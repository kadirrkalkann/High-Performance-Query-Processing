#pragma once
#include <string>
#include <vector>
#include <variant>
#include <memory>
#include <algorithm>

#include "Operator.hpp"
#include "tpch.hpp"
#include "predicate.hpp"

namespace p2c {



struct VisitOperand {
  std::string operator()(IUExp exp){
    return fmt::format("db.column_reference(\"{}\")", exp.iu->name);
  }
  template <typename T>
  std::string operator()(ConstExp<T> exp){
    Type type = type_tag<T>::tag;
    auto constVar = genVar("const");
    if (type == Type::Date){
      auto dateVar = genVar("date");
      auto dateStr = exp.compile();
      // Strip parentheses if present
      if (dateStr.front() == '(' && dateStr.back() == ')') {
        dateStr = dateStr.substr(1, dateStr.length() - 2);
      }
      fmt::print("std::string {}(\"{}\");\n", dateVar, dateStr);
      fmt::print("date {0} = stringToType<date>({1}.data(), {1}.size());\n", constVar, dateVar);
    }else{
      fmt::print("{} {} = {};\n", TYPE_NAMES[(int)type], constVar, exp.compile());
    }
    return fmt::format("pred::ConstVal{{ Type::{}, &{} }}", TYPE_ENUM_NAMES[(int)type], constVar);
  }
};

struct TablePredicateExp;
class TablePredicateOperand {
    // a table predicate operand is either a constant expression
    // or a reference to a column (represented by IUExp)
    template<typename... Ts>
    using TypeErasedExp = std::variant<IUExp, ConstExp<Ts>...>;
    using Operand = p2c_type_template<TypeErasedExp>::type;
    Operand value;
    friend TablePredicateExp;

    TablePredicateOperand(IUExp exp) : value(exp) {}
    template<typename T> 
    TablePredicateOperand(ConstExp<T> exp) : value(exp) {}
public:
    // constructor for column reference
    static TablePredicateOperand column(IU* iu) { return TablePredicateOperand{IUExp(iu)}; }
    // constructor for constant value
    template<typename T>
    static TablePredicateOperand constant(T x) { return TablePredicateOperand{ConstExp<T>(x)}; }

    std::string compile(){
      return std::visit(VisitOperand(), value);
    };

    bool is_column() const {
        return std::holds_alternative<IUExp>(value);
    }

    IU* getIU() const {
        if (std::holds_alternative<IUExp>(value)) {
            return std::get<IUExp>(value).iu;
        }
        throw std::logic_error("Operand is not a column (IUExp)");
    }
};

struct TablePredicateExp : public Exp {
 pred::Kind pred;                 // comparison operator
 TablePredicateOperand lhs, rhs;  // left and right operands

 TablePredicateExp(pred::Kind pred, TablePredicateOperand lhs, TablePredicateOperand rhs) : pred(pred), lhs(lhs), rhs(rhs) {}

 std::string compile() override {
    std::string cmp;
    #define CASE(enum_value, comp)\
        case pred::Kind::enum_value:\
            cmp = comp; break;
    switch (pred){
        CASE(LessThan, "<")
        CASE(LessThanEqual, "<=")
        CASE(Equal, "==")
        CASE(GreaterThan, ">")
        CASE(GreaterThanEqual, ">=")
        CASE(NotEqual, "!=")
        default:
            throw std::logic_error("Unknown comparison!");
    }
    #undef CASE
    return fmt::format("{} {} {}", lhs.compile(), cmp, rhs.compile());
 }

 IUSet iusUsed() override {
    auto extractIus = [](auto& operand) -> IUSet {
      return operand.iusUsed();
    };
    return std::visit(extractIus, lhs.value) | std::visit(extractIus, rhs.value);
 }

 
 
};

// convenience functions for creating table predicates with comparison operators
using Cmp = TablePredicateExp;
using Op = TablePredicateOperand;
// clang-format off
inline Cmp operator<(const Op& lhs, const Op& rhs)  { return Cmp{pred::Kind::LessThan,         lhs, rhs}; }
inline Cmp operator<=(const Op& lhs, const Op& rhs) { return Cmp{pred::Kind::LessThanEqual,    lhs, rhs}; }
inline Cmp operator==(const Op& lhs, const Op& rhs) { return Cmp{pred::Kind::Equal,            lhs, rhs}; }
inline Cmp operator!=(const Op& lhs, const Op& rhs) { return Cmp{pred::Kind::NotEqual,         lhs, rhs}; }
inline Cmp operator>(const Op& lhs, const Op& rhs)  { return Cmp{pred::Kind::GreaterThan,      lhs, rhs}; }
inline Cmp operator>=(const Op& lhs, const Op& rhs) { return Cmp{pred::Kind::GreaterThanEqual, lhs, rhs}; }
// clang-format on

// table scan operator




struct VectorScan : public Operator {

    // Add pointer to store scan counts
    const std::unordered_map<std::string, int>* scanCounts;
    // IU storage for all available attributes
    std::vector<IU> attributes;
    // relation name
    std::string relName;
    // Predicates to evaluate
    std::vector<std::unique_ptr<TablePredicateExp>> predicates;
    //totalvectorscancount
    int totalScansForThisTable = 0;

    // constructor
    explicit VectorScan(const std::string& relName) 
        : relName(relName), scanCounts(nullptr) {
        // get relation info from schema
        auto it = TPCH::schema.find(relName);
        assert(it != TPCH::schema.end());
        auto& rel = it->second;
        // create IUs for all available attributes
        attributes.reserve(rel.size());
        for (auto& att : rel) attributes.emplace_back(IU{att.first, att.second});
        
        if (scanCounts && scanCounts->find(relName) != scanCounts->end()) {
            totalScansForThisTable = scanCounts->at(relName);
        }
    }


    explicit VectorScan(const std::string& relName, 
                const std::unordered_map<std::string, int>* counts) 
        : relName(relName), scanCounts(counts) {
        // get relation info from schema
        auto it = TPCH::schema.find(relName);
        assert(it != TPCH::schema.end());
        auto& rel = it->second;
        // create IUs for all available attributes
        attributes.reserve(rel.size());
        for (auto& att : rel) attributes.emplace_back(IU{att.first, att.second});

        if (scanCounts && scanCounts->find(relName) != scanCounts->end()) {
            totalScansForThisTable = scanCounts->at(relName);
        }
    }

    // Add a predicate to evaluate
    void addPredicate(std::unique_ptr<TablePredicateExp> pred) {
        predicates.push_back(std::move(pred));
    }

    // destructor
    ~VectorScan() {}

    IUSet availableIUs() override {
        IUSet result;
        for (auto& iu : attributes) result.add(&iu);
        return result;
    }

    
    
    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {

       

       

        

        auto globalStringBuffer = genVar("globalStringBuffer");

        fmt::print("ParallelTupleBuffer<std::tuple<char>> {};\n",
        globalStringBuffer);

        // Load columns
        std::vector<IU*> required_vec(required.begin(), required.end());
        std::sort(required_vec.begin(), required_vec.end(), [this](IU* a, IU* b) {
            return getColumnIndex(a->name) < getColumnIndex(b->name);
        });

        




      

        std::unordered_map<IU*, std::string> bufferNames;

        auto l_orderkey_buffer = genVar("l_orderkey_buffer");
        auto l_suppkey = genVar("col_l_suppkey");


        

        if(totalScansForThisTable > 1) {

                    for (IU* iu : required_vec) {
                    
                        std::string bufferName = genVar(iu->varname);  // e.g., "l_orderkey_buffer_0"
                    
                        // Store in map
                        bufferNames[iu] = bufferName;
                    
                        fmt::print("auto& {} = hpqp::g_columnBufferRegistry.getOrInit<{}>(\"{}\", {}, db.num_rowgroups(\"{}\"));\n",
                            bufferName,tname(iu->type), relName, getColumnIndexExpr(*iu), relName);
                }

                


            }
        

        


       

      
     




        genBlock(fmt::format("parallel_for(BlockedRange{{0, db.num_rowgroups(\"{}\")}}, [&](BlockedRange rowgroups)", relName), [&] {

            //fmt::print("std::cout  << \" totalrowgouprs = \"<< db.num_rowgroups(\"{}\")  << std::endl;\n",relName);
             

              fmt::print("auto& localStringBuffer = {}.local();\n", globalStringBuffer);
        
        fmt::print("PQLScan scan(db, \"{}\");\n", relName);
        init();  // downstream init

        if (!predicates.empty()) {
            for (size_t i = 0; i < predicates.size(); ++i) {
                auto& pred = *predicates[i];
                handleOperand(pred.lhs, i, "lhs");
                handleOperand(pred.rhs, i, "rhs");
            }

            fmt::print("TablePredicate tablePreds{{\n"); 
            for (size_t i = 0; i < predicates.size(); ++i) {
                if (i > 0) fmt::print(",\n");
                generatePredicateComparison(*predicates[i], i);
            }
            fmt::print("}};\n");
            fmt::print("VectorizedPredicateEvaluator evaluator(scan, tablePreds);\n");
        }

   


        genBlock("for (size_t rgid = rowgroups.begin; rgid < rowgroups.end; ++rgid)", [&] {


            for (IU* iu : required) {

                

                //fmt::print("auto chunk_infos_{} = scan.get_chunk_info_new(rgid, {});\n", iu->varname,  getColumnIndexExpr(*iu) );

                //fmt::print("std::cout  << \" relName = \"<< \"{}\" << \" rgid = \"<< rgid << \" col = \"<< {}  << \" chunk_ptr = \"<< chunk_infos_{}.chunk_ptr << \" data_ptr = \" << chunk_infos_{}.data_ptr  << \" data_size =  \" << chunk_infos_{}.data_size << \" total_size =  \" << chunk_infos_{}.total_size << std::endl;\n",relName, getColumnIndexExpr(*iu), iu->varname,iu->varname,iu->varname, iu->varname, iu->varname , iu->varname    );
                

                //fmt::print("auto chunk_infos_{} = scan.get_chunk_info_new(rgid, {});\n", iu->varname,  getColumnIndexExpr(*iu) );

                //fmt::print("std::cout  << \" relName = \"<< \"{}\" << \" rgid = \"<< rgid << \" col = \"<< {}  << \" data_ptr = \"<< chunk_infos_{}.data_ptr << \" size = \"<< chunk_infos_{}.size << std::endl;\n",relName, getColumnIndexExpr(*iu), iu->varname ,  iu->varname );
                

                //fmt::print("scan.collect_pages(chunk_infos_{}.file_offset, chunk_infos_{}.size);\n", iu->varname,  iu->varname );


                

                   
                     
                
            }

            if (!predicates.empty()) {


            

            


            

           


            /*fmt::print("auto infos = scan.get_chunk_infos(rgid, std::array<unsigned, 2>{{5, 6}});\n");

            fmt::print(" auto ranges = scan.coalesce_ranges(infos);\n" );
            fmt::print(" scan.collect_pages(ranges[0].first, ranges[0].second);\n" );*/


             //fmt::print("std::cout  << \" Total distinct 4KB pages accessed: = \"<< scan.accessed_pages.size()  << std::endl;\n");



           






            
                    
                    fmt::print("EvaluatedPredicate predResult = evaluator.evaluateAllPredicates(rgid);\n");
                    fmt::print(" const std::vector<size_t>& sel_vec = predResult.selected_indices;\n");
                     genBlock("if (sel_vec.empty())", [&] {
                        //fmt::print("std::cout  << \" empty = \"<<  std::endl;\n");
                        fmt::print("continue;\n");



                    });

                     


                }

            
            

            for (size_t i = 0; i < required_vec.size(); ++i) {
                IU* iu = required_vec[i];
                int current_idx = getColumnIndex(iu->name);
                
                // Check if this column starts a consecutive sequence
                std::vector<int> consecutive_indices;
                consecutive_indices.push_back(current_idx);
                
                // Look ahead to find consecutive columns
                size_t j = i + 1;
                while (j < required_vec.size()) {
                    IU* next_iu = required_vec[j];
                    int next_idx = getColumnIndex(next_iu->name);
                    if (next_idx == current_idx + consecutive_indices.size()) {
                        consecutive_indices.push_back(next_idx);
                        ++j;
                    } else {
                        break;
                    }
                }
                
                if (consecutive_indices.size() > 100) {




                    // Generate coalesced column loading for consecutive columns
                    std::string type_list;
                    std::string var_list;
                    std::string index_list;
                    
                    for (size_t k = 0; k < consecutive_indices.size(); ++k) {
                        if (k > 0) {
                            type_list += ", ";
                            var_list += ", ";
                            index_list += ", ";
                        }
                        
                        // Find the IU for this index
                        IU* col_iu = nullptr;
                        for (IU* req_iu : required_vec) {
                            if (getColumnIndex(req_iu->name) == consecutive_indices[k]) {
                                col_iu = req_iu;
                                break;
                            }
                        }
                        
                        type_list += tname(col_iu->type);
                        var_list += fmt::format("col_{}", col_iu->varname);
                        index_list += std::to_string(consecutive_indices[k]);
                    }
                    
                    fmt::print("auto [{}] = scan.get_coalesced_column_chunks<{}>(rgid, std::array<unsigned, {}>{{{}}});\n",
                        var_list, type_list, consecutive_indices.size(), index_list);
                    
                    // Skip the columns we just handled
                    i = j - 1;
                } else {
                    // Single column - load normally
                    
                    /*auto start = genVar("start");
                    auto end = genVar("end");
                    fmt::print("auto {} = std::chrono::high_resolution_clock::now();", start);*/
                    if(totalScansForThisTable > 100) {

                        std::string bufferName = bufferNames.at(iu);  // safe if iu was in required_vec
                        //fmt::print("// Use buffer: {}\n", bufferName);

                        fmt::print("auto* col_{} = {}.load(rgid);\n",
                            iu->varname, bufferName);
    
    
                            genBlock(fmt::format("if (!col_{})", iu->varname) , [&] {
                                fmt::print("auto chunk = scan.get_column_chunk<{}>(rgid, {});\n",
                                     tname(iu->type), getColumnIndexExpr(*iu));
                                
                                    fmt::print("{}.store(rgid, std::move(chunk));\n",
                                        bufferName,iu->varname);

                             fmt::print("col_{} = {}.load(rgid);\n",
                            iu->varname, bufferName);
        
        
                            });


                    }
                    else{
                        fmt::print("auto col_{} = scan.get_column_chunk<{}>(rgid, {});\n",
                                    iu->varname, tname(iu->type), getColumnIndexExpr(*iu));
                    }
                    
                    
                   
                    
                   


                        
                        


                     
                        /*fmt::print("auto {} = std::chrono::high_resolution_clock::now();", end);
                        fmt::print("{} += std::chrono::duration_cast<std::chrono::microseconds>({} - {}).count();", total_time, end, start);*/

                       
                }
            }

            

            if (!predicates.empty()) {

                // Loop over rows in the row group
            genBlock("for (size_t i : sel_vec)", [&] {

                //fmt::print("std::cout  << \" find index = \"<< i <<  std::endl;\n");
                


                for (IU* iu : required) {

                    std::string type = tname(iu->type);
                    if (type == "std::string_view") {
                         auto original = genVar("original");
                         auto stable_ptr = genVar("stable_ptr");


                        
                        

                        fmt::print("std::string_view {} = col_{}[i];\n", original, iu->varname);
                         fmt::print("char* {} = localStringBuffer.storeBytes({}.size());\n",stable_ptr, original);
                         fmt::print("std::memcpy({}, {}.data(), {}.size());\n",stable_ptr, original, original);
                         fmt::print("std::string_view {}({}, {}.size());\n", iu->varname, stable_ptr, original);
                        
                    }

                    else {
                       provideIU(iu, fmt::format("col_{}[i]", iu->varname));
                    }
                    
                }
                consume();  // downstream consume
            });


                }

            if (predicates.empty()) {

                fmt::print("size_t rowCount = scan.rows_in_rowgroup(rgid);\n");
            // Loop over rows in the row group
            genBlock("for (size_t i = 0; i < rowCount; ++i)", [&] {

                for (IU* iu : required) {

                    std::string type = tname(iu->type);
                    if (type == "std::string_view") {
                         auto original = genVar("original");
                         auto stable_ptr = genVar("stable_ptr");


                        
                        

                        fmt::print("std::string_view {} = col_{}[i];\n", original, iu->varname);
                         fmt::print("char* {} = localStringBuffer.storeBytes({}.size());\n",stable_ptr, original);
                         fmt::print("std::memcpy({}, {}.data(), {}.size());\n",stable_ptr, original, original);
                         fmt::print("std::string_view {}({}, {}.size());\n", iu->varname, stable_ptr, original);
                        
                    }

                    else {
                       provideIU(iu, fmt::format("col_{}[i]", iu->varname));
                    }
                    
                }
                consume();  // downstream consume
            });


                }

             

            
        });
    });

    
    fmt::print(");\n");  // end of parallel_for

   
    //fmt::print("std::cout  << \" total time: = \"<<  {}  << std::endl;\n", total_time);
    fmt::print("{}.finalize();\n", globalStringBuffer);

   

    }

     IU* getIU(const std::string& attName) {
        for (IU& iu : attributes)
            if (iu.name == attName) return &iu;
        throw;
    }

    private:
    int getColumnIndex(const std::string& column_name) const {
        int idx = 0;
        for (const auto& col : TPCH::schema.at(relName)) {
            if (col.first == column_name) return idx;
            ++idx;
        }
        throw std::runtime_error("Column not found in schema");
    }

    std::string getColumnIndexExpr(const IU& iu) const {
        return std::to_string(getColumnIndex(iu.name));
    }

    // Helper function to handle operand code generation
    void handleOperand(TablePredicateOperand& operand, size_t predIndex, const std::string& side) {
        if (operand.is_column()) {
            IU* iu = operand.getIU();
            if (tname(iu->type) == "int32_t") {
                fmt::print("auto type{}_{} = p2c::Type::Integer;\n", predIndex, side);
            } else if (tname(iu->type) == "date") {
                fmt::print("auto type{}_{} = p2c::Type::Date;\n", predIndex, side);
            } else if (tname(iu->type) == "char") {
                fmt::print("auto type{}_{} = p2c::Type::Char;\n", predIndex, side);
            } else if (tname(iu->type) == "std::string_view") {
                fmt::print("auto type{}_{} = p2c::Type::String;\n", predIndex, side);
            } else if (tname(iu->type) == "double") {
                fmt::print("auto type{}_{} = p2c::Type::Double;\n", predIndex, side);
            } else {
                fmt::print("auto type{}_{} = p2c::Type::{};\n", predIndex, side, tname(iu->type));
            }
            fmt::print("auto index{}_{} = {};\n", predIndex, side, getColumnIndexExpr(*iu));
        } else {
            fmt::print("auto constpart{}_{} = {};\n", predIndex, side, operand.compile());
        }
    }

    // Helper function to generate predicate comparison code
    void generatePredicateComparison(TablePredicateExp& pred, size_t predIndex) {
        std::string predKind;
        switch (pred.pred) {
            case pred::Kind::LessThan: predKind = "pred::Kind::LessThan"; break;
            case pred::Kind::LessThanEqual: predKind = "pred::Kind::LessThanEqual"; break;
            case pred::Kind::Equal: predKind = "pred::Kind::Equal"; break;
            case pred::Kind::GreaterThan: predKind = "pred::Kind::GreaterThan"; break;
            case pred::Kind::GreaterThanEqual: predKind = "pred::Kind::GreaterThanEqual"; break;
            case pred::Kind::NotEqual: predKind = "pred::Kind::NotEqual"; break;
            default: throw std::runtime_error("Unknown predicate kind");
        }

        fmt::print("    pred::Cmp{{\n");
        fmt::print("        .pred = {},\n", predKind);
        
        // Handle lhs
        if (pred.lhs.is_column()) {
            fmt::print("        .lhs = pred::ColRef{{ type{}_lhs, index{}_lhs }},\n", predIndex, predIndex);
        } else {
            fmt::print("        .lhs = constpart{}_lhs,\n", predIndex);
        }

        // Handle rhs
        if (pred.rhs.is_column()) {
            fmt::print("        .rhs = pred::ColRef{{ type{}_rhs, index{}_rhs }}\n", predIndex, predIndex);
        } else {
            fmt::print("        .rhs = constpart{}_rhs\n", predIndex);
        }
        
        fmt::print("    }}\n");
    }

    

   
};

} // namespace p2c