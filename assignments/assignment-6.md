# Task 6 - Vectorized Predicate Evaluation
- Allow for evaluating predicates inside the vectorized scan
    - Implement your logic in `VectorizedPredicateEvaluator.hpp` and generate calls to it from `pqlitedb.hpp`
    - Support all comparison expressions on all types
    - Implement one of the meth
    - Specialize your evaluation of predicates on compressed data and avoid decompression altogether when possible

# Hints
- To compile a query using vectorized predicate evaluation include `INPUT_MODE=2` in your make command
- Heavily rely on templating and macros, don't handwrite all combinations
- Use the [compiler explorer](https://godbolt.org/) to verify your abstractions are compile-time only
- `predicate.hpp` defines predicates you need to handle

To submit, create a branch called `week6` before the deadline of `03.06.2025 23:59`.