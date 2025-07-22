#pragma once
#include <functional>
#include <thread>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <vector>
#include <stdexcept>
#include <memory>
#include <cstddef>
#include <cassert>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <chrono>
#include <emmintrin.h> // for SSE2 instructions
#include <deque>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <random>
#include <optional>
#include <algorithm>


namespace hpqp {





   


struct BlockedRange {
    size_t begin, end;
};






void parallel_for( BlockedRange range, const std::function<void(BlockedRange)>& cb) {

    //size_t threads = std::thread::hardware_concurrency(); //number of hardware threads.
    //if (threads == 0) threads = 4; // fallback
    size_t threads=1;
    size_t total = range.end - range.begin;
    size_t morsel_size = std::max<size_t>(1, total / (threads * 3)); //  //  around 3 morsels per thread (so threads can steal)

    std::atomic<size_t> next(range.begin);

    std::vector<std::thread> workers;
    

    for (size_t t = 0; t < threads; ++t) {
        workers.emplace_back([&, t]() {
           
            while (true) {
                size_t start = next.fetch_add(morsel_size);
                if (start >= range.end) // completed
                    break;

                size_t end = std::min(start + morsel_size, range.end);
                cb(BlockedRange{start, end});
            }
        });
    }

    for (auto& thread : workers)
        thread.join();

    // Add this to make sure everything is visible globally:
    std::atomic_thread_fence(std::memory_order_seq_cst);
}


void parallel_for_phase_1( BlockedRange range, const std::function<void(BlockedRange)>& cb) {

    //size_t threads = std::thread::hardware_concurrency(); //number of hardware threads.
    //if (threads == 0) threads = 4; // fallback
    size_t threads=16;
    size_t total = range.end - range.begin;
    size_t morsel_size = std::max<size_t>(1, total / (threads * 3)); //  //  around 3 morsels per thread (so threads can steal)

    std::atomic<size_t> next(range.begin);

    std::vector<std::thread> workers;
    

    for (size_t t = 0; t < threads; ++t) {
        workers.emplace_back([&, t]() {
           
            while (true) {
                size_t start = next.fetch_add(morsel_size);
                if (start >= range.end) // completed
                    break;

                size_t end = std::min(start + morsel_size, range.end);
                cb(BlockedRange{start, end});
            }
        });
    }

    for (auto& thread : workers)
        thread.join();

    // Add this to make sure everything is visible globally:
    std::atomic_thread_fence(std::memory_order_seq_cst);
}



//stringview
/*template<typename T>
struct ColumnBuffer {
    std::vector<std::optional<p2c::DataColumn<T>>> rgid_data;  // Store DataColumn objects

    void init(size_t num_rgs) {
        rgid_data.resize(num_rgs);
    }

    void store(size_t rgid, p2c::DataColumn<T> data) {  // Store DataColumn by value
        rgid_data[rgid] = std::move(data);
    }

    // Return whatever type data() returns
    auto load(size_t rgid) const -> decltype(std::declval<p2c::DataColumn<T>>().data()) {
        if (rgid < rgid_data.size() && rgid_data[rgid].has_value()) {
            return rgid_data[rgid]->data();
        }
        return nullptr;
    }
};*/

template<typename T>
struct ColumnBuffer {
    std::vector<std::optional<p2c::DataColumn<T>>> rgid_data;  // Store DataColumn objects

    void init(size_t num_rgs) {
        rgid_data.resize(num_rgs);
    }

    void store(size_t rgid, p2c::DataColumn<T> data) {  // Store DataColumn by value
        rgid_data[rgid] = std::move(data);
    }

    const T* load(size_t rgid) const {
        if (rgid < rgid_data.size() && rgid_data[rgid].has_value()) {
            return rgid_data[rgid]->data();  // Assuming DataColumn has a data() method
        }
        return nullptr;
    }
};


struct ColumnBufferRegistry {
    // table_name → col_idx → ColumnBuffer<T>
    std::unordered_map<std::string, std::unordered_map<uint32_t, std::shared_ptr<void>>> registry;

    template<typename T>
    hpqp::ColumnBuffer<T>& getOrInit(const std::string& table, uint32_t col_idx, size_t num_rowgroups) {
        auto& colMap = registry[table];
        if (!colMap.count(col_idx)) {
            auto buf = std::make_shared<hpqp::ColumnBuffer<T>>();
            buf->init(num_rowgroups);
            colMap[col_idx] = buf;
        }
        return *reinterpret_cast<hpqp::ColumnBuffer<T>*>(colMap[col_idx].get());
    }

    template<typename T>
    hpqp::ColumnBuffer<T>& get(const std::string& table, uint32_t col_idx) {
        return *reinterpret_cast<hpqp::ColumnBuffer<T>*>(registry.at(table).at(col_idx).get());
    }

    void clear() {
        registry.clear();
    }
};

// Global instance
inline ColumnBufferRegistry g_columnBufferRegistry;




// for localbuffer t is : ThreadLocalBuffer<TupleFormat>, [thread-1-id] = ThreadLocalBuffer<tuple<int32_t, std::string_view>>,
template <class T> //provides a way to maintain a thread-local instance of any object T and allows iterating over all per-thread instances after parallel work is done.
class enumerable_thread_specific {
    std::function<T()> constructor; //callback function used to construct a new instance of T when needed (per-thread).
    std::unordered_map<std::thread::id, T> data;  // A mapping from thread IDs to their corresponding thread-local instances.
    std::mutex m;  // A mutex to synchronize access to the data map during thread-local lookups and insertions.
 public:
  
  struct Iterator { //A simple forward iterator for iterating over the values (T) in the data map.
    using InnerIt = typename std::unordered_map<std::thread::id, T>::iterator;
    InnerIt it;

    Iterator(InnerIt i) : it(i) {}
    Iterator& operator++() { ++it; return *this; }
    bool operator!=(const Iterator& other) const { return it != other.it; }
    T& operator*() { return it->second; }
};

  enumerable_thread_specific(std::function<T()> cb) : constructor(cb) { //Saves the factory function (cb) to use later when a thread accesses its local storage for the first time.
    //throw std::runtime_error("Implement me!");
  }

  T& local() {  //Returns a reference to the thread-local instance of T for the current thread. If it doesn't exist, it creates one using the constructor function.
    auto id = std::this_thread::get_id();

    {
        std::lock_guard<std::mutex> guard(m);
        auto it = data.find(id);
        if (it != data.end())
            return it->second;

        // Not found → create new
        auto [new_it, success] = data.emplace(id, constructor());
        return new_it->second;
    }
}

  Iterator begin()  { return Iterator(data.begin()); } // These allow iteration over the local instances from different threads after all parallel work is complete
  Iterator end() { return Iterator(data.end()); }
};

// A chunk of memory to store multiple values (e.g., array, vector, custom memory)
// Buffer {  Header: bytes_used / count , Tuple 0, Tuple 1 , Tuple N }


// Represents a chunk of memory used to store tuples of type TupleFormat.
template <typename TupleFormat>
struct Buffer {
    union { // A union: before finalization, it tracks bytes used; after, it tracks the number of tuples.
        size_t bytes_used = sizeof(Buffer); // Initial offset after header
        size_t count;                       // Filled when finalized
    };

    char* alloc(size_t size, size_t alignment = alignof(std::max_align_t)) { //Allocates memory inside the buffer, ensuring proper alignment and Updates bytes_used to track how much space is consumed.
        assert(bytes_used >= sizeof(Buffer));
        uintptr_t raw_addr = reinterpret_cast<uintptr_t>(this) + bytes_used;
        uintptr_t aligned_addr = (raw_addr + alignment - 1) & ~(alignment - 1);
        bytes_used = aligned_addr - reinterpret_cast<uintptr_t>(this) + size;
        return reinterpret_cast<char*>(aligned_addr);
    }

    void finalize(size_t tuple_size) { //Converts the raw bytes_used to a tuple count and Ensures a complete number of tuples have been written.
        assert(bytes_used >= sizeof(Buffer));
        auto bytes = bytes_used - sizeof(Buffer);
        assert(bytes % tuple_size == 0);
        count = bytes / tuple_size;
    }
};



// A custom deleter for Buffer, used with std::unique_ptr.
//When the ParallelTupleBuffer is destroyed, it destroys locals, which destroys all thread-local ThreadLocalBuffers,
template <typename TupleFormat> // When the ThreadLocalBuffer instance itself is destroyed, its old_buffers vector is also destroyed,
struct BufferDeleter {
    void operator()(Buffer<TupleFormat>* ptr) const { //Ensures the buffer is properly destructed and memory is deallocated using aligned delete.
        ptr->~Buffer<TupleFormat>();
        ::operator delete(ptr, std::align_val_t(alignof(Buffer<TupleFormat>)));
    }
};

// Represents a per-thread tuple storage area, made of one or more Buffers
template <typename TupleFormat>
struct ThreadLocalBuffer {
    size_t alloc_size, tuple_size; // alloc_size: initial buffer size (doubles when more space is needed).,  tuple_size: size of each tuple.
    std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>> current; //current: the buffer currently being written to.
    std::vector<std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>> old_buffers; //old_buffers: completed buffers.

    ThreadLocalBuffer(size_t alloc_size, size_t tuple_size)
        : alloc_size(alloc_size), tuple_size(tuple_size) {
        current = allocBuffer(alloc_size);
    }

    std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>> allocBuffer(size_t size) {
        void* mem = ::operator new(sizeof(Buffer<TupleFormat>) + size, std::align_val_t(alignof(Buffer<TupleFormat>)));
        auto* buf = new (mem) Buffer<TupleFormat>();
        return std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>(buf);
    }

    char* storeTuple() { //Allocates space in the current buffer for a new tuple., If the buffer is full, finalizes it, stores it in old_buffers, and creates a new larger buffer.
        assert(current->bytes_used <= sizeof(Buffer<TupleFormat>) + alloc_size);
        if (current->bytes_used + tuple_size > alloc_size + sizeof(Buffer<TupleFormat>)) [[unlikely]] {
            current->finalize(tuple_size);
            old_buffers.push_back(std::move(current));
            current = allocBuffer(alloc_size *= 2);
        }
        return current->alloc(tuple_size, alignof(TupleFormat));
    }
     char* storeBytes(size_t len) {
        if (current->bytes_used + len > alloc_size + sizeof(Buffer<char>)) {
            current->finalize(1);  // tuple_size doesn't matter here
            old_buffers.push_back(std::move(current));
            current = allocBuffer(alloc_size *= 2);
        }
        return current->alloc(len, alignof(char));
    }

    void finalize() { //Finalizes the last in-use buffer and moves it into the list of old buffers.
        if (current) {
            current->finalize(tuple_size);
            old_buffers.push_back(std::move(current));
        }
    }

    const std::vector<std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>>& buffers() const { //Accessor to retrieve the completed buffers for reading.
        return old_buffers;
    }

    size_t getTupleCount() const {
    size_t count = 0;
    for (const auto& buffer : old_buffers)
        count += buffer->count;
    return count;   
    }

    const TupleFormat& operator[](size_t index) const {
    for (const auto& block : old_buffers) {
        if (index < block->count) {
            // Compute raw base address just after the Buffer header
            uintptr_t raw_addr = reinterpret_cast<uintptr_t>(block.get()) + sizeof(Buffer<TupleFormat>);
            
            // Cast safely after alignment
            auto* tuples = reinterpret_cast<const TupleFormat*>(raw_addr);

            return tuples[index];
        }
        index -= block->count;
    }
    throw std::out_of_range("ThreadLocalBuffer::operator[] index out of bounds");
}


   
   

};



//ParallelTupleBuffer does not store the tuples itself. Instead, it manages the per-thread tuple buffers using enumerable_thread_specific.
// Parallel tuple buffer (multi-threaded)
template <typename TupleFormat>
class ParallelTupleBuffer { //This class wraps multiple ThreadLocalBuffer instances using enumerable_thread_specific, giving each thread its own buffer and providing finalization and iteration across them.
    enumerable_thread_specific<ThreadLocalBuffer<TupleFormat>> locals; //This holds the per-thread tuple buffers.

public:
    ParallelTupleBuffer(size_t alloc_size = 64 * 1024, size_t tuple_size = sizeof(TupleFormat))
        : locals([=]() { return ThreadLocalBuffer<TupleFormat>(alloc_size, tuple_size); }) {}

    ThreadLocalBuffer<TupleFormat>& local() { //Access the buffer for the current thread.
        return locals.local();
    }

    void finalize() {
        for (auto& buffer : locals)
            buffer.finalize();
    }

    auto begin() { return locals.begin(); } //Allows access to all buffers for merging or output
    auto end() { return locals.end(); }

    size_t getTupleCount() const {
    size_t total = 0;
    auto& nonConstLocals = const_cast<decltype(locals)&>(locals);
    for (const auto& threadBuffer : nonConstLocals)
        total += threadBuffer.getTupleCount();
    return total;
}
 size_t getBufferCount() const {
    auto& nonConstLocals = const_cast<decltype(locals)&>(locals);
    size_t count = 0;
    for (auto it = nonConstLocals.begin(); it != nonConstLocals.end(); ++it) {
        ++count;
    }
    return count;
}


};




template <typename TupleFormat, typename HashKey, typename HashValue, size_t NumPartitions>
class ParallelPartitionBuffer {
    struct LocalData {
        std::unordered_map<HashKey, HashValue> localHashTable;
        std::vector<ThreadLocalBuffer<TupleFormat>> partitionBuffers;

        LocalData(size_t allocSize, size_t tupleSize) {
            partitionBuffers.reserve(NumPartitions);
            for (size_t i = 0; i < NumPartitions; ++i) {
                partitionBuffers.emplace_back(allocSize, tupleSize);
            }
        }
    };

    
    size_t allocSize;
    size_t tupleSize;
    enumerable_thread_specific<LocalData> localData;

public:
    ParallelPartitionBuffer(size_t alloc_size = 64 * 1024,
                            size_t tuple_size = sizeof(TupleFormat))
        : allocSize(alloc_size), tupleSize(tuple_size),
          localData([=]() { return LocalData(alloc_size, tuple_size); }) {}

    // Accessors
    auto& local() { return localData.local(); }
    auto begin() { return localData.begin(); }
    auto end()   { return localData.end(); }

    auto begin() const { return localData.begin(); }
    auto end()   const { return localData.end(); }

    // Access partition buffer by partitionId
    ThreadLocalBuffer<TupleFormat>& getPartitionBuffer(size_t partitionId) {
        return localData.local().partitionBuffers[partitionId];
    }

    // Finalize buffers
    void finalize() {
        for (auto& local : localData) {
            for (auto& buf : local.partitionBuffers) {
                buf.finalize();
            }
        }
        std::atomic_thread_fence(std::memory_order_seq_cst);
    }

    size_t getTotalTupleCount() const {
        size_t total = 0;
        for (const auto& local : localData) {
            for (const auto& buf : local.partitionBuffers) {
                total += buf.getTupleCount();
            }
        }
        return total;
    }

    template <typename Tuple>
    size_t hashKeyGeneric(const Tuple& key) {
        if constexpr (std::tuple_size_v<Tuple> == 0) {
            return 0x517cc1b727220a95ul; // fallback for empty tuple
        } else {
            size_t hash = 0;
            std::apply([&](const auto&... elems) {
                ((hash = p2c::combineHashes(hash, 
                    [&]() {
                        if constexpr (std::is_same_v<std::decay_t<decltype(elems)>, std::string_view>) {
                            return murmur::murmurHash(elems.data(), elems.size());
                        } else {
                            return murmur::hash64bit(elems);
                        }
                    }()
                )), ...);
            }, key);
            return hash;
        }
    }


    void flush() {
        for (auto& local : localData) {
            for (const auto& [key, value] : local.localHashTable) {
                size_t hash = hashKeyGeneric(key);
                size_t partitionId = hash & (NumPartitions - 1);

                auto* slot = local.partitionBuffers[partitionId].storeTuple();
                new (slot) TupleFormat{key, value};  // Adjust if TupleFormat differs
            }
            local.localHashTable.clear();
        }
    }


    
};









class HyperLogLog {
    static constexpr uint8_t precision = 12; // 2^12 = 4096 registers
    static constexpr size_t num_registers = 1 << precision;
    std::array<uint8_t, num_registers> registers{};

public:
    void add(uint64_t hash) {
        // Extract top `precision` bits for index
        uint32_t index = hash >> (64 - precision);

        // Use remaining bits for rank estimation
        uint64_t remaining = hash << precision;

        // Make sure we don't call clzll on 0
        uint8_t rank = remaining ? leading_zeroes(remaining) + 1 : 1;

        // Update register with maximum observed rank
        registers[index] = std::max(registers[index], rank);
    }

    size_t estimate() const {
        double alphaMM = 0.7213 / (1 + 1.079 / num_registers) * num_registers * num_registers;
        double sum = 0.0;
        for (uint8_t reg : registers) {
            sum += 1.0 / (1ULL << reg);
        }
        double estimate = alphaMM / sum;

        // Apply small-range correction if needed
        size_t zeros = std::count(registers.begin(), registers.end(), 0);
        if (estimate <= 2.5 * num_registers && zeros != 0) {
            estimate = num_registers * std::log(static_cast<double>(num_registers) / zeros);
        }

        return static_cast<size_t>(estimate);
    }

    void merge(const HyperLogLog& other) {
        for (size_t i = 0; i < num_registers; ++i) {
            registers[i] = std::max(registers[i], other.registers[i]);
        }
    }

private:
    static uint8_t leading_zeroes(uint64_t x) {
        return static_cast<uint8_t>(__builtin_clzll(x)); // x is never 0 here
    }
};









}  // namespace hpqp