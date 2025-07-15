#pragma once
#include "provided/io.hpp"
#include "provided/encoding.hpp"
#include "provided/types.hpp"
#include "provided/simd.hpp"
#include <memory>
#include <span>
#include <unordered_map>

namespace pqlite {
////////////////////////////////////////////////////////////////////////////////
///  track statistics about the data to make an informed decision about the
/// compression scheme to use

template <typename T>
struct PQLiteStatisticsBase {
  using page_t = p2c::DataColumn<T>;
  size_t output_size{page_t::GLOBAL_OVERHEAD};

  void track(const T& val) {
    if constexpr (page_t::size_tag::IS_VARIABLE) {
      output_size += val.size() + page_t::PER_ITEM_OVERHEAD;
    } else {
      output_size += sizeof(T);
    }
  }

  void clear() {
    output_size = initialOutputSize();
  }

  [[nodiscard]] PQLEncoding suggestEncoding() const { return PQLEncoding::Uncompressed; }
  [[nodiscard]] size_t initialOutputSize() const {return page_t::GLOBAL_OVERHEAD;}
};

/// generic case
template <typename T>
struct PQLiteStatistics : PQLiteStatisticsBase<T> {};

/// statistics for strings
template <typename T> requires (p2c::type_tag<T>::tag == p2c::Type::String)
struct PQLiteStatistics<T> : PQLiteStatisticsBase<T> {
  std::unordered_map<T, unsigned> unique_values;
  size_t cumlen{0};
  size_t values{0};

  void clear() {
    unique_values.clear();
    cumlen = 0;
    values = 0;
    PQLiteStatisticsBase<T>::clear();
  }

  void track(const T& val) {
    ++values;
    cumlen += val.size();
    ++unique_values[val];
    this->PQLiteStatisticsBase<T>::track(val);
  }

  [[nodiscard]] PQLEncoding suggestEncoding() const {
    if (unique_values.size() < 0.5 * values && (1.0 * cumlen / values) > 8) {
      return PQLEncoding::Dictionary;
    }
    return PQLEncoding::Uncompressed;
  }
};

/// statistics for numbers (char is arithmetic, don't track that here)
template <typename T> requires std::is_arithmetic_v<T> && (sizeof(T) >= 4)
struct PQLiteStatistics<T> : PQLiteStatisticsBase<T> {
  T min{std::numeric_limits<T>::max()};
  T max{std::numeric_limits<T>::min()};
  size_t values{0};
  unsigned leading_zeros{255};

  void clear() {
    min = std::numeric_limits<T>::max();
    max = std::numeric_limits<T>::min();
    values = 0;
    leading_zeros = 255;
    PQLiteStatisticsBase<T>::clear();
  }

  void track(const T& val) {
    ++values;
    min = std::min(min, val);
    max = std::max(max, val);
    leading_zeros = std::min(leading_zeros, count_lz(val));
    this->PQLiteStatisticsBase<T>::track(val);
  }

  constexpr unsigned count_lz(T val) {
    if constexpr (sizeof(T) == 4) {
      return __builtin_clz(val);
    } else if constexpr (sizeof(T) == 8) {
      return __builtin_clzll(val);
    } else {
      return 0;
    }
  }

  [[nodiscard]] PQLEncoding suggestEncoding() const {
    if (std::is_integral_v<T> && values > 128 && leading_zeros > 2 && leading_zeros > .5 * sizeof(T) * 8) {
      return PQLEncoding::Bitpacking;
    }
    /// XXX use min/max to determine whether frame-of-reference makes sense
    return PQLEncoding::Uncompressed;
  }
};

////////////////////////////////////////////////////////////////////////////////
///  bitpacking

template <typename T> requires (!p2c::type_tag<T>::is_variable_size)
struct BitpackedPage {
    using bucket = uint64_t;
    T reference;
    unsigned count;
    unsigned buckets;
    unsigned bits_per_value;
    bucket data[];

    [[nodiscard]] size_t uncompressed_size() const { return count * sizeof(T); }

      static size_t compress(std::byte* output, std::span<T> input, PQLiteStatistics<T>& stats) {
        auto bucketbits = sizeof(bucket) * 8;
        auto lz = stats.count_lz(stats.max - stats.min);
        assert(lz >= stats.leading_zeros);
        auto bits_per_value = sizeof(T) * 8 - lz;
        // choose divisible number of bits per value; not good
        // for compression ratio, but makes decompression way easier.
        while (bucketbits % bits_per_value != 0) { ++bits_per_value; }
        // compute number of buckets
        auto values_per_bucket = bucketbits / bits_per_value;
        auto buckets = (input.size() * bits_per_value) / (sizeof(bucket)*8) + 1;
        // allocate output
        auto result_size = sizeof(BitpackedPage<T>) + buckets * sizeof(bucket);
        auto* page = reinterpret_cast<BitpackedPage*>(output);
        page->reference = stats.min;
        page->count = input.size();
        page->buckets = buckets;
        page->bits_per_value = bits_per_value;

        // pack values into buckets using SIMD
        auto* src = reinterpret_cast<T*>(input.data());
        auto* dst = page->data;
        
        // SIMD-optimized compression
        if constexpr (sizeof(T) == 4) {
            // Use AVX2 for 32-bit integers (8 values at once)
            const __m256i reference_vec = _mm256_set1_epi32(static_cast<int32_t>(page->reference));
            const size_t simd_width = 8;
            
            for (unsigned i = 0; i < buckets; ++i) {
                bucket value = 0;
                const size_t base_idx = i * values_per_bucket;
                
                // Process up to values_per_bucket elements for this bucket
                for (unsigned j = 0; j < values_per_bucket; ++j) {
                    const size_t idx = base_idx + j;
                    if (idx < input.size()) {
                        // Use SIMD when we have enough elements
                        if (j + simd_width <= values_per_bucket && idx + simd_width <= input.size()) {
                            __m256i values = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(&src[idx]));
                            __m256i adjusted = _mm256_sub_epi32(values, reference_vec);
                            
                            // Extract and pack individual values
                            alignas(32) int32_t extracted[8];
                            _mm256_store_si256(reinterpret_cast<__m256i*>(extracted), adjusted);
                            
                            for (int k = 0; k < 8 && j + k < values_per_bucket; ++k) {
                                value |= static_cast<bucket>(extracted[k]) << ((j + k) * bits_per_value);
                            }
                            j += 7; // Skip processed elements (loop increment will add 1)
                        } else {
                            // Fallback for remaining elements
                            value |= static_cast<bucket>(src[idx] - page->reference) << (j * bits_per_value);
                        }
                    }
                }
                dst[i] = value;
            }
        } else if constexpr (sizeof(T) == 8) {
            // Use AVX2 for 64-bit integers (4 values at once)
            const __m256i reference_vec = _mm256_set1_epi64x(static_cast<int64_t>(page->reference));
            const size_t simd_width = 4;
            
            for (unsigned i = 0; i < buckets; ++i) {
                bucket value = 0;
                const size_t base_idx = i * values_per_bucket;
                
                for (unsigned j = 0; j < values_per_bucket; ++j) {
                    const size_t idx = base_idx + j;
                    if (idx < input.size()) {
                        if (j + simd_width <= values_per_bucket && idx + simd_width <= input.size()) {
                            __m256i values = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(&src[idx]));
                            __m256i adjusted = _mm256_sub_epi64(values, reference_vec);
                            
                            alignas(32) int64_t extracted[4];
                            _mm256_store_si256(reinterpret_cast<__m256i*>(extracted), adjusted);
                            
                            for (int k = 0; k < 4 && j + k < values_per_bucket; ++k) {
                                value |= static_cast<bucket>(extracted[k]) << ((j + k) * bits_per_value);
                            }
                            j += 3; // Skip processed elements
                        } else {
                            value |= static_cast<bucket>(src[idx] - page->reference) << (j * bits_per_value);
                        }
                    }
                }
                dst[i] = value;
            }
        } else {
            // Fallback for other sizes
            for (unsigned i = 0; i < buckets; ++i) {
                bucket value = 0;
                for (unsigned j = 0; j < values_per_bucket; ++j) {
                    if (i * values_per_bucket + j < input.size()) {
                        value |= static_cast<bucket>(src[i * values_per_bucket + j] - page->reference) << (j * bits_per_value);
                    }
                }
                dst[i] = value;
            }
        }

        return result_size;
    }

    /// SIMD-optimized decompression
    p2c::DataColumn<T> decompress() const {
        auto bucketbits = sizeof(bucket) * 8;
        auto values_per_bucket = bucketbits / bits_per_value;
        auto result_size = count * sizeof(T);
        p2c::DataColumn<T> result(result_size);
        bucket mask = (static_cast<bucket>(1) << bits_per_value) - 1;
        auto* src = data;
        auto* dst = result.data();

        if constexpr (sizeof(T) == 4) {
            // Use AVX2 for 32-bit integers
            const __m256i reference_vec = _mm256_set1_epi32(static_cast<int32_t>(reference));
            const __m256i mask_vec = _mm256_set1_epi32(static_cast<int32_t>(mask));
            const size_t simd_width = 8;
            
            for (unsigned i = 0; i < buckets; ++i) {
                const bucket current_bucket = src[i];
                const size_t base_idx = i * values_per_bucket;
                
                // Process elements in SIMD batches when possible
                unsigned j = 0;
                while (j + simd_width <= values_per_bucket && base_idx + j + simd_width <= count) {
                    alignas(32) int32_t extracted[8];
                    
                    // Extract values from bucket
                    for (int k = 0; k < 8; ++k) {
                        extracted[k] = static_cast<int32_t>((current_bucket >> ((j + k) * bits_per_value)) & mask);
                    }
                    
                    // Load extracted values and add reference using SIMD
                    __m256i values = _mm256_load_si256(reinterpret_cast<const __m256i*>(extracted));
                    __m256i result_vals = _mm256_add_epi32(values, reference_vec);
                    
                    // Store result
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(&dst[base_idx + j]), result_vals);
                    j += 8;
                }
                
                // Handle remaining elements
                while (j < values_per_bucket && base_idx + j < count) {
                    dst[base_idx + j] = static_cast<T>((current_bucket >> (j * bits_per_value)) & mask) + reference;
                    ++j;
                }
            }
        } else if constexpr (sizeof(T) == 8) {
            // Use AVX2 for 64-bit integers
            const __m256i reference_vec = _mm256_set1_epi64x(static_cast<int64_t>(reference));
            const __m256i mask_vec = _mm256_set1_epi64x(static_cast<int64_t>(mask));
            const size_t simd_width = 4;
            
            for (unsigned i = 0; i < buckets; ++i) {
                const bucket current_bucket = src[i];
                const size_t base_idx = i * values_per_bucket;
                
                unsigned j = 0;
                while (j + simd_width <= values_per_bucket && base_idx + j + simd_width <= count) {
                    alignas(32) int64_t extracted[4];
                    
                    for (int k = 0; k < 4; ++k) {
                        extracted[k] = static_cast<int64_t>((current_bucket >> ((j + k) * bits_per_value)) & mask);
                    }
                    
                    __m256i values = _mm256_load_si256(reinterpret_cast<const __m256i*>(extracted));
                    __m256i result_vals = _mm256_add_epi64(values, reference_vec);
                    
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(&dst[base_idx + j]), result_vals);
                    j += 4;
                }
                
                // Handle remaining elements
                while (j < values_per_bucket && base_idx + j < count) {
                    dst[base_idx + j] = static_cast<T>((current_bucket >> (j * bits_per_value)) & mask) + reference;
                    ++j;
                }
            }
        } else {
            // Fallback for other sizes or when SIMD is not beneficial
            for (unsigned i = 0; i < buckets; ++i) {
                for (unsigned j = 0; j < values_per_bucket; ++j) {
                    if (i * values_per_bucket + j < count) {
                        dst[i * values_per_bucket + j] = static_cast<T>((src[i] >> (j * bits_per_value)) & mask) + reference;
                    }
                }
            }
        }

        return result;
    }
};

////////////////////////////////////////////////////////////////////////////////
///  dictionary encoding

template <typename T> requires (p2c::type_tag<T>::tag == p2c::Type::String)
struct DictionaryPage {
    unsigned unique_count, value_count;
    unsigned offsets_offset;
    unsigned dictionary_offset;
    /// store all strings back to back
    /// store offsets to the strings
    /// store the dictionary values (= index into offsets array)
    std::byte data[];

    uint16_t* values() { return reinterpret_cast<uint16_t*>(data + dictionary_offset); }
    [[nodiscard]] const uint16_t* values() const { return reinterpret_cast<const uint16_t*>(data + dictionary_offset); }
    unsigned* offsets() { return reinterpret_cast<unsigned*>(data + offsets_offset); }
    [[nodiscard]] const unsigned* offsets() const { return reinterpret_cast<const unsigned*>(data + offsets_offset); }

    [[nodiscard]] std::string_view at(unsigned idx) const {
        auto* off = offsets();
        auto* dict = values();
        auto from = off[dict[idx]], to = off[dict[idx] + 1];
        return std::string_view(reinterpret_cast<const char*>(data + from), to - from);
    }

    static size_t compress(std::byte* output, std::span<T> input, PQLiteStatistics<T>& stats) {
        auto dict_entry_size = sizeof(uint16_t);
        auto offset_size = sizeof(unsigned);
        // auto exp_size = sizeof(DictionaryPage) + stats.cumlen + (stats.unique_values.size() + 1) * offset_size + input.size() * dict_entry_size;
        auto* page = reinterpret_cast<DictionaryPage*>(output);

        page->unique_count = stats.unique_values.size();
        page->value_count = input.size();
        page->offsets_offset = 0;
        page->dictionary_offset = page->offsets_offset + (page->unique_count + 1) * offset_size;
        auto* str_start = page->data + page->dictionary_offset + page->value_count * dict_entry_size;
        auto* str_end = str_start;
        unsigned dictidx = 0;
        for (auto& [k, count] : stats.unique_values) {
            std::memcpy(str_end, k.data(), k.size());
            // assign dictionary value for later
            count = dictidx++;
            page->offsets()[count] = str_end - page->data;
            str_end += k.size();
            page->offsets()[count + 1] = str_end - page->data;
        }
        assert(dictidx == stats.unique_values.size());

        unsigned idx = 0;
        for (auto i = 0u; i != input.size(); ++i) {
           auto v = input[i];
           auto dictkey = stats.unique_values.find(v)->second;
           page->values()[idx++] = static_cast<uint16_t>(dictkey);
        }
        assert(page->at(idx - 1) == input.back());
        assert(page->at(0) == input[0]);
        assert(idx == input.size());
        return str_end - output;
    }

    p2c::DataColumn<T> decompress() const {
      auto dataSize = offsets()[unique_count] - offsets()[0];
      auto dataOffset = offsets()[0];
      auto overhead = value_count * p2c::DataColumn<T>::PER_ITEM_OVERHEAD + p2c::DataColumn<T>::GLOBAL_OVERHEAD;
      p2c::DataColumn<T> result(dataSize + overhead);
      result.data()->count = value_count;
      for (size_t i=0; i!=value_count; i++){
        auto offset_pos = values()[i];
        result.data()->slot[i] = {offsets()[offset_pos+1] - offsets()[offset_pos], offsets()[offset_pos] + overhead - dataOffset};
      }
      auto* resdata = reinterpret_cast<char*>(result.data());
      memcpy(resdata + overhead, data + dataOffset, dataSize);
      return result;
    }
};

struct CompressionOutput {
  size_t bytes_written;
  PQLEncoding encoding;
};

template<typename T>
class PQLColumnCompressionBase {
protected:
  using Page = p2c::DataColumn<T>;
  using Stats = PQLiteStatistics<T>;
public:
  static CompressionOutput compress(std::byte* output, std::span<T> input, Stats& stats) {
    auto bytes = input.size() * sizeof(T);
    std::memcpy(output, input.data(), bytes);
    return CompressionOutput{bytes, PQLEncoding::Uncompressed};
  }

  static Page decompress(const std::byte* data, size_t size, PQLEncoding encoding) {
    assert(encoding == PQLEncoding::Uncompressed);
    Page result(size);
    std::copy(data, data + size, reinterpret_cast<std::byte*>(result.data()));
    return result;
  }
};

/// default case
template<typename T> class PQLColumnCompression : public PQLColumnCompressionBase<T> {};

/// numbers
template <typename T>
  requires(!p2c::type_tag<T>::is_variable_size && std::is_integral_v<T> && (sizeof(T) >= 4))
class PQLColumnCompression<T> : public PQLColumnCompressionBase<T> {
  using Base = PQLColumnCompressionBase<T>;
  using Page = Base::Page;
  using Stats = Base::Stats;

 public:
  static CompressionOutput compress(std::byte* output, std::span<T> input, Stats& stats) {
    auto encoding = stats.suggestEncoding();
    switch (encoding) {
      case PQLEncoding::Bitpacking:
        return {BitpackedPage<T>::compress(output, input, stats), encoding};
      default:
        return Base::compress(output, input, stats);
    }
  }

  /// TODO think about what format you want to use to consume the decompressed
  /// data in your engine. the format needs to be somehow passed in an 'untyped' way
  /// to the vectorized engine, so that the compiled code does not have to change.
  ///
  /// this means you can type by the type of single columns, but not by tuples, b/c the
  /// number of potential type combinations of a tuple is infinite
  static Page decompress(const std::byte* data, size_t size, PQLEncoding encoding) {
    switch (encoding) {
      case PQLEncoding::Bitpacking:
        return reinterpret_cast<const BitpackedPage<T>*>(data)->decompress();
      default:
        return Base::decompress(data, size, encoding);
    }
  }
};

/// strings
template <typename T>
  requires p2c::type_tag<T>::is_variable_size
class PQLColumnCompression<T> : public PQLColumnCompressionBase<T> {
  using Base = PQLColumnCompressionBase<T>;
  using Page = Base::Page;
  using Stats = Base::Stats;

 public:
  static CompressionOutput compress(std::byte* output, std::span<T> input, Stats& stats) {
    auto encoding = stats.suggestEncoding();
    switch (encoding) {
      case PQLEncoding::Dictionary:
        return {DictionaryPage<T>::compress(output, input, stats), encoding};
      default: {
        // construct slotted page
        // TODO could do in place, but need to adapt datacolumn type a bit
        p2c::DataColumn<T> page(stats.output_size, alignof(T));
        auto idx = 0ul;
        auto offset = page.file_size;
        char* data = reinterpret_cast<char*>(page.data());
        for (auto& str : input) {
          offset -= str.size();
          std::copy(str.begin(), str.end(), data + offset);
          page.slot_at(idx++) = {str.size(), offset};
        }
        page.data()->count = idx;
        std::memcpy(output, page.data(), page.file_size);
        return {page.file_size, PQLEncoding::Uncompressed};
      }
    }
  }

  /// TODO think about what format you want to use to consume the decompressed
  /// data in your engine
  static Page decompress(const std::byte* data, size_t size, PQLEncoding encoding) {
    switch (encoding) {
      case PQLEncoding::Dictionary:
        return reinterpret_cast<const DictionaryPage<T>*>(data)->decompress();
      default:
        return Base::decompress(data, size, encoding);
    }
  }
};

}  // namespace pqlite