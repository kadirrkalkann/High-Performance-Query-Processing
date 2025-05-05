#pragma once
#include <algorithm>
#include <string>
#include "p2c/iu.hpp"
#include "p2c/operators/Operator.hpp"

namespace p2c {

/// like an operator, but without an output
struct TupleSink {
  // consume tuples
  virtual void produce(std::unique_ptr<Operator> op, const std::vector<IU*>& ius, const std::vector<std::string>& names) = 0;

  // destructor
  virtual ~TupleSink() = default;
};

/// root operator that prints the tuples it receives
class PrintTupleSink : public TupleSink {
  std::string output;
  std::string sep;
  bool header;
 public:
  explicit PrintTupleSink(std::string output = "std::cout", std::string sep = " ", bool header = false)
    : output(std::move(output))
    , sep(std::move(sep))
    , header(header) {}
  ~PrintTupleSink() override = default;

  void produce(std::unique_ptr<Operator> op, const std::vector<IU*>& ius, const std::vector<std::string>&) override {
    if (header) {
      for (IU* iu : ius) fmt::print(R"(std::cout << "{}" << "{}";)", iu->name, sep);
      fmt::print("cout << endl;\n");
    }
    op->produce(IUSet(ius), [&]() {
      for (IU* iu : ius) fmt::print(R"(std::cout << {} << "{}";)", iu->varname, sep);
      fmt::print("cout << endl;\n");
    }, []() {});
  }
};

/// root operator that checks the tuples it receives against umbra
/// assumes the output is sorted!
class AssertTupleSink : public TupleSink {
    std::unordered_map<std::string, std::vector<std::string>> expectedValues;
    bool printAssertions;
 public:
  explicit AssertTupleSink(std::unordered_map<std::string, std::vector<std::string>> expectedValues,bool printAssertions = false)
    : expectedValues(expectedValues)
    , printAssertions(printAssertions) {}

  ~AssertTupleSink() override = default;

  void produce(std::unique_ptr<Operator> op, const std::vector<IU*>& ius, const std::vector<std::string>& names) override {
    /// generate code to check the values.
    /// not the prettiest thing, since it requires us to generate
    /// the expected output into the binary.
    std::string expectedVarPrefix = "resultAssert";
    fmt::print("unsigned {}_idx = 0;\n", expectedVarPrefix);
    if (expectedValues.empty()) { // could not fetch results from umbra
      op->produce(IUSet(ius), [&]() {
        fmt::print("std::cout << \"\033[1;31mskipping umbra result comparison because umbra was not available!\033[0m\" << std::endl;");
        fmt::print("{}_idx++;\n", expectedVarPrefix);
      }, []() {});
      return;
    }
    for (size_t i=0; i!=ius.size(); i++) {
      auto& iu = ius[i];
      auto& name = names[i];
      auto exp = expectedValues.find(name);
      if (exp == expectedValues.end()) { throw std::runtime_error("IU not found in expected values: " + name); }
      auto& vals = exp->second;
      fmt::print("std::vector<{}> {}_{} = {{{{", tname(iu->type), expectedVarPrefix, iu->varname);
      for (size_t i = 0; i < vals.size(); i++) {
        switch(iu->type) {
          case Type::String: fmt::print("\"{}\"", vals[i]); break;
          case Type::Char: fmt::print("'{}'", vals[i]); break;
          case Type::Date: fmt::print("stringToType<date>(\"{}\", 10)", vals[i]); break;
          default: fmt::print("{}", vals[i]); break;
        }
        if (i + 1 < vals.size()) fmt::print(", ");
      }
      fmt::print("}}}};\n");
    }
    if (printAssertions) {
      fmt::print("std::cout << \"expected == actual: \"  << std::endl;\n");
    }
    fmt::print(R"(if (db.lineitem.tupleCount != 6001215) {{ std::cout << "Skipping result check on larger scale factors" << std::endl; }} )");
    op->produce(IUSet(ius), [&]() {
      // only check scale factor 1
      fmt::print("if (db.lineitem.tupleCount != 6001215) {{ continue; }}\n");
      for (IU* iu : ius) {
        if (printAssertions) {
          fmt::print(R"(std::cout << {}_{}[{}_idx] << " == " << {} << std::endl;)", expectedVarPrefix, iu->varname, expectedVarPrefix, iu->varname);
        }
        fmt::print("ensure(type_tag<{}>::approx({}_{}[{}_idx], {}));\n", tname(iu->type), expectedVarPrefix, iu->varname, expectedVarPrefix, iu->varname);
      }
      fmt::print("{}_idx++;\n", expectedVarPrefix);
<<<<<<< HEAD
    });
    fmt::print("if (db.lineitem.tupleCount == 6001215) ensure({0}_idx == {0}_{1}.size());\n", expectedVarPrefix, ius[0]->varname);
=======
    }, []() {});
    fmt::print(R"(if (db.lineitem.tupleCount == 6001215) {{ ensure({0}_idx == {0}_{1}.size()); }} )", expectedVarPrefix, ius[0]->name);
>>>>>>> 36225f5 (amend produce)
  }
};

struct UserBenchmarkParameters {
  // Describe your implementation
  std::string impl;
  // The table with the highest cardinality in the query
  std::string largestTable;
  // The variant (often query) of the current leaderboard
  std::string variant;
};

inline void initializePerfEventBlock(UserBenchmarkParameters ubp) {
  fmt::print("params.setParam(\"impl\", \"{}\");", ubp.impl);
  fmt::print("params.setParam(\"variant\", \"{}\");", ubp.variant);
  fmt::print("PerfEventBlock perfBlock(perf, db.{}.tupleCount, params, run == 0);", ubp.largestTable);
}

inline void produce(std::unique_ptr<Operator> root, const std::vector<IU*>& ius, const std::vector<std::string>& names, std::unique_ptr<TupleSink> tupleSink, UserBenchmarkParameters ubp) {
  initializePerfEventBlock(ubp);
  tupleSink->produce(std::move(root), ius, names);
}

inline void produceAndPrint(std::unique_ptr<Operator> root, const std::vector<IU*>& ius, const std::vector<std::string> names, UserBenchmarkParameters ubp, bool header = false, std::string sep = " ") {
  initializePerfEventBlock(ubp);
  produce(std::move(root), ius, names, std::make_unique<PrintTupleSink>("std::cout", std::move(sep), header), ubp);
}

}  // namespace p2c
