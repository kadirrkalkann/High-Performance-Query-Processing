# Task 2 - Parallel Join

Complete the methods `parallel_for` and `enumerable_thread_specific` in `parallel.hpp`.

Use these building blocks to completely parallelize your `Scan` and `(LeftSemi/LeftAnti/Inner)Join. Other operators should be capable of accepting tuples in parallel, but may still process the accepted tuples in a single-threaded fashion.

In particular, the Operators `produce` method should be changed from 
```
produce(const IUSet& required, ConsumerFn consume)
```
to
```
produce(const IUSet& required, ConsumerFn consume, MorselInitFn init)
```

To submit, create a branch called `week2` before the deadline of `06.05.2025 23:59`.

## Hints
- Build the `ParallelTupleBuffer` abstraction
    - For the join, then only need atomic swaps of the pointers in the dictionary of the hash table
    - For not completely parallelized operators, use `ParallelTupleBuffer` as an intermediary step for accepting tuples, then do a single threaded pass over all materialized data followed by the operator specific logic

