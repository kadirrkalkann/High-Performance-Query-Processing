#pragma once
#include <fmt/core.h>
#include <fmt/ranges.h>

#include <functional>
#include <iostream>
#include <memory>
#include <source_location>
#include <string>
#include <utility>

#include "p2c/iu.hpp"

namespace p2c {

// consumer callback function
using ConsumerFn = std::function<void ()>;

/// called to initialzie morsel state
using MorselInitFn = std::function<void(void)>;

// generate curly-brace block of C++ code (helper function)
template <class Fn>
void genBlock(const std::string& str, Fn fn, const std::source_location& location = std::source_location::current()) {
  std::cout << str << "{ //" << location.line() << "; " << location.function_name() << std::endl;
  fn();
  std::cout << "}" << std::endl;
}

// generate curly-brace block of C++ code which closest (helper function)
template <class Fn>
void genLambdaCall(const std::string& str, Fn fn,
                   const std::source_location& location = std::source_location::current()) {
  genBlock(str, std::forward(fn), location);
  fmt::print(");\n");
}

// abstract base class of all operators
struct Operator {
  // compute *all* IUs this operator produce
  virtual IUSet availableIUs() = 0;

  // generate code for operator providing 'required' IUs and pushing them to 'consume' callback
  virtual void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) = 0;

  // destructor
  virtual ~Operator() = default;
};
}  // namespace p2c
