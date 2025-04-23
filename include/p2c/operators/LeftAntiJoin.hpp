#pragma once
#include "HashJoin.hpp"

namespace p2c {

// hash join operator
struct LeftAntiJoin : public HashJoin {
    IU iterator{"iterator", Type::Undefined};

    // constructor
    LeftAntiJoin(std::unique_ptr<Operator> left, std::unique_ptr<Operator> right,
             const std::vector<IU*>& leftKeyIUs,const std::vector<IU*>& rightKeyIUs, std::unique_ptr<Exp>(joinCond)){}

    // destructor
    ~LeftAntiJoin() {}

    void produce(const IUSet& required, ConsumerFn consume) override {
        throw std::runtime_error{"Implement me!"};
    }

    IUSet availableIUs() override { throw std::runtime_error{"Implement me!"}; }
};

}  // namespace p2c
