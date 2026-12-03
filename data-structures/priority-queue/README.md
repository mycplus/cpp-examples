# Priority Queue in C++

[![priority-queue](https://github.com/mycplus/cpp-examples/actions/workflows/priority-queue.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/priority-queue.yml)

Companion code for [Priority Queue and Binary Heap in C, C++, Java, Python and C#](https://www.mycplus.com/computer-science/data-structures/priority-queue/) on MYCPLUS.

This article owns the priority queue and the binary heap: the abstract data type, the 0-based array layout, the two repairs, the standard library defaults, decrease-key and the measured cost against `std::priority_queue`. The Algorithms category's Heap Sort article covers the sorting use of the same array, and this directory does not teach it.

| File | What it is |
| --- | --- |
| `include/priority_queue.hpp` | `PriorityQueue<T, Compare = std::less<T>>`: a min-heap in a 0-based `std::vector` of priorities, with a parallel handle array, a handle to position map, and push, peek, pop, change_priority, heapify, size and empty; absent results are `std::optional` |
| `src/heap_demo.cpp` | The article's `ordered` demo |
| `src/std_bench.cpp` | 1,000,000 inserts and extracts for the custom min-heap, `std::priority_queue` with `std::greater<int>` and the default max `std::priority_queue`, then 1,000,000 build only for `std::make_heap` against a push loop, median of 5 runs with reproducible checksums |
| `pitfalls/priority_queue_max_default.cpp` | The default `std::priority_queue<int>` is a max-heap, so a program written for a min-priority queue pops 93 before 8. **Do not copy it.** |
| `tests/` | The demo sequence, a differential run against `std::multiset<int>`, heap property and index map checks, heapify, duplicates, invalid handles, a million-element queue, and the expected output of the demo |

`Compare` decides which value is the higher priority: the queue serves the value that compares before the others, so `std::less` puts the smallest number on top and `std::greater` makes the largest number the highest priority. A handle returned by `push` stays valid while its element is in the queue, is never reused afterwards, and gives `change_priority` an O(log n) route to the element, the decrease-key operation that `std::priority_queue` does not offer; the standard adapter has no handles at all. Equal priorities are allowed, but the order between equal priorities is unspecified, and neither the demo nor the tests depends on it. `peek` and `pop` return `std::optional`, so an empty queue reports absence instead of throwing. `heapify` builds the heap from a vector in O(n) by bottom-up repair and discards the previous contents. It returns the first new handle: `priorities[i]` gets `first + i`, numbered after every handle issued before, so an old handle is rejected rather than reaching a new element.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `heap_demo` prints exactly the output shown in the article: the seven pushes peek 8, a pop drains 8 17 23 42 55 71 93, the handle returned by `push(61)` is used to change 61 to 2, and heapify of 9, 3, 7, 1, 8, 2 peeks 1.
- `PriorityQueue<int>` agrees with `std::multiset<int>` over 100,000 random push, pop, peek and change_priority operations with churn. The differential test keeps every live priority unique so the popped element is unambiguous; separate tests cover equal priorities and never depend on their order.
- After every 1,000 differential operations a full drain of a copy of the queue is compared with the model, and `valid()` checks the heap property and the index map: every heap position names the handle that is mapped back to it, the number of live handles equals the size, and no parent compares after its children.
- A change that raises a priority and a change that lowers it both move the element and keep the heap valid; a change to the same priority is accepted; invalid handles, out of range, already popped or from before a `heapify`, are rejected and leave the queue unchanged, including after later pushes.
- `heapify` of a random array with duplicates produces the same order as pushing the same priorities one at a time, and rebuilding a queue that already holds elements replaces its contents.
- The template works with a custom comparator (`std::greater<int>` gives a max-priority queue) and with a non-int type (`std::string`), and destroys a queue of 1,000,000 live elements without leaking.
- The tests and the demo run clean under AddressSanitizer and UndefinedBehaviorSanitizer; the million-element test leaves nothing for LeakSanitizer.
- `priority_queue_max_default` prints `93 17 8` where the article's contract needs `8 17 93`, followed by the mismatch line the workflow asserts.

`std_bench` is run by CTest, but only for its checksum: the custom heap and the `std::priority_queue` min run must fold the ascending extraction into the same value, and the max run has its own descending value. Both checksums are the same on every machine and on every compiler. The timings themselves are not checked, because they depend on the machine, and the figures in the article come from one captured run.

`T` must be copyable: `peek()` returns a copy of the top priority and `heapify()` copies the array it is given. The comparison must be a strict weak ordering, like the comparator of `std::priority_queue`.
