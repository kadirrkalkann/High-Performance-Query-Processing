#include <iostream>
#include "pqlite.hpp"

using namespace pqlite;

template<typename T> requires (!p2c::type_tag<T>::is_variable_size)
void print_uncompressed_column(const PQLColumnChunk& chunk, unsigned col) {
  assert(chunk.encoding == PQLEncoding::Uncompressed);
  assert(chunk.type == p2c::type_tag<T>::tag);
  auto* sptr = reinterpret_cast<const T*>(chunk.data);
  auto len = chunk.size_bytes / sizeof(T);
  auto trunc = std::min(len, 25ul);
  std::cout << "column " << col << " (" << p2c::tname(chunk.type) << ") x " << len << ": ";
  for (auto v : std::span(sptr, trunc)) { std::cout << v << ", "; }
  if (len != trunc) std::cout << "...";
  std::cout << std::endl;
}

template<typename T> requires (p2c::type_tag<T>::is_variable_size)
void print_uncompressed_column(const PQLColumnChunk& chunk, unsigned col) {
  assert(chunk.encoding == PQLEncoding::Uncompressed);
  assert(chunk.type == p2c::type_tag<T>::tag);
  p2c::DataColumn<T> dc(chunk.size_bytes);
  std::memcpy(dc.data(), chunk.data, chunk.size_bytes);
  auto trunc = std::min(dc.size(), 5ul);
  std::cout << "column " << col << " (" << p2c::tname(chunk.type) << ") x " << dc.size() << ": ";
  for (auto i = 0u; i != trunc; ++i) {
    std::cout << "(" << dc[i].size() << ")" << dc[i] << ", ";
  }
  if (dc.size() != trunc) std::cout << "...";
  std::cout << std::endl;
}

template<typename T>
void print_bitpacked_column(const PQLColumnChunk& chunk, unsigned col) {
  assert(chunk.encoding == PQLEncoding::Bitpacking);
  assert(chunk.type == p2c::type_tag<T>::tag);
  auto* bp = reinterpret_cast<const BitpackedPage<T>*>(chunk.data);
  std::cout << "column " << col <<  " (BPed " << p2c::tname(chunk.type) << ") "
    << "[count " << bp->count << " buckets " << bp->buckets << " bits/val " << bp->bits_per_value << "]: ";
  auto datacol = bp->decompress();
  assert(datacol.size() == bp->count);
  auto trunc = std::min(datacol.size(), 25ul);
  for (auto i = 0u; i != trunc; ++i) { std::cout << datacol[i] << ", "; }
  if (datacol.size() != trunc) std::cout << "...";
  std::cout << std::endl;
}

template<typename T>
void print_dict_column(const PQLColumnChunk& chunk, unsigned col) {
  assert(chunk.encoding == PQLEncoding::Dictionary);
  assert(chunk.type == p2c::type_tag<T>::tag);
  auto* pg = reinterpret_cast<const DictionaryPage<T>*>(chunk.data);
  std::cout << "column " << col <<  " (dict " << p2c::tname(chunk.type) << ") "
    << "[vals " << pg->value_count << " unique " << pg->unique_count << "]: ";
  auto trunc = std::min(pg->value_count, 5u);
  for (auto i = 0u; i != trunc; ++i) {
    auto v = pg->at(i);
    std::cout << "(" << v.size() << ")" << v << ", ";
  }
  if (pg->value_count != trunc) std::cout << "...";
  std::cout << std::endl;
}

template<typename T>
void print_skip_column(const PQLColumnChunk& chunk, unsigned col) {
  std::cout << "skipping column " << col << "(" << to_string(chunk.encoding) << " " << p2c::tname(chunk.type) << ")" << std::endl;
}

template<typename F>
void print_column(const PQLColumnChunk* cc, unsigned col, F fn) {
  using enum p2c::Type;
  switch (cc->type) {
    case Integer:
      fn.template operator() <int32_t>(*cc, col);
      break;
    case BigInt:
      fn.template operator() <int64_t>(*cc, col);
      break;
    case Char:
      fn.template operator()<char>(*cc, col);
      break;
    case Double:
      fn.template operator()<double>(*cc, col);
      break;
    case String:
      fn.template operator()<std::string_view>(*cc, col);
      break;
    default:
      std::cout << "skipping column " << col << "(type " << p2c::tname(cc->type) << ")" << std::endl;
      break;
  }
}

void print_rowgroup(const PQLRowGroup& rg, unsigned rgid, bool verbose) {
  std::cout << "rg " << rgid << " columns: " << rg.column_count() << std::endl;
  std::cout << "rg " << rgid << " rows: " << rg.row_count() << std::endl;
  std::cout << "rg " << rgid << " column chunks: ";
  for (auto cc : rg) {
    std::cout << "(" << to_string(cc->encoding) << " " << p2c::tname(cc->type) << " " << cc->size_bytes << ") ";
  }
  std::cout << std::endl;

  // loop over rest of row groups
  if (!verbose) {
    return;
  }
  unsigned idx{0};
  for (auto cc : rg) {
    if (cc->encoding == PQLEncoding::Uncompressed) {
      print_column(cc, idx, []<typename T>(auto& cc, auto idx) { print_uncompressed_column<T>(cc, idx); });
    } else if (cc->encoding == PQLEncoding::Bitpacking) {
      print_column(cc, idx, []<typename T>(auto& cc, auto idx) {
        if constexpr (std::is_integral_v<T>) {
          print_bitpacked_column<T>(cc, idx);
        } else {
          print_skip_column<T>(cc, idx);
        }
      });
    } else if (cc->encoding == PQLEncoding::Dictionary) {
      print_column(cc, idx, []<typename T>(auto& cc, auto idx) {
        if constexpr (p2c::type_tag<T>::is_variable_size) {
          print_dict_column<std::string_view>(cc, idx);
        } else {
          print_skip_column<T>(cc, idx);
        }
      });
    } else {
      break;
    }
    ++idx;
  }
}

int main(int argc, char *argv[]) {
    /// db file
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <db file.pqlite> [verbose]" << std::endl;
        return 1;
    }
    bool verbose = argc > 2 && std::string(argv[2]).starts_with('v');
    PQLFileReader reader(argv[1]);
    PQLiteFile& f = *reader.mapping;
    auto& meta = f.metadata();

    std::cout << "File " << argv[1] << std::endl;
    std::cout << "version: " << f.getHeader().version << std::endl;
    std::cout << "size: " << static_cast<double>(f.getHeader().file_size) / 1024.0 / 1024.0 << " MiB" << std::endl;
    std::cout << "columns: " << meta.column_count()<< std::endl;
    std::cout << "rowgroups: " << meta.row_group_count() << std::endl;

    /// print column names first
    std::cout << "column names: ";
    for (auto cname : meta) {
        std::cout << cname << " ";
    }
    std::cout << std::endl << std::endl;

    print_rowgroup(f.getRowGroup(0), 0, verbose);
    std::cout << "----------------------------------------" << std::endl;
    print_rowgroup(f.getRowGroup(1), 1, verbose);
    std::cout << "----------------------------------------" << std::endl;
    auto last = meta.row_group_count() - 1;
    print_rowgroup(f.getRowGroup(last), last, verbose);

    return 0;
}
