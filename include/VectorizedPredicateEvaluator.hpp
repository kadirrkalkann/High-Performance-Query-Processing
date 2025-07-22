#pragma once
#include <vector>
#include <variant>
#include <numeric>

#include "predicate.hpp"
#include "pqlitedb.hpp"

namespace p2c {

struct EvaluatedPredicate {};

// Only relevant for assignment 6
class VectorizedPredicateEvaluator {
    PQLScan scan;
    TablePredicate predicates;

public:
    VectorizedPredicateEvaluator(const PQLScan& pqlscan, TablePredicate tablePredicates) : scan(pqlscan), predicates(tablePredicates){}

    EvaluatedPredicate evaluateAllPredicates(unsigned rowgroup){
        throw std::runtime_error{"Implement me!"};
    }
};

}  // namespace p2c
