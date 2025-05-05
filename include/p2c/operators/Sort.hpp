#pragma once
#include "Operator.hpp"

namespace p2c {

// sort operator
struct Sort : public Operator {
  std::unique_ptr<Operator> input;
  std::vector<IU*> keyIUs;
  std::vector<bool> descending;
  IU v{"vector", Type::Undefined};
  IU cmp{"custom_cmp", Type::Undefined};

  // constructor
  Sort(std::unique_ptr<Operator> input, const std::vector<IU*>& keyIUs, const std::vector<bool> descending)
      : input(std::move(input)), keyIUs(keyIUs), descending(descending) {}

  // destructor
  ~Sort() {}

  IUSet availableIUs() override { return input->availableIUs(); }

  void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {

    // compute IUs
    IUSet restIUs = required - IUSet(keyIUs);
    std::vector<IU*> allIUs = keyIUs;
    allIUs.insert(allIUs.end(), restIUs.v.begin(), restIUs.v.end());

    // define custom comparator
    genBlock("struct", [&](){
      genBlock(fmt::format("bool operator()(const tuple<{0}>& lhs, const tuple<{0}>& rhs) const", formatTypes(allIUs)), [&](){
        for (size_t i=0; i!=keyIUs.size(); i++){
            fmt::print("if (get<{0}>(lhs) != get<{0}>(rhs)) return get<{0}>(lhs) {1} get<{0}>(rhs);\n", i, descending[i] ? ">" : "<");
        }
        fmt::print("return false;\n");
      });
   });
   fmt::print("{};\n", cmp.varname);

    // collect tuples
    fmt::print("vector<tuple<{}>> {};\n", formatTypes(allIUs), v.varname);
    input->produce(IUSet(allIUs), [&]() { fmt::print("{}.push_back({{{}}});\n", v.varname, formatVarnames(allIUs)); },init);

    // sort
    fmt::print(
        "sort({0}.begin(), {0}.end(), {1});\n",
        v.varname, cmp.varname);

    // iterate
    genBlock(fmt::format("for (auto& t : {})", v.varname), [&]() {
      for (unsigned i = 0; i < allIUs.size(); i++)
        if (required.contains(allIUs[i])) provideIU(allIUs[i], fmt::format("get<{}>(t)", i));
      consume();
    });
  };
};

}  // namespace p2c
