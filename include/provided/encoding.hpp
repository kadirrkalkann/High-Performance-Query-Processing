#pragma once
#include <cstdint>
#include <string_view>

namespace pqlite {
/// XXX you can implement more encoding schemes here to get even smaller files
enum class PQLEncoding : uint8_t { Uncompressed = 0, Dictionary = 1, Bitpacking = 2 };
constexpr inline unsigned pql_encoding_count = 3;
inline std::string_view to_string(PQLEncoding encoding) {
  switch (encoding) {
    case PQLEncoding::Uncompressed:
      return "Uncompressed";
    case PQLEncoding::Dictionary:
      return "Dictionary";
    case PQLEncoding::Bitpacking:
      return "Bitpacking";
  }
  return "Unknown";
}
}  // namespace pqlite
