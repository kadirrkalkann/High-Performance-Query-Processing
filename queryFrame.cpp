#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <queue>
#include <ranges>
#include <string>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <vector>


#include "tpch.hpp"
#include "debug.hpp"
#include "parallel.hpp"
#include "perfevent.hpp"

using namespace std;
using namespace hpqp;
using namespace p2c;

int main(int argc, char** argv) {
  TPCH db(argc >= 2 ? argv[1] : "data-generator/output/");
  //PQLDatabase db(argc >= 2 ? argv[1] : "data-generator/output/");
  unsigned run_count = argc >= 3 ? atoi(argv[2]) : 3;
  [[maybe_unused]] const size_t num_threads = getenv("threads") ? atoi(getenv("threads")) : std::thread::hardware_concurrency();
  [[maybe_unused]] PerfEvent perf;
  BenchmarkParameters params;
  params.setParam("task", "01-codegen");
  params.setParam("workload", "SF" + std::to_string(db.estimate_scale_factor()));
  for (unsigned run = 0; run < run_count; ++run) {
    params.setParam("run", run);
#include "gen.cpp"
  }
  return 0;
}

