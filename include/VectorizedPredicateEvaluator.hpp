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
    std::vector<size_t> selected_indices;
};

class VectorizedPredicateEvaluator {
    PQLScan scan;
    TablePredicate predicates;

public:
    VectorizedPredicateEvaluator(const PQLScan& pqlscan, TablePredicate tablePredicates)
        : scan(pqlscan), predicates(tablePredicates) {}

    EvaluatedPredicate evaluateAllPredicates(unsigned rowgroup) {
        size_t rowCount = scan.rows_in_rowgroup(rowgroup);
        std::vector<size_t> sel_vec(rowCount);
        std::iota(sel_vec.begin(), sel_vec.end(), 0);

        auto restrictions = predicates.restrictions;

        // Sort restrictions based on the cost of evaluating them
        
        /*std::sort(restrictions.begin(), restrictions.end(), [&](const auto& a, const auto& b) {
            auto get_colref = [](const pred::Cmp& cmp) -> std::optional<pred::ColRef> {
                if (std::holds_alternative<pred::ColRef>(cmp.lhs.value)) {
                    return std::get<pred::ColRef>(cmp.lhs.value);
                } else if (std::holds_alternative<pred::ColRef>(cmp.rhs.value)) {
                    return std::get<pred::ColRef>(cmp.rhs.value);
                } else {
                    return std::nullopt;
                }
            };

            auto a_col = get_colref(a);
            auto b_col = get_colref(b);

            auto a_cost = a_col ? predicateCost(*a_col) : std::numeric_limits<int>::max();
            auto b_cost = b_col ? predicateCost(*b_col) : std::numeric_limits<int>::max();

            return a_cost < b_cost;
        });*/

        for (const auto& cmp : restrictions) {
            auto lhs = cmp.lhs;
            auto rhs = cmp.rhs;

            // Handle column-to-column comparison
            if (lhs.is_column() && rhs.is_column()) {
                auto lhsColRef = std::get<pred::ColRef>(lhs.value);
                auto rhsColRef = std::get<pred::ColRef>(rhs.value);

                if (lhsColRef.type == Type::Integer && rhsColRef.type == Type::Integer) {
                    apply_col_col_pred<int32_t>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Double && rhsColRef.type == Type::Double) {
                    apply_col_col_pred<double>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Date && rhsColRef.type == Type::Date) {
                    apply_col_col_pred<date>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::Char && rhsColRef.type == Type::Char) {
                    apply_col_col_pred<char>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
                } else if (lhsColRef.type == Type::String && rhsColRef.type == Type::String) {
                    apply_col_col_pred<std::string_view>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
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
                    apply_pred<int32_t>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Double) {
                    apply_pred<double>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Date) {
                    apply_pred<date>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::Char) {
                    apply_pred<char>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
                } else if (colRef.type == Type::String) {
                    apply_pred<std::string_view>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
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
                    apply_pred<int32_t>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Double) {
                    apply_pred<double>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Date) {
                    apply_pred<date>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::Char) {
                    apply_pred<char>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
                } else if (colRef.type == Type::String) {
                    apply_pred<std::string_view>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
                } else {
                    throw std::runtime_error("Unsupported type in predicate evaluator: " + 
                        std::to_string(static_cast<int>(colRef.type)));
                }
            }
            else {
                throw std::runtime_error("Unsupported operand combination in predicate evaluator");
            }
        }

        return EvaluatedPredicate{sel_vec};
    }

private:

    // This function is a placeholder for the cost estimation logic.

    /*int predicateCost(const pred::ColRef& colRef) const {
        switch (colRef.type) {
            case Type::Integer:
            case Type::Date:
            case Type::Char:
                return 0; // very cheap
            case Type::Double:
                return 1; // moderately expensive
            case Type::String:
                return 2; // expensive
            default:
                return 3; // unknown/very expensive
        }
    }*/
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
    void apply_col_col_pred(std::vector<size_t>& sel_vec, unsigned rowgroup, int lhs_col_idx,
                            int rhs_col_idx, pred::Kind kind) {
        const auto* lhs_chunk = scan.get_column_chunk(rowgroup, lhs_col_idx);
        const auto* rhs_chunk = scan.get_column_chunk(rowgroup, rhs_col_idx);

        auto lhs_column = pqlite::PQLColumnCompression<T>::decompress(lhs_chunk->data, lhs_chunk->size_bytes, lhs_chunk->encoding);
        auto rhs_column = pqlite::PQLColumnCompression<T>::decompress(rhs_chunk->data, rhs_chunk->size_bytes, rhs_chunk->encoding);

        std::vector<size_t> new_sel_vec;
        for (size_t idx : sel_vec) {
            if (compare(lhs_column[idx], rhs_column[idx], kind)) {
                new_sel_vec.push_back(idx);
            }
        }

        sel_vec = std::move(new_sel_vec);
    }


    template<typename T>
    void apply_pred(std::vector<size_t>& sel_vec, unsigned rowgroup, int col_idx,
                    const pred::ConstVal& rhs, pred::Kind kind) {

        /*if (chunk->encoding == EncodingKind::DICTIONARY && std::is_same_v<T, std::string_view>) {
            apply_pred_dict(sel_vec, rowgroup, col_idx, rhs, kind);
            return;
        }*/
        const auto* chunk = scan.get_column_chunk(rowgroup, col_idx);
        auto column = pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);

        T constant = *reinterpret_cast<T*>(rhs.val);

        std::vector<size_t> new_sel_vec;
        for (size_t idx : sel_vec) {
            T val = column[idx];
            if (compare(val, constant, kind)) {
                new_sel_vec.push_back(idx);
            }
        }

        sel_vec = std::move(new_sel_vec);
    }

    /*void apply_pred_dict(std::vector<size_t>& sel_vec, unsigned rowgroup, int col_idx,
                        const pred::ConstVal& rhs, pred::Kind kind) {
        const auto* chunk = scan.get_column_chunk(rowgroup, col_idx);
        const auto& dict = chunk->dictionary;  // Assume you have access

        std::string_view target(reinterpret_cast<const char*>(rhs.val), rhs.len);  // len should be passed in rhs

        int dict_index = -1;
        for (size_t i = 0; i < dict.size(); ++i) {
            if (compare<std::string_view>(dict[i], target, pred::Kind::Equal)) {
                dict_index = static_cast<int>(i);
                break;
            }
        }

        if (dict_index == -1 && kind == pred::Kind::Equal) {
            sel_vec.clear();  // constant doesn't exist in dictionary
            return;
        }

        auto indices = pqlite::PQLColumnCompression<int32_t>::decode_dict_indices(chunk->data, chunk->size_bytes);

        std::vector<size_t> new_sel_vec;
        for (size_t idx : sel_vec) {
            if (compare(indices[idx], dict_index, kind)) {
                new_sel_vec.push_back(idx);
            }
        }

        sel_vec = std::move(new_sel_vec);
    }*/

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
