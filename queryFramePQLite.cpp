#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <queue>
#include <ranges>

#include "tpch.hpp"
#include "pqlitedb.hpp"
#include "debug.hpp"
#include "parallel.hpp"
#include "perfevent.hpp"
#include "VectorizedPredicateEvaluator.hpp"

using namespace std;
using namespace p2c;
using namespace hpqp;

int main(int argc, char** argv) {
  PQLDatabase db(argc >= 2 ? argv[1] : "data-generator/output/");
  unsigned run_count = argc >= 3 ? atoi(argv[2]) : 3;
  [[maybe_unused]] const size_t num_threads = getenv("threads") ? atoi(getenv("threads")) : std::thread::hardware_concurrency();
  [[maybe_unused]] PerfEvent perf;
  BenchmarkParameters params;
  for (unsigned run = 0; run < run_count; ++run) {
    params.setParam("run", run);
#include "gen.cpp"
  }
  return 0;
}
