# Queue in C++

[![queue](https://github.com/mycplus/cpp-examples/actions/workflows/queue.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/queue.yml)

Companion code for [Queue Implementation in C, C++, Java, Python and C#](https://www.mycplus.com/computer-science/data-structures/queue-implementation/) on MYCPLUS.

| File | What it is |
| --- | --- |
| `include/array_queue.hpp` | `ArrayQueue<T>`: growable circular buffer with a head index and a count, doubling when it fills |
| `include/ring_queue.hpp` | `RingQueue<T>`: fixed circular buffer with the capacity given at construction; `push` returns false when full |
| `include/linked_queue.hpp` | `LinkedQueue<T>`: `std::unique_ptr`-owned nodes with head and tail pointers, destroyed iteratively |
| `src/array_queue_demo.cpp` | The article's demo for `ArrayQueue` and `RingQueue` |
| `src/linked_queue_demo.cpp` | The same sequence on `LinkedQueue<int>` |
| `src/deque_demo.cpp` | `std::deque` as a double-ended queue, and sliding-window maxima with a monotonic deque |
| `src/std_queue_bench.cpp` | `std::queue<int>` over `std::deque` and `std::list`: 5,000,000 push and pop pairs, and heap bytes for 1,000,000 ints |
| `pitfalls/empty_std_queue.cpp` | `std::queue::front()` on an empty queue. **Do not copy it.** |
| `tests/` | Tests against `std::queue` and `std::deque` models, and the expected output of each demo |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `ArrayQueue` and `LinkedQueue` agree with `std::queue<int>` over 100,000 random operations, including `INT_MIN`, `INT_MAX` and 0.
- An `ArrayQueue` keeps FIFO order when the tail wraps and then the buffer grows, and `clear()` releases the stored elements.
- A `RingQueue` of capacity 8 matches a `std::deque<int>` model over 10,000 operations; `push` returns false only when the ring is full; a capacity of 0 accepts nothing.
- All three queues work with a move-only element type (`std::unique_ptr<int>`).
- `pop()` and `front()` on an empty queue throw `std::out_of_range`; `try_pop()` returns false and leaves its argument untouched.
- A `LinkedQueue` of 1,000,000 nodes is destroyed and cleared without recursing, and move construction and move assignment free the old chain iteratively.
- `array_queue_demo`, `linked_queue_demo` and `deque_demo` print exactly the output shown in the article.
- The tests and demos run clean under AddressSanitizer and UndefinedBehaviorSanitizer.
- `std::queue<int>::front()` on an empty queue aborts under `-D_GLIBCXX_ASSERTIONS` (Linux, libstdc++).

`std_queue_bench` is built on Linux only and its figures are not checked: timings and heap bytes depend on the machine and on the glibc allocator.
