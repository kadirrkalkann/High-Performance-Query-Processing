#pragma once
#include <initializer_list>
#include <unordered_map>
#include <string>
#include <cstddef>
#include <filesystem>
#include <utility>

#include "pqlite.hpp"
#include "types.hpp"
#include "predicate.hpp"

namespace p2c {

class PQLDatabase {
    // TODO assignment 5 implement this class
public:
    PQLDatabase(std::string pqldir){
        throw std::runtime_error("Implement me!");
    }

    template <typename T>
    p2c::DataColumn<T> get_column_chunk(const std::string& rel, const std::string& column_name, size_t rgid) {
        throw std::runtime_error("Implement me!");
    }

    size_t rows_in_rowgroup(std::string relName, size_t index) {
        return get_table(relName).getRowGroup(index).rows;
    }

    size_t num_rowgroups(const std::string& table) const {
        return get_table(table).getFooter().row_group_count();
    }

    int64_t estimate_scale_factor() {
      return lround(static_cast<double>(lineitem.tupleCount) / (6e6 + 2e4));  // approx. scale factor
    }

    /// some of the provided code uses lineitem to estimate the scale factor
    // TODO update this value during constructor
    struct {
        size_t tupleCount = 6001215;
    } lineitem;

    pqlite::PQLiteFile& get_table(const std::string& table) const {
       throw std::runtime_error{"Implement me!"};
    }
};


// You may change the interface of this method
class PQLScan {
public:
    PQLScan(const PQLDatabase& db, const std::string& table) {}

    [[gnu::always_inline]] const pqlite::PQLColumnChunk* get_column_chunk(unsigned rowgroup, unsigned col) const {
        throw std::runtime_error{"Implement me!"};
    }

    template<typename T>
    [[gnu::always_inline]] DataColumn<T> get_column_chunk(unsigned rowgroup, unsigned col) const {
        throw std::runtime_error{"Implement me!"};
    }

    size_t rows_in_rowgroup(unsigned rowgroup) const {
        throw std::runtime_error{"Implement me!"};
    }
};

}  // namespace p2c

