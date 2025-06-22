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

    
private:
    std::unordered_map<std::string, pqlite::PQLFileReader> table_files;
    std::unordered_map<std::string, std::pair<p2c::Type, int>> col_defs;
public:
    PQLDatabase(std::string pqldir) {
        using namespace std::filesystem;
        for (const auto& tbl : directory_iterator(pqldir)) {
            if (tbl.path().extension() == ".pqlite") {
                std::string tablename = tbl.path().stem().string();
                table_files[tablename] = pqlite::PQLFileReader(tbl.path().c_str());

                auto* file = table_files[tablename].data();  // FileMapping<T>::data() returns T*
                auto& footer = file->getFooter();            
                for (size_t i = 0; i < footer.column_count(); ++i) {
                    std::string colname = std::string(footer.column_name_at(i));
                    col_defs[colname] = std::make_pair(p2c::Type::Undefined, static_cast<int>(i));
                }

                size_t tupleCount = 0;
                for (size_t i = 0; i < footer.row_group_count(); ++i)
                    tupleCount += file->getRowGroup(i).row_count();

                if (tablename == "lineitem") lineitem.tupleCount = tupleCount;
                else if (tablename == "orders") orders.tupleCount = tupleCount;
                else if (tablename == "customer") customer.tupleCount = tupleCount;
                else if (tablename == "supplier") supplier.tupleCount = tupleCount;
                else if (tablename == "part") part.tupleCount = tupleCount;
                else if (tablename == "partsupp") partsupp.tupleCount = tupleCount;
                else if (tablename == "nation") nation.tupleCount = tupleCount;
                else if (tablename == "region") region.tupleCount = tupleCount;
            }
        }
    }

    template <typename T>
    p2c::DataColumn<T> get_column_chunk(const std::string& rel, const std::string& column_name, size_t rgid) {
        auto& table = get_table(rel);  // returns PQLiteFile&
        auto& footer = table.getFooter();

        int col_idx = -1;
        for (size_t i = 0; i < footer.column_count(); ++i) {
            if (footer.column_name_at(i) == column_name) {
                col_idx = static_cast<int>(i);
                break;
            }
        }
        if (col_idx == -1)
            throw std::runtime_error("Column not found: " + column_name);

        const auto& rowgroup = table.getRowGroup(rgid);
        const auto* chunk = rowgroup.column_chunk_at(col_idx);
        return pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);
    }

    size_t rows_in_rowgroup(std::string relName, size_t index) {
        return get_table(relName).getRowGroup(index).row_count();
    }

    size_t num_rowgroups(const std::string& table) const {
        return get_table(table).getFooter().row_group_count();


    }

    //This scale factor is used to estimate the relative size of the data

    int64_t estimate_scale_factor() {
      return lround(static_cast<double>(lineitem.tupleCount) / (6e6 + 2e4));  // approx. scale factor
    }

    /// some of the provided code uses lineitem to estimate the scale factor
    // TODO update this value during constructor
    //6001215 is a reference baseline for scale factor 1.
    // Structs for each table with tupleCount field
    struct { size_t tupleCount = 0; } 
        customer, lineitem, nation, orders, part, partsupp, region, supplier;

    pqlite::PQLiteFile& get_table(const std::string& table) const {
        return *table_files.at(table).data();  // Get pointer and dereference
    }
};


// You may change the interface of this method
class PQLScan {
public:
    PQLScan(const PQLDatabase& db, const std::string& table)
        : db_(db), table_(table) {}

    [[gnu::always_inline]] const pqlite::PQLColumnChunk* get_column_chunk(unsigned rowgroup, unsigned col) const {
        auto& pqlfile = db_.get_table(table_);
        return pqlfile.getRowGroup(rowgroup).column_chunk_at(col);
    }

    template<typename T>
    [[gnu::always_inline]] DataColumn<T> get_column_chunk(unsigned rowgroup, unsigned col) const {
        const auto* chunk = get_column_chunk(rowgroup, col);
        return pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);
    }

    size_t rows_in_rowgroup(unsigned rowgroup) const {
        return db_.get_table(table_).getRowGroup(rowgroup).row_count();
    }

    struct ChunkInfo {
        size_t column_index;
        size_t file_offset;
        size_t size;
    };

    ChunkInfo get_chunk_info(unsigned rowgroup, unsigned col) const {
        auto& file = db_.get_table(table_);
        auto& rg = file.getRowGroup(rowgroup);
        auto& footer = file.getFooter();

        auto [rel_chunk_offset, size] = rg.chunk_relative_offset_and_size(col);
        size_t row_group_offset = footer.row_group_file_offset(rowgroup);

        size_t chunk_data_offset = reinterpret_cast<const std::byte*>(rg.data + rg.offsets.chunk_data)
                                 - reinterpret_cast<const std::byte*>(&file);

        size_t file_offset = row_group_offset + chunk_data_offset + rel_chunk_offset;
        return {col, file_offset, size};
    }

    std::vector<ChunkInfo> get_chunk_infos(unsigned rowgroup, std::span<const unsigned> columns) const {
        std::vector<ChunkInfo> out;
        out.reserve(columns.size());
        for (unsigned col : columns) {
            out.push_back(get_chunk_info(rowgroup, col));
        }
        return out;
    }


private:
    const PQLDatabase& db_;
    std::string table_;
};

}  // namespace p2c

