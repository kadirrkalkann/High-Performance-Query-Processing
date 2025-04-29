#pragma once
#include "Operator.hpp"
#include "expression.hpp"

namespace p2c {

// hash join operator
struct HashJoin : public Operator {
    std::unique_ptr<Operator> left;
    std::unique_ptr<Operator> right;
    std::vector<IU*> leftKeyIUs, rightKeyIUs;
    IU ht{"joinHT", Type::Undefined};
    
    HashJoin(std::unique_ptr<Operator> left,
        std::unique_ptr<Operator> right,
        const std::vector<IU*>& leftKeyIUs,
        const std::vector<IU*>& rightKeyIUs)
   : left(std::move(left)),
     right(std::move(right)),
     leftKeyIUs(leftKeyIUs),
     rightKeyIUs(rightKeyIUs) {}

virtual ~HashJoin() {}
};

}  // namespace p2c
