#pragma once
#include "Operator.hpp"

namespace p2c {

// combined sort and limit (fixed size) operator
struct TopK : public Operator {
    std::unique_ptr<Operator> input;
    std::vector<IU*> keyIUs;
    std::vector<bool> desc;
    IU cmp{"custom_cmp", Type::Undefined};
    IU pq{"priority_queue", Type::Undefined};
    IU buffer{"vector", Type::Undefined};
    int limit;
 
    // constructor
    TopK(std::unique_ptr<Operator> input, const std::vector<IU*>& keyIUs, const std::vector<bool>& desc, int limit) 
       : input(std::move(input)), keyIUs(keyIUs), desc(desc), limit(limit)  {
       assert(keyIUs.size() == desc.size());
    }
 
    // destructor
    ~TopK() {}
 
    IUSet availableIUs() override {
      throw std::runtime_error{"Implement me!"};
    }
 
    void produce(const IUSet& required, ConsumerFn consume) override {
      throw std::runtime_error{"Implement me!"};
    };
 };
 
}  // namespace p2c 