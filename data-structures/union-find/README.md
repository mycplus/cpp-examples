# Union-Find (Disjoint Set) in C++

[![union-find](https://github.com/mycplus/cpp-examples/actions/workflows/union-find.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/union-find.yml)

Companion code for [Union-Find (Disjoint Set) in C, C++ and Python: Path Compression and Union by Rank](https://www.mycplus.com/computer-science/data-structures/union-find/) on MYCPLUS.

This directory owns the disjoint-set forest: the parent array, union by rank, path compression, why the two heuristics combine into the inverse-Ackermann bound, and the measured final find depth with neither, one and both. The minimum spanning tree use belongs to the Kruskal's Algorithm article, which keeps a short union-find section and links here; this directory does not teach Kruskal.

`UnionFind` is a class over three `std::vector<int>` arrays, parent, rank and size, plus the component count. The constructor rejects a count below 1 with `std::invalid_argument`. `find` is iterative and compresses the whole path: one walk finds the root and a second points every node on that walk straight at it. `union_sets` links two roots by rank, the lower rank under the higher one; equal ranks attach the second root under the first and raise the first root's rank by one, and that is the convention the demo and the depth experiment share. `connected` compares two roots, `component_count` is maintained by every merge, and `rank_of` and `tree_size` are the diagnostics the demo prints. An index outside `0..n-1` is rejected: `find`, `rank_of`, `tree_size` and `depth_of` throw `std::out_of_range`, while `union_sets` and `connected` return false. `depth_of` is a test diagnostic that counts parent hops without compressing the path; the algorithms never call it.

The depth experiment builds 10,000 elements with the chain unions `union(i, i + 1)` for i from 0 to 9,998 and then finds every element once under four policies. The measurements are deterministic and identical in the C, C++ and Python versions:

| Policy | total_hops | max_depth | avg_depth |
| --- | --- | --- | --- |
| neither | 49,995,000 | 9,999 | 4999.50 |
| compression only | 19,997 | 9,999 | 2.00 |
| rank only | 9,999 | 1 | 1.00 |
| both | 9,999 | 1 | 1.00 |

Without either heuristic the forest is one 10,000-node chain, so the find pass walks 49,995,000 hops and its first find alone walks 9,999. Path compression alone still makes that first find walk 9,999 hops, but the same find flattens the whole chain, so the remaining 9,998 finds cost one hop each and the pass totals 19,997 hops (average 2.00). Union by rank changes the shape instead: in this union order every merge joins the growing tree with a new singleton, so the singleton always hangs under the root and the final tree is one hop deep. Rank alone and rank plus compression therefore both measure 9,999 hops, max_depth 1 and average 1.00. That is the article's point: the heuristics are independent, and the adversarial sequence that punishes one is not the sequence that punishes the other.

The two pitfalls are complete programs that print the failure instead of hiding it. `missing_rank_increment` forgets the rank increment after an equal-rank merge, so every merge looks like a tie and ordered unions build a chain 9,999 deep against a correct depth of 1. `double_decrement` decrements the component count for a union whose elements already share a root, so the count falls to 0 and then to -1 while one set remains.

| File | What it is |
| --- | --- |
| `include/union_find.hpp` | `UnionFind`: the parent, rank and size vectors, full iterative path compression, union by rank, `connected`, `component_count`, `rank_of`, `tree_size` and the test diagnostic `depth_of` |
| `src/union_find_demo.cpp` | The article's `ordered` demo |
| `src/depth_experiment.cpp` | The four-policy depth experiment on 10,000 elements |
| `pitfalls/missing_rank_increment.cpp` | Rank is never incremented, so ordered unions build a chain of depth 9,999. **Do not copy it.** |
| `pitfalls/double_decrement.cpp` | A union of already connected elements decrements the count to 0 and then -1. **Do not copy it.** |
| `tests/` | The demo sequence, the rank convention, the path-compression check, out-of-range rejection, the rank and size invariants, a 20,000-operation differential run against a relabelled-vector model, the 10,000-element balanced build, and `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `union_find_demo` prints exactly the ten lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- `UnionFind` agrees with a relabelled-vector model over 20,000 random unions and finds. The model keeps one group number and one group size per set, so it shares no code with the forest; after every 500 operations the test checks every element, and therefore the whole forest.
- After each of those batches one find per element has run, so every node must be at most one hop from its root: the full-path-compression invariant. `test_path_compression` also builds a two-hop path, checks that `depth_of` reports 2, calls `find` and checks that both nodes on the path are now one hop down.
- The rank invariant holds after every batch: a root of rank r holds at least 2^r elements, and the component count matches the model.
- A balanced 10,000-element build reaches rank 13, the logarithmic bound for 10,000 elements, with leaves 13 hops down; one find pass then flattens every tree to one hop and `tree_size(0)` reports 10,000.
- The single-element case works, a union of an element with itself is false, the constructor rejects 0 and negative counts with `std::invalid_argument`, and every out-of-range call either throws `std::out_of_range` or returns false without changing the count.
- `missing_rank_increment` prints a maximum depth of 9,999 against 1 for the correct merge, and `double_decrement` prints the count at 1, then 0, then -1 while the real number of sets stays 1; CTest asserts both failure lines.
- The tests, the demo and the depth experiment run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact ten-line demo contract, and the C version prints the same bytes.

There are no third-party dependencies.
