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

        

        
        auto [metadata, data] = table.getRowGroup(rgid).column_at(col_idx);
    
        return pqlite::PQLColumnCompression<T>::decompress(data, metadata->size_bytes, metadata->encoding);

        

       
       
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

    /*[[gnu::always_inline]] const pqlite::PQLColumnChunk* get_column_chunk(unsigned rowgroup, unsigned col) const {
        auto& pqlfile = db_.get_table(table_);
        return pqlfile.getRowGroup(rowgroup).column_chunk_at(col);
    }

    template<typename T>
    [[gnu::always_inline]] DataColumn<T> get_column_chunk(unsigned rowgroup, unsigned col) const {
        const auto* chunk = get_column_chunk(rowgroup, col);
        return pqlite::PQLColumnCompression<T>::decompress(chunk->data, chunk->size_bytes, chunk->encoding);
    }*/

    template<typename T>
    [[gnu::always_inline]] DataColumn<T> get_column_chunk(unsigned rowgroup, unsigned col) const {
        auto& pqlfile = db_.get_table(table_);
        auto [metadata, data] = pqlfile.getRowGroup(rowgroup).column_at(col);
        
        return pqlite::PQLColumnCompression<T>::decompress(data, metadata->size_bytes, metadata->encoding);
    }

    // In PQLScan class
    [[gnu::always_inline]] std::tuple<const pqlite::PQLColumnChunkMetadata*, const std::byte*> 
    get_column_chunk_pred(unsigned rowgroup, unsigned col) const {
        auto& pqlfile = db_.get_table(table_);
        return pqlfile.getRowGroup(rowgroup).column_at(col);
    }

    size_t rows_in_rowgroup(unsigned rowgroup) const {
        return db_.get_table(table_).getRowGroup(rowgroup).row_count();
    }

        /*struct ChunkInfoNew {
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
        }*/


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
        /*const auto* first_chunk = rowgroup_ref.column_chunk_at(col_indices[0]);
        const auto* last_chunk = rowgroup_ref.column_chunk_at(col_indices.back());*/

        auto [metadata_first, first_chunk] = rowgroup_ref.column_at(col_indices[0]);
        auto [metadata_last, last_chunk] = rowgroup_ref.column_at(col_indices.back());
        
        // Calculate the total memory range
        const std::byte* start_ptr = reinterpret_cast<const std::byte*>(first_chunk);
        const std::byte* end_ptr = reinterpret_cast<const std::byte*>(last_chunk) +  metadata_last->size_bytes;
        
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

        auto [metadata, data] = rowgroup_ref.column_at(col_idx);
        
        return pqlite::PQLColumnCompression<T>::decompress(data, metadata->size_bytes, metadata->encoding);

        
    }



// Usage example:
// auto [col_suppkey, col_name, col_address] = scan.get_coalesced_column_chunks<int32_t, std::string_view, std::string_view>(
//     rgid, std::array<unsigned, 3>{0, 1, 2});

    /*struct ChunkInfo {
        size_t column_index;
        size_t file_offset;
        size_t size;
        const std::byte* chunk_data_base; 
        pqlite::PQLEncoding encoding;
    };

    ChunkInfo get_chunk_info(unsigned rowgroup, unsigned col) const {
        auto& file = db_.get_table(table_);
        auto& rg = file.getRowGroup(rowgroup);

        const auto* chunk = rg.column_chunk_at(col);

        // The chunk pointer points to the full PQLColumnChunk
        size_t file_offset = static_cast<size_t>(
            reinterpret_cast<const std::byte*>(chunk) - reinterpret_cast<const std::byte*>(&file)
        );

        return {col, file_offset, chunk->size_bytes, chunk->data, chunk->encoding};
    }

    std::vector<ChunkInfo> get_chunk_infos(unsigned rowgroup, std::span<const unsigned> columns) const {
        std::vector<ChunkInfo> out;
        out.reserve(columns.size());
        for (unsigned col : columns) {
            out.push_back(get_chunk_info(rowgroup, col));
        }
        return out;
    }

    

   std::vector<std::pair<size_t, size_t>> coalesce_ranges(std::vector<ChunkInfo> infos, size_t max_gap = 4096) const{
        std::sort(infos.begin(), infos.end(), [](const auto& a, const auto& b) {
            return a.file_offset < b.file_offset;
        });

        std::vector<std::pair<size_t, size_t>> coalesced;
        size_t current_start = infos[0].file_offset;
        size_t current_end = current_start + infos[0].size;

        for (size_t i = 1; i < infos.size(); ++i) {
            size_t next_start = infos[i].file_offset;
            size_t next_end = next_start + infos[i].size;

            if (next_start <= current_end + max_gap) {
                current_end = std::max(current_end, next_end);
            } else {
                coalesced.emplace_back(current_start, current_end - current_start);
                current_start = next_start;
                current_end = next_end;
            }
        }
        coalesced.emplace_back(current_start, current_end - current_start);
        return coalesced;
    }

    

   


        template <typename... Types>
        std::tuple<DataColumn<Types>...> get_coalesced_column_chunks(unsigned rowgroup, std::array<unsigned, sizeof...(Types)> col_indices) const {
            // Step 1: Gather chunk infos in original order
            auto chunk_infos = get_chunk_infos(rowgroup, std::span<const unsigned>(col_indices));

            for (const auto& info : chunk_infos) {
                std::cout << "Column " << info.column_index
                        << " | offset = " << info.file_offset
                        << " | size = " << info.size << std::endl;
            }

            // Step 2: Compute contiguous block range directly (no sort needed)
            size_t start_offset = chunk_infos.front().file_offset;
            size_t end_offset   = chunk_infos.back().file_offset + chunk_infos.back().size;
            size_t total_size   = end_offset - start_offset;

          

            // Step 3: Map base pointer into file
            const std::byte* base_ptr = reinterpret_cast<const std::byte*>(&db_.get_table(table_));
            const std::byte* full_block = base_ptr + start_offset;

            // ✅ Step 3.5: Touch memory to force coalesced SSD read
            volatile const std::byte* touch_ptr = full_block;
            for (size_t i = 0; i < total_size; i += 64) {
                [[maybe_unused]] std::byte b = touch_ptr[i];
            }

            for (const auto& info : chunk_infos) {
                std::cout << "Col: " << info.column_index
                        << ", file_offset: " << info.file_offset
                        << ", base_offset: " << start_offset
                        << ", rel_offset: " << (info.file_offset - start_offset)
                        << ", size: " << info.size
                        << ", full_block: " << full_block
                        << std::endl;

            
            }

            // Step 4: Decompress each column using original offset from start_offset
            return decompress_impl1<Types...>(rowgroup, chunk_infos, start_offset, full_block, std::index_sequence_for<Types...>{});
        }

        template <typename... Types, std::size_t... Is>
        std::tuple<DataColumn<Types>...> decompress_impl(
            unsigned rowgroup,
            const std::vector<ChunkInfo>& infos,
            size_t base_offset,
            const std::byte* full_block,
            std::index_sequence<Is...>) const {

            return std::make_tuple(
                pqlite::PQLColumnCompression<Types>::decompress(
                    full_block + (infos[Is].file_offset - base_offset),
                    infos[Is].size,
                    get_column_chunk(rowgroup, infos[Is].column_index)->encoding
                )...
            );
        }

         template <typename... Types, std::size_t... Is>
        std::tuple<DataColumn<Types>...> decompress_impl1(
            unsigned rowgroup,
            const std::vector<ChunkInfo>& infos,
            size_t base_offset,
            const std::byte* full_block,
            std::index_sequence<Is...>) const {

            //std::cout << "Decompressing " << sizeof...(Types) << " columns from coalesced block:\n";

            (void)std::initializer_list<int>{
                (
                    [&]() {
                        const size_t rel_offset = infos[Is].file_offset - base_offset;
                        const std::byte* coalesced_ptr = full_block + rel_offset;
                        const std::byte* original_ptr = reinterpret_cast<const std::byte*>(
                            get_column_chunk(rowgroup, infos[Is].column_index)->data);

                        std::cout << "  [Col " << infos[Is].column_index << "]\n"
                                << "    rel_offset      : " << rel_offset << "\n"
                                << "    coalesced_ptr   : " << static_cast<const void*>(coalesced_ptr) << "\n"
                                << "    original_ptr    : " << static_cast<const void*>(original_ptr) << "\n"
                                << "    size            : " << infos[Is].size << "\n"
                                << "    encoding        : " << static_cast<int>(infos[Is].encoding) << "\n"
                                << std::endl;
                    }(), 0
                )...
            };

            return std::make_tuple(
                pqlite::PQLColumnCompression<Types>::decompress(
                    reinterpret_cast<const pqlite::PQLColumnChunk*>(
                        full_block + (infos[Is].file_offset - base_offset)
                    )->data,
                    infos[Is].size,
                    infos[Is].encoding
                )...
            );
        }


     void collect_pages(size_t offset, size_t size) {
        static constexpr size_t PAGE_SIZE = 4096;
        size_t first_page = offset / PAGE_SIZE;
        size_t last_page = (offset + size - 1) / PAGE_SIZE;

        for (size_t page = first_page; page <= last_page; ++page) {
            accessed_pages.insert(page);
        }
    }

    std::set<size_t> accessed_pages;*/



private:
    const PQLDatabase& db_;
    std::string table_;
};

}  // namespace p2c

