#include <iostream>
#include <iomanip>
#include <string>
#include <cstddef>
#include "include/provided/pqlite.hpp"  // Adjust if needed

using namespace pqlite;

void debug_pqlite_layout(const pqlite::PQLFileReader& reader) {
    // Unsafe const_cast: Use only if you promise not to modify the file!
    auto& file = const_cast<pqlite::PQLiteFile&>(*reader.data());

    const auto& header = file.getHeader();
    const auto& footer = file.getFooter();

    std::cout << "Version: " << std::string(header.version) << "\n";
    std::cout << "Footer Offset: " << header.footer_offset << "\n";
    std::cout << "File Size: " << header.file_size << "\n\n";

    for (unsigned rgid = 0; rgid < footer.row_group_count(); ++rgid) {
        std::cout << "Row Group " << rgid << ":\n";
        const auto& rg = file.getRowGroup(rgid);

        const std::byte* base = reinterpret_cast<const std::byte*>(rg.column_chunk_at(0)); // Base = first column start

        for (size_t col = 0; col < rg.column_count(); ++col) {
            const auto* chunk = rg.column_chunk_at(col);
            const std::byte* chunk_ptr = reinterpret_cast<const std::byte*>(chunk);
            size_t offset = static_cast<size_t>(chunk_ptr - base);
            size_t size =  chunk->size_bytes;

            std::cout << ", size = " << size
                      << "\n";
        }
        std::cout << "\n";
    }
}

int main() {
    const char* path = "data-generator/output/supplier.pqlite";

    try {
        PQLFileReader reader(path);
        debug_pqlite_layout(reader);
    } catch (const std::exception& ex) {
        std::cerr << "Error reading file: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
