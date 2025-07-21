#include "Operator.hpp"
#include "TableScan.hpp"
#include "Join.hpp"
#include "Map.hpp"
#include "GroupBy.hpp"
#include "Sort.hpp"
#include "EarlyExecution.hpp"
#include "Select.hpp"

#include "UmbraWebinterfaceConnector.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>

#include "json.hpp"

// Working Q01 - Q10, Q12, Q14, Q17 - Q21
// TODO PG Q11 singletonjoin
// TODO PG Q13 Non star count, left outer join
// TODO PG Q15 pipelinebreakerscan, singletonjoin
// TODO PG Q16 count distinct, rightantijoin (untested)

int Expression::exprCount = 0;
int Operator::operatorCount = 0;
int TableScan::selCount = 0;
bool TableScan::USE_PQLITE = false;
bool TableScan::VECTORIZED_EXPRESSIONS = false;
std::string TableScan::largestTable = "";
size_t TableScan::cardinality;
std::unordered_map<std::string, p2c::Type> IU::knownTypes = {};

std::string loadFileToString(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("Failed to open file: " + filename);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Function to count VectorScans during first pass
void countVectorScans(const nlohmann::json& op, std::unordered_map<std::string, int>& scanCounts) {
    const std::string& type = op["operator"];
    
    if (type == "tablescan" && TableScan::USE_PQLITE) {
        std::string tableName = op["tablename"];
        scanCounts[tableName]++;
    }
    
    // Recursively process child operators
    if (type == "join") {
        countVectorScans(op["left"], scanCounts);
        countVectorScans(op["right"], scanCounts);
    } else if (type == "groupby" || type == "sort" || type == "map" || 
               type == "earlyexecution" || type == "select") {
        if (op.contains("input")) {
            countVectorScans(op["input"], scanCounts);
        }
    }
}

std::unique_ptr<Operator> translateOperator(const nlohmann::json& op) {
    const std::string& type = op["operator"];
    if (type == "join") {
        return std::make_unique<Join>(op, translateOperator(op["left"]), translateOperator(op["right"]));
    } else if (type == "groupby") {
        return std::make_unique<GroupBy>(op, translateOperator(op["input"]));
    } else if (type == "sort") {
        return std::make_unique<Sort>(op, translateOperator(op["input"]));
    } else if (type == "map") {
        return std::make_unique<Map>(op, translateOperator(op["input"]));
    } else if (type == "tablescan") {
        return std::make_unique<TableScan>(op);
    } else if (type == "earlyexecution") {
        return std::make_unique<EarlyExecution>(op, translateOperator(op["input"]));
    }else if (type == "select"){
        return std::make_unique<Select>(op, translateOperator(op["input"]));
    }
    throw std::runtime_error{"operator " + type + " is not implemented!"};
}

int main(int argc, char** argv) {
    assert(argc == 2 || argc == 3);
    
    std::string folder = "queries/definitions/";
    folder += argv[1];
    std::string query = loadFileToString(folder + "/definition.sql");

    int mode = 0;
    if (argc == 3){
        mode = atoi(argv[2]);
    }
    TableScan::USE_PQLITE = mode > 0;
    TableScan::VECTORIZED_EXPRESSIONS = mode > 1;
    
    auto map = UmbraWebInterfaceConnector::getPlan(query);
    auto j = nlohmann::json::parse(map);
    const auto& step = j["optimizersteps"][6]["plan"];
    
    // First pass: count VectorScans
    std::unordered_map<std::string, int> vectorScanCounts;
    countVectorScans(step["plan"], vectorScanCounts);

    // Set flag in TableScan if we have counts
    TableScan::hasVectorScanCounts = !vectorScanCounts.empty() && TableScan::USE_PQLITE;

    
    // Generate code
    fmt::print("#include \"../../includes.hpp\"\n");
    fmt::print("#include \"result.hpp\"\n");
    fmt::print("int main(){{\n");
    fmt::print("UserBenchmarkParameters ubp;\n");
    fmt::print("ubp.largestTable = \"{}\";\n", "lineitem");
    
    // Generate VectorScan count declarations
    if (!vectorScanCounts.empty() && TableScan::USE_PQLITE) {
        fmt::print("// VectorScan usage count per table\n");
        fmt::print("static const std::unordered_map<std::string, int> vectorScanCounts = {{\n");
        
        bool first = true;
        for (const auto& [table, count] : vectorScanCounts) {
            if (!first) fmt::print(",\n");
            first = false;
            fmt::print("    {{\"{}\", {}}}", table, count);
        }
        
        fmt::print("\n}};\n\n");
        
        // Also generate a comment for clarity
        fmt::print("// Table scan summary:\n");
        for (const auto& [table, count] : vectorScanCounts) {
            fmt::print("// - Table '{}' will be scanned {} time{}\n", 
                     table, count, count > 1 ? "s" : "");
        }
        fmt::print("\n");
    }
    
    // Second pass: generate actual operators
    auto rootOperator = translateOperator(step["plan"]);
    
    std::unordered_set<IU> outputIus;
    std::string rootName = rootOperator->compile(outputIus);

    std::vector<std::string> formattedOutputIus;
    std::vector<std::string> names;
    for (const auto& outputValue : step["output"]) {
        Expression expr(outputValue["iu"], outputValue["name"]);
        names.push_back(fmt::format("\"{}\"", outputValue["name"]));
        formattedOutputIus.push_back(expr.compile(rootName));
    }
    
    fmt::print(
        "produce(std::move({}), std::vector<IU*>{{{}}}, std::vector<std::string>{{{}}}, make_unique<AssertTupleSink>(expectedValues), ubp);\n",
        rootName, fmt::join(formattedOutputIus, ", "), fmt::join(names, ","));
    fmt::print("return 0;\n}}\n");
    return 0; 
}