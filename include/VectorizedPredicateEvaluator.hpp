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

            // Handle column-to-column comparison
            if (lhs.is_column() && rhs.is_column()) {
                auto lhsColRef = std::get<pred::ColRef>(lhs.value);
                auto rhsColRef = std::get<pred::ColRef>(rhs.value);

                if (lhsColRef.type == Type::Integer && rhsColRef.type == Type::Integer) {
                    apply_col_col_pred<int32_t>(bitmap, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Double && rhsColRef.type == Type::Double) {
                    apply_col_col_pred<double>(bitmap, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Date && rhsColRef.type == Type::Date) {
                    apply_col_col_pred<date>(bitmap, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Char && rhsColRef.type == Type::Char) {
                    apply_col_col_pred<char>(bitmap, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::String && rhsColRef.type == Type::String) {
                    apply_col_col_pred<std::string_view>(bitmap, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else {
                    throw std::runtime_error("Unsupported type combination in predicate evaluator: " + 
                        std::to_string(static_cast<int>(lhsColRef.type)) + " and " + 
                        std::to_string(static_cast<int>(rhsColRef.type)));
                }
            }
            // Handle column-to-constant comparison
            else if (lhs.is_column() && rhs.is_constant()) {
                auto colRef = std::get<pred::ColRef>(lhs.value);
                auto constVal = std::get<pred::ConstVal>(rhs.value);

                if (colRef.type == Type::Integer) {
                    apply_pred<int32_t>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Double) {
                    apply_pred<double>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Date) {
                    apply_pred<date>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Char) {
                    apply_pred<char>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::String) {
                    apply_pred<std::string_view>(bitmap, rowgroup, colRef.index, constVal, cmp.pred);
                } else {
                    throw std::runtime_error("Unsupported type in predicate evaluator: " + 
                        std::to_string(static_cast<int>(colRef.type)));
                }
            }
            // Handle constant-to-column comparison by swapping operands and inverting predicate
            else if (lhs.is_constant() && rhs.is_column()) {
                auto colRef = std::get<pred::ColRef>(rhs.value);
                auto constVal = std::get<pred::ConstVal>(lhs.value);
                pred::Kind invertedPred = invertPredicate(cmp.pred);

                if (colRef.type == Type::Integer) {
                    apply_pred<int32_t>(bitmap, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Double) {
                    apply_pred<double>(bitmap, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Date) {
                    apply_pred<date>(bitmap, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Char) {
                    apply_pred<char>(bitmap, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::String) {
                    apply_pred<std::string_view>(bitmap, rowgroup, colRef.index, constVal, invertedPred);
                } else {
                    throw std::runtime_error("Unsupported type in predicate evaluator: " + 
                        std::to_string(static_cast<int>(colRef.type)));
                }
            }
            else {
                throw std::runtime_error("Unsupported operand combination in predicate evaluator");
            }
        }

        return EvaluatedPredicate{bitmap};
    }

private:
    pred::Kind invertPredicate(pred::Kind kind) {
        switch (kind) {
            case pred::Kind::LessThan: return pred::Kind::GreaterThan;
            case pred::Kind::LessThanEqual: return pred::Kind::GreaterThanEqual;
            case pred::Kind::Equal: return pred::Kind::Equal;
            case pred::Kind::GreaterThan: return pred::Kind::LessThan;
            case pred::Kind::GreaterThanEqual: return pred::Kind::LessThanEqual;
            case pred::Kind::NotEqual: return pred::Kind::NotEqual;
            default: throw std::logic_error("Unknown comparison kind");
        }
    }

    template<typename T>
    void apply_col_col_pred(std::vector<bool>& bitmap, unsigned rowgroup, int lhs_col_idx,
                          int rhs_col_idx, pred::Kind kind) {
        const auto* lhs_chunk = scan.get_column_chunk(rowgroup, lhs_col_idx);
        const auto* rhs_chunk = scan.get_column_chunk(rowgroup, rhs_col_idx);
        
        auto lhs_column = pqlite::PQLColumnCompression<T>::decompress(lhs_chunk->data, lhs_chunk->size_bytes, lhs_chunk->encoding);
        auto rhs_column = pqlite::PQLColumnCompression<T>::decompress(rhs_chunk->data, rhs_chunk->size_bytes, rhs_chunk->encoding);

        for (size_t i = 0; i < bitmap.size(); ++i) {
            if (!bitmap[i]) continue;
            T lhs_val = lhs_column[i];
            T rhs_val = rhs_column[i];
            if (!compare(lhs_val, rhs_val, kind)) {
                bitmap[i] = false;
            }
        }
    }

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
