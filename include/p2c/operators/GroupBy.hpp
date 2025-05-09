#pragma once
#include "Operator.hpp"

namespace p2c {

// Generic Aggregate function, look at tpch_q18_mod.cpp for an example implementation
struct Aggregate {
  IU* inputIU;  // IU to aggregate (is nullptr when aggFn==Count)
  IU resultIU;

  Aggregate(const std::string& name, IU* _inputIU) : inputIU(_inputIU), resultIU(std::move(name), _inputIU->type) {}
  Aggregate(std::string name, Type type) : inputIU(nullptr), resultIU(std::move(name), type) {}

  virtual std::string genInitValue() = 0;
  virtual std::string genUpdate(std::string oldValueRef) = 0;
};

// Sample concrete implementation of an aggregate function
struct CountAggregate : Aggregate {
  CountAggregate(std::string name) : Aggregate(name, Type::Integer) {}
  std::string genInitValue() override { return "1"; }
  std::string genUpdate(std::string oldValueRef) override { return fmt::format("{} + 1", oldValueRef); }
};

struct SumAggregate : Aggregate {
  SumAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
  std::string genInitValue() override {return fmt::format("{}", inputIU->varname); }
  std::string genUpdate(std::string oldValueRef) override {
    return fmt::format("{} + {}", oldValueRef, inputIU->varname);
  }
};

struct MaxAggregate : Aggregate {
  MaxAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
  std::string genInitValue() override { return fmt::format("{}", inputIU->varname); }
  std::string genUpdate(std::string oldValueRef) override {
    return fmt::format("std::max({}, {})", oldValueRef, inputIU->varname);
  }
};

struct MinAggregate : Aggregate {
    MinAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
    std::string genInitValue() override { return fmt::format("{}", inputIU->varname); }
    std::string genUpdate(std::string oldValueRef) override {
      return fmt::format("std::min({}, {})", oldValueRef, inputIU->varname);
    }
  };

  struct AnyAggregate : Aggregate {
    AnyAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
    std::string genInitValue() override { return fmt::format("{}", inputIU->varname); }
    std::string genUpdate(std::string oldValueRef) override {
      return oldValueRef;
    }
  };

// group by operator
struct GroupBy : public Operator {
    std::unique_ptr<Operator> input;
    IUSet groupKeyIUs;
    std::vector<std::unique_ptr<Aggregate>> aggs;
    IU ht{"aggHT", Type::Undefined};

    // constructor
    GroupBy(std::unique_ptr<Operator> input, const IUSet& groupKeyIUs)
        : input(std::move(input)), groupKeyIUs(groupKeyIUs) {}

    // destructor
    ~GroupBy() {}

    void addAggregate(std::unique_ptr<Aggregate> agg) { aggs.emplace_back(std::move(agg)); }

    std::vector<IU*> resultIUs() {
        std::vector<IU*> v;
        for (auto& agg : aggs) v.push_back(&agg->resultIU);
        return v;
    }

    IUSet inputIUs() {
        IUSet v;
        for (auto& agg : aggs)
            if (agg->inputIU) v.add(agg->inputIU);
        return v;
    }

    IUSet availableIUs() override { return groupKeyIUs | IUSet(resultIUs()); }

    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {
      IUSet requiredIUs =  inputIUs() | groupKeyIUs ;
  
      // Create tuple buffer → for materialization phase (flattened → only payload!)
      auto tupleBufVar = genVar("tupleBuffer");
      auto localBufVar = genVar("localBuf");
  
      fmt::print("ParallelTupleBuffer<std::tuple<{}, {}>> {};\n",
        formatTypes(groupKeyIUs.v),
        formatTypes(inputIUs().v),
        tupleBufVar);

    // Materialize group keys + input IUs
    input->produce(requiredIUs, [&]() {
        fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);
        fmt::print("new (raw) std::tuple<{}, {}>({}, {});\n",
            formatTypes(groupKeyIUs.v),
            formatTypes(inputIUs().v),
            formatVarnames(groupKeyIUs.v),
            formatVarnames(inputIUs().v));
    }, [&]() {
        fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
    });
  
      // Finalize materialization
    fmt::print("{}.finalize();\n", tupleBufVar);

    // Define hash table
    fmt::print("unordered_map<tuple<{}>, tuple<{}>> {};\n",
        formatTypes(groupKeyIUs.v),
        formatTypes(resultIUs()),
        ht.varname);

    // Outer loop: for (auto& buf : tupleBufVar)
    genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {

        // Inner loop: for (auto& block : buf.buffers())
        genBlock("for (auto& block : buf.buffers())", [&]() {

            
            
              
        
            

                auto tupleType = fmt::format("std::tuple<{}, {}>", formatTypes(groupKeyIUs.v), formatTypes(inputIUs().v));
                fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<{}>);\n", tupleType);
                fmt::print("auto* tuples = reinterpret_cast<{}*>(base);\n", tupleType);

                auto key = std::make_tuple(std::get<0>(input), std::get<1>(input));
                

            // Loop over tuples
            genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
                fmt::print("auto key = std::make_tuple({});\n", formatVarnames(groupKeyIUs.v));
                fmt::print("auto& input = tuples[i];\n");
                fmt::print("auto it = {}.find(key);\n", ht.varname);

                // if (it == ht.end())
                genBlock(fmt::format("if (it == {}.end())", ht.varname), [&]() {
                    std::vector<std::string> initValues;
                    for (unsigned i = 0; i < aggs.size(); i++) {
                        std::string inputRef = fmt::format("std::get<{}>(input)", i);
                        std::string initVal = aggs[i]->inputIU ? inputRef : aggs[i]->genInitValue();
                        initValues.push_back(initVal);
                    }
                    fmt::print("{}.insert({{key, std::make_tuple({})}});\n",
                              ht.varname, fmt::join(initValues, ", "));
                });

                // else block for updating aggregates
                genBlock("else", [&]() {
                    fmt::print("auto& agg = it->second;\n");
                    for (unsigned i = 0; i < aggs.size(); i++) {
                        std::string inputRef = fmt::format("std::get<{}>(input)", i);
                        std::string updateExpr;
                        if (aggs[i]->inputIU) {
                            updateExpr = fmt::format("std::get<{}>(agg) + {}", i, inputRef);
                        } else {
                            updateExpr = fmt::format("std::get<{}>(agg)", i);  // or keep same
                        }
                        fmt::print("std::get<{}>(agg) = {};\n", i, updateExpr);
                    }
                });
            });
        });
    });

  
      // Emit phase
      genBlock(fmt::format("for (auto& [key, agg] : {})", ht.varname), [&]() {
          for (unsigned i = 0; i < groupKeyIUs.v.size(); i++) {
              IU* iu = groupKeyIUs.v[i];
              provideIU(iu, fmt::format("get<{}>(key)", i));
          }
  
          for (unsigned i = 0; i < aggs.size(); i++) {
              IU* iu = &aggs[i]->resultIU;
              provideIU(iu, fmt::format("get<{}>(agg)", i));
          }
  
          consume();
      });
  }
  
  
  
  

  IU* getIU(const std::string& attName) {
    for (IU* iu : groupKeyIUs.v) {
        if (iu->name == attName)  
            return iu;
    }
    for (const auto& agg : aggs) {
        if (agg->resultIU.name == attName)  
            return &agg->resultIU;
    }
    throw std::runtime_error("Unknown IU requested in GroupBy: " + attName);
}
};

}  // namespace p2c