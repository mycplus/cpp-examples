# Bloom Filter in C++

[![bloom-filter](https://github.com/mycplus/cpp-examples/actions/workflows/bloom-filter.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/bloom-filter.yml)

Companion code for [Bloom Filter in C and C++: Measured False Positives and the Bits-Per-Key Trade](https://www.mycplus.com/computer-science/data-structures/bloom-filter/) on MYCPLUS.

This directory owns the probabilistic membership filter: the byte array of bits, the k indexes per key that double hashing produces, the false-positive formula, the bits-per-key and hash-count trade, the measured false-positive rate against the formula, and the practical uses. The Hash Table article owns exact hashing and collision handling; here hashing is only the source of the k bit indexes.

`BloomFilter` keeps a `std::vector<std::uint8_t>` of `(m + 7) / 8` bytes, the bit count m, the hash count k and an insert counter, and it owns no other resource. The layout is fixed: bit index i is bit `i % 8` of byte `i / 8`, counting from the least significant bit, so the last byte may have unused high bits. The constructor rejects a zero bit count or a zero hash count with `std::invalid_argument`, the standard library vector frees the array, and the class needs no destructor of its own. `insert` answers whether the key was probably present, then marks its k bits and increments the counter; `contains` ANDs the k bits; `clear` zeroes every byte and resets the counter; `bits`, `hashes`, `size` and `set_bits` report the state; `bit(index)` is a single-bit diagnostic that the tests use to check the byte and mask layout.

The k indexes come from double hashing with the splitmix64 finalizer, the same contract as the C companion:

```text
mix(z): z ^= z >> 30; z *= 0xBF58476D1CE4E5B9; z ^= z >> 27;
        z *= 0x94D049BB133111EB; z ^= z >> 31; return z
h1 = mix((std::uint64_t)key ^ 0x9E3779B97F4A7C15)
h2 = mix((std::uint64_t)key ^ 0xBF58476D1CE4E5B9) | 1
index(i) = (h1 + i * h2) % m     for i = 0, 1, ..., k - 1
```

The key is widened from `int` to `std::uint64_t` before the xor and every 64-bit sum wraps, so the indexes are the same on every platform. The `| 1` forces h2 odd: with a power-of-two m an odd step reaches every index, while an even step would keep a key's whole probe sequence in one parity class, which is exactly what the first pitfall demonstrates. One pair of 64-bit hashes per key produces all k positions, so the query cost is k modulo operations and no second hash call.

Deletion is not supported and the demo says so by clearing the whole filter. Clearing one key's bits could clear a bit that another key shares, and the next query for that other key would then be a false negative, the one error a Bloom filter must not make.

The demo builds a 64-bit filter with 3 hashes, inserts 10, 20, 30 and 40, prints the sizes and the contains results, prints the bits per key, counts false negatives over the four inserted keys, clears the filter and shows that 10 is gone. It never prints a false-positive probe, so the nine lines are byte-identical on every run and in both languages. `tests/expected/ordered.txt` is the nine-line contract, 307 bytes with LF endings, and the workflow diffs the demo against it byte for byte.

The false-positive experiment builds a fresh filter for each row, inserts the keys 0..N-1 with N = 100,000, queries the absent keys 1,000,000..1,099,999 with Q = 100,000, and prints the measured rate, the theoretical `(1 - e^(-k n / m))^k` rate and their ratio. The first four rows are bits-per-key 4, 8, 12 and 16 with k = round(bits per key * ln 2) = 3, 6, 8 and 11; the next eight are bits-per-key 8 with k = 1..8, the sweep that runs past the optimum. The captured run below is one run on WSL2 Ubuntu 24.04.5 LTS on an Intel Core i7-8700K (12 logical CPUs), g++ 13.3.0, C++17, Release. Integer hashing and integer counters make the table deterministic, so every run prints the same bytes, and the C companion printed the same 580 bytes and the same SHA-256.

| bits/key | k | measured | theory | ratio |
| --- | --- | --- | --- | --- |
| 4 | 3 | 0.147580 | 0.146892 | 1.005 |
| 8 | 6 | 0.021760 | 0.021577 | 1.008 |
| 12 | 8 | 0.003310 | 0.003142 | 1.053 |
| 16 | 11 | 0.000470 | 0.000459 | 1.025 |
| 8 | 1 | 0.115280 | 0.117503 | 0.981 |
| 8 | 2 | 0.048220 | 0.048929 | 0.986 |
| 8 | 3 | 0.031630 | 0.030579 | 1.034 |
| 8 | 4 | 0.024660 | 0.023969 | 1.029 |
| 8 | 5 | 0.021890 | 0.021679 | 1.010 |
| 8 | 6 | 0.021760 | 0.021577 | 1.008 |
| 8 | 7 | 0.022860 | 0.022930 | 0.997 |
| 8 | 8 | 0.026010 | 0.025492 | 1.020 |

The measured column tracks the formula within 5.3 percent on every row. At 4 bits per key the filter misses the formula by about 0.5 percent and still turns 14.8 percent of absent queries into false positives; 8 bits per key brings that to 2.2 percent, 12 bits to 0.33 percent and 16 bits to 0.047 percent, so each doubling of the bit count roughly squares the rate. The k sweep at 8 bits per key shows the full U. One hash costs 0.115280, two hashes 0.048220, and the rate falls to its minimum of 0.021760 at six hashes; seven hashes cost 0.022860 and eight hashes 0.026010, so past the optimum each extra hash adds probes and collisions. The formula's optimum k = round(8 * ln 2) = 6 matches the measured minimum, and five and six hashes are within 0.000130 of each other because the curve is flat at its bottom.

The two pitfalls are complete programs that print the failure instead of hiding it. `even_step_hash` forces h2 even while m = 2^20, so every key's probe sequence has the parity of h1 and only 524,288 of the 1,048,576 bit positions are reachable from that key. The measured false-positive rate barely moves, which is why the defect survives a rate test; the reachable index count is what exposes it. `partial_clear` zeroes only the first byte of the array instead of every byte, so the size drops to zero while 457,136 stale bits stay set and the measured false-positive rate after the clear is 0.082493 against 0 for the correct clear.

| File | What it is |
| --- | --- |
| `include/bloom_filter.hpp` | `BloomFilter` with the byte-array bits, the splitmix64 h1 and the odd h2, double hashing, insert, contains, clear, size, bits, hashes, set_bits and the single-bit diagnostic |
| `src/bloom_filter_demo.cpp` | The article's nine-line ordered demo |
| `src/fpr_experiment.cpp` | The measured false-positive table for bits per key 4/8/12/16 with k = 3/6/8/11 and for bits per key 8 with k = 1..8 |
| `pitfalls/even_step_hash.cpp` | An even second hash with a power-of-two bit count leaves half the bits unreachable for every key. Do not copy it. |
| `pitfalls/partial_clear.cpp` | A clear that zeroes one byte leaves stale bits and their false positives behind. Do not copy it. |
| `tests/` | The empty filter, the demo contract, insert and contains, the byte and mask layout against an independent replay of the documented hashes, the size counter, clear, constructor validation, no false negatives, the measured rate against the formula, tiny filters and a 4,000-operation differential run against a model bit array, plus `tests/expected/ordered.txt` |

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `bloom_filter_demo` prints exactly the nine lines shown in the article, checked byte for byte by `tests/compare_output.cmake`.
- The empty filter reports the bit and hash counts, size 0, no set bits and no probable presence, and a clear on it is harmless.
- Insert marks k bits, contains them, and a repeated insert reports probable presence and still increments the size, because the filter cannot tell a duplicate from a false positive.
- The byte and mask layout, the splitmix64 salts, the forced odd h2 and the index formula match an independent replay written in the tests, checked for every bit of a 137-bit array whose last byte is not full.
- The constructor throws `std::invalid_argument` for a zero bit count or a zero hash count.
- No inserted key produces a false negative, including negative keys, a 1-bit array and a 1-byte array.
- A measured false-positive rate over 5,000 absent queries stays within a factor of two of the formula.
- A 4,000-operation differential run against a model bit array checks every bit, the set-bit count and the size.
- The false-positive experiment is deterministic and exits non-zero when the derived k values, the no-false-negative scan, a measured rate outside its sanity band, the repeated 8/6 row or the fall and rise of the k sweep disagrees; the workflow asserts the 14-line table, its 12 rows and its header.
- The two pitfalls print their failure lines and the workflow asserts them: the halved reachable bit space of the even step and the stale bits after the partial clear.
- The tests, the demo, the experiment and both pitfalls run clean under AddressSanitizer and UndefinedBehaviorSanitizer, including LeakSanitizer.
- `tests/expected/ordered.txt` is the exact nine-line demo contract, and the C companion prints the same 307 bytes and the same 580-byte false-positive table.

There are no third-party dependencies.
