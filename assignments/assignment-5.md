# Task 5 - PQLite
- Integrate the PQLite file format into your engine
    - Load the database and give access to `pqlitedb.hpp`
    - Implement `VectorScan` to integrate PQLite into your compiling engine using your `PQLScan`
- Speed up the decompression of encoded data by using SIMD intrinsics
    - Change the implementation in the compress and decompress methods of BitpackedPage in `compression.hpp`

# Hints
- To compile a query using vectorized scan include `INPUT_MODE=1` in your make command
    - Can still use the binary column files with `INPUT_MODE=0` or leaving the parameter out
- Be careful about strings, if you copy them for decompression they have a scoped lifetime
    - Dangerous if you are using `std::string_view`
    - Options:
        - change interface to avoid copying
        - copy string values in global buffer

To submit, create a branch called `week5` before the deadline of `27.05.2025 23:59`.