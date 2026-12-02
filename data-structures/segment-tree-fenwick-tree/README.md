# Segment Tree and Fenwick Tree in C++

[![segment-tree-fenwick-tree](https://github.com/mycplus/cpp-examples/actions/workflows/segment-tree-fenwick-tree.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/segment-tree-fenwick-tree.yml)

Companion code for [Segment Tree and Fenwick Tree (Binary Indexed Tree) in C++ and Python](https://www.mycplus.com/computer-science/data-structures/segment-tree-fenwick-tree/) on MYCPLUS.

This directory owns range sums with point updates: the prefix array and its rebuild cost, the Fenwick low-bit walk on a 1-indexed array, the segment tree's power-of-two leaf partition and recursive inclusive-range query, the memory and build constants of the three structures, and the timed mixed-workload comparison. The AVL Tree and Red-Black Tree articles own balanced trees for ordered keys, and the Binary Trees article owns the tree vocabulary; this directory does not teach either of them.

`PrefixArray` keeps `prefix_[i] = values[0] + ... + values[i]` in a `std::vector<long long>`. `build` is O(n), `sum` and `total` are O(1), and `add` changes the single entry at the index and then rebuilds every later entry, which is O(n) in the worst case. That rebuild is what the mixed workload measures against the two trees.

`Fenwick` keeps a 1-indexed array of n + 1 `long long` slots where `tree_[i]` holds the sum of the block of length `i & -i` that ends at i. `build` fills the slots with the values and folds each slot into its parent in O(n); `add` walks up with `i += i & -i` and `sum` walks down with `i -= i & -i`, both O(log n); `total` is one prefix sum over n. The low bit goes through a small `low_bit` helper written as `i & (0 - i)`, the unsigned form of `i & -i`, so MSVC `/W4` does not warn about a unary minus on an unsigned value. `slots()` reports the array's n + 1 slots, which the demo prints.

`SegmentTree` stores the values in the leaves of a complete binary tree whose leaf count is the smallest power of two that is at least n; the unused leaves stay zero and every internal node holds its subtree sum. `build` is O(leaf count) = O(n), `add` updates the leaf and every ancestor, and `sum` is the recursive partition of the inclusive range `[left, right]`: a node fully inside the range answers from its stored sum, a partly covered node splits at its midpoint, and the two halves are asked separately, so the query is O(log n). `total` is the root, `height()` is the number of edges from the root to a leaf, ceil(log2(n)) for n > 1 and 0 for n = 1, and `leaf_count()` is the power-of-two leaf count the padding adds.

The demo builds the three structures from 1..8, prints the total 36 and the prefix sum of 0..4 as 15, adds 10 to index 2 in all three, prints the new value 13, the prefix sum 25 and the Fenwick and segment tree answers 25, prints the range sum 2..5 as 28, prints the total 46 with all three structures agreeing, and finishes with the segment tree height 3 and the Fenwick array's 9 slots. `tests/expected/ordered.txt` is the nine-line contract, compared byte for byte on every build, and the Python companion prints the same nine lines.

The workload experiment builds the same deterministic array in all three structures and runs the same M = 20,000 operations against each one: 2,000 point updates and 18,000 inclusive range sums. The values and the operations come from one 64-bit xorshift state seeded with 88172645463325252 (`0x0139408D3F1C3A44`), the seed the other examples use: `state ^= state << 13; state ^= state >> 7; state ^= state << 17`, with 64-bit wraparound. The first N = 100,000 draws fill `values[i] = next() % 1000 + 1`, so every value is in 1..1000. The next draws form the operations, two per step: when `step % 10 == 0` the step is an update with `index = next() % N` and `delta = next() % 1000 + 1`, otherwise it is a query with two draws a and b turned into the inclusive bounds `min(a, b)` and `max(a, b)`. The operation list is generated once and replayed against every structure, and each structure is built from a fresh copy of the same values, so the rows differ only in the data structure. The checksum is the sum of the 18,000 query results. The build of each structure is timed once and the whole workload is timed once with `std::chrono::steady_clock`; milliseconds print with three decimals and operations per second is `M / workload_seconds` truncated to an integer.

The captured run below is one run per structure on WSL2 Ubuntu 24.04.5 LTS on an Intel Core i7-8700K (12 logical CPUs), g++ 13.3, C++17, Release. The checksum column is exact and identical in every run; the timings are indicative and the article names the machine.

| structure | build_ms | workload_ms | ops_per_second | checksum |
| --- | --- | --- | --- | --- |
| prefix rebuild | 0.345 | 22.976 | 870477 | 303214309122 |
| Fenwick | 0.407 | 0.441 | 45351473 | 303214309122 |
| segment tree | 0.892 | 3.753 | 5329072 | 303214309122 |

The prefix array pays the update cost it is known for: 2,000 updates rebuild about half of the 100,000 entries each time, so the workload costs tens of milliseconds against the Fenwick tree's fraction of a millisecond. The Fenwick tree is the cheapest structure per operation because its update and query are both a short loop over the same flat array. The segment tree answers the same questions in logarithmic node visits, but the recursive query carries call and two-child overhead, so on this machine it runs several times slower than the Fenwick tree even though both are O(log n); the table separates the algorithmic bound from the constant factor. The Python companion uses N = 10,000 and M = 5,000 with the same generator, draw order and update pattern, because the prefix array's suffix rebuild makes the C++ scale impractical in Python; the article reports both scales. At the smaller scale the same three C++ classes reproduce the Python results exactly, including checksum 7906140745 and the first build values 513, 516, 313, 854, 307, so the two languages share one generator and one pattern.

The three pitfalls are complete programs that print the failure instead of hiding it. `fenwick_wrong_lowbit` computes the low bit as `i & (i - 1)`, which clears the lowest set bit instead of isolating it; updates walk the wrong nodes, so the sum of 0..7 after updates at index 2 and index 6 comes out 36 against the correct 56, and the sum of 0..3 comes out 10 against 20. The two update indices are even, which keeps the broken walk moving; the same expression on a power-of-two node steps by zero and loops forever. `segment_tree_wrong_child` hands the right child the range `[mid, right]` instead of `[mid + 1, right]`, so the child ranges overlap at the boundary and the walk counts a slot outside the request; the sum of 2..5 comes out 25 against the correct 18. The broken half carries a leaf guard so that it prints instead of splitting a two-slot range forever, and the correct half needs no such guard. `prefix_update_forgets_suffix` changes only `prefix[index]` and leaves every later entry stale; the sum of 3..7 comes out 20 against the correct 30 and the whole total comes out 36 against 46.

| File | What it is |
| --- | --- |
| `include/range_sum.hpp` | `PrefixArray`, `Fenwick` and `SegmentTree` with the shared `build`, `add`, `sum` and `total` interface, 64-bit sums, the Fenwick `slots()` diagnostic and the segment tree `height()` and `leaf_count()` accessors |
| `src/range_sum_demo.cpp` | The article's nine-line ordered demo |
| `src/workload_experiment.cpp` | The timed mixed workload at N = 100,000 and M = 20,000, with the deterministic generator and the checksum comparison |
| `pitfalls/fenwick_wrong_lowbit.cpp` | A low bit computed as `i & (i - 1)` walks the wrong update nodes. **Do not copy it.** |
| `pitfalls/segment_tree_wrong_child.cpp` | A right child queried over `[mid, right]` overlaps the boundary and over-counts. **Do not copy it.** |
| `pitfalls/prefix_update_forgets_suffix.cpp` | An update that changes one prefix entry leaves every later entry stale. **Do not copy it.** |
| `tests/` | The single-value cases, the demo contract, the height and slot counts over 11 sizes, every range on a small array, a 4,000-operation differential run per structure, a rebuild, a 64-bit sum, and `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `range_sum_demo` prints exactly the nine lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- One value: all three structures report total and range sum, the segment tree reports height 0 and one leaf, the Fenwick array reports 2 slots, and a negative update is reflected everywhere.
- The demo contract: the build total 36, the prefix sum 15, the update to 13 and the prefix sum 25, the Fenwick and segment tree answers 25, the range sum 28, the total 46 and the segment tree height 3 with 9 Fenwick slots.
- The segment tree height and leaf count are checked for n = 1, 2, 3, 4, 5, 8, 9, 16, 17, 100 and 1,000, and the Fenwick array keeps n + 1 slots.
- Every range of an eight-value array with negative entries agrees with a plain array sum in all three structures.
- Each structure survives a 4,000-operation differential run against a plain `std::vector<long long>` model: mixed updates with deltas in -100..100, inclusive range sums and whole-array totals.
- A second `build` replaces the stored sums instead of adding to them, in all three structures.
- A 50,000-value build plus one delta of 3,000,000,000 checks that the single value, the range sum and the total are 64-bit and do not wrap.
- The workload experiment exits non-zero if the three checksums disagree or if any final total differs from the plain array model.
- The three pitfalls print their failure lines and the workflow asserts them: lowbit sums 36 and 10, right-child sum 25 against 18, stale sum 20 against 30.
- The tests, the demo, the workload experiment and the pitfalls run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact nine-line demo contract, and the Python version prints the same bytes.

There are no third-party dependencies.
