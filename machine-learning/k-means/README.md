# K-Means Clustering in C++

[![K-Means](https://github.com/mycplus/cpp-examples/actions/workflows/k-means.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/k-means.yml)

Companion code for [K-Means Clustering and K-Means++: Algorithm, Python and C++](https://www.mycplus.com/computer-science/ai/k-means-clustering/) on MYCPLUS. `src/kmeans.hpp` mirrors `kmeans.py` in [python-examples/machine-learning/k-means](https://github.com/mycplus/python-examples/tree/main/machine-learning/k-means): the same assignment rule (the lower index wins a tie), the same empty-cluster rule and the same stopping rule.

| File | What it is |
| --- | --- |
| `src/kmeans.hpp` | Header-only Lloyd's algorithm, k-means++ seeding with a portable generator (splitmix64) and a strict CSV reader; C++17, no dependencies |
| `src/kmeans_digits.cpp` | Runs Lloyd on the digits training rows from the shared starting centres and prints the report the Python program prints |
| `src/kmeans_bench.cpp` | Times the same run; the Python folder's `benchmark.py` does the same work |
| `data/` | `digits_train.csv` (1,347 rows, 64 pixels) and `digits_start.csv` (10 centres), written by `data.py` in the Python folder |
| `tests/test_kmeans.cpp` | Worked example, tie rule, empty clusters, stopping rule, inertia that never rises, k-means++ odds, malformed input |
| `tests/expected/lloyd_report.txt` | The same file the Python test compares against |
| `tests/mutations.py` | Puts 12 deliberate mistakes into copies of the sources and checks each one is caught |

## Build and test

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/kmeans_digits data/digits_train.csv data/digits_start.csv
```

On Ubuntu or WSL, `bash run_all.sh` builds with g++ and clang++ in C++17 and C++20, runs the sanitizers, Valgrind and the mutation check, and writes the results to `results-linux.md` or `results-wsl.md`.

## What the build checks

- GCC and Clang (C++17 and C++20) on Ubuntu 24.04 and MSVC on Windows, warnings as errors.
- AddressSanitizer and UndefinedBehaviorSanitizer on the whole test suite.
- `kmeans_digits` prints the Python program's report byte for byte: 21 iterations, inertia 873910.3355, the same cluster sizes and labels.
- `tests/mutations.py`: all 12 deliberate mistakes are caught.
