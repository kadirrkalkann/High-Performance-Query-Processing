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
    const auto* chunk = scan.get_column_chunk(rowgroup, col_idx);
    T constant = *reinterpret_cast<const T*>(rhs.val);

    std::vector<size_t> new_sel_vec;

    // First case: Bitpacking (only if fixed-width type)
    if constexpr (!p2c::type_tag<T>::is_variable_size) {
        
        if (chunk->encoding == pqlite::PQLEncoding::Bitpacking) {
            //std::cout << "Applying bitpacking filter for type: " << type_name(chunk->type) << std::endl;
            auto* page = reinterpret_cast<const pqlite::BitpackedPage<T>*>(chunk->data);
            filter_bit<T>(page, kind, constant, sel_vec, new_sel_vec);
            sel_vec = std::move(new_sel_vec);
            return;
        }
    }

    // Second case: Dictionary (only for strings)
    if constexpr (p2c::type_tag<T>::tag == p2c::Type::String) {
        
        if (chunk->encoding == pqlite::PQLEncoding::Dictionary) {
            //std::cout << "Applying dictionary filter for type: " << type_name(chunk->type) << std::endl;
            auto* page = reinterpret_cast<const pqlite::DictionaryPage<T>*>(chunk->data);
            filter_dic(page, kind, constant, sel_vec, new_sel_vec);
            sel_vec = std::move(new_sel_vec);
            return;
        }
    }

    // Fallback: Generic decompression and filtering
    //std::cout << "Applying generic decompression filter for type: "  << type_name(chunk->type) << std::endl;
    auto column = pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);
    for (size_t idx : sel_vec) {
        T val = column[idx];
        if (compare(val, constant, kind)) {
            new_sel_vec.push_back(idx);
        }
    }

    sel_vec = std::move(new_sel_vec);
}



    template<typename T>
    void filter_bit(const pqlite::BitpackedPage<T>* page,
                    pred::Kind kind,
                    T constant,
                    const std::vector<size_t>& sel_vec,
                    std::vector<size_t>& out_indices) {
        using bucket = typename pqlite::BitpackedPage<T>::bucket;
        const bucket* data = page->data;
        unsigned bits = page->bits_per_value;
        size_t values_per_bucket = sizeof(bucket) * 8 / bits;
        bucket mask = (static_cast<bucket>(1) << bits) - 1;
        T ref = page->reference;

        for (size_t idx : sel_vec) {
            size_t i = idx / values_per_bucket;
            size_t j = idx % values_per_bucket;
            bucket b = data[i];

            T val;
            if constexpr (std::is_same_v<T, p2c::date>) {
                val.value = static_cast<int32_t>((b >> (j * bits)) & mask) + ref.value;
            } else {
                val = static_cast<T>((b >> (j * bits)) & mask) + ref;
            }


            if (compare(val, constant, kind)) {
                out_indices.push_back(idx);
            }
        }
    }


    void filter_dic(const pqlite::DictionaryPage<std::string_view>* page,
                    pred::Kind kind,
                    const std::string_view& constant,
                    const std::vector<size_t>& sel_vec,
                    std::vector<size_t>& out_indices) {
        auto* dict = page->values();
        auto* offsets = page->offsets();

        for (size_t idx : sel_vec) {
            uint16_t dict_idx = dict[idx];
            std::string_view val(reinterpret_cast<const char*>(page->data + offsets[dict_idx]),
                                offsets[dict_idx + 1] - offsets[dict_idx]);
            if (compare(val, constant, kind)) {
                out_indices.push_back(idx);
            }
        }
    }

    inline const char* type_name(p2c::Type type) {
        using enum p2c::Type;  // C++20 style (or remove this and use full names)
        switch (type) {
            case Integer: return "Integer";
            case Double: return "Double";
            case Char: return "Char";
            case String: return "String";
            case Date: return "Date";
            default: return "Unknown";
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
