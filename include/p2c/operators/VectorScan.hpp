#pragma once
#include <string>
#include <vector>
#include <variant>
#include <memory>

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
      fmt::print("std::string {}(\"{}\");\n", dateVar, exp.compile());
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
    // IU storage for all available attributes
    std::vector<IU> attributes;
    // relation name
    std::string relName;
    // Predicates to evaluate
    std::vector<std::unique_ptr<TablePredicateExp>> predicates;

    // constructor
    explicit VectorScan(const std::string& relName) : relName(relName) {
        // get relation info from schema
        auto it = TPCH::schema.find(relName);
        assert(it != TPCH::schema.end());
        auto& rel = it->second;
        // create IUs for all available attributes
        attributes.reserve(rel.size());
        for (auto& att : rel) attributes.emplace_back(IU{att.first, att.second});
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



        genBlock(fmt::format("parallel_for(BlockedRange{{0, db.num_rowgroups(\"{}\")}}, [&](BlockedRange rowgroups)", relName), [&] {
             

              fmt::print("auto& localStringBuffer = {}.local();\n", globalStringBuffer);
        
        fmt::print("PQLScan scan(db, \"{}\");\n", relName);
        init();  // downstream init

        genBlock("for (size_t rgid = rowgroups.begin; rgid < rowgroups.end; ++rgid)", [&] {
            // Load columns
            for (IU* iu : required) {

                std::string type = tname(iu->type);
                   

                   
                      fmt::print("auto col_{} = scan.get_column_chunk<{}>(rgid, {});\n",
                        iu->varname, tname(iu->type), getColumnIndexExpr(*iu));
                    
                
            }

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
        });
    });
    fmt::print(");\n");  // end of parallel_for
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

    

   
};

} // namespace p2c
