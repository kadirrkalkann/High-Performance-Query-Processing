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


#define APPLY_TYPED_PREDICATE(type_enum, cpp_type, action) \
    case Type::type_enum: \
        action(cpp_type{}); \
        break;

#define DISPATCH_ALL_TYPES(colRef, action) \
    switch(colRef.type) { \
        APPLY_TYPED_PREDICATE(Integer, int32_t, action) \
        APPLY_TYPED_PREDICATE(Double, double, action) \
        APPLY_TYPED_PREDICATE(Date, date, action) \
        APPLY_TYPED_PREDICATE(Char, char, action) \
        APPLY_TYPED_PREDICATE(String, std::string_view, action) \
        default: \
            throw std::runtime_error("Unsupported type in predicate evaluator: " + \
                std::to_string(static_cast<int>(colRef.type))); \
    }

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

        
        
        

       // And change your lambda definitions to use tag dispatch instead of template syntax:
for (const auto& cmp : restrictions) {
    auto lhs = cmp.lhs;
    auto rhs = cmp.rhs;

    // Handle column-to-column comparison
    if (lhs.is_column() && rhs.is_column()) {
        auto lhsColRef = std::get<pred::ColRef>(lhs.value);
        auto rhsColRef = std::get<pred::ColRef>(rhs.value);

        if (lhsColRef.type != rhsColRef.type) {
            throw std::runtime_error("Type mismatch in column-column comparison");
        }

        auto apply_col_col = [&](auto type_tag) {
            using T = decltype(type_tag);
            apply_col_col_pred<T>(sel_vec, rowgroup, lhsColRef.index, rhsColRef.index, cmp.pred);
        };

        DISPATCH_ALL_TYPES(lhsColRef, apply_col_col)
    }
    // Handle column-to-constant comparison
    else if (lhs.is_column() && rhs.is_constant()) {
        auto colRef = std::get<pred::ColRef>(lhs.value);
        auto constVal = std::get<pred::ConstVal>(rhs.value);

        auto apply_col_const = [&](auto type_tag) {
            using T = decltype(type_tag);
            apply_pred<T>(sel_vec, rowgroup, colRef.index, constVal, cmp.pred);
        };

        DISPATCH_ALL_TYPES(colRef, apply_col_const)
    }
    // Handle constant-to-column comparison by swapping operands and inverting predicate
    else if (lhs.is_constant() && rhs.is_column()) {
        auto colRef = std::get<pred::ColRef>(rhs.value);
        auto constVal = std::get<pred::ConstVal>(lhs.value);
        pred::Kind invertedPred = invertPredicate(cmp.pred);

        auto apply_const_col = [&](auto type_tag) {
            using T = decltype(type_tag);
            apply_pred<T>(sel_vec, rowgroup, colRef.index, constVal, invertedPred);
        };

        DISPATCH_ALL_TYPES(colRef, apply_const_col)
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

        // Updated to use new API
        auto [lhs_metadata, lhs_data] = scan.get_column_chunk_pred(rowgroup, lhs_col_idx);
        auto [rhs_metadata, rhs_data] = scan.get_column_chunk_pred(rowgroup, rhs_col_idx);

        auto lhs_column = pqlite::PQLColumnCompression<T>::decompress(lhs_data, lhs_metadata->size_bytes, lhs_metadata->encoding);
        auto rhs_column = pqlite::PQLColumnCompression<T>::decompress(rhs_data, rhs_metadata->size_bytes, rhs_metadata->encoding);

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
        // Updated to use new API
        auto [metadata, data] = scan.get_column_chunk_pred(rowgroup, col_idx);
        T constant = *reinterpret_cast<const T*>(rhs.val);

        std::vector<size_t> new_sel_vec;

        // STEP 1: Block-level early termination checks
        if (can_skip_block<T>(metadata, data, constant, kind)) {
            // Early exit: no matches possible in this entire block
            sel_vec.clear();
            return;
        }

        // STEP 2: Your existing compression-aware evaluation
        // First case: Bitpacking (only for integer types and date)
        if constexpr (std::is_integral_v<T> || std::is_same_v<T, p2c::date>) {
            if (metadata->encoding == pqlite::PQLEncoding::Bitpacking) {
                auto* page = reinterpret_cast<const pqlite::BitpackedPage<T>*>(data);
                filter_bit<T>(page, kind, constant, sel_vec, new_sel_vec);
                sel_vec = std::move(new_sel_vec);
                return;
            }
        }

        // Second case: Dictionary (only for strings)
        if constexpr (p2c::type_tag<T>::tag == p2c::Type::String) {
            if (metadata->encoding == pqlite::PQLEncoding::Dictionary) {
                auto* page = reinterpret_cast<const pqlite::DictionaryPage<T>*>(data);
                filter_dic(page, kind, constant, sel_vec, new_sel_vec);
                sel_vec = std::move(new_sel_vec);
                return;
            }
        }

        // Fallback: Generic decompression and filtering
        auto column = pqlite::PQLColumnCompression<T>::decompress(data, metadata->size_bytes, metadata->encoding);
        for (size_t idx : sel_vec) {
            T val = column[idx];
            if (compare(val, constant, kind)) {
                new_sel_vec.push_back(idx);
            }
        }

        sel_vec = std::move(new_sel_vec);
    }

    // Updated can_skip_block to use separated metadata/data
    template<typename T>
    bool can_skip_block(const pqlite::PQLColumnChunkMetadata* metadata, const std::byte* data, 
                        T constant, pred::Kind kind) {
        // For bitpacking: check if predicate can be satisfied given min/max possible values
        // Only applies to integer types and date
        if constexpr (std::is_integral_v<T> || std::is_same_v<T, p2c::date>) {
            if (metadata->encoding == pqlite::PQLEncoding::Bitpacking) {
                auto* page = reinterpret_cast<const pqlite::BitpackedPage<T>*>(data);
                return can_skip_bitpacked_block(page, constant, kind);
            }
        }

        // For dictionary: check if constant exists in dictionary
        if constexpr (p2c::type_tag<T>::tag == p2c::Type::String) {
            if (metadata->encoding == pqlite::PQLEncoding::Dictionary) {
                auto* page = reinterpret_cast<const pqlite::DictionaryPage<T>*>(data);
                return can_skip_dictionary_block(page, constant, kind);
            }
        }

        // For other encodings, can't skip without more metadata
        return false;
    }



// Helper for bitpacking early termination
template<typename T>
bool can_skip_bitpacked_block(const pqlite::BitpackedPage<T>* page, T constant, pred::Kind kind) {
    // Bitpacking only works with integer types
    static_assert(std::is_integral_v<T> || std::is_same_v<T, p2c::date>, 
                  "Bitpacking only supported for integral types and date");
    
    T ref = page->reference;
    unsigned bits = page->bits_per_value;
    
    T max_delta;
    if constexpr (std::is_same_v<T, p2c::date>) {
        max_delta.value = (static_cast<int32_t>(1) << bits) - 1;
    } else {
        max_delta = (static_cast<T>(1) << bits) - 1;
    }
    
    T min_val = ref;
    T max_val;
    if constexpr (std::is_same_v<T, p2c::date>) {
        max_val.value = ref.value + max_delta.value;
    } else {
        max_val = ref + max_delta;
    }

    // Check if predicate can never be satisfied
    switch (kind) {
        case pred::Kind::Equal:
            return constant < min_val || constant > max_val;
        case pred::Kind::NotEqual:
            return min_val == max_val && min_val == constant; // All values same and equal to constant
        case pred::Kind::LessThan:
            return constant <= min_val; // All values >= min_val >= constant
        case pred::Kind::LessThanEqual:
            return constant < min_val;
        case pred::Kind::GreaterThan:
            return constant >= max_val; // All values <= max_val <= constant
        case pred::Kind::GreaterThanEqual:
            return constant > max_val;
        default:
            return false;
    }
}

// Helper for dictionary early termination
bool can_skip_dictionary_block(const pqlite::DictionaryPage<std::string_view>* page, 
                              const std::string_view& constant, pred::Kind kind) {
    // For equality: if constant not in dictionary, skip entire block
    if (kind == pred::Kind::Equal) {
        return !dictionary_contains(page, constant);
    }
    
    // For inequality: if constant not in dictionary, all values satisfy !=
    if (kind == pred::Kind::NotEqual) {
        return dictionary_contains(page, constant) && dictionary_size(page) == 1;
    }
    
    // For other comparisons, would need sorted dictionary or more metadata
    return false;
}

// Helper to check if dictionary contains a value
bool dictionary_contains(const pqlite::DictionaryPage<std::string_view>* page, 
                        const std::string_view& constant) {
    
    size_t dict_size = dictionary_size(page);
    
    auto* offsets = page->offsets();
    
    for (size_t i = 0; i < dict_size; i++) {
        std::string_view dict_val(reinterpret_cast<const char*>(page->data + offsets[i]),
                                 offsets[i + 1] - offsets[i]);
        if (dict_val == constant) {
            return true;
        }
    }
    return false;
}

size_t dictionary_size(const pqlite::DictionaryPage<std::string_view>* page) {
    return page->unique_count;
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

    /*inline const char* type_name(p2c::Type type) {
        using enum p2c::Type;  // C++20 style (or remove this and use full names)
        switch (type) {
            case Integer: return "Integer";
            case Double: return "Double";
            case Char: return "Char";
            case String: return "String";
            case Date: return "Date";
            default: return "Unknown";
        }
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