#pragma once
#include <initializer_list>
#include <unordered_map>
#include <string>
#include <cstddef>
#include <filesystem>
#include <utility>
#include <set>

#include "pqlite.hpp"
#include "types.hpp"
#include "predicate.hpp"
#include "encoding.hpp"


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

        struct ChunkInfoNew {
            size_t chunk_ptr;
            size_t data_ptr;
            size_t data_size;
            size_t total_size;

        };

        ChunkInfoNew get_chunk_info_new(unsigned rowgroup, unsigned col) const {
            auto& file = db_.get_table(table_);
            auto& rg = file.getRowGroup(rowgroup);
            
            auto [chunk_ptr, header_size] = rg.chunk_info(col);
            
            
            return {reinterpret_cast<size_t>(chunk_ptr),  reinterpret_cast<size_t>(chunk_ptr->data), chunk_ptr->size_bytes, header_size + chunk_ptr->size_bytes};
        }


       // New coalesced column chunks function
    template<typename... Types>
    [[gnu::always_inline]] std::tuple<DataColumn<Types>...> get_coalesced_column_chunks(
        unsigned rowgroup, 
        std::array<unsigned, sizeof...(Types)> col_indices) const {
        
        auto& pqlfile = db_.get_table(table_);
        const auto& rowgroup_ref = pqlfile.getRowGroup(rowgroup);
        
        
        
        
        return get_contiguous_columns<Types...>(rowgroup_ref, col_indices);
        
    }

private:
    template<typename... Types>
    std::tuple<DataColumn<Types>...> get_contiguous_columns(
        const pqlite::PQLRowGroup& rowgroup_ref,
        const std::array<unsigned, sizeof...(Types)>& col_indices) const {
        
        // Get the memory range that spans all requested columns
        const auto* first_chunk = rowgroup_ref.column_chunk_at(col_indices[0]);
        const auto* last_chunk = rowgroup_ref.column_chunk_at(col_indices.back());
        
        // Calculate the total memory range
        const std::byte* start_ptr = reinterpret_cast<const std::byte*>(first_chunk);
        const std::byte* end_ptr = reinterpret_cast<const std::byte*>(last_chunk) + 
                                  sizeof(pqlite::PQLColumnChunk) + last_chunk->size_bytes;
        
        // Touch the memory range to ensure it's paged in
        // This is a hint to the OS to load the pages
        size_t total_size = end_ptr - start_ptr;
        volatile const std::byte* touch_ptr = start_ptr;
        
        /*for (size_t offset = 0; offset < total_size; offset += 4096) {
            // Touch each page to ensure it's loaded
            [[maybe_unused]] volatile auto dummy = *(touch_ptr + offset);
        }*/

        // Ensure we read every 4KB page boundary
        for (size_t offset = 0; offset < total_size; offset += 4096) {
            std::atomic_thread_fence(std::memory_order_acquire);  // Prevent reordering
            [[maybe_unused]] volatile auto dummy = *(touch_ptr + offset);
        }
        // Touch the last byte as well
        [[maybe_unused]] volatile auto dummy = *(end_ptr - 1);
        
        // Now decompress each column
        return decompress_columns<Types...>(rowgroup_ref, col_indices, std::index_sequence_for<Types...>{});
    }
    
    
    
    template<typename... Types, size_t... Is>
    std::tuple<DataColumn<Types>...> decompress_columns(
        const pqlite::PQLRowGroup& rowgroup_ref,
        const std::array<unsigned, sizeof...(Types)>& col_indices,
        std::index_sequence<Is...>) const {
        
        return std::make_tuple(
            decompress_single_column<Types>(rowgroup_ref, col_indices[Is])...
        );
    }
    
    template<typename T>
    DataColumn<T> decompress_single_column(const pqlite::PQLRowGroup& rowgroup_ref, unsigned col_idx) const {
        const auto* chunk = rowgroup_ref.column_chunk_at(col_idx);
        return pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);
    }






private:
    const PQLDatabase& db_;
    std::string table_;
};

}  // namespace p2c

