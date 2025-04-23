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
  std::string genInitValue() override { throw std::runtime_error{"Implement me!"}; }
  std::string genUpdate(std::string oldValueRef) override { throw std::runtime_error{"Implement me!"}; }
};

struct SumAggregate : Aggregate {
  SumAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
  std::string genInitValue() override { throw std::runtime_error{"Implement me!"}; }
  std::string genUpdate(std::string oldValueRef) override {
    throw std::runtime_error{"Implement me!"};
  }
};

struct MaxAggregate : Aggregate {
  MaxAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
  std::string genInitValue() override { throw std::runtime_error{"Implement me!"}; }
  std::string genUpdate(std::string oldValueRef) override {
    throw std::runtime_error{"Implement me!"};
  }
};

struct MinAggregate : Aggregate {
    MinAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
    std::string genInitValue() override { return fmt::format("{}", inputIU->varname); }
    std::string genUpdate(std::string oldValueRef) override {
      throw std::runtime_error{"Implement me!"};
    }
  };

  struct AnyAggregate : Aggregate {
    AnyAggregate(std::string name, IU* _inputIU) : Aggregate(name, _inputIU) {}
    std::string genInitValue() override { return fmt::format("{}", inputIU->varname); }
    std::string genUpdate(std::string oldValueRef) override {
      throw std::runtime_error{"Implement me!"};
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

    void produce(const IUSet& required, ConsumerFn consume) override {
      throw std::runtime_error{"Implement me!"};
    }

    IU* getIU(const std::string& attName) {
      throw std::runtime_error{"Implement me!"};
    }
};

}  // namespace p2c
