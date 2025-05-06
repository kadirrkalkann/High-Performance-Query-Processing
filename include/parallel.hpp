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


struct Buffer {
  union {
      size_t bytes_used = sizeof(Buffer);  // Start allocation after header (this struct itself)
      size_t count;                        // finalized tuple count
  };

  // Allocate space for tuple data
  char* alloc(size_t size) {
      char* ptr = reinterpret_cast<char*>(this) + bytes_used;
      bytes_used += size;
      return ptr;
  }

  // Finalize → calculate number of tuples
  void finalize(size_t tuple_size) {
      auto bytes = bytes_used - sizeof(Buffer);
      count = bytes / tuple_size;
      // Optional safety check (commented out in slides)
      // assert(bytes % tuple_size == 0);
  }




};


struct ThreadLocalBuffer {
  size_t alloc_size, tuple_size;                     // Fixed size tuples only
  std::unique_ptr<Buffer> current;                   // Currently active buffer
  std::vector<std::unique_ptr<Buffer>> old_buffers;  // Full buffers

  // Constructor
  ThreadLocalBuffer(size_t alloc_size, size_t tuple_size)
      : alloc_size(alloc_size), tuple_size(tuple_size) {
      current = allocBuffer(alloc_size);
  }

  std::unique_ptr<Buffer> allocBuffer(size_t size) {
    // Allocate (sizeof(Buffer) + size) raw memory
    char* mem = new char[sizeof(Buffer) + size];

    // Placement-new → construct Buffer in allocated space
    auto* buf = new (mem) Buffer();

    return std::unique_ptr<Buffer>(buf);
}

  // Allocate space for new tuple
  char* storeTuple() {
    if (current->bytes_used + tuple_size > sizeof(Buffer) + alloc_size) [[unlikely]] {
        current->finalize(tuple_size);
        old_buffers.push_back(std::move(current));
        current = allocBuffer(alloc_size *= 2);
    }
    return current->alloc(tuple_size);
}

  // Finalize current buffer → when parallel work is done
  void finalize() {
      if (current) {
          current->finalize(tuple_size);
          old_buffers.push_back(std::move(current));
      }
  }

  // Access finalized buffers
  const std::vector<std::unique_ptr<Buffer>>& buffers() const { return old_buffers; }
};



// Parallel Tuple Buffer for operator → one ThreadLocalBuffer per thread
template <typename TupleFormat>
class ParallelTupleBuffer {
    // For each thread → a ThreadLocalBuffer
    enumerable_thread_specific<ThreadLocalBuffer> locals;

public:
    // Constructor → tuple size is sizeof(TupleFormat)
    ParallelTupleBuffer(size_t alloc_size = 64 * 1024, size_t tuple_size = sizeof(TupleFormat))
        : locals([=]() { return ThreadLocalBuffer(alloc_size, tuple_size); }) {}

    // Get the current thread's local buffer
    ThreadLocalBuffer& local() {
        return locals.local();
    }

    // Finalize → called after parallel phase to mark buffers as done
    void finalize() {
        for (auto& buffer : locals)
            buffer.finalize();
    }

    // Iterators → range-based for use
    auto begin() { return locals.begin(); }
    auto end() { return locals.end(); }
};








}  // namespace hpqp

