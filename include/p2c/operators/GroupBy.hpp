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

    void produce(const IUSet& required, ConsumerFn consume,MorselInitFn init) override {
      IUSet requiredIUs = groupKeyIUs | inputIUs();

      // create the hash table
      fmt::print("unordered_map<tuple<{}>, tuple<{}>> {};\n",
          formatTypes(groupKeyIUs.v),
          formatTypes(resultIUs()),
          ht.varname);
  
      // push hash table
      input->produce(requiredIUs, [&]() {
  
          // Create group key
          fmt::print("auto key = std::make_tuple({});\n", formatVarnames(groupKeyIUs.v));
          fmt::print("auto it = {}.find(key);\n", ht.varname);
  
          // new group
          fmt::print("if (it == {}.end()) {{\n", ht.varname);
          std::vector<std::string> initValues;
          for (const auto& agg : aggs) {
            auto initVal = agg->genInitValue();
            initValues.push_back(initVal);
        }
  
          fmt::print("{}.insert({{key, std::make_tuple({})}});\n",
              ht.varname, fmt::join(initValues, ", "));
          fmt::print("}} else {{\n");
  
          // existing
          fmt::print("auto& agg = it->second;\n");
          for (unsigned i = 0; i < aggs.size(); i++) {
              const auto& agg = aggs[i];
              auto updateExpr = agg->genUpdate(fmt::format("std::get<{}>(agg)", i));
              fmt::print("std::get<{}>(agg) = {};\n", i, updateExpr);
          }
          fmt::print("}}\n");
      }, init);
  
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
