# Skip List in C++

[![skip-list](https://github.com/mycplus/cpp-examples/actions/workflows/skip-list.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/skip-list.yml)

Companion code for [Skip List in C and C++: Layered Search, Measured Levels and the Redis Sorted Set](https://www.mycplus.com/computer-science/data-structures/skip-list/) on MYCPLUS.

This directory owns the probabilistic layered list: the level generator, the search that moves right and then drops a level, insertion and deletion across the levels a node owns, the expected-cost argument behind a promotion probability of 1/4, the measured level distribution against p^(k-1), the comparison of successful lookups against an insert-only AVL tree, and the Redis sorted-set use case. The AVL Tree and Red-Black Tree articles own balanced trees for ordered keys, and the Binary Trees article owns the tree vocabulary; this directory uses a small AVL tree only as the measured reference and does not teach it.

`SkipList` keeps a head sentinel and every node with a fixed array of 32 forward pointers, so a node is a key, its generated level and the pointer array. The head owns the level-0 chain and every level above it. The list keeps its current level, its size, one 64-bit xorshift state, and a comparison counter that the experiments reset between phases. `insert` descends from the top level, records the last node before the key on every level, rejects a duplicate with `false`, then draws one level for the new node and links it into every level it owns; a node above the current list level also updates the head pointers. `contains` descends the same way and tests the level-0 successor for equality. `erase` unlinks the node from every level it owns, frees it, and lowers the list level while the top levels are empty. `min` is the first level-0 node in O(1), `max` walks down the levels from the top to the last node in O(log n) expected, and `keys()` walks the level-0 chain into a `std::vector<int>` sized from the node count. A rejected duplicate draws no level, so the stream stays aligned with the successful inserts.

The level generator is a 64-bit xorshift stream seeded with 88172645463325252 (`0x0139408D3F1C3A44`), the seed the other examples use: `state ^= state << 13; state ^= state >> 7; state ^= state << 17`, with 64-bit wraparound. Each successful insert draws one level with `level = 1; while (level < 32 && (next() & 3) == 0) ++level;`, so a node reaches level k with probability (1/4)^(k-1). That is the promotion probability Redis uses for the skip list behind its sorted sets. The fixed 32-pointer array costs 264 bytes per node, so N = 100,000 nodes cost about 25 MiB; the array is the trade that keeps the code free of variable-length allocation and makes the generator the only source of randomness.

The comparison counter counts one comparison per existing forward pointer inspected during a descent, at every level, and does not add the level-0 equality test. That is the unit the lookup experiment reports, and it is the same definition the C companion uses, so the two languages produce the same averages.

The demo inserts 3, 1 and 2, prints the size with the min and max, searches for a key that is present and one that is absent, inserts 5 and 4, prints the in-order sequence, deletes 3, prints the new size, the failed search and the new min and max, prints the in-order sequence again, and deletes a key that was never inserted. It never prints a generated level, so the nine lines are byte-identical on every run and in both languages. `tests/expected/ordered.txt` is the nine-line contract, 271 bytes with LF endings, and the workflow diffs the demo against it byte for byte.

The level experiment inserts the keys 0..N-1 with N = 100,000 into an empty list and counts, for k = 1..12, the nodes whose generated level is at least k. It prints the measured fraction nodes / N and the theoretical probability p^(k-1) with six decimals. The captured run below is one run on WSL2 Ubuntu 24.04.5 LTS on an Intel Core i7-8700K (12 logical CPUs), g++ 13.3, C++17, Release. The table is deterministic, so there is no timing column and every run prints the same bytes.

| level | nodes | measured | theory |
| --- | --- | --- | --- |
| 1 | 100000 | 1.000000 | 1.000000 |
| 2 | 25248 | 0.252480 | 0.250000 |
| 3 | 6266 | 0.062660 | 0.062500 |
| 4 | 1550 | 0.015500 | 0.015625 |
| 5 | 390 | 0.003900 | 0.003906 |
| 6 | 92 | 0.000920 | 0.000977 |
| 7 | 24 | 0.000240 | 0.000244 |
| 8 | 10 | 0.000100 | 0.000061 |
| 9 | 1 | 0.000010 | 0.000015 |
| 10 | 0 | 0.000000 | 0.000004 |
| 11 | 0 | 0.000000 | 0.000001 |
| 12 | 0 | 0.000000 | 0.000000 |

The measured column tracks the theory column down to the tail: level 2 holds 0.252480 against 0.250000, level 4 holds 0.015500 against 0.015625, and the single level-9 node is the only one past level 8. The tail rows also show why the max level is a diagnostic rather than a guarantee: at N = 100,000 the theory expects about 1.5 nodes at level 9 and 0.38 at level 10, and this seed drew one node above level 8.

The lookup experiment builds a fresh list from the keys 0..N-1 for N in 1,000, 10,000 and 100,000, searches every key once and records the comparison total, then builds an insert-only AVL tree from the same keys in the same order, searches every key once with one comparison per node visited, and records the AVL height. Both structures reset the counter after the build, so the rows compare searches only. The AVL helper lives in the experiment file, not in the header: it is the measured reference, and the tree never appears in the article's interface. The captured run is the same machine and build as the level table.

| N | skip_cmp | avl_cmp | skip_max_level | avl_height |
| --- | --- | --- | --- | --- |
| 1000 | 17.873 | 8.987 | 5 | 9 |
| 10000 | 23.173 | 12.363 | 8 | 13 |
| 100000 | 29.906 | 15.689 | 9 | 16 |

One successful lookup costs the skip list 17.873 forward-pointer inspections at N = 1,000 and 29.906 at N = 100,000, while the AVL tree costs 8.987 and 15.689 key comparisons. The AVL tree wins the comparison count here because ascending insertion produces the complete-tree shape, with height 9, 13 and 16 against the theoretical floor(log2 N), so its search visits the minimum possible number of nodes. The skip list pays for the layers: the descent tests a forward pointer at every level, and the counter counts each test. Both structures are O(log n); insert and erase on the skip list remain expected O(log n) without any rotation, and the list does not care about the insertion order, which is the trade the article weighs. The skip list's max level grows with N in this run, 5 to 8 to 9.

The two pitfalls are complete programs that print the failure instead of hiding it. `stale_forward_pointer` links a new node into every level except level 0, where the predecessor keeps pointing at the old successor, so the node count is 5 while the level-0 chain holds 1 2 3 5, and a search for 4 returns false against the correct list's true. `duplicate_insert` omits the duplicate check, so the in-order sequence becomes 1 2 2 3 with size 4 against the correct 1 2 3 with size 3. Both print the violated invariant as their last line and the workflow asserts the failure lines.

| File | What it is |
| --- | --- |
| `include/skip_list.hpp` | `SkipList` with the fixed 32-pointer nodes, the head sentinel, the xorshift64 level generator, insert, contains, erase, min, max, keys, the comparison counter and the level diagnostic |
| `src/skip_list_demo.cpp` | The article's nine-line ordered demo |
| `src/level_experiment.cpp` | The measured level distribution at N = 100,000 for levels 1..12 against p^(k-1) |
| `src/lookup_experiment.cpp` | Successful lookups at N = 1,000, 10,000 and 100,000 against an insert-only AVL tree, with the AVL helper in the file |
| `pitfalls/stale_forward_pointer.cpp` | A level-0 predecessor left pointing at the old successor makes a search miss an inserted key. **Do not copy it.** |
| `pitfalls/duplicate_insert.cpp` | A missing duplicate check links a second node with the same key. **Do not copy it.** |
| `tests/` | The empty list, the demo contract, duplicate rejection, min and max, erasing every key and collapsing the level, the comparison counter, a 10,000-insert generator replay against the class histogram, and a 4,000-operation differential run against `std::set`, plus `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `skip_list_demo` prints exactly the nine lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- The empty list reports size 0, level 1, no min and no max, no keys, no comparisons, and a false erase.
- The demo contract: insert 3, 1, 2 gives size 3 with min 1 and max 3, the in-order sequence is 1 2 3 4 5, deleting 3 leaves 1 2 4 5 with max 5, and deleting 99 returns false.
- A duplicate insert returns false, leaves the size unchanged, and draws no level, so a list built with every key offered twice has the same level histogram as one built with each key offered once.
- `min` and `max` follow the smallest and largest keys after erases, and erasing every key collapses the list level to 1.
- The comparison counter is 0 for a miss on an empty list, resets to 0, and two identical successful searches cost the same count.
- A 10,000-insert list reports the max level and level histogram of an independent replay of the documented generator from the seed; the replay is written in the test, not shared with the class.
- A 4,000-operation differential run against `std::set` checks insert, erase and contains, then the size, the in-order keys, min, max and the level-0 node count.
- The level experiment is deterministic and exits non-zero when the node count or the non-increasing level counts are wrong; the workflow asserts all 12 rows and the theory column.
- The lookup experiment is deterministic and exits non-zero when a search misses a key or the AVL height falls outside the balanced range; the workflow asserts all three rows, including the max level and the AVL height.
- The two pitfalls print their failure lines and the workflow asserts them: the stale level-0 link and the duplicate key.
- The tests, the demo, both experiments and both pitfalls run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact nine-line demo contract, and the C version prints the same bytes and the same two experiment tables.

There are no third-party dependencies.
