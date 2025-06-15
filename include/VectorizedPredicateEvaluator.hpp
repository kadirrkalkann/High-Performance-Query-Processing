#pragma once
#include <vector>
#include <variant>
#include <numeric>
#include <bitset>
#include <cassert>
#include <cstring>
#include "predicate.hpp"
#include "pqlitedb.hpp"
#include "compression.hpp"

namespace p2c {

struct EvaluatedPredicate {
    std::vector<bool> bitmap;
};

class VectorizedPredicateEvaluator {
    PQLScan scan;
    TablePredicate predicates;

public:
    VectorizedPredicateEvaluator(const PQLScan& pqlscan, TablePredicate tablePredicates)
        : scan(pqlscan), predicates(tablePredicates) {}

    EvaluatedPredicate evaluateAllPredicates(unsigned rowgroup) {
        size_t rowCount = scan.rows_in_rowgroup(rowgroup);
        std::vector<bool> bitmap(rowCount, true);  // Start with all true

        for (const auto& cmp : predicates.restrictions) {
            auto lhs = cmp.lhs;
            auto rhs = cmp.rhs;

            // Only support column op constant for now
            assert(lhs.is_column() && rhs.is_constant());

            auto colRef = std::get<pred::ColRef>(lhs.value);
            auto constVal = std::get<pred::ConstVal>(rhs.value);

            if (colRef.type == Type::Integer) {
                apply_pred<int32_t>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
            } else if (colRef.type == Type::Double) {
                apply_pred<double>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
            } else if (colRef.type == Type::Date) {
                apply_pred<date>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
            } else {
                throw std::runtime_error("Unsupported type in predicate evaluator");
            }
        }

        return EvaluatedPredicate{bitmap};
    }

private:
    template<typename T>
    void apply_pred(std::vector<bool>& bitmap, unsigned rowgroup, int col_idx,
                    const pred::ConstVal& rhs, pred::Kind kind) {
        const auto* chunk = scan.get_column_chunk(rowgroup, col_idx);
        auto column = pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);

        T constant = *reinterpret_cast<T*>(rhs.val);

        for (size_t i = 0; i < bitmap.size(); ++i) {
            if (!bitmap[i]) continue;
            T val = column[i];
            if (!compare(val, constant, kind)) {
                bitmap[i] = false;
            }
        }
    }

    template <typename T>
    bool compare(T lhs, T rhs, pred::Kind kind) {
        switch (kind) {
            case pred::Kind::Equal: return lhs == rhs;
            case pred::Kind::NotEqual: return lhs != rhs;
            case pred::Kind::LessThan: return lhs < rhs;
            case pred::Kind::LessThanEqual: return lhs <= rhs;
            case pred::Kind::GreaterThan: return lhs > rhs;
            case pred::Kind::GreaterThanEqual: return lhs >= rhs;
            default: throw std::logic_error("Unknown comparison kind");
        }
    }
};

}  // namespace p2c
