#pragma once
#include <functional>
#include <thread>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <vector>
#include <stdexcept>

namespace hpqp {

struct BlockedRange {
  size_t begin;  // inclusive
  size_t end;    // exclusive
};

void simple_parallel_for(size_t threads, BlockedRange range, const std::function<void(BlockedRange)>& cb) {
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
    std::unordered_map<std::thread::id, T> data;
    std::mutex m;
 public:
  // TODO change to using Iterator = typename <your container>::iterator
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

}  // namespace hpqp

