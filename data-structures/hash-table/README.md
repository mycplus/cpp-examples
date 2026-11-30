# Hash Table in C++

[![hash-table](https://github.com/mycplus/cpp-examples/actions/workflows/hash-table.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/hash-table.yml)

Companion code for [Hash Table in C, C++, Java, Python and C#: Chaining, Open Addressing and Load Factor](https://www.mycplus.com/computer-science/data-structures/hash-table/) on MYCPLUS.

| File | What it is |
| --- | --- |
| `include/chain_map.hpp` | `ChainMap<K, V, Hash>`: separate chaining with one `std::unique_ptr` list per bucket; 8 buckets at construction, doubling when the next insert would push live entries / capacity above 0.75 |
| `include/open_map.hpp` | `OpenMap<K, V, Hash>`: open addressing with linear probing and tombstones, and the same capacity policy; a lookup stops only at an empty slot and a rehash drops every tombstone |
| `src/chain_demo.cpp` | The article's `chaining` demo |
| `src/open_demo.cpp` | The article's `open_addressing` demo |
| `src/unordered_map_bench.cpp` | `std::unordered_map` with three configurations and `OpenMap<int, int>`: 1,000,000 inserts and lookups, median of 5 runs, the custom map's capacity and longest probe, and heap bytes (Linux/glibc only) |
| `pitfalls/operator_index.cpp` | `std::unordered_map::operator[]` on a missing key inserts it. **Do not copy it.** |
| `tests/` | Differential tests against `std::unordered_map`, tombstone and resize checks, and the expected output of each demo |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- Both maps agree with `std::unordered_map` over 100,000 random put, get and remove operations with string and int keys, including duplicate updates, removals of absent keys, the empty string, `INT_MIN` and `INT_MAX`.
- The capacity policy is exact: 8 buckets or slots at construction, doubling when the next insert would push live entries / capacity above 0.75, with the threshold computed as `(live + 1) > (capacity * 3) / 4`; an update never grows. Both demo sequences end at capacity 256.
- An `OpenMap` lookup walks past tombstones, an insert reuses the first tombstone on its probe path, and a rehash drops every tombstone. An insert rehashes when tombstones have filled every slot, so no probe can wrap forever.
- A map of 1,000,000 entries survives a churn that removes every third key and inserts the same number of fresh ones, and updates never grow it.
- Both maps work with a move-only value type (`std::unique_ptr<int>`), and both stay correct with a constant hash functor that makes every key collide.
- `chain_demo` and `open_demo` print exactly the output shown in the article.
- The tests and demos run clean under AddressSanitizer and UndefinedBehaviorSanitizer.
- `std::unordered_map::operator[]` on a missing key inserts a zero value; the pitfall program shows the size change.

`OpenMap` stores its keys and values in parallel `std::vector` arrays that are sized at construction, so `K` and `V` must be default constructible and movable; a removed slot resets both.

`unordered_map_bench` is built on Linux only and its figures are not checked: timings and heap bytes depend on the machine and on the glibc allocator.
