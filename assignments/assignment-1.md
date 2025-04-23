# Task 1 - Codegen Introduction

Implement the missing code in `GroupBy.hpp`, `TopK.hpp`, `LeftAntiJoin.hpp`, `LeftSemiJoin.hpp`. You can find all files in `include/p2c/operators`.

Focus on understanding the p2c framework. Performance optimizations such as custom hash tables, bloom filters and HLL sketches are optional though implementing some of these optimizations at some point will help you meet the performance targets at the end of the assignment phase.

To check whether your code works, compile and run queries tpch-q01, tpch-q04, tpch-q14, tpch-q21. Instructions on how to do that are given in the main README of this repository.

Your implementation should work for generic queries, not just the given four sample queries. While this is not tested for this week's assignment, a generic implementation will save you effort for future weeks.

To submit create a branch called `week1` before the deadline of `29.04.2025 23:59`.

## Hints

### Different join implementations
The different join variants share a lot of logic. Check out the provided inner join implementation in `InnerJoin.hpp` and try to generalize using markers. We already provide a (almost empty) file (`HashJoin.hpp`) to move your generic logic to.

### Top K
- Do not sort the entire input data. This will absolutely tank performance in many queries
- Key insight: You only need to keep a state of the K best elements at every point and be able to identify the worst of these efficiently for comparisons
- Target runtime O(n log(k)) where n is the input size
- Check out `Sort.hpp` if you are facing issues with custom comparators.
