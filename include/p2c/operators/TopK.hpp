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
  





















// Step 1: Declare the global priority queue
auto globalPQ = genVar("priority_queue");
fmt::print("priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})> {}({});\n",
           formatTypes(allIUs), formatTypes(allIUs), cmp.varname, globalPQ, cmp.varname);

// Step 2: Declare the thread-local priority queues
auto pqVar = genVar("localPQ");
fmt::print("enumerable_thread_specific<priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})>> {}([&]() {{\n", 
           formatTypes(allIUs), formatTypes(allIUs), cmp.varname, pqVar);
fmt::print("    return priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})>({});\n", 
           formatTypes(allIUs), formatTypes(allIUs), cmp.varname, cmp.varname);
fmt::print("}});\n");

// Step 3: Inside input->produce, push to local priority queue
input->produce(IUSet(allIUs), [&]() {
    fmt::print("auto& localPQ = {}.local();\n", pqVar);
    fmt::print("if (localPQ.size() < {}) {{\n", limit);
    fmt::print("    localPQ.push({{{}}});\n", formatVarnames(allIUs));
    fmt::print("}} else if ({}({{{}}}, localPQ.top())) {{\n", cmp.varname, formatVarnames(allIUs));
    fmt::print("    localPQ.pop();\n");
    fmt::print("    localPQ.push({{{}}});\n", formatVarnames(allIUs));
    fmt::print("}}\n");
}, [&]() {
    // No init needed anymore
});

// Step 4: Merge thread-local queues into global queue
fmt::print("for (auto& localPQ : {}) {{\n", pqVar);
fmt::print("    while (!localPQ.empty()) {{\n");
fmt::print("        auto& t = localPQ.top();\n");
fmt::print("        if ({}.size() < {}) {{ {}.push(t); }}\n", globalPQ, limit, globalPQ);
fmt::print("        else if ({}(t, {}.top())) {{ {}.pop(); {}.push(t); }}\n", 
           cmp.varname, globalPQ, globalPQ, globalPQ);
fmt::print("        localPQ.pop();\n");
fmt::print("    }}\n");
fmt::print("}}\n");

// Step 5: Move global top-k into a vector
auto bufferVar = genVar("topKFinalBuffer");
fmt::print("vector<tuple<{}>> {};\n", formatTypes(allIUs), bufferVar);
fmt::print("while (!{}.empty()) {{\n", globalPQ);
fmt::print("    {}.push_back({}.top());\n", bufferVar, globalPQ);
fmt::print("    {}.pop();\n", globalPQ);
fmt::print("}}\n");

// Step 6: Sort the Top-K result for final output
fmt::print("sort({}.begin(), {}.end(), {});\n", bufferVar, bufferVar, cmp.varname);

// Step 7: Emit the result to consumer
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