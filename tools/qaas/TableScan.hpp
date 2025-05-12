#include "Operator.hpp"

class TableScan final : public Operator {
    static int selCount;
    static size_t cardinality;
    
    std::string tableName;
    std::vector<Expression> restrictions;
    std::unordered_map<IU, std::string> columnName;

    void compileRestriction(Expression& expr){
        std::string input = operatorName;
        operatorName = fmt::format("selection{}", operatorCount++);
        fmt::print("auto {} = make_unique<Selection>(std::move({}), {});\n",
            operatorName, input, expr.compile(operatorName));
    }
public:
    static std::string largestTable;

    TableScan(const nlohmann::json& op) {
        tableName = op["tablename"];
        operatorName = fmt::format("{}{}", tableName, operatorCount++);
        for (const auto& attr : op["attributes"]) {
            IU iu(attr["iu"]["iu"].get<std::string>(), attr["iu"]["type"]["type"].get<std::string>());
            providedIus.insert(iu);
            columnName[iu] = attr["name"];
        }

        for (const auto& cond : op["restrictions"]){
            const std::string& mode = cond["mode"];
            if (mode == "expression"){
                restrictions.emplace_back(cond["value"]);
                continue;
            }
            nlohmann::json restriction = {{"expression", "compare"}};
            restriction["direction"] = cond["mode"];
            int attribute = cond["attribute"];
            restriction["left"] = op["attributes"][attribute]["iu"];
            restriction["left"]["expression"] = "iuref";
            restriction["right"] = cond["value"];
            if (mode == "[]"){
                restriction["direction"] = ">=";
            }
        
            restrictions.emplace_back(restriction);
            if (mode == "[]"){
                restriction["direction"] = "<=";
                restriction["right"] = cond["upper"];
                restrictions.emplace_back(restriction);
            }
        } 

        for (const auto& res : op["residuals"]){
            restrictions.emplace_back(res);
        }

        // determine largest table
        if (op["cardinality"] > cardinality){
            cardinality = op["cardinality"];
            largestTable = tableName;
        }
    }

    std::string compile(std::unordered_set<IU> requestedIUs) override {
        fmt::print("auto {} = make_unique<Scan>(\"{}\");\n", operatorName, tableName);

        for (const auto& iu : providedIus){
             fmt::print("IU* {} = {}->getIU(\"{}\");\n", iu.name, operatorName, columnName[iu]);
        }

        std::string inputName = operatorName;
        for (const auto& restr : restrictions){
            std::string iuName = restr.compile(inputName);
            fmt::print("auto selIu{} = make_unique<IUExp>({});\n", selCount++, iuName);
            fmt::print("auto sel{0} = make_unique<Selection>(std::move({1}), make_unique<IUExp>({2}));\n", operatorCount, inputName, iuName);
            inputName = fmt::format("sel{}", operatorCount++);
        }
        return inputName;
    };
};