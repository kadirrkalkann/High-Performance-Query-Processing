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

    // 1. Declare ParallelTupleBuffer for materialization
    auto tupleBufVar = genVar("tupleBuffer");
    auto localBufVar = genVar("localBuf");
    fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n", formatTypes(allIUs), tupleBufVar);

    // 2. Materialize tuples in parallel threads
    input->produce(IUSet(allIUs), [&]() {
        fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);
        fmt::print("new (raw) std::tuple<{}>({});\n",
                  formatTypes(allIUs), formatVarnames(allIUs));
    }, [&]() {
        fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
    });

    // 3. Finalize buffers to prepare for sequential processing
    fmt::print("{}.finalize();\n", tupleBufVar);

    // 4. Flatten all tuples into a vector
    auto flatVecVar = genVar("sortedVector");
    fmt::print("vector<std::tuple<{}>*> {};\n", formatTypes(allIUs), flatVecVar);
    fmt::print("for (auto& buf : {}) {{\n", tupleBufVar);
    fmt::print("  for (auto& block : buf.buffers()) {{\n");
    fmt::print("    char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}>>);\n", formatTypes(allIUs));
    fmt::print("    auto* tuples = reinterpret_cast<std::tuple<{}>*>(base);\n", formatTypes(allIUs));
    fmt::print("    for (size_t i = 0; i < block->count; ++i)\n");
    fmt::print("      {}.push_back(&tuples[i]);\n", flatVecVar);
    fmt::print("  }}\n");
    fmt::print("}}\n");

    // 5. Sort the vector
    genBlock(fmt::format(
        "std::sort({0}.begin(), {0}.end(), [&](const auto* lhs, const auto* rhs)", flatVecVar
    ), [&]() {
        fmt::print("    return {}(*lhs, *rhs);\n", cmp.varname);
    });
    fmt::print(");\n");

    // 6. Emit sorted tuples
    genBlock(fmt::format("for (auto* t : {})", flatVecVar), [&]() {
        for (unsigned i = 0; i < allIUs.size(); ++i) {
            if (required.contains(allIUs[i]))
                provideIU(allIUs[i], fmt::format("get<{}>(*t)", i));
        }
        consume();
    });

  };
};

}  // namespace p2c
