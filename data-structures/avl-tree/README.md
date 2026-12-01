# AVL Tree in C++

[![avl-tree](https://github.com/mycplus/cpp-examples/actions/workflows/avl-tree.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/avl-tree.yml)

Companion code for [AVL Tree in C and C++: Rotations, Insertion and Deletion](https://www.mycplus.com/computer-science/data-structures/avl-tree/) on MYCPLUS.

This directory owns the AVL balancing scheme: the stored heights, the balance factor, the four rotation cases, the insertion and deletion retracing, the height bound and the measured comparison with an unbalanced BST. The Binary Search Tree article owns the search tree interface and the Binary Trees article owns the basic tree vocabulary; this directory does not teach either of them.

`AvlTree` is a class over `std::unique_ptr<Node>` links. Each node stores a key, its height in edges and its two children; a leaf has height 0 and the empty tree has height -1. The balance factor of a node is `height(left) - height(right)` and the invariant is -1 to 1 at every node. `insert` rejects a duplicate and `erase` rejects an absent key, each returning false. Insertion and deletion retrace the search path, refresh every stored height and run one of the four rotations: LL and RR are single rotations, LR and RL are double rotations, and the counter adds one per single rotation, so a double rotation adds 2. Erasing a node with two children copies the in-order successor's key into the node and unlinks the successor, then retraces from the successor's old parent. `contains` is the search, `height`, `size` and `rotations` are the diagnostics the demo prints, and `keys()` returns every key in ascending order. `root_key()` is the root accessor the demo uses, and `check_invariants()` is the test diagnostic that recomputes the real height and balance factor at every node.

The height experiment builds a sorted BST, a seeded pseudo-random BST and the AVL tree for N = 100, 1,000, 10,000 and 100,000. The pseudo-random permutation is a Fisher-Yates shuffle driven by a 64-bit xorshift seeded with 88172645463325252, the same seed and generator as the C version, so the two programs print identical bytes:

| N | bst_sorted | bst_random | avl_height | avl_bound | avl_rotations |
| --- | --- | --- | --- | --- | --- |
| 100 | 99 | 13 | 6 | 10 | 93 |
| 1000 | 999 | 24 | 9 | 15 | 990 |
| 10000 | 9999 | 28 | 13 | 19 | 9986 |
| 100000 | 99999 | 38 | 16 | 24 | 99983 |

The sorted BST is a chain, so its height is N-1 in every row. The random BST heights are the measured heights for the shared permutation. The AVL tree stays at or below the bound `ceil(1.4405 * log2(N + 2) - 0.3277)` in every row: 6 against 10, 9 against 15, 13 against 19 and 16 against 24. Ascending insertion triggers a rotation on almost every insert, so the rotation totals are close to N: 93, 990, 9,986 and 99,983.

The three pitfalls are complete programs that print the failure instead of hiding it. `stale_height` rotates without refreshing the heights of the two moved nodes, so a later insert reads a stale balance factor, performs extra rotations and leaves a tree whose reported height is 5 while its real height is 4, with a root balance factor of -2. `delete_without_rebalance` unlinks deleted nodes without retracing, so after deleting the five largest keys of a tree of 1..10 it reports height 3 against a real height of 2 and a correct AVL height of 2. `duplicate_keys` inserts without an equality check, so the five insertions 10, 20, 10, 20, 10 produce the in-order sequence 10 10 10 20 20 and a size of 5 instead of 2.

| File | What it is |
| --- | --- |
| `include/avl_tree.hpp` | `AvlTree`: stored heights in edges, the balance factor, recursive insert and erase with retracing, the LL, RR, LR and RL rotations, the rotation counter, `contains`, `height`, `size`, `keys()` and the test diagnostics |
| `src/avl_tree_demo.cpp` | The article's ordered demo |
| `src/height_experiment.cpp` | The four-size height and rotation comparison |
| `pitfalls/stale_height.cpp` | A rotation that skips its height updates makes the next insert read a stale balance factor. **Do not copy it.** |
| `pitfalls/delete_without_rebalance.cpp` | A deletion that unlinks without retracing leaves stale heights behind. **Do not copy it.** |
| `pitfalls/duplicate_keys.cpp` | An insertion that compares with < only stores duplicate keys. **Do not copy it.** |
| `tests/` | The empty and single-key cases, the demo contract, the four rotation cases, duplicate rejection, the three erasure shapes, an erasure that rotates, a 5,000-operation differential run against `std::set`, a 10,000-key ascending stress run, the move operations, and `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `avl_tree_demo` prints exactly the ten lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- Each of the four rotation cases starts from an empty tree and checks the new root, the height and the rotation count: LL and RR cost 1, LR and RL cost 2.
- A duplicate insert returns false, leaves the size unchanged and is not stored; an absent erase returns false and changes nothing.
- Erasing a leaf, an erasing of a node with one child and an erasing of a node with two children are each checked by their remaining in-order keys, and the two-children case checks that the in-order successor's key replaces the removed key.
- An erasure that makes a node left heavy performs one right rotation: erasing 30 from 20, 10, 30, 5 raises the counter from 0 to 1 and makes 10 the root.
- `AvlTree` agrees with `std::set` over 5,000 random insert, erase and contains operations. After every operation the test checks the size, the stored heights and balance factors through `check_invariants`, the full ascending key sequence against the set, and the height against the bound.
- A 10,000-key ascending build stays inside the height bound, reports a positive rotation count, rejects duplicates, and deletes the lower half ascending and the upper half descending until the tree is empty.
- The move constructor and move assignment transfer the nodes and leave the source empty with height -1.
- `stale_height` prints a real height of 4 against a reported height of 5 and a root balance factor of -2, `delete_without_rebalance` prints a reported height of 3 against a real height of 2, and `duplicate_keys` prints the in-order sequence 10 10 10 20 20 with size 5; CTest asserts all three failure lines.
- The height experiment prints the same five-line table as the C version, with the sorted BST at N-1 and the AVL height at or below the bound in every row; CTest runs it on every build and it exits non-zero if a row violates the bound.
- The tests, the demo and the height experiment run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact ten-line demo contract, and the C version prints the same bytes.

There are no third-party dependencies.
