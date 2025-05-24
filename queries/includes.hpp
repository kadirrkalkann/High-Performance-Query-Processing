#include <string>
#include <vector>
#include <unordered_map>

#include "operators/GroupBy.hpp"
#include "operators/InnerJoin.hpp"
#include "operators/LeftSemiJoin.hpp"
#include "operators/LeftAntiJoin.hpp"
#include "operators/Map.hpp"
#include "operators/Operator.hpp"
#include "operators/Scan.hpp"
#include "operators/Selection.hpp"
#include "operators/Sort.hpp"
#include "operators/TopK.hpp"
#include "operators/VectorScan.hpp"
#include "output.hpp"

using namespace std;
using namespace p2c;