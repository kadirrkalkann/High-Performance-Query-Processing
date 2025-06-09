#pragma once
#include <functional>
#include <thread>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <vector>
#include <stdexcept>
#include <vector>
#include <memory>
#include <cstddef>
#include <cassert>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <chrono>

#include <thread>
#include <vector>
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

class WorkStealingThreadPool {
public:
    WorkStealingThreadPool(size_t num_threads) : shutdown(false), num_threads(num_threads) {
        task_queues.resize(num_threads);
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back([this, i] { worker_loop(i); });
        }
    }

    ~WorkStealingThreadPool() {
        {
            std::unique_lock lock(mutex);
            shutdown = true;
            cv.notify_all();
        }
        for (auto& t : workers) t.join();
    }

    void submit(size_t thread_id, std::function<void()> task) {
        {
            std::lock_guard lock(mutex);
            task_queues[thread_id].emplace_back(std::move(task));
        }
        cv.notify_all();
    }

private:
    void worker_loop(size_t id) {
        std::mt19937 rng(id + 1);
        while (true) {
            std::function<void()> task;

            {
                std::unique_lock lock(mutex);

                if (!task_queues[id].empty()) {
                    task = std::move(task_queues[id].front());
                    task_queues[id].pop_front();
                } else {
                    for (size_t offset = 1; offset < num_threads; ++offset) {
                        size_t victim = (id + offset) % num_threads;
                        if (!task_queues[victim].empty()) {
                            task = std::move(task_queues[victim].back());
                            task_queues[victim].pop_back();
                            break;
                        }
                    }

                    if (!task && !shutdown)
                        cv.wait(lock);
                }

                if (shutdown && !task)
                    return;
            }

            if (task)
                task();
        }
    }

    size_t num_threads;
    std::atomic<bool> shutdown;
    std::vector<std::deque<std::function<void()>>> task_queues;
    std::vector<std::thread> workers;
    std::mutex mutex;
    std::condition_variable cv;
};

inline WorkStealingThreadPool& getGlobalThreadPool(size_t threads = std::thread::hardware_concurrency()) {
    static WorkStealingThreadPool pool(threads);
    return pool;
}

inline void parallel_for_new(BlockedRange range, const std::function<void(BlockedRange)>& cb, size_t threads = std::thread::hardware_concurrency()) {
    size_t total = range.end - range.begin;
    size_t morsel_size = std::max<size_t>(1, total / (threads * 3));

    std::atomic<size_t> next(range.begin);
    std::atomic<size_t> active(threads);

    std::mutex wait_mtx;
    std::condition_variable wait_cv;

    WorkStealingThreadPool& pool = getGlobalThreadPool(threads);

    for (size_t t = 0; t < threads; ++t) {
        pool.submit(t, [&, t]() {
            while (true) {
                size_t start = next.fetch_add(morsel_size);
                if (start >= range.end)
                    break;

                size_t end = std::min(start + morsel_size, range.end);
                cb(BlockedRange{start, end});
            }

            if (active.fetch_sub(1) == 1) {
                std::lock_guard<std::mutex> lock(wait_mtx);
                wait_cv.notify_all();
            }
        });
    }

    std::unique_lock<std::mutex> lock(wait_mtx);
    wait_cv.wait(lock, [&] { return active.load() == 0; });
}



void parallel_for( BlockedRange range, const std::function<void(BlockedRange)>& cb) {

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

void parallel_for_debug( BlockedRange range, const std::function<void(BlockedRange)>& cb) {

    size_t threads = std::thread::hardware_concurrency(); //number of hardware threads.
    if (threads == 0) threads = 4; // fallback
    //size_t threads=32;
    size_t total = range.end - range.begin;
     size_t morsel_size = std::max<size_t>(1, total / (threads * 3)); //  //  around 3 morsels per thread (so threads can steal)

    std::atomic<size_t> next(range.begin);

    std::vector<std::thread> workers;
    std::mutex mu;

    for (size_t t = 0; t < threads; ++t) {
        
        workers.emplace_back([&, tid = t]() {
            int chunkCount = 0;
            while (true) {
                size_t start = next.fetch_add(morsel_size);
                if (start >= range.end) // completed
                    break;

                size_t end = std::min(start + morsel_size, range.end);
                chunkCount += morsel_size;
                cb(BlockedRange{start, end});
            }
            std::lock_guard<std::mutex> lock(mu); // protect std::cout
            std::cout << "Thread " << tid << " got " << chunkCount << " chunks.\n";
            
        });
    }

    for (auto& thread : workers)
        thread.join();

    // Add this to make sure everything is visible globally:
    std::atomic_thread_fence(std::memory_order_seq_cst);
}

void static_parallel_for(BlockedRange range, const std::function<void(BlockedRange)>& cb) {
    size_t threads = std::thread::hardware_concurrency();
    if (threads == 0) threads = 4;

    size_t total = range.end - range.begin;
    size_t chunk = (total + threads - 1) / threads; // ceil division

    std::vector<std::thread> workers;
    //std::mutex mu;

    for (size_t t = 0; t < threads; ++t) {
        //int chunkCount = 0;
        size_t start = range.begin + t * chunk;
        size_t end = std::min(start + chunk, range.end);
        if (start >= end)
            break; // No work for this thread

        workers.emplace_back([=]() {
            
            cb(BlockedRange{start, end});
        });

       // std::lock_guard<std::mutex> lock(mu); // protect std::cout
         //   std::cout << "Thread " << t << " got " << chunkCount << " chunks.\n";
    }

    for (auto& thread : workers)
        thread.join();
}


void parallel_for_partitions( BlockedRange range, const std::function<void(BlockedRange)>& cb) {

    //size_t threads = std::thread::hardware_concurrency(); //number of hardware threads.
    //if (threads == 0) threads = 4; // fallback
    size_t threads =2;
    const size_t morsel_size = 4;  // one morsel size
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


template <typename Key, typename Value, size_t Capacity>
struct CustomHashTableChained {
    struct Entry {
        Key key;
        Value value;
    };

    // Each bucket is a vector of Entry objects
    static constexpr size_t NumBuckets = Capacity / 4; // Adjust to tune load factor
    std::array<std::vector<Entry>, NumBuckets> buckets;
    size_t entryCount = 0;

    std::function<bool(const Key&, const Key&)> key_equal = std::equal_to<Key>{};

    void insert(size_t hash, const Key& k, const Value& v) {
        size_t bucketId = hash % NumBuckets;
        auto& bucket = buckets[bucketId];

        for (auto& entry : bucket) {
            if (key_equal(entry.key, k)) {
                entry.value = v; // overwrite
                return;
            }
        }

        if (entryCount >= Capacity)
            return; // Trigger eviction externally

        bucket.push_back(Entry{ k, v });
        ++entryCount;
    }

    Value* find(size_t hash, const Key& k) {
        size_t bucketId = hash % NumBuckets;
        auto& bucket = buckets[bucketId];

        for (auto& entry : bucket) {
            if (key_equal(entry.key, k))
                return &entry.value;
        }

        return nullptr;
    }

    bool isFull() const {
        return entryCount >= Capacity;
    }

    template <typename EmitFn>
    void evict_to(EmitFn emit_fn) {
        for (auto& bucket : buckets) {
            for (auto& entry : bucket) {
                emit_fn(entry.key, entry.value);
            }
            bucket.clear();
        }
        entryCount = 0;
    }

    void clear() {
        for (auto& bucket : buckets) {
            bucket.clear();
        }
        entryCount = 0;
    }
};





// Fixed-size local hash table designed for L1 cache

template <typename Key, typename Value, size_t Capacity >
struct CustomHashTable {
    struct Entry {
        Key key;
        Value value;
        bool valid = false;
    };

    std::array<Entry, Capacity> entries;
    size_t entryCount = 0;

    
    std::function<bool(const Key&, const Key&)> key_equal = std::equal_to<Key>{};

    void insert(size_t hash, const Key& k, const Value& v) {
        size_t pos = hash % Capacity;
        for (size_t i = 0; i < Capacity; ++i) {
            size_t idx = (pos + i) % Capacity;
            Entry& e = entries[idx];

            if (!e.valid) {
                e.key = k;
                e.value = v;
                e.valid = true;
                ++entryCount;
                return;
            }

            if (key_equal(e.key, k)) {
                e.value = v;
                return;
            }
        }
        // Table full — must be evicted externally
    }

    Value* find(size_t hash,const Key& k) {
        size_t pos = hash % Capacity;
        for (size_t i = 0; i < Capacity; ++i) {
            size_t idx = (pos + i) % Capacity;
            Entry& e = entries[idx];

            if (!e.valid)
                return nullptr;

            if (key_equal(e.key, k))
                return &e.value;
        }
        return nullptr;
    }

    bool isFull() const {
        return entryCount >= Capacity;
    }

    template <typename EmitFn>
    void evict_to(EmitFn emit_fn) {
        for (auto& e : entries) {
            if (e.valid) {
                emit_fn(e.key, e.value);
                e.valid = false;
            }
        }
        entryCount = 0;
    }

    void clear() {
        for (auto& e : entries)
            e.valid = false;
        entryCount = 0;
    }
};

template <typename Key, typename Value>
struct PartitionHashTableChained {
    struct Entry {
        Key key;
        Value value;
    };

    std::vector<std::vector<Entry>> buckets;
    size_t capacity;
    size_t bucket_mask;

    explicit PartitionHashTableChained(size_t capacity_)
        : buckets(capacity_), capacity(capacity_), bucket_mask(capacity_ - 1)
    {
        assert((capacity_ & (capacity_ - 1)) == 0 && "Capacity must be power of 2!");
    }

    bool insert(size_t shift, size_t hash, const Key& key, const Value& value) {
        size_t bucket = (hash >> shift) & bucket_mask;
        auto& chain = buckets[bucket];

        for (auto& e : chain) {
            if (e.key == key) {
                e.value = value;
                return true;
            }
        }

        chain.push_back({key, value});
        return true;
    }

    Value* find(size_t shift, size_t hash, const Key& key) {
        size_t bucket = (hash >> shift) & bucket_mask;
        auto& chain = buckets[bucket];

        for (auto& e : chain) {
            if (e.key == key)
                return &e.value;
        }

        return nullptr;
    }

    void clear() {
        for (auto& chain : buckets)
            chain.clear();
    }

    bool is_valid(size_t idx) const {
        return !buckets[idx].empty();
    }

    const std::vector<Entry>& entry_at(size_t idx) const {
        return buckets[idx];
    }
};

template <typename Key, typename Value>
struct PartitionHashTable {
    struct Entry {
        Key key;
        Value value;
        bool valid = false;
    };

    std::unique_ptr<Entry[]> entries;
    size_t capacity;
    size_t bucket_mask;

    explicit PartitionHashTable(size_t capacity_)
        : entries(std::make_unique<Entry[]>(capacity_)),
          capacity(capacity_),
          bucket_mask(capacity_ - 1)
    {
        assert((capacity_ & (capacity_ - 1)) == 0 && "Capacity must be power of 2!");
    }

    bool insert(size_t shift,size_t hash,const Key& key, const Value& value) {
        
        
        size_t bucket = (hash >> shift) & bucket_mask;

        for (size_t i = 0; i < capacity; ++i) {
            size_t idx = (bucket + i) & bucket_mask;
            auto& e = entries[idx];
            if (!e.valid) {
                e.key = key;
                e.value = value;
                e.valid = true;
                return true;
            }
        }
        return false;
    }

    Value* find(size_t shift, size_t hash,const Key& key) {

        size_t bucket = (hash >> shift) & bucket_mask;

        for (size_t i = 0; i < capacity; ++i) {
            size_t idx = (bucket + i) & bucket_mask;
            auto& e = entries[idx];
            if (e.valid && e.key == key) {
                return &e.value;
            }
        }
        return nullptr;
    }

    void clear() {
        for (size_t i = 0; i < capacity; ++i)
            entries[i].valid = false;
    }

    bool is_valid(size_t idx) const {
        return entries[idx].valid;
    }

    const Entry& entry_at(size_t idx) const {
    return entries[idx];
}
};

template <typename Key, typename Value>
struct CustomHLLHashTable {
    struct Entry {
        Key key;
        Value value;
        bool valid = false;
    };

    std::unique_ptr<Entry[]> entries;
    size_t capacity;
    size_t bucket_mask;
    static constexpr size_t max_probe = 2048;

    explicit CustomHLLHashTable(size_t capacity_)
        : entries(std::make_unique<Entry[]>(capacity_)),
          capacity(capacity_),
          bucket_mask(capacity_ - 1)
    {
        assert((capacity_ & (capacity_ - 1)) == 0 && "Capacity must be power of 2!");
    }

    bool insert(size_t num_partitions, size_t local_bucket_size, size_t hash, const Key& key, const Value& value) {
    size_t pid = hash & (num_partitions - 1);                  // Partition ID
    size_t base = pid * local_bucket_size;                     // Partition start index
    size_t local_bucket = (hash >> std::countr_zero(num_partitions)) & (local_bucket_size - 1); // Offset inside partition

    for (size_t i = 0; i < local_bucket_size; ++i) {
        size_t local_idx = (local_bucket + i) % local_bucket_size;
        size_t idx = base + local_idx;
        auto& e = entries[idx];
        if (!e.valid || e.key == key) {
            e.key = key;
            e.value = value;
            e.valid = true;
            return true;
        }
    }
    return false; // Partition full
}

    Value* find(size_t num_partitions, size_t local_bucket_size, size_t hash,const Key& key) {
        size_t pid = hash & (num_partitions - 1);                  // Partition ID  682
        size_t base = pid * local_bucket_size;                     // Partition start index 682 * 32 = 21,824  [21824, 21855]
        size_t local_bucket = (hash >> std::countr_zero(num_partitions)) & (local_bucket_size - 1); // Offset inside partition  [0, 31]

        for (size_t i = 0; i < local_bucket_size; ++i) {
            size_t local_idx = (local_bucket + i) % local_bucket_size;
            size_t idx = base + local_idx; // ensure probing stays inside the partition
            auto& e = entries[idx];
            if (e.valid && e.key == key) {
                return &e.value;
            }
        }
        return nullptr;
    }



    void clear() {
        for (size_t i = 0; i < capacity; ++i)
            entries[i].valid = false;
    }

    bool is_valid(size_t idx) const {
        return entries[idx].valid;
    }

    Entry& entry_at(size_t idx) {
        return entries[idx];
    }
};


/*template <typename Key, typename Value>
struct CustomHLLHashTable {
    struct Entry {
        Key key;
        Value value;
        std::atomic_thread_fence(std::memory_order_release);
        e.valid.store(true, std::memory_order_relaxed);  // valid set last
    };

    std::unique_ptr<Entry[]> entries;
    size_t capacity;
    size_t bucket_mask;
    static constexpr size_t max_probe = 2048;

    explicit CustomHLLHashTable(size_t capacity_)
        : entries(std::make_unique<Entry[]>(capacity_)),
          capacity(capacity_),
          bucket_mask(capacity_ - 1)
    {
        assert((capacity_ & (capacity_ - 1)) == 0 && "Capacity must be power of 2!");
    }

    bool insert(size_t num_partitions, size_t local_bucket_size, size_t hash, const Key& key, const Value& value) {
    size_t pid = hash & (num_partitions - 1);                  // Partition ID
    size_t base = pid * local_bucket_size;                     // Partition start index
    size_t local_bucket = (hash >> std::countr_zero(num_partitions)) & (local_bucket_size - 1); // Offset inside partition

    for (size_t i = 0; i < local_bucket_size; ++i) {
        size_t local_idx = (local_bucket + i) % local_bucket_size;
        size_t idx = base + local_idx;
        auto& e = entries[idx];
        if (!e.valid.load(std::memory_order_relaxed)) {
                e.key = key;
                e.value = value;
                std::atomic_thread_fence(std::memory_order_release);
                e.valid.store(true, std::memory_order_relaxed);
                return true;
            } else if (e.key == key) {
                return true;  // Already inserted
        }
    }
    return false; // Partition full
}

    Value* find(size_t num_partitions, size_t local_bucket_size, size_t hash,const Key& key) {
        size_t pid = hash & (num_partitions - 1);                  // Partition ID  682
        size_t base = pid * local_bucket_size;                     // Partition start index 682 * 32 = 21,824  [21824, 21855]
        size_t local_bucket = (hash >> std::countr_zero(num_partitions)) & (local_bucket_size - 1); // Offset inside partition  [0, 31]

        for (size_t i = 0; i < local_bucket_size; ++i) {
            size_t local_idx = (local_bucket + i) % local_bucket_size;
            size_t idx = base + local_idx; // ensure probing stays inside the partition
            auto& e = entries[idx];
            if (e.valid.load(std::memory_order_relaxed)) {
                std::atomic_thread_fence(std::memory_order_acquire);
                if (e.key == key) {
                    return &e.value;
                }
            }
        }
        return nullptr;
    }



    void clear() {
        for (size_t i = 0; i < capacity; ++i)
            entries[i].valid = false;
    }

    bool is_valid(size_t idx) const {
        return entries[idx].valid;
    }

    Entry& entry_at(size_t idx) {
        return entries[idx];
    }
};

template <typename Key, typename Value, size_t Capacity>
struct CustomGlobalHashTable {
    

    struct Entry {
        Key key;
        Value value;
        bool valid = false;
    };

    std::array<Entry, Capacity> entries;

    static constexpr size_t bucket_mask = Capacity - 1; // For fast bitmasking
    static constexpr size_t max_probe = 16;             // Max probing steps

    // Insert using low 16 bits of the hash (i.e., hash & 0xFFFF)
    bool insert(const Key& key, const Value& value) {
        size_t hash = std::hash<Key>{}(key);
        size_t bucket = hash & bucket_mask;

        for (size_t i = 0; i < max_probe; ++i) {
            size_t idx = (bucket + i) & bucket_mask;
            auto& e = entries[idx];
            if (!e.valid || e.key == key) {
                e.key = key;
                e.value = value;
                e.valid = true;
                return true;
            }
        }
        return false; // region full or probing limit hit
    }

    // Find using same probing logic
    Value* find(const Key& key) {
        size_t hash = std::hash<Key>{}(key);
        size_t bucket = hash & bucket_mask;

        for (size_t i = 0; i < max_probe; ++i) {
            size_t idx = (bucket + i) & bucket_mask;
            auto& e = entries[idx];
            if (e.valid && e.key == key) {
                return &e.value;
            }
        }
        return nullptr;
    }

    // Clear all entries
    void clear() {
        for (auto& e : entries)
            e.valid = false;
    }

    // Access helpers
    bool is_valid(size_t idx) const {
        return entries[idx].valid;
    }

    Entry& entry_at(size_t index) {
        return entries[index];
    }
};*/


template <typename Key, typename Value, size_t Capacity>
struct CustomHashTable1 {
    struct Entry {
        Key key;
        Value value;
        bool valid = false;
    };

    std::array<Entry, Capacity> entries;

   // New: insert into a range with linear probing
    bool insert_in_region(size_t start_idx, size_t region_size, const Key& key, const Value& value) {
        for (size_t i = 0; i < region_size; ++i) {
            size_t idx = start_idx + i;
            auto& e = entries[idx];
            if (!e.valid || e.key == key) {
                e.key = key;
                e.value = value;
                e.valid = true;
                return true;
            }
        }
        return false; // No empty slot found
    }

    // New: find in a range with linear probing
    Value* find_in_region(size_t start_idx, size_t region_size, const Key& key) {
        for (size_t i = 0; i < region_size; ++i) {
            size_t idx = start_idx + i;
            auto& e = entries[idx];
            if (e.valid && e.key == key)
                return &e.value;
        }
        return nullptr;
    }

    bool is_valid(size_t idx) const {
        return entries[idx].valid;
    }

    void clear() {
        for (auto& e : entries)
            e.valid = false;
    }
    Entry& entry_at(size_t index) {
    return entries[index];
    }
};




// Parallel partitioned tuple buffer
// Each thread holds N partitions (N ThreadLocalBuffers)
// After finalize(), each partition id can be accessed across all threads

template <typename TupleFormat, size_t NumPartitions>
class ParallelPartitionBuffer_new {
    using PartitionArray = std::array<std::unique_ptr<ThreadLocalBuffer<TupleFormat>>, NumPartitions>;

    size_t allocSize;
    size_t tupleSize;
    enumerable_thread_specific<PartitionArray> partitionedLocals;

public:
    ParallelPartitionBuffer_new(size_t alloc_size = 64 * 4, size_t tuple_size = sizeof(TupleFormat))
        : allocSize(alloc_size), tupleSize(tuple_size),
          partitionedLocals([=]() {
              PartitionArray arr;
              for (size_t i = 0; i < NumPartitions; ++i)
                  arr[i] = std::make_unique<ThreadLocalBuffer<TupleFormat>>(alloc_size, tuple_size);
              return arr;
          }) {}

    ThreadLocalBuffer<TupleFormat>& local(size_t partitionId) {
        return *partitionedLocals.local()[partitionId];
    }

    void finalize() {
        for (auto& arr : partitionedLocals)
            for (auto& buf : arr)
                buf->finalize();
    }

    auto begin() { return partitionedLocals.begin(); }
    auto end()   { return partitionedLocals.end(); }
};


template <typename TupleFormat, size_t NumPartitions >
class ParallelPartitionBuffer {
    using PartitionArray = std::vector<ThreadLocalBuffer<TupleFormat>>;

   

    size_t allocSize;
    size_t tupleSize;
    enumerable_thread_specific<PartitionArray> partitionedLocals;
public:
    ParallelPartitionBuffer(size_t alloc_size = 64 * 1024, size_t tuple_size = sizeof(TupleFormat))
        : allocSize(alloc_size), tupleSize(tuple_size),
          partitionedLocals([=]() {
              PartitionArray arr;
              arr.reserve(NumPartitions); 
              for (size_t i = 0; i < NumPartitions; ++i)
                  arr.emplace_back(alloc_size, tuple_size); // Construct each with args
              return arr;
          }) {}

    ThreadLocalBuffer<TupleFormat>& local(size_t partitionId) {
        return partitionedLocals.local()[partitionId];
    }

    void finalize() {
        for (auto& arr : partitionedLocals)
            for (auto& buf : arr)
                buf.finalize();
    }

    auto begin() { return partitionedLocals.begin(); }
    auto end() { return partitionedLocals.end(); }

    
};

template <typename TupleType>
void parallel_for_threadbuffers(ParallelTupleBuffer<TupleType>& tupleBuffer,
                                const std::function<void(const ThreadLocalBuffer<TupleType>&)>& cb) {
    size_t totalBuffers = tupleBuffer.getBufferCount();
    
    //size_t threads = std::thread::hardware_concurrency();
    //if (threads == 0) threads = 4;
    size_t threads = 2; // For testing, use a fixed number of threads
    std::vector<const ThreadLocalBuffer<TupleType>*> bufferPtrs;
    for (auto& tlb : tupleBuffer)
        bufferPtrs.push_back(&tlb);

    // Limit number of threads to available buffers
    size_t numWorkers = std::min(threads, bufferPtrs.size());

    std::vector<std::thread> workers;

    for (size_t t = 0; t < numWorkers; ++t) {
        size_t begin = (t * totalBuffers) / numWorkers;
        size_t end = ((t + 1) * totalBuffers) / numWorkers;
        workers.emplace_back([=, &bufferPtrs]() {
            for (size_t i = begin; i < end; ++i) {
                cb(*bufferPtrs[i]);
            }
        });
    }

    for (auto& w : workers)
        w.join();

    std::atomic_thread_fence(std::memory_order_seq_cst);
}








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

uint64_t hll_hash(uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccd;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53;
    x ^= x >> 33;
    return x;
}






}  // namespace hpqp

