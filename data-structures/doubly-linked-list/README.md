# Doubly Linked List in C++

[![doubly-linked-list](https://github.com/mycplus/cpp-examples/actions/workflows/doubly-linked-list.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/doubly-linked-list.yml)

Companion code for [Doubly Linked List in C, C++, Java, Python and C#: Sentinels, Circular Lists and O(1) Removal](https://www.mycplus.com/computer-science/data-structures/doubly-linked-list/) on MYCPLUS.

This directory owns the doubly linked list: the two links per node, the circular ring with one sentinel node, O(1) removal of a node whose handle you already hold, the reverse walk, rotation, and the comparison with the standard containers. The singly linked list and its traversal and insertion material stay with the Linked List in C page, and the hash-map-plus-list cache pattern belongs to the LRU cache article, so this directory mentions both and does not teach them.

`CircularList<T>` stores one sentinel `Link` and the count. The sentinel is a link, not a node: it needs the two pointers and no value, so `T` does not have to be default constructible. An empty list has `sentinel.next == sentinel.prev == &sentinel_`, so `push_back`, `push_front`, `pop_front` and `pop_back` need no head or tail test; `attach_before` and `detach` are four pointer writes either way. `find` returns an iterator handle, and `remove_node` unlinks that node in O(1) without searching because the node already names both of its neighbours. `rotate_left(k)` moves the first `k` values behind the last by splicing one block, and `k == 0`, `k == size()` and every multiple of the size change nothing. `forward()` and `reverse()` walk the ring in both directions, and `size()` is the maintained count, never a walk. `front`, `back`, `pop_front` and `pop_back` throw `std::out_of_range` on an empty list; `find`, `remove` and `remove_node` report absence with `end()` or `false`. Copies are deep, moves are constant time and leave the source empty, and the destructor unlinks one node per loop iteration, so a list of a million nodes is destroyed without recursion.

The benchmark compares the custom list with `std::list` and `std::deque` on 1,000,000 `push_back` calls, a forward sum and 1,000,000 `pop_front` calls, timing five runs and reporting the median. Each run starts from a fixed seed and sums the values in the order both walks read them, so the checksum is reproducible and all three containers must produce the same one. The timings belong to the machine and the standard library build, so the build checks only the checksums.

| File | What it is |
| --- | --- |
| `include/circular_list.hpp` | `CircularList<T>`: one sentinel `Link` and nodes with `value`, `prev` and `next`; `push_back`, `push_front`, `front`, `back`, `pop_front`, `pop_back`, `insert_before`, `insert_after`, `find`, `remove`, `remove_node`, `rotate_left`, `size`, `empty`, `forward`, `reverse`, `clear` and the `begin`/`end` iterator handles |
| `src/list_demo.cpp` | The article's `ordered` demo |
| `src/std_list_bench.cpp` | 1,000,000 `push_back`, a forward sum and 1,000,000 `pop_front`, median of 5 runs, for the custom list, `std::list` and `std::deque`, with reproducible checksums |
| `pitfalls/erase_then_deref.cpp` | Erases a `std::list` node and then dereferences the iterator that named it, which AddressSanitizer reports as a heap-use-after-free. **Do not copy it.** |
| `tests/` | The demo and its exact contract, the ring invariants through the public handles, a 100,000-operation differential run against a `std::vector<int>` model, handles, rotation, an empty list, copy and move, the 1,000,000-node destruction and `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `list_demo` prints exactly the ten lines shown in the article: the pushes at both ends, the front and back values, the removal and the insertion, the two pops, the rotation and the cleared list.
- `CircularList` agrees with a `std::vector<int>` model over 100,000 random pushes, pops, inserts, removals, rotations and clears. After every 1,000 operations the forward walk equals the model, the reverse walk equals the reversed model, the sizes agree, and every ring invariant is checked.
- The ring invariants are checked through the public handles only: size increments from `begin()` land on `end()`, size decrements from `end()` land on `begin()`, `begin()--` is `end()`, `end()++` is `begin()`, and for every node `++` then `--` returns the same handle.
- `find` returns the first node holding a value, `remove_node` removes the node that handle names in O(1) and leaves the ring intact, and the test drains a list one handle at a time.
- `rotate_left(k)` equals `k` single left rotations for every `k` of a 100-value list; a value of zero, the size and every multiple of the size change nothing; an empty list ignores `k`.
- `front`, `back`, `pop_front` and `pop_back` throw `std::out_of_range` on an empty list; the inserts, `remove` and `remove_node` report false; `clear()` on an empty list is a no-op.
- A 1,000,000-node list is destroyed by its destructor and cleared through `clear()` without recursive calls.
- A copy is deep, a move leaves the source empty, and self-assignment and self-move are safe.
- The tests and the demo run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `erase_then_deref` reports `AddressSanitizer: heap-use-after-free` when the erased iterator is read; the workflow greps the error type.
- `std_list_bench` is built everywhere and runs as a test, which asserts that the three containers agree on the checksum. The millisecond figures are not asserted because the machine decides them.

There are no third-party dependencies. Values are `T` and every count is a `std::size_t`.
