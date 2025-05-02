#pragma once
#include <functional>
#include <thread>
#include <unordered_map>

namespace hpqp {

struct BlockedRange {
  size_t begin;  // inclusive
  size_t end;    // exclusive
};

void simple_parallel_for(size_t threads, BlockedRange range, const std::function<void(BlockedRange)>& cb) {
  throw std::runtime_error("Implement me!");
}

template <class T>
class enumerable_thread_specific {
    std::function<T()> constructor;
 public:
  // TODO change to using Iterator = typename <your container>::iterator
  struct Iterator {};

  enumerable_thread_specific(std::function<T()> cb) : constructor(cb) {
    throw std::runtime_error("Implement me!");
  }

  T& local() {
    throw std::runtime_error("Implement me!");
  }

  Iterator begin() { throw std::runtime_error("Implement me!"); }
  Iterator end() { throw std::runtime_error("Implement me!"); }
};

}  // namespace hpqp

