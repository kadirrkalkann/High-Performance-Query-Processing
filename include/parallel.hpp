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

namespace hpqp {

struct BlockedRange {
  size_t begin;  // inclusive
  size_t end;    // exclusive
};

void parallel_for(size_t threads, BlockedRange range, const std::function<void(BlockedRange)>& cb) {
    const size_t total = range.end - range.begin; // how many items to process
    const size_t morsel_size = 100;  // one morsel size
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

template <class T>
class enumerable_thread_specific {
    std::function<T()> constructor;
    std::unordered_map<std::thread::id, T> data;  // holds thread_id and threadlocalbuffer
    std::mutex m;  // only local uses it
 public:
  
  struct Iterator {
    using InnerIt = typename std::unordered_map<std::thread::id, T>::iterator;
    InnerIt it;

    Iterator(InnerIt i) : it(i) {}
    Iterator& operator++() { ++it; return *this; }
    bool operator!=(const Iterator& other) const { return it != other.it; }
    T& operator*() { return it->second; }
};

  enumerable_thread_specific(std::function<T()> cb) : constructor(cb) {
    //throw std::runtime_error("Implement me!");
  }

  T& local() {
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

  Iterator begin() { return Iterator(data.begin()); } // allow operators to combine local buffers after parallel work is done
  Iterator end() { return Iterator(data.end()); }
};


// Buffer structure to hold tuples
template <typename TupleFormat>
struct Buffer {
    union {
        size_t bytes_used = sizeof(Buffer); // Initial offset after header
        size_t count;                       // Filled when finalized
    };

    char* alloc(size_t size, size_t alignment = alignof(std::max_align_t)) {
        assert(bytes_used >= sizeof(Buffer));
        uintptr_t raw_addr = reinterpret_cast<uintptr_t>(this) + bytes_used;
        uintptr_t aligned_addr = (raw_addr + alignment - 1) & ~(alignment - 1);
        bytes_used = aligned_addr - reinterpret_cast<uintptr_t>(this) + size;
        return reinterpret_cast<char*>(aligned_addr);
    }

    void finalize(size_t tuple_size) {
        assert(bytes_used >= sizeof(Buffer));
        auto bytes = bytes_used - sizeof(Buffer);
        assert(bytes % tuple_size == 0);
        count = bytes / tuple_size;
    }
};

// Aligned deleter for Buffer
template <typename TupleFormat>
struct BufferDeleter {
    void operator()(Buffer<TupleFormat>* ptr) const {
        ptr->~Buffer<TupleFormat>();
        ::operator delete(ptr, std::align_val_t(alignof(Buffer<TupleFormat>)));
    }
};

// Thread-local buffer for tuple storage
template <typename TupleFormat>
struct ThreadLocalBuffer {
    size_t alloc_size, tuple_size;
    std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>> current;
    std::vector<std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>> old_buffers;

    ThreadLocalBuffer(size_t alloc_size, size_t tuple_size)
        : alloc_size(alloc_size), tuple_size(tuple_size) {
        current = allocBuffer(alloc_size);
    }

    std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>> allocBuffer(size_t size) {
        void* mem = ::operator new(sizeof(Buffer<TupleFormat>) + size, std::align_val_t(alignof(Buffer<TupleFormat>)));
        auto* buf = new (mem) Buffer<TupleFormat>();
        return std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>(buf);
    }

    char* storeTuple() {
        assert(current->bytes_used <= sizeof(Buffer<TupleFormat>) + alloc_size);
        if (current->bytes_used + tuple_size > alloc_size + sizeof(Buffer<TupleFormat>)) [[unlikely]] {
            current->finalize(tuple_size);
            old_buffers.push_back(std::move(current));
            current = allocBuffer(alloc_size *= 2);
        }
        return current->alloc(tuple_size, alignof(TupleFormat));
    }

    void finalize() {
        if (current) {
            current->finalize(tuple_size);
            old_buffers.push_back(std::move(current));
        }
    }

    const std::vector<std::unique_ptr<Buffer<TupleFormat>, BufferDeleter<TupleFormat>>>& buffers() const {
        return old_buffers;
    }
};

// Parallel tuple buffer (multi-threaded)
template <typename TupleFormat>
class ParallelTupleBuffer {
    enumerable_thread_specific<ThreadLocalBuffer<TupleFormat>> locals;

public:
    ParallelTupleBuffer(size_t alloc_size = 64 * 1024, size_t tuple_size = sizeof(TupleFormat))
        : locals([=]() { return ThreadLocalBuffer<TupleFormat>(alloc_size, tuple_size); }) {}

    ThreadLocalBuffer<TupleFormat>& local() {
        return locals.local();
    }

    void finalize() {
        for (auto& buffer : locals)
            buffer.finalize();
    }

    auto begin() { return locals.begin(); }
    auto end() { return locals.end(); }
};










}  // namespace hpqp

