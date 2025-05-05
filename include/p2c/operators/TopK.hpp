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
  
      // define priority queue
      fmt::print("priority_queue<tuple<{}>, vector<tuple<{}>>, decltype({})> {};\n",
                 formatTypes(allIUs), formatTypes(allIUs), cmp.varname, pq.varname);
  
      // process input
      input->produce(IUSet(allIUs), [&]() {
          // check if pq has space
          fmt::print("if ({}.size() < {}) {{\n", pq.varname, limit);
          fmt::print("    {}.push({{{}}});\n", pq.varname, formatVarnames(allIUs));
          fmt::print("}} else if (decltype({})()({{{}}}, {}.top())) {{\n", cmp.varname, formatVarnames(allIUs), pq.varname);
          fmt::print("    {}.pop();\n", pq.varname);
          fmt::print("    {}.push({{{}}});\n", pq.varname, formatVarnames(allIUs));
          fmt::print("}}\n");
      },init);
  
      // move Top-K to vector for final sorting
      fmt::print("vector<tuple<{}>> {};\n", formatTypes(allIUs), buffer.varname);
      fmt::print("while (!{}.empty()) {{\n", pq.varname);
      fmt::print("    {}.push_back({}.top());\n", buffer.varname, pq.varname);
      fmt::print("    {}.pop();\n", pq.varname);
      fmt::print("}}\n");
  
      
      // final sort 
        fmt::print("sort({}.begin(), {}.end(), {});\n", buffer.varname, buffer.varname, cmp.varname);

  
      // emit
      genBlock(fmt::format("for (auto& t : {})", buffer.varname), [&]() {
        

        for (unsigned i = 0; i < allIUs.size(); i++)
            if (required.contains(allIUs[i]))
                provideIU(allIUs[i], fmt::format("get<{}>(t)", i));
        consume();
      });
  }
  
  
 };
 
}  // namespace p2c 