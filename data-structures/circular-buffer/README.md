# Circular Buffer in C++

[![circular-buffer](https://github.com/mycplus/cpp-examples/actions/workflows/circular-buffer.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/circular-buffer.yml)

Companion code for [Circular Buffer (Ring Buffer) in C and C++: Masking, Full/Empty and a Lock-Free SPSC Queue](https://www.mycplus.com/computer-science/data-structures/circular-buffer/) on MYCPLUS.

This directory owns the ring buffer as a systems technique: fixed-capacity storage, the power-of-two mask that replaces modulo, the full/empty ambiguity and the count that settles it, cache-line separation, and the acquire and release ordering of a lock-free single-producer/single-consumer queue. The Queue article owns the circular queue as a data type and its FIFO interface, so this directory links there and does not re-teach it.

`RingBuffer<T, Capacity>` stores `std::array<T, Capacity>`, a head index, a tail index and a count. `Capacity` is a compile-time power of two: a `static_assert` rejects 0, 3 and every other capacity that is not a power of two, and every access wraps with `index & (Capacity - 1)`, one AND instead of a division. `head` is the next write slot, `tail` is the next read slot and `count` is the number of stored values: `empty()` is `count == 0` and `full()` is `count == Capacity`, so neither state is inferred from `head == tail` and a full ring can never look empty. `push` returns false when full, `pop` returns `std::nullopt` when empty, and `front` and `back` return `std::optional` copies of the oldest and newest values. Nothing is allocated after construction.

`SpscRing<T, Capacity>` is the lock-free version for one producer thread and one consumer thread. `head` and `tail` are free-running `std::size_t` counters that only grow; each is masked with `& (Capacity - 1)` when it indexes the array, so a counter passes the array length without ever being reset. A 64-bit counter incremented once per nanosecond takes about 584 years to wrap, so the counters never wrap in practice. The producer writes `slots[head & mask]`, then release-stores `head + 1`. The consumer acquire-loads `head`, reads `slots[tail & mask]`, then release-stores `tail + 1`. A release store orders every memory operation before it, so the slot write or slot read is complete and visible before the counter that publishes it; an acquire load orders every operation after it, so the thread that reads the counter sees the slot access that the counter published. The producer acquire-loads `tail` before a push and the consumer acquire-loads `head` before a pop, again paired with the other side's release store, so a slot is never overwritten before the consumer read it and a value is never read before the producer wrote it. The two counters are `alignas(64)`, each alone on a 64-byte cache line, so the producer and the consumer write different lines and one line does not bounce between their caches. MSVC reports C4324 for that deliberate padding, so the header silences that one warning across the two members. `push` returns false when full and `pop` returns `std::nullopt` when empty, both without waiting. `size()` is a snapshot for diagnostics: it is exact while the other thread is idle, and push and pop are the only correct full and empty signals while both threads run.

The capacity is fixed, so the tests use small rings (1, 4, 8 and 256 slots) for the contract and order checks, and the threaded test moves 1,000,000 values through 1,024 slots. The full/empty rule is a count in both classes; no code infers either state from a head/tail comparison.

| File | What it is |
| --- | --- |
| `include/ring_buffer.hpp` | `RingBuffer<T, Capacity>`: power-of-two `static_assert`, fixed `std::array`, mask indexing, count-based `empty` and `full`, `push`, `pop`, `front`, `back`, `size`, `capacity`, `clear` |
| `include/spsc_ring.hpp` | `SpscRing<T, Capacity>`: free-running `std::atomic<std::size_t>` head and tail counters masked on access, release stores and acquire loads, `alignas(64)` cache-line separation of the producer and consumer state, non-blocking `push` and `pop` |
| `src/ring_demo.cpp` | The article's `ordered` demo |
| `tests/` | The ring contract, the power-of-two rule and `std::optional`, a 100,000-operation differential run against a bounded `std::deque<int>` model, the 1,000,000-item single-producer/single-consumer test, and the byte comparison |
| `tests/expected/ordered.txt` | The exact demo contract |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## ThreadSanitizer

The CMake option `ENABLE_TSAN` builds `tests/test_spsc.cpp` again with `-fsanitize=thread`:

```sh
cmake -S . -B build-tsan -DENABLE_TSAN=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build-tsan --target test_spsc_tsan
ctest --test-dir build-tsan -R spsc_tsan --output-on-failure
```

The same test without CMake:

```sh
g++ -std=c++17 -g -O1 -fsanitize=thread -pthread -Iinclude tests/test_spsc.cpp -o test_spsc_tsan
./test_spsc_tsan
```

A clean run prints the item and checksum line, prints the passed line and exits 0. ThreadSanitizer writes a `WARNING: ThreadSanitizer: data race` report and exits 66 when the ordering is wrong, so the test and the header are written to stay clean.

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `ring_demo` prints exactly the eight lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- `RingBuffer` agrees with a bounded `std::deque<int>` model over 100,000 random pushes, pops and clears. After every operation the size, `empty()`, `full()`, `front()` and `back()` agree with the model, and every 1,000 operations the ring is drained and the whole order is compared.
- A capacity of 1 and a capacity of 8 both fill, reject the extra push and drain in FIFO order; both indexes wrap many times across a 1,000-cycle run.
- `front()` and `back()` return `std::nullopt` on an empty ring and copies otherwise; `pop()` on an empty ring returns `std::nullopt`; `clear()` returns the ring to the empty state.
- `SpscRing` passes the same single-threaded contract and moves 10,000 values through a one-slot ring, so the free-running counters pass the array length 10,000 times and the mask keeps every access inside it.
- One producer thread and one consumer thread move 1,000,000 values through 1,024 slots. The consumer checks that every value arrives in order and that the total is 499,999,500,000.
- `tests/test_spsc.cpp` is clean under ThreadSanitizer with both g++ and clang++: no `WARNING: ThreadSanitizer` and exit status 0.
- The demo and both tests run clean under AddressSanitizer and UndefinedBehaviorSanitizer.

There are no third-party dependencies. Values are `T`; every index and count is a `std::size_t`.
