# Binary Search Tree in C++

[![binary-search-tree](https://github.com/mycplus/cpp-examples/actions/workflows/binary-search-tree.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/binary-search-tree.yml)

Companion code for [Binary Search Tree in C, C++, Java, Python and C#: Ordered Operations and the Three Delete Cases](https://www.mycplus.com/computer-science/data-structures/binary-search-tree/) on MYCPLUS.

This article owns the ordered operations. The earlier [Binary Trees](https://www.mycplus.com/computer-science/data-structures/binary-trees/) companion in `data-structures/binary-tree/` covers the node, the four traversals and recursion depth, and this directory does not repeat them.

| File | What it is |
| --- | --- |
| `include/binary_search_tree.hpp` | `BinarySearchTree<K, Compare = std::less<K>>`: unique keys, `std::unique_ptr` nodes, a subtree size in every node, and the full ordered API: insert, contains, erase, min, max, successor, predecessor, floor, ceiling, rank, select, height, size and in_order |
| `src/bst_demo.cpp` | The article's `ordered` demo |
| `src/set_bench.cpp` | 100,000 random and 10,000 sorted inserts plus lookups: `BinarySearchTree<int>` against `std::set<int>`, median of 5 runs, and a checksum the two containers must agree on |
| `pitfalls/dangling_set_reference.cpp` | A reference to a `std::set` element held across `erase()`. **Do not copy it.** |
| `tests/` | Differential tests against `std::set<int>`, augmentation and rank/select checks, a one-million-node tree, and the expected output of the demo |

Absent results come back as `std::optional`, so a missing key cannot be confused with a stored value. `select(k)` is rank-indexed: it returns the key with exactly `k` stored keys smaller than it, so `select(0)` is the minimum, `select(size() - 1)` is the maximum and `rank(select(k)) == k`. `successor` and `predecessor` are defined for a key that is not in the tree as well, where they are the next larger and next smaller stored key. Height is counted in edges: -1 for an empty tree and 0 for a single node.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with GCC and Clang under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- The demo tree matches `std::set<int>` over the whole API: the eight inserts give size 8 and height 3, the in-order output is ascending, and the leaf, one-child and two-child deletions each leave the tree the article describes. A duplicate insert changes nothing.
- `successor`, `predecessor`, `floor` and `ceiling` agree with `std::set` bounds for every key from -3 to 1003 on the even keys 0 to 1000, and across 100,000 random operations that mix inserts, erases, lookups and ordered queries.
- The subtree sizes are checked through `rank` and `select` after every 1,000 operations: every stored key has `rank(key) == k` and `select(k) == key` for its position, and `select(size())` is absent. A churn test deletes and reinserts alternate keys three times.
- `INT_MIN` and `INT_MAX` are stored and found, and the rank and select boundaries, `select(0)`, `select(size() - 1)` and `select(size())`, report the expected key or absence.
- A tree with a custom comparator (`std::greater<int>` and `std::greater<std::string>`) orders, ranks and selects by that comparator, and move construction and move assignment leave the source empty.
- A 5,000-key ascending chain reports height 4,999, and a one-million-node random tree is cleared and then destroyed without recursion.
- `bst_demo` prints exactly the output shown in the article.
- The tests and the demo run clean under AddressSanitizer and UndefinedBehaviorSanitizer.
- `dangling_set_reference` prints its first three lines and then AddressSanitizer reports `heap-use-after-free` on the read of the erased element; the sanitizer job in the workflow asserts the report.

The build does **not** run `set_bench`: its timings depend on the machine, and the benchmark is not a pass or fail test. It builds the target so the code stays warning-clean.
