#pragma once
#include "Operator.hpp"

namespace p2c {

// combined sort and limit (fixed size) operator
struct TopK : public Operator {
    std::unique_ptr<Operator> input;
    std::vector<IU*> keyIUs;
    std::vector<bool> desc;
    IU cmp{"custom_cmp", Type::Undefined};
    IU pq{"priority_queue", Type::Undefined};
    IU buffer{"vector", Type::Undefined};
    int limit;
 
    // constructor
    TopK(std::unique_ptr<Operator> input, const std::vector<IU*>& keyIUs, const std::vector<bool>& desc, int limit) 
       : input(std::move(input)), keyIUs(keyIUs), desc(desc), limit(limit)  {
       assert(keyIUs.size() == desc.size());
    }
 
    // destructor
    ~TopK() {}
 
    IUSet availableIUs() override {
      return input->availableIUs();
    }
 
    void produce(const IUSet& required, ConsumerFn consume, MorselInitFn init) override {

      
      IUSet restIUs = required - IUSet(keyIUs);
      std::vector<IU*> allIUs = keyIUs;
      allIUs.insert(allIUs.end(), restIUs.v.begin(), restIUs.v.end());
  
      // define comparator
      genBlock("struct", [&]() {
          genBlock(fmt::format("bool operator()(const tuple<{0}>& lhs, const tuple<{0}>& rhs) const", formatTypes(allIUs)), [&]() {
              for (size_t i = 0; i < keyIUs.size(); i++) {
                  fmt::print("if (get<{0}>(lhs) != get<{0}>(rhs)) return get<{0}>(lhs) {1} get<{0}>(rhs);\n",
                             i, desc[i] ? ">" : "<");
              }
              fmt::print("return false;\n");
          });
      });
      fmt::print("{};\n", cmp.varname);
  




















 // Step 1: Materialize input into a parallel tuple buffer
auto tupleBufVar = genVar("tupleBuffer");
auto localBufVar = genVar("localBuf");

fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n", formatTypes(allIUs), tupleBufVar);

input->produce(IUSet(allIUs), [&]() {
    fmt::print("auto* raw = {}.storeTuple();\n", localBufVar);
    fmt::print("new (raw) std::tuple<{}>({});\n", formatTypes(allIUs), formatVarnames(allIUs));
}, [&]() {
    fmt::print("auto& {} = {}.local();\n", localBufVar, tupleBufVar);
});

fmt::print("{}.finalize();\n", tupleBufVar);





// Step 1: Build hash table from ParallelTupleBuffer
auto htVar = genVar("topKHT");
fmt::print("unordered_map<tuple<{}>, tuple<>> {};\n", formatTypes(allIUs), htVar);  // key only

genBlock(fmt::format("for (auto& buf : {})", tupleBufVar), [&]() {
    genBlock("for (auto& block : buf.buffers())", [&]() {
        fmt::print("char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}>>);\n", formatTypes(allIUs));
        fmt::print("auto* tuples = reinterpret_cast<std::tuple<{}>*>(base);\n", formatTypes(allIUs));
        genBlock("for (size_t i = 0; i < block->count; ++i)", [&]() {
            fmt::print("{}.insert({{ tuples[i], {{}} }});\n", htVar);
        });
    });
});

auto entriesVec = genVar("entriesVec");

// 2. Materialize the hash table to a vector for parallel access
fmt::print("std::vector<std::pair<decltype({0}.begin()->first), decltype({0}.begin()->second)>> {1}({0}.begin(), {0}.end());\n",
    htVar, entriesVec);

// Step 3: Declare output buffer
auto topKBufVar = genVar("topKBuffer");
auto topKLocalVar = genVar("localTopKBuf");
fmt::print("ParallelTupleBuffer<std::tuple<{}>> {};\n", formatTypes(allIUs), topKBufVar);

// Step 4: Parallel top-k per thread from hash map entries
fmt::print("parallel_for({}, BlockedRange{{0, {}.size()}}, [&](BlockedRange r) {{\n", 4, entriesVec);
fmt::print("    auto& {} = {}.local();\n", topKLocalVar, topKBufVar);
auto iVar = genVar("i");
auto pqVar = genVar("localPQ");

fmt::print("    priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})> {}({});\n",
           formatTypes(allIUs), formatTypes(allIUs), cmp.varname, pqVar, cmp.varname);

fmt::print("    for (size_t {} = r.begin; {} < r.end; ++{}) {{\n", iVar, iVar, iVar);
fmt::print("        auto& [key, _] = {}[{}];\n", entriesVec, iVar);
fmt::print("        auto t = key;\n");  // key holds full tuple

fmt::print("        if ({}.size() < {}) {{ {}.push(t); }}\n", pqVar, limit, pqVar);
fmt::print("        else if ({}(t, {}.top())) {{ {}.pop(); {}.push(t); }}\n", cmp.varname, pqVar, pqVar, pqVar);
fmt::print("    }}\n");

// Step 5: Flush PQ into buffer
fmt::print("    while (!{}.empty()) {{\n", pqVar);
fmt::print("        auto* raw = {}.storeTuple();\n", topKLocalVar);
fmt::print("        new (raw) std::tuple<{}>({}.top());\n", formatTypes(allIUs), pqVar);
fmt::print("        {}.pop();\n", pqVar);
fmt::print("    }}\n");

fmt::print("}});\n");
fmt::print("{}.finalize();\n", topKBufVar);




















          // Step 1: Declare the final global priority queue
auto globalPQ = genVar("priority_queue");
fmt::print("priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})> {}({});\n",
           formatTypes(allIUs), formatTypes(allIUs), cmp.varname, globalPQ, cmp.varname);

// Step 2: Merge all local Top-K results into the global PQ
fmt::print("for (auto& buf : {}) {{\n", topKBufVar);
fmt::print("    for (auto& block : buf.buffers()) {{\n");
fmt::print("        char* base = reinterpret_cast<char*>(block.get()) + sizeof(hpqp::Buffer<std::tuple<{}>>);\n", formatTypes(allIUs));
fmt::print("        auto* tuples = reinterpret_cast<std::tuple<{}>*>(base);\n", formatTypes(allIUs));
fmt::print("        for (size_t i = 0; i < block->count; ++i) {{\n");
fmt::print("            auto& t = tuples[i];\n");
fmt::print("            if ({}.size() < {}) {{ {}.push(t); }}\n", globalPQ, limit, globalPQ);
fmt::print("            else if ({}(t, {}.top())) {{ {}.pop(); {}.push(t); }}\n", cmp.varname, globalPQ, globalPQ, globalPQ);
fmt::print("        }}\n");
fmt::print("    }}\n");
fmt::print("}}\n");

// Step 3: Move the final Top-K into a vector for sorting
auto bufferVar = genVar("topKFinalBuffer");
fmt::print("vector<tuple<{}>> {};\n", formatTypes(allIUs), bufferVar);
fmt::print("while (!{}.empty()) {{\n", globalPQ);
fmt::print("    {}.push_back({}.top());\n", bufferVar, globalPQ);
fmt::print("    {}.pop();\n", globalPQ);
fmt::print("}}\n");

// Step 4: Sort the buffer to restore total ordering
fmt::print("sort({}.begin(), {}.end(), {});\n", bufferVar, bufferVar, cmp.varname);

// Step 5: Emit results to downstream consumer
genBlock(fmt::format("for (auto& t : {})", bufferVar), [&]() {
    for (unsigned i = 0; i < allIUs.size(); ++i) {
        if (required.contains(allIUs[i])) {
            provideIU(allIUs[i], fmt::format("get<{}>(t)", i));
        }
    }
    consume();
});


  


}
  
  
 };
 
}  // namespace p2c 