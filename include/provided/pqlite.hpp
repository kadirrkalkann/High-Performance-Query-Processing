#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

#include "io.hpp"
#include "types.hpp"
#include "encoding.hpp"
#include "compression.hpp"

/// 'parquet lite'
namespace pqlite {
/// header at the beginning of the file
class PQLHeader;
/// header in each row group
class PQLRowGroup;
/// column metadata (stored separately from data)
struct PQLColumnChunkMetadata;
/// footer at the end of the file
class PQLFooter;
/// overall file
class PQLiteFile;


/// various utilities for encoding/decoding
namespace detail {
/// align the given pointer to alignof(T)
template <typename T, typename C>
void align(C*& cursor) {
  cursor = std::bit_cast<C*>((reinterpret_cast<size_t>(cursor) + alignof(T) - 1) & -alignof(T));
}
/// round up the given value to the next multiple of granularity
static constexpr size_t round_to_next(size_t value, uint64_t granularity) {
  auto mod = (value % granularity);
  return mod ? value - mod + granularity : value;
}
/// round up the given value to the next multiple of granularity
template <size_t granularity>
static constexpr size_t round_to_next(size_t value) {
  return round_to_next(value, granularity);
}
/// extend from this to prevent copying
struct no_copy {
  no_copy() = default;
  no_copy(const no_copy&) = delete;
  no_copy& operator=(const no_copy&) = delete;
};
/// extend from this to prevent moving
struct no_move {
  no_move() = default;
  no_move(no_move&&) = delete;
  no_move& operator=(no_move&&) = delete;
};
}  // namespace detail


struct PQLHeader {
  char version[16];
  size_t footer_offset;
  size_t file_size;
};

// Metadata for a column chunk (stored separately from data)
struct PQLColumnChunkMetadata {
  size_t size_bytes;
  PQLEncoding encoding;
  p2c::Type type;
};

// Updated writer function to work with separated structure
using ColumnChunkWriter = std::function<void(PQLColumnChunkMetadata&, std::byte*)>;

struct PQLRowGroup : detail::no_copy, detail::no_move {
    size_t columns;
    size_t rows;
    size_t metadata_size;  // Total size of metadata section
    size_t data_size;      // Total size of data section
    
    struct {
        // Offsets for metadata
        size_t chunk_offsets_metadata;  // Offset to metadata offset array (relative to storage[0])
        size_t chunk_data_metadata;     // Offset to first PQLColumnChunkMetadata (relative to storage[0])
        
        // Offsets for actual data  
        size_t chunk_offsets;           // Offset to data offset array (relative to storage[metadata_size])
        size_t chunk_data;              // Offset to first column data (relative to storage[metadata_size])
    } offsets;
    
    // Storage layout:
    // storage[0..metadata_size-1]:              Metadata section [offset array][PQLColumnChunkMetadata objects]
    // storage[metadata_size..metadata_size+data_size-1]: Data section [offset array][actual column data]
    std::byte storage[];

private:
    // Helper to get metadata array pointer
    std::byte* metadata_ptr() {
        return storage;
    }
    
    const std::byte* metadata_ptr() const {
        return storage;
    }
    
    // Helper to get data array pointer
    std::byte* data_ptr() {
        return storage + metadata_size;
    }
    
    const std::byte* data_ptr() const {
        return storage + metadata_size;
    }

public:
    // returns the number of columns
    [[nodiscard]] size_t column_count() const { return columns; }

    // returns the number of rows
    [[nodiscard]] size_t row_count() const { return rows; }

    // access metadata for a specific column chunk by index
    [[nodiscard]] const PQLColumnChunkMetadata* column_metadata_at(size_t i) const {
        auto metadata = metadata_ptr();
        auto offsets_ptr = reinterpret_cast<const unsigned*>(metadata + offsets.chunk_offsets_metadata);
        auto metadata_base = metadata + offsets.chunk_data_metadata;

        size_t start = offsets_ptr[i];
        return reinterpret_cast<const PQLColumnChunkMetadata*>(metadata_base + start);
    }

    // access data for a specific column chunk by index
    [[nodiscard]] const std::byte* column_data_at(size_t i) const {
        auto data = data_ptr();
        auto offsets_ptr = reinterpret_cast<const unsigned*>(data + offsets.chunk_offsets);
        auto data_base = data + offsets.chunk_data;

        size_t start = offsets_ptr[i];
        return data_base + start;
    }

    // get both metadata and data for a column
    [[nodiscard]] std::tuple<const PQLColumnChunkMetadata*, const std::byte*> column_at(size_t i) const {
        return {column_metadata_at(i), column_data_at(i)};
    }

    // iterator over column chunks (returns metadata + data pointer pairs)
    struct ColumnChunkIterator {
        const PQLRowGroup* group;
        size_t idx;

        using value_type = std::tuple<const PQLColumnChunkMetadata*, const std::byte*>;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type*;
        using reference = value_type;
        using iterator_category = std::forward_iterator_tag;

        reference operator*() const {
            return group->column_at(idx);
        }

        ColumnChunkIterator& operator++() {
            ++idx;
            return *this;
        }

        ColumnChunkIterator operator++(int) {
            ColumnChunkIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const ColumnChunkIterator& other) const {
            return group == other.group && idx == other.idx;
        }
    };

    [[nodiscard]] ColumnChunkIterator begin() const { return ColumnChunkIterator{this, 0}; }
    [[nodiscard]] ColumnChunkIterator end() const { return ColumnChunkIterator{this, column_count()}; }

    //without 4KB alignment

    static PQLRowGroup& writeAt(std::byte*& cursor, size_t rows, std::span<ColumnChunkWriter> columns) {
        // Layout:
        // [PQLRowGroup header with columns, rows, metadata_size, data_size, offsets]
        // storage[]:
        //   === METADATA SECTION ===
        //   [metadata offset array of unsigned (columns+1)]
        //   [PQLColumnChunkMetadata 1]
        //   [PQLColumnChunkMetadata 2]
        //   ...
        //   === DATA SECTION ===
        //   [data offset array of unsigned (columns+1)]
        //   [Column data 1]
        //   [Column data 2]
        //   ...

        detail::align<PQLRowGroup>(cursor);
        auto group_ptr = reinterpret_cast<PQLRowGroup*>(cursor);
        group_ptr->columns = columns.size();
        group_ptr->rows = rows;

        // === PREPARE SECTIONS ===
        
        // Metadata offsets array
        auto metadata_section = group_ptr->storage;
        auto metadata_offsets_ptr = reinterpret_cast<unsigned*>(metadata_section);
        detail::align<unsigned>(metadata_offsets_ptr);
        metadata_offsets_ptr[0] = 0;

        // Metadata objects start
        auto metadata_start = reinterpret_cast<std::byte*>(metadata_offsets_ptr + (columns.size() + 1));
        detail::align<PQLColumnChunkMetadata>(metadata_start);

        // Calculate metadata section size first
        auto temp_metadata_ptr = metadata_start;
        for (size_t i = 0; i < columns.size(); ++i) {
            detail::align<PQLColumnChunkMetadata>(temp_metadata_ptr);
            temp_metadata_ptr += sizeof(PQLColumnChunkMetadata);
            metadata_offsets_ptr[i + 1] = static_cast<unsigned>(temp_metadata_ptr - metadata_start);
        }
        group_ptr->metadata_size = temp_metadata_ptr - metadata_section;

        // Data section setup
        auto data_section_start = group_ptr->storage + group_ptr->metadata_size;
        detail::align<unsigned>(data_section_start);
        
        // Data offsets array
        auto data_offsets_ptr = reinterpret_cast<unsigned*>(data_section_start);
        data_offsets_ptr[0] = 0;

        // Actual data start
        auto data_start = reinterpret_cast<std::byte*>(data_offsets_ptr + (columns.size() + 1));
        detail::align<std::max_align_t>(data_start);

        // === SINGLE PASS: COMPRESS AND WRITE ===
        
        auto metadata_ptr = metadata_start;
        auto data_ptr = data_start;
        unsigned data_offset = 0;

        for (size_t i = 0; i < columns.size(); ++i) {
            // Get pointers to where metadata and data should be written
            auto meta_ptr = reinterpret_cast<PQLColumnChunkMetadata*>(
                metadata_start + metadata_offsets_ptr[i]
            );
            detail::align<std::max_align_t>(data_ptr);

            // Call the writer once with both metadata and data pointers
            columns[i](*meta_ptr, data_ptr);

            // Update data offset based on actual compressed size
            auto data_size = static_cast<unsigned>(
                detail::round_to_next<alignof(std::max_align_t)>(meta_ptr->size_bytes)
            );
            data_offset += data_size;
            data_ptr += data_size;
            data_offsets_ptr[i + 1] = data_offset;

            // Debug output
            std::cout << "Column " << i 
                      << " metadata at " << reinterpret_cast<size_t>(meta_ptr)
                      << " data at " << reinterpret_cast<size_t>(data_ptr - data_size)
                      << " size_bytes=" << meta_ptr->size_bytes << std::endl;
        }

        // Calculate total data size
        group_ptr->data_size = data_ptr - data_section_start;

        // Update cursor to point after everything
        cursor = data_ptr;

        // Set offsets
        // Metadata offsets are relative to storage[0]
        group_ptr->offsets.chunk_offsets_metadata = reinterpret_cast<std::byte*>(metadata_offsets_ptr) - group_ptr->storage;
        group_ptr->offsets.chunk_data_metadata = metadata_start - group_ptr->storage;
        // Data offsets are relative to storage[metadata_size] (start of data section)
        group_ptr->offsets.chunk_offsets = reinterpret_cast<std::byte*>(data_offsets_ptr) - data_section_start;
        group_ptr->offsets.chunk_data = data_start - data_section_start;

        return *group_ptr;
    }

    // with 4KB aligment to data section start:
    /*static PQLRowGroup& writeAt(std::byte*& cursor, size_t rows, std::span<ColumnChunkWriter> columns) {
        // Layout:
        // [PQLRowGroup header with columns, rows, metadata_size, data_size, offsets]
        // storage[]:
        //   === METADATA SECTION ===
        //   [metadata offset array of unsigned (columns+1)]
        //   [PQLColumnChunkMetadata 1]
        //   [PQLColumnChunkMetadata 2]
        //   ...
        //   === DATA SECTION ===
        //   [data offset array of unsigned (columns+1)]
        //   [Column data 1 - 4KB aligned]
        //   [Column data 2 - 4KB aligned]
        //   ...

        constexpr size_t PAGE_SIZE = 4096;  // 4KB alignment for SSD pages

        detail::align<PQLRowGroup>(cursor);
        auto group_ptr = reinterpret_cast<PQLRowGroup*>(cursor);
        group_ptr->columns = columns.size();
        group_ptr->rows = rows;

        // === PREPARE SECTIONS ===
        
        // Metadata offsets array
        auto metadata_section = group_ptr->storage;
        auto metadata_offsets_ptr = reinterpret_cast<unsigned*>(metadata_section);
        detail::align<unsigned>(metadata_offsets_ptr);
        metadata_offsets_ptr[0] = 0;

        // Metadata objects start
        auto metadata_start = reinterpret_cast<std::byte*>(metadata_offsets_ptr + (columns.size() + 1));
        detail::align<PQLColumnChunkMetadata>(metadata_start);

        // Calculate metadata section size first
        auto temp_metadata_ptr = metadata_start;
        for (size_t i = 0; i < columns.size(); ++i) {
            detail::align<PQLColumnChunkMetadata>(temp_metadata_ptr);
            temp_metadata_ptr += sizeof(PQLColumnChunkMetadata);
            metadata_offsets_ptr[i + 1] = static_cast<unsigned>(temp_metadata_ptr - metadata_start);
        }
        group_ptr->metadata_size = temp_metadata_ptr - metadata_section;

        // Data section setup
        auto data_section_start = group_ptr->storage + group_ptr->metadata_size;
        detail::align<unsigned>(data_section_start);
        
        // Data offsets array
        auto data_offsets_ptr = reinterpret_cast<unsigned*>(data_section_start);
        data_offsets_ptr[0] = 0;

        // First column data start - align to 4KB boundary
        auto data_start = reinterpret_cast<std::byte*>(data_offsets_ptr + (columns.size() + 1));
        
        // Align the first column to 4KB boundary relative to the entire file/buffer
        auto absolute_data_start = reinterpret_cast<size_t>(data_start);
        auto aligned_absolute_start = (absolute_data_start + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
        data_start = reinterpret_cast<std::byte*>(aligned_absolute_start);

        // === SINGLE PASS: COMPRESS AND WRITE ===
        
        auto metadata_ptr = metadata_start;
        auto data_ptr = data_start;

        for (size_t i = 0; i < columns.size(); ++i) {
            // Get pointer to where metadata should be written
            auto meta_ptr = reinterpret_cast<PQLColumnChunkMetadata*>(
                metadata_start + metadata_offsets_ptr[i]
            );
            
            // Ensure data pointer is 4KB aligned
            auto absolute_ptr = reinterpret_cast<size_t>(data_ptr);
            auto aligned_ptr = (absolute_ptr + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
            data_ptr = reinterpret_cast<std::byte*>(aligned_ptr);
            
            // Update offset for this column
            data_offsets_ptr[i] = static_cast<unsigned>(data_ptr - data_start);

            // Call the writer once with both metadata and data pointers
            columns[i](*meta_ptr, data_ptr);

            // Move data pointer past the written data
            data_ptr += meta_ptr->size_bytes;

            // Debug output
            std::cout << "Column " << i 
                      << " metadata at " << reinterpret_cast<size_t>(meta_ptr)
                      << " data at " << aligned_ptr
                      << " size_bytes=" << meta_ptr->size_bytes 
                      << " (aligned to 4KB)" << std::endl;
        }

        // Final offset (for consistency)
        auto final_absolute_ptr = reinterpret_cast<size_t>(data_ptr);
        auto final_aligned_ptr = (final_absolute_ptr + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
        data_offsets_ptr[columns.size()] = static_cast<unsigned>(
            reinterpret_cast<std::byte*>(final_aligned_ptr) - data_start
        );

        // Calculate total data size (including padding)
        group_ptr->data_size = reinterpret_cast<std::byte*>(final_aligned_ptr) - data_section_start;

        // Update cursor to point after everything
        cursor = reinterpret_cast<std::byte*>(final_aligned_ptr);

        // Set offsets
        // Metadata offsets are relative to storage[0]
        group_ptr->offsets.chunk_offsets_metadata = reinterpret_cast<std::byte*>(metadata_offsets_ptr) - group_ptr->storage;
        group_ptr->offsets.chunk_data_metadata = metadata_start - group_ptr->storage;
        // Data offsets are relative to storage[metadata_size] (start of data section)
        group_ptr->offsets.chunk_offsets = reinterpret_cast<std::byte*>(data_offsets_ptr) - data_section_start;
        group_ptr->offsets.chunk_data = data_start - data_section_start;

        return *group_ptr;
    }*/


/*
/// header at the beginning of the file
class PQLHeader;
/// header in each row group
class PQLRowGroup;
/// column parts in each row group
class PQLColumnChunk;
/// footer at the end of the file
class PQLFooter;
/// overall file
class PQLiteFile;


/// various utilities for encoding/decoding
namespace detail {
/// align the given pointer to alignof(T)
template <typename T, typename C>
void align(C*& cursor) {
  cursor = std::bit_cast<C*>((reinterpret_cast<size_t>(cursor) + alignof(T) - 1) & -alignof(T));
}
/// round up the given value to the next multiple of granularity
static constexpr size_t round_to_next(size_t value, uint64_t granularity) {
  auto mod = (value % granularity);
  return mod ? value - mod + granularity : value;
}
/// round up the given value to the next multiple of granularity
template <size_t granularity>
static constexpr size_t round_to_next(size_t value) {
  return round_to_next(value, granularity);
}
/// extend from this to prevent copying
struct no_copy {
  no_copy() = default;
  no_copy(const no_copy&) = delete;
  no_copy& operator=(const no_copy&) = delete;
};
/// extend from this to prevent moving
struct no_move {
  no_move() = default;
  no_move(no_move&&) = delete;
  no_move& operator=(no_move&&) = delete;
};
}  // namespace detail


struct PQLHeader {
  char version[16];
  size_t footer_offset;
  size_t file_size;
};

struct PQLColumnChunk {
  size_t size_bytes;
  PQLEncoding encoding;
  p2c::Type type;
  alignas(std::max_align_t) std::byte data[];
};
using ColumnChunkWriter = std::function<void(PQLColumnChunk&)>;

struct PQLRowGroup : detail::no_copy, detail::no_move {
    size_t columns;
    size_t rows;
    struct {
        size_t chunk_offsets; // Array of (columns+1) offsets into chunk_data
        size_t chunk_data;
    } offsets;
    std::byte data[];

public:
    // returns the number of columns
    [[nodiscard]] size_t column_count() const { return columns; }

    // returns the number of rows
    [[nodiscard]] size_t row_count() const { return rows; }

    // access a specific column chunk by index
    // returns a pointer to the PQLColumnChunk structure within this row group
    [[nodiscard]] const PQLColumnChunk* column_chunk_at(size_t i) const {
        auto offsets_ptr = reinterpret_cast<const unsigned*>(data + offsets.chunk_offsets);
        auto chunk_base  = data + offsets.chunk_data;

        size_t start = offsets_ptr[i];
        
        
        return reinterpret_cast<const PQLColumnChunk*>(chunk_base + start);
    }

        // Add this to PQLRowGroup class (returns individual values, not ChunkInfoNew)
    [[nodiscard]] std::tuple<const PQLColumnChunk*, size_t> chunk_info(size_t i) const {
        auto offsets_ptr = reinterpret_cast<const unsigned*>(data + offsets.chunk_offsets);
        auto chunk_base  = data + offsets.chunk_data;

        size_t start = offsets_ptr[i];
        auto chunk_ptr = reinterpret_cast<const PQLColumnChunk*>(chunk_base + start);

        
        
        return {chunk_ptr ,sizeof(PQLColumnChunk) };
    }

    // iterator over column chunks
    struct ColumnChunkIterator {
        const PQLRowGroup* group;
        size_t idx;

        using value_type = const PQLColumnChunk*;
        using difference_type = std::ptrdiff_t;
        using pointer = const PQLColumnChunk*;
        using reference = const PQLColumnChunk*;
        using iterator_category = std::forward_iterator_tag;

        reference operator*() const {
            return group->column_chunk_at(idx);
        }

        ColumnChunkIterator& operator++() {
            ++idx;
            return *this;
        }

        ColumnChunkIterator operator++(int) {
            ColumnChunkIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const ColumnChunkIterator& other) const {
            return group == other.group && idx == other.idx;
        }
    };

    [[nodiscard]] ColumnChunkIterator begin() const {return ColumnChunkIterator{this, 0};}
    [[nodiscard]] ColumnChunkIterator end() const {return ColumnChunkIterator{this, column_count()};}

    static PQLRowGroup& writeAt(std::byte*& cursor, size_t rows, std::span<ColumnChunkWriter> columns) {
        // layout:
        // [offset array of unsigned (columns+1)]
        // [PQLColumnChunk 1: size_bytes, encoding, data...]
        // [PQLColumnChunk 2: ...]
        // ...
        detail::align<PQLRowGroup>(cursor);
        auto group_ptr = reinterpret_cast<PQLRowGroup*>(cursor);
        group_ptr->columns = columns.size();
        group_ptr->rows = rows; // set later

        // offsets array:
        // we store (columns+1) offsets, where offsets[i] points to the start of chunk i
        // within chunk_data. offsets[0] = 0 by definition.
        auto offsets_ptr = reinterpret_cast<unsigned*>(group_ptr->data);
        detail::align<unsigned>(offsets_ptr);

        offsets_ptr[0] = 0;

        // write out column chunks
        auto chunk_data_start = reinterpret_cast<std::byte*>(offsets_ptr + (columns.size() + 1));
        detail::align<PQLColumnChunk>(chunk_data_start);

        auto chunk_data_ptr = chunk_data_start;
        unsigned current_offset = 0;

        for (size_t i = 0; i < columns.size(); ++i) {
            // write PQLColumnChunk header
            auto chunk_ptr = reinterpret_cast<PQLColumnChunk*>(chunk_data_ptr);
            detail::align<PQLColumnChunk>(chunk_ptr);

            // write chunk data using the provided writer
            columns[i](*chunk_ptr);

            // advance pointers
            auto chunk_total_size = static_cast<unsigned>(detail::round_to_next<alignof(PQLColumnChunk)>(sizeof(PQLColumnChunk) + chunk_ptr->size_bytes));

            current_offset += chunk_total_size;
            chunk_data_ptr += chunk_total_size;
            offsets_ptr[i + 1] = current_offset;

            // Debug output
            std::cout << "Chunk " << i << " at " << reinterpret_cast<size_t>(chunk_ptr)

                    << " size_bytes=" << chunk_ptr->size_bytes << " chunk_total_size=" << chunk_total_size << std::endl;

        }

        // update cursor
        cursor = chunk_data_ptr;

        // set offsets in the row group
        auto base_byte = reinterpret_cast<std::byte*>(group_ptr->data);
        group_ptr->offsets.chunk_offsets = reinterpret_cast<std::byte*>(offsets_ptr) - base_byte;
        group_ptr->offsets.chunk_data    = reinterpret_cast<std::byte*>(chunk_data_start) - base_byte;

        return *group_ptr;
    }*/

    // static size_t estimateOnDiskSize(std::span<const PQLInMemoryColumnChunk> columns) {
    //     size_t total = (columns.size() + 1) * sizeof(unsigned);
    //     total += columns.size() * (alignof(PQLColumnChunk) + sizeof(PQLColumnChunk));
    //     for (auto& c : columns) { total += c.size_bytes; }
    //     return total;
    // }


    //new version with size_t offsets

    /*static PQLRowGroup& writeAt(std::byte*& cursor, size_t rows, std::span<ColumnChunkWriter> columns) {
        // layout:
        // [offset array of unsigned (columns+1)]
        // [PQLColumnChunk 1: size_bytes, encoding, data...]
        // [PQLColumnChunk 2: ...]
        // ...
        detail::align<PQLRowGroup>(cursor);
        auto group_ptr = reinterpret_cast<PQLRowGroup*>(cursor);
        group_ptr->columns = columns.size();
        group_ptr->rows = rows;

        // offsets array:
        // we store (columns+1) offsets, where offsets[i] points to the start of chunk i
        // within chunk_data. offsets[0] = 0 by definition.
        auto offsets_ptr = reinterpret_cast<unsigned*>(group_ptr->data);
        detail::align<unsigned>(offsets_ptr);

        offsets_ptr[0] = 0;

        // write out column chunks
        auto chunk_data_start = reinterpret_cast<std::byte*>(offsets_ptr + (columns.size() + 1));
        detail::align<PQLColumnChunk>(chunk_data_start);
        
        constexpr size_t kPageSize = 4096;
        
        auto chunk_data_ptr = chunk_data_start;

        auto distinct_column_chunk = 0;

        for (size_t i = 0; i < columns.size(); ++i) {
            distinct_column_chunk+=1;
            // Align chunk_data_ptr to 4KB page boundary
            std::byte* aligned_ptr = reinterpret_cast<std::byte*>(
                detail::round_to_next<kPageSize>(reinterpret_cast<size_t>(chunk_data_ptr))
            );
            
            // Update pointer to aligned location
            chunk_data_ptr = aligned_ptr;

            // Write PQLColumnChunk at aligned location
            auto chunk_ptr = reinterpret_cast<PQLColumnChunk*>(chunk_data_ptr);

            // Write chunk data using the provided writer
            columns[i](*chunk_ptr);

            // NOW store the offset to this chunk (relative to chunk_data_start)
            // offsets[i] points to chunk i, so we set offsets[i] not offsets[i+1]
            offsets_ptr[i] = static_cast<unsigned>(chunk_data_ptr - chunk_data_start);

            // Calculate full size and align to chunk alignment
            size_t chunk_total_size = sizeof(PQLColumnChunk) + chunk_ptr->size_bytes;
            //chunk_total_size = detail::round_to_next<alignof(PQLColumnChunk)>(chunk_total_size);

            // Calculate full size and align to 4KB page boundary
            
            chunk_total_size = detail::round_to_next<kPageSize>(chunk_total_size);  // Use kPageSize instead

            // Debug output
            std::cout << "Chunk " << i << " at " << reinterpret_cast<size_t>(chunk_ptr)

                    << " size_bytes=" << chunk_ptr->size_bytes << " chunk_total_size=" << chunk_total_size << std::endl;

            // Update for next iteration
            chunk_data_ptr += chunk_total_size;
        }

        //std::cout << "distinct_column_chunk: "<<distinct_column_chunk <<std::endl;
        
        // Set the final offset (points past the last chunk)
        offsets_ptr[columns.size()] = static_cast<unsigned>(chunk_data_ptr - chunk_data_start);

        // update cursor
        cursor = chunk_data_ptr;

        // set offsets in the row group
        auto base_byte = reinterpret_cast<std::byte*>(group_ptr->data);
        group_ptr->offsets.chunk_offsets = reinterpret_cast<std::byte*>(offsets_ptr) - base_byte;
        group_ptr->offsets.chunk_data    = reinterpret_cast<std::byte*>(chunk_data_start) - base_byte;

        return *group_ptr;
    }*/



    // 4kb chunk->data alignment.

    /*static PQLRowGroup& writeAt(std::byte*& cursor, size_t rows, std::span<ColumnChunkWriter> columns) {
        // layout:
        // [offset array of unsigned (columns+1)]
        // [PQLColumnChunk 1: size_bytes, encoding, data...]
        // [PQLColumnChunk 2: ...]
        // ...
        detail::align<PQLRowGroup>(cursor);
        auto group_ptr = reinterpret_cast<PQLRowGroup*>(cursor);
        group_ptr->columns = columns.size();
        group_ptr->rows = rows;
    
        // offsets array:
        // we store (columns+1) offsets, where offsets[i] points to the start of chunk i
        // within chunk_data. offsets[0] = 0 by definition.
        auto offsets_ptr = reinterpret_cast<unsigned*>(group_ptr->data);
        detail::align<unsigned>(offsets_ptr);
    
        offsets_ptr[0] = 0;
    
        // write out column chunks
        auto chunk_data_start = reinterpret_cast<std::byte*>(offsets_ptr + (columns.size() + 1));
        detail::align<PQLColumnChunk>(chunk_data_start);
        
        constexpr size_t kPageSize = 4096;
        
        auto chunk_data_ptr = chunk_data_start;
    
        auto distinct_column_chunk = 0;
    
        for (size_t i = 0; i < columns.size(); ++i) {
            distinct_column_chunk += 1;
            
            // Store offset to the chunk start (before alignment)
            offsets_ptr[i] = static_cast<unsigned>(chunk_data_ptr - chunk_data_start);
            
            // Write PQLColumnChunk header at current position
            auto chunk_ptr = reinterpret_cast<PQLColumnChunk*>(chunk_data_ptr);
            
            // Calculate where chunk->data would be
            auto chunk_data_field_ptr = reinterpret_cast<std::byte*>(chunk_ptr->data);
            
            // Align chunk->data to 4KB boundary
            std::byte* aligned_data_ptr = reinterpret_cast<std::byte*>(
                detail::round_to_next<kPageSize>(reinterpret_cast<size_t>(chunk_data_field_ptr))
            );
            
            // Calculate padding needed between header and data
            size_t padding = aligned_data_ptr - chunk_data_field_ptr;
            
            // If we need padding, we might need to move the entire chunk
            if (padding > 0) {
                // Move chunk_ptr forward so that chunk->data aligns to 4KB
                chunk_data_ptr = aligned_data_ptr - offsetof(PQLColumnChunk, data);
                chunk_ptr = reinterpret_cast<PQLColumnChunk*>(chunk_data_ptr);
                
                // Update the offset since we moved the chunk
                offsets_ptr[i] = static_cast<unsigned>(chunk_data_ptr - chunk_data_start);
            }
            
            // Write chunk data using the provided writer
            columns[i](*chunk_ptr);
            
            // Now chunk->data is aligned to 4KB boundary
            // Calculate total size from chunk start to end of data
            size_t chunk_total_size = offsetof(PQLColumnChunk, data) + chunk_ptr->size_bytes;
            
            // Align the end to prepare for next chunk
            chunk_total_size = detail::round_to_next<alignof(PQLColumnChunk)>(chunk_total_size);
            
            // Debug output
            std::cout << "Chunk " << i 
                      << " at " << reinterpret_cast<size_t>(chunk_ptr)
                      << " data at " << reinterpret_cast<size_t>(chunk_ptr->data)
                      << " (aligned: " << (reinterpret_cast<size_t>(chunk_ptr->data) % kPageSize == 0 ? "yes" : "no") << ")"
                      << " size_bytes=" << chunk_ptr->size_bytes 
                      << " chunk_total_size=" << chunk_total_size << std::endl;
    
            // Update for next iteration
            chunk_data_ptr += chunk_total_size;
        }
    
        //std::cout << "distinct_column_chunk: "<<distinct_column_chunk <<std::endl;
        
        // Set the final offset (points past the last chunk)
        offsets_ptr[columns.size()] = static_cast<unsigned>(chunk_data_ptr - chunk_data_start);
    
        // update cursor
        cursor = chunk_data_ptr;
    
        // set offsets in the row group
        auto base_byte = reinterpret_cast<std::byte*>(group_ptr->data);
        group_ptr->offsets.chunk_offsets = reinterpret_cast<std::byte*>(offsets_ptr) - base_byte;
        group_ptr->offsets.chunk_data    = reinterpret_cast<std::byte*>(chunk_data_start) - base_byte;
    
        return *group_ptr;
    }*/











};

class PQLFooter : detail::no_copy, detail::no_move {
    size_t rowgroups;
    size_t columns;
    struct {
        size_t column_name_offsets; // Array of offsets into column_names block
        size_t column_names;        // All column names concatenated
        size_t row_group_meta;      // Row group metadata
    } offsets;
    std::byte data[];

public:
    /// we only store the offset of the row group for now
    /// but can be extended in the future, as long as file_offset
    /// remains the first field
    struct RowGroupMeta {
        size_t file_offset;
    };

    // the number of columns
    [[nodiscard]] size_t column_count() const { return columns; }

    // the number of row groups
    [[nodiscard]] size_t row_group_count() const { return rowgroups; }

    // access a specific column name by index
    [[nodiscard]] std::string_view column_name_at(size_t i) const {
        // offsets array: column_count()+1 offsets (0-based start)
        auto offsets_ptr = reinterpret_cast<const unsigned*>(data + offsets.column_name_offsets);
        auto names_ptr   = reinterpret_cast<const char*>(data + offsets.column_names);

        size_t start = offsets_ptr[i];
        size_t end   = offsets_ptr[i + 1];
        return {names_ptr + start, end - start};
    }

    // column name iterator
    struct ColumnIterator {
        const PQLFooter* footer;
        size_t idx;

        using value_type = std::string_view;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = value_type;
        using iterator_category = std::forward_iterator_tag;

        reference operator*() const {
            return footer->column_name_at(idx);
        }

        ColumnIterator& operator++() {
            ++idx;
            return *this;
        }

        ColumnIterator operator++(int) {
            ColumnIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const ColumnIterator& other) const {
            return footer == other.footer && idx == other.idx;
        }

        bool operator!=(const ColumnIterator& other) const {
            return !(*this == other);
        }
    };

    [[nodiscard]] ColumnIterator begin() const {return ColumnIterator{this, 0};}

    [[nodiscard]] ColumnIterator end() const {return ColumnIterator{this, column_count()};}

    size_t row_group_file_offset(unsigned int row_group) {
        auto row_group_meta_ptr = reinterpret_cast<const RowGroupMeta*>(data + offsets.row_group_meta);
        return row_group_meta_ptr[row_group].file_offset;
    }

    static PQLFooter& writeAt(std::byte*& cursor,
                              std::span<std::string_view> column_names,
                              std::span<size_t> row_group_offsets) {
        static_assert(sizeof(PQLFooter) ==
                      sizeof(std::declval<PQLFooter>().rowgroups) +
                      sizeof(std::declval<PQLFooter>().columns) +
                      sizeof(std::declval<PQLFooter>().offsets),
                      "PQLFooter layout does not match expectation");

        detail::align<PQLFooter>(cursor);
        auto footer_ptr = reinterpret_cast<PQLFooter*>(cursor);

        // set basic fields
        footer_ptr->rowgroups = row_group_offsets.size();
        footer_ptr->columns   = column_names.size();

        // layout in data:
        // [column offsets array (columns+1) of unsigned] [concatenated column names] [row_group_meta array]

        // write column offsets
        auto column_offsets_ptr = reinterpret_cast<unsigned*>(footer_ptr->data);
        column_offsets_ptr[0] = 0;
        unsigned total_length = 0;
        for (size_t i = 0; i < column_names.size(); ++i) {
            total_length += static_cast<unsigned>(column_names[i].size());
            column_offsets_ptr[i + 1] = total_length;
        }

        // write column names
        auto column_names_ptr = reinterpret_cast<char*>(column_offsets_ptr + column_names.size() + 1);
        for (const auto& col : column_names) {
            std::memcpy(column_names_ptr, col.data(), col.size());
            column_names_ptr += col.size();
        }

        // write row group meta
        auto row_group_meta_base = reinterpret_cast<RowGroupMeta*>(column_names_ptr);
        detail::align<RowGroupMeta>(row_group_meta_base);
        auto row_group_meta_ptr = row_group_meta_base;
        for (auto offset : row_group_offsets) {
            // std::cout << "writing row group offset " << offset << std::endl;
            row_group_meta_ptr->file_offset = offset;
            ++row_group_meta_ptr;
        }

        // update cursor
        cursor = reinterpret_cast<std::byte*>(row_group_meta_ptr);

        // set offsets
        auto base_byte = footer_ptr->data;
        footer_ptr->offsets.column_name_offsets = reinterpret_cast<std::byte*>(column_offsets_ptr) - base_byte;
        footer_ptr->offsets.column_names        = reinterpret_cast<std::byte*>(column_offsets_ptr + column_names.size() + 1) - base_byte;
        footer_ptr->offsets.row_group_meta      = reinterpret_cast<std::byte*>(row_group_meta_base) - base_byte;

        return *footer_ptr;
    }

    static size_t estimateOnDiskSize(std::span<std::string_view> column_names, size_t rowgroup_count) {
        size_t total = sizeof(PQLFooter);
        total += (column_names.size() + 1) * sizeof(unsigned);
        size_t names_len = 0;
        for (auto& col : column_names) names_len += col.size();
        total += names_len;
        total += alignof(PQLFooter::RowGroupMeta) + rowgroup_count * sizeof(PQLFooter::RowGroupMeta);
        return total;
    }
};

class PQLiteFile : detail::no_copy, detail::no_move {
    PQLHeader header;
    std::byte data[];
public:

    PQLHeader& getHeader() { return header; }
    void setHeader(PQLFooter* footer, size_t file_size) {
        static constexpr std::string version = "PQLite 1.0";
        static_assert(version.size() < sizeof(header.version), "Version string too long");
        std::memcpy(header.version, version.data(), version.size());
        header.footer_offset = reinterpret_cast<std::byte*>(footer) - data;
        header.file_size = file_size;
        assert(header.footer_offset < file_size);
    }

    PQLFooter& getFooter() {
        return *reinterpret_cast<PQLFooter*>(data + header.footer_offset);
    }

    PQLFooter& metadata() { return getFooter(); }

    PQLRowGroup& getRowGroup(unsigned row_group) {
       auto offset = getFooter().row_group_file_offset(row_group);
       return *reinterpret_cast<PQLRowGroup*>(data + offset);
    }

private:
    std::byte* raw() {
        return data;
    }
};

using PQLFileReader = p2c::FileMapping<PQLiteFile>;

class PQLFileWriter : detail::no_copy, detail::no_move {
    int fd_;
    ssize_t max_file_size_;
    std::byte* current_;
    std::byte* base_, *data_start;
    ssize_t committed_size_;
    std::vector<size_t> row_group_offsets_;
public:
    explicit PQLFileWriter(const char* filename, ssize_t max_file_size = 1LL << 40) // 1TB by default
        : fd_(-1), max_file_size_(max_file_size), current_(nullptr), base_(nullptr), committed_size_(0)
    {
        fd_ = ::open(filename, O_RDWR | O_CREAT | O_TRUNC, 0644);
        if (fd_ < 0) {
            std::perror("open");
            std::exit(1);
        }

        // reserve a large virtual address space region without committing physical memory
        void* reserved = ::mmap(nullptr, max_file_size_, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        ::madvise(reserved, max_file_size_, MADV_HUGEPAGE); // hint for huge pages
        if (reserved == MAP_FAILED) {
            std::perror("mmap reserve");
            std::exit(1);
        }

        // initially, commit a small portion of this space as the file mapping.
        // start small, say 2MB (= hugepage size), and expand on demand.
        ssize_t initial_size = 2ul * 1024 * 1024;
        if (::ftruncate(fd_, initial_size) != 0) {
            std::perror("ftruncate");
            std::exit(1);
        }

        void* file_mapping = ::mmap(reserved, initial_size, PROT_READ | PROT_WRITE,
                                    MAP_SHARED | MAP_FIXED, fd_, 0);
        if (file_mapping == MAP_FAILED) {
            std::perror("mmap file");
            std::exit(1);
        }

        base_ = reinterpret_cast<std::byte*>(file_mapping);
        data_start = base_ + sizeof(PQLiteFile);
        current_ = data_start; // ensure space for file header
        committed_size_ = initial_size;
    }

    ~PQLFileWriter() {
        if (base_) {
            ::msync(base_, committed_size_, MS_SYNC);
            ::munmap(base_, max_file_size_);
        }
        if (fd_ >= 0) {
            ::close(fd_);
        }
    }

    void addRowGroup(std::span<ColumnChunkWriter> columns, size_t rows, size_t est_on_disk_size) {
        ensureSpace(est_on_disk_size);

        std::byte* write_start = current_;
        PQLRowGroup::writeAt(current_, rows, columns); // returns row group, but we don't need it
        // size_t written = current_ - write_start;

        row_group_offsets_.push_back(static_cast<size_t>(write_start - data_start));
    }

    void finalizeFooter(std::span<std::string_view> column_names) {
        ensureSpace(PQLFooter::estimateOnDiskSize(column_names, row_group_offsets_.size()));

        // std::byte* write_start = current_;
        auto& footer = PQLFooter::writeAt(current_, column_names, std::span(row_group_offsets_));
        // size_t written = current_ - write_start;

        // resize file to the final size
        auto final_size = static_cast<ssize_t>(current_ - base_);
        if (::ftruncate(fd_, final_size) != 0) {
            std::perror("ftruncate final");
            std::exit(1);
        }
        fileView().setHeader(&footer, final_size);
    }

private:
    PQLiteFile& fileView() {
        return *reinterpret_cast<PQLiteFile*>(base_);
    }

    void ensureSpace(size_t needed) {
        auto used = static_cast<ssize_t>(current_ - base_);
        ssize_t required = used + needed;
        if (required > committed_size_) {
            // expand the file and mmap region
            // increase by a factor or just go straight to required
            ssize_t new_size = committed_size_;
            while (new_size < required) {
                new_size *= 2;
                if (new_size > max_file_size_) {
                    throw std::runtime_error("Exceeded max_file_size");
                }
            }
            if (::ftruncate(fd_, new_size) != 0) {
                throw std::runtime_error("ftruncate expand");
            }
            // remap the expanded file region on top of the reserved space
            void* remap = ::mmap(base_, new_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd_, 0);
            if (remap == MAP_FAILED) {
                throw std::runtime_error("mmap remap");
            }
            base_ = reinterpret_cast<std::byte*>(remap);
            current_ = base_ + used;
            committed_size_ = new_size;
        }
    }
};

}  // namespace pqlite