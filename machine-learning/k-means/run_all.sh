#!/usr/bin/env bash
# run_all.sh - every check behind the article's "What I Verified" table for
# the C++ version, on Ubuntu or WSL. Run from this directory:  bash run_all.sh
# Prints one PASS/FAIL/SKIP line per row and writes them, with the benchmark
# output, to results-wsl.md (under WSL) or results-linux.md. A failing step's
# output is saved in run_all-<step>.log next to this script.
set -u
cd "$(dirname "$0")"
results=()
row() { results+=("$(printf '%-48s %s' "$1" "$2")"); }
run() {
  local name=$1 log; shift
  log="run_all-$(echo "$name" | tr -c 'A-Za-z0-9\n' '-' | tr -s '-' | cut -c1-40).log"
  if "$@" >"$log" 2>&1; then row "$name" PASS; rm -f "$log"; else row "$name" "FAIL (see $log)"; fi
}

if ! command -v cmake >/dev/null; then echo "cmake is required (sudo apt install cmake)"; exit 2; fi
for cxx in g++ clang++; do
  if ! command -v "$cxx" >/dev/null; then row "Build and CTest, $cxx" "SKIP (not installed)"; continue; fi
  for std in 17 20; do
    run "Build and CTest, $cxx C++$std" bash -c "rm -rf build-$cxx-$std && cmake -S . -B build-$cxx-$std -DCMAKE_CXX_COMPILER=$cxx -DCMAKE_CXX_STANDARD=$std && cmake --build build-$cxx-$std && ctest --test-dir build-$cxx-$std --output-on-failure"
  done
done
run "AddressSanitizer + UBSan (g++), CTest" bash -c "rm -rf build-asan && cmake -S . -B build-asan -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all -g' && cmake --build build-asan && ctest --test-dir build-asan --output-on-failure"
if command -v valgrind >/dev/null; then
  run "Valgrind, test suite" bash -c "cd build-g++-17 && valgrind -q --error-exitcode=9 --leak-check=full ./test_kmeans ../data/digits_train.csv"
else row "Valgrind, test suite" "SKIP (not installed)"; fi
if command -v python3 >/dev/null; then
  run "Deliberate mistakes caught (tests/mutations.py)" python3 tests/mutations.py g++
else row "Deliberate mistakes caught (tests/mutations.py)" "SKIP (python3 not installed)"; fi
bench=$(build-g++-17/kmeans_bench data/digits_train.csv data/digits_start.csv 50 2>&1)

out=results-linux.md
grep -qi microsoft /proc/version 2>/dev/null && out=results-wsl.md
{
  echo "Environment: $(uname -sr), $(grep -s PRETTY_NAME /etc/os-release | cut -d'"' -f2)"
  grep -qi microsoft /proc/version 2>/dev/null && echo "Running under WSL"
  g++ --version 2>/dev/null | head -1
  clang++ --version 2>/dev/null | head -1
  printf '%s\n' "${results[@]}"
  echo
  echo "kmeans_bench (g++, Release):"
  echo "$bench"
} | tee "$out"
printf '%s\n' "${results[@]}" | grep -q FAIL && exit 1 || exit 0
