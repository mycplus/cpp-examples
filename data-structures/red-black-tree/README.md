# Red-Black Tree in C++

[![red-black-tree](https://github.com/mycplus/cpp-examples/actions/workflows/red-black-tree.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/red-black-tree.yml)

Companion code for [Red-Black Tree in C++ and Java: Rotations, Height and the Standard Maps](https://www.mycplus.com/computer-science/data-structures/red-black-tree/) on MYCPLUS.

This directory owns the red-black balancing scheme: the shared nil sentinel, the two node colours, the five properties, the CLRS insert and delete fixups, the recolouring and rotation cases, the black-height diagnostic, the measured height and rotation comparison with an AVL tree built from the same keys, and the counted comparison with `std::map`. The AVL Tree article owns the stricter height-balanced tree, the Binary Search Tree article owns the search tree interface and the Binary Trees article owns the basic tree vocabulary; this directory does not teach either of them.

`RedBlackTree` is a class over raw `Node*` links with one shared nil sentinel that all missing children and the root's parent point at. Each real node stores a key, its colour and its parent, left and right links. `insert` searches like a binary search tree, rejects a duplicate and links a new red node; the CLRS insert fixup then restores the root-black and no-red-red properties with recolouring and single rotations. `erase` rejects an absent key and transplants the CLRS way, using the in-order successor when the removed node has two children; when the removed colour was black the delete fixup restores the black-height property. Every single left or right rotation increments the counter, so a double rotation adds 2. `contains` is the search, `height` counts edges on the longest root-to-nil path and is -1 for an empty tree, `black_height` counts the black nodes on the root-to-nil path below the root (the root and the sentinel are not counted, so an empty tree reports 0), and `size` and `rotations` are the other diagnostics the demo prints. `comparisons` counts one three-way key comparison per node visited by `insert`, `erase` or `contains`, which is the unit the map comparison weighs against `std::map`'s counting comparator. `keys()` returns every key in ascending order, `root_key()` is the root accessor the demo uses, and `check_invariants()` is the test diagnostic that rechecks the five properties, the binary search order, the parent links and the node count.

The demo prints the ten-line contract: three ascending keys rotate once, two more ascending keys bring the count to two (40 is the red-uncle recolouring and 50 rotates again), 25 is inserted without a rotation, the in-order sequence is printed, the red leaf 25 is deleted, the black leaf 50 is deleted by the delete fixup, and the final shape is printed. `tests/expected/ordered.txt` is compared byte for byte on every build.

The height experiment builds a red-black tree and an insert-only AVL tree from the same key sequence for N = 100, 1,000, 10,000 and 100,000, once in ascending order and once in a fixed pseudo-random permutation. The permutation is a Fisher-Yates shuffle driven by a 64-bit xorshift seeded with 88172645463325252 (0x0139408D3F1C3A44): `state ^= state << 13; state ^= state >> 7; state ^= state << 17`, and for `i` from `n - 1` down to 1 the swap partner is `next() % (i + 1)`. One state value carries across the four sizes in ascending N order, and for each size the sorted row comes first, then the random row. The AVL column reproduces the AVL article's sorted-order results exactly: heights 6, 9, 13 and 16 and rotations 93, 990, 9,986 and 99,983. The red-black rotations are the CLRS single-rotation totals. Both trees are checked before a row is printed.

| N | order | rb_height | rb_rotations | avl_height | avl_rotations |
| --- | --- | --- | --- | --- | --- |
| 100 | sorted | 10 | 89 | 6 | 93 |
| 100 | random | 7 | 65 | 7 | 74 |
| 1000 | sorted | 16 | 983 | 9 | 990 |
| 1000 | random | 11 | 572 | 11 | 691 |
| 10000 | sorted | 23 | 9976 | 13 | 9986 |
| 10000 | random | 15 | 5898 | 15 | 7130 |
| 100000 | sorted | 30 | 99969 | 16 | 99983 |
| 100000 | random | 19 | 58838 | 19 | 70221 |

The sorted red-black heights stay inside the bound of 2 log2(N + 1): 10 against 13.32, 16 against 19.93, 23 against 26.58 and 30 against 33.22. Ascending insertion rotates on almost every insert, so the red-black rotation totals are close to N, while the AVL tree rotates slightly more often on the same sorted input. On the random permutation both trees end at the same height in every row, and the AVL tree performs more rotations because it rebalances after every change.

The map comparison inserts the sorted keys 1..N into `std::map<int, bool, CountingLess>`, where the comparator counts every call, then finds every key and counts the calls; the same insertion and lookup runs through `RedBlackTree`. The build columns are raw totals for the N inserts and the lookup columns are the totals for one lookup of every key divided by N, so they are average comparisons per successful search with two decimals. The red-black columns count one three-way comparison per node visited, the same unit as one comparator call.

| N | map_build_cmp | map_lookup_cmp | rb_build_cmp | rb_lookup_cmp |
| --- | --- | --- | --- | --- |
| 100 | 1007 | 8.09 | 809 | 6.20 |
| 1000 | 16479 | 11.39 | 14481 | 9.41 |
| 10000 | 231381 | 14.88 | 211383 | 12.89 |
| 100000 | 2972387 | 18.10 | 2772389 | 16.10 |

Both containers are red-black trees, so the two sides track each other. The `std::map` excess is the library's call accounting, not a different tree: libstdc++ spends one comparator call on the equivalence check after every unique insert and one more to choose the side of the new node, which is exactly `2 * (N - 1)` extra build comparisons, and `find` is a `lower_bound` walk with a closing comparison and a tour of the found node's left-subtree right spine, about two extra comparisons per successful lookup. The red-black columns come from the explicit tree and match the Java version's byte for byte; the `std::map` columns are libstdc++ totals and the Java `TreeMap` table has its own, smaller totals, which the article captures for both languages.

The three pitfalls are complete programs that print the failure instead of hiding it. `red_root_after_insert` keeps the CLRS insert fixup but drops the last line, which paints the root black after a recolouring reaches the top; inserting 10, 20, 30 and 40 leaves the same shape with root 20 red against the correct black, and prints the violated root-black property. `uncle_ignored` drops the red-uncle recolouring case, so every red parent is treated as having a black uncle and the fixup rotates instead of recolouring; the same four ascending keys leave 20 red above the red 10 and the program prints the first red-red violation. Its black counts on the root-to-nil paths stay equal, which is why the uncle check is the case that protects the red-red rule. `delete_fixup_missing` builds a correct tree from 10, 20, 30, 40 and 50 and deletes the black leaf 10 with a plain binary search tree unlink and no fixup; the left root-to-nil path then has black height 0 against 1 on the paths through 40, and the program prints both counts and the violated equal-black-height property.

| File | What it is |
| --- | --- |
| `include/red_black_tree.hpp` | `RedBlackTree`: the shared nil sentinel, the two colours, CLRS insert and delete with both fixups, the rotation counter, `contains`, `height`, `black_height`, `size`, `comparisons`, `keys()` and the test diagnostics |
| `src/red_black_tree_demo.cpp` | The article's ordered demo |
| `src/height_experiment.cpp` | The four-size red-black against AVL height and rotation comparison, with the shared xorshift64 shuffle |
| `src/map_compare.cpp` | The counted comparison of `std::map` and the article's tree on sorted insertion and lookups |
| `pitfalls/red_root_after_insert.cpp` | A fixup that never forces the root black leaves a red root. **Do not copy it.** |
| `pitfalls/uncle_ignored.cpp` | A fixup that skips the red-uncle recolouring leaves a red node with a red child. **Do not copy it.** |
| `pitfalls/delete_fixup_missing.cpp` | A deletion that skips the delete fixup leaves unequal black heights. **Do not copy it.** |
| `tests/` | The empty and single-key cases, the demo contract, the rotation and black-height checks, duplicate rejection, the four deletion shapes, a deletion that rotates, the comparison counter, a 5,000-operation differential run against `std::set`, a 10,000-key ascending stress run, and `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `red_black_tree_demo` prints exactly the ten lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- The empty tree reports height -1, black height 0, size 0 and no root; a single key reports height 0, and its duplicate insert and second delete return false.
- The demo contract: three ascending keys rotate once, the next two keys bring the count to 2, inserting 25 raises the height to 3 without a rotation, and the two deletions keep the root 20 and end at size 4.
- Seven ascending keys stay inside the height bound and black-height property, the comparison counter matches one comparison per visited node, and an absent key changes nothing.
- The three deletion shapes are checked: a red leaf, a black leaf that runs the delete fixup, a one-child node and a two-children node whose in-order successor replaces the removed key.
- A deletion that rotates is checked: erasing the black leaf 1 from the tree built by 1, 2, 3, 4 raises the counter from 1 to 2 and makes 3 the root.
- `RedBlackTree` agrees with `std::set` over 5,000 random insert, erase and contains operations. After every operation the test checks the size, all five properties through `check_invariants`, the full ascending key sequence, the height against 2 log2(n + 1), the black-height diagnostic and the rotation counter.
- A 10,000-key ascending build stays inside the height bound, reports a positive rotation count, rejects duplicates, and deletes the lower half ascending and the upper half descending until the tree is empty.
- The height experiment prints the nine-line table, its AVL column matches the AVL article's sorted heights and rotations, and it exits non-zero if any property, key count or height-bound check fails.
- The map comparison checks that both containers keep every key, prints the six-line table, and exits non-zero if a lookup is lost.
- The three pitfalls print their violation lines and the workflow asserts them: root 20 red after the recolouring case, parent 20 red above child 10 after the ignored uncle, and black heights 0 and 1 after the missing delete fixup.
- The tests, the demo, both experiments and the pitfalls run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact ten-line demo contract, and the Java version prints the same bytes.

There are no third-party dependencies.
