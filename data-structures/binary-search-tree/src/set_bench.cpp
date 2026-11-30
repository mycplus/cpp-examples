// set_bench.cpp - BinarySearchTree<int> against std::set<int> on two insertion
// orders: 100,000 distinct random keys, then 10,000 keys inserted in ascending
// order. Each configuration inserts every key and then looks up every key, and
// the median of five runs is reported in milliseconds. The ascending order
// makes the custom tree a chain, which is the degeneration cost the article
// measures. The checksum folds both workloads; the containers must agree on
// each workload and on the folded value printed at the end.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude src/set_bench.cpp -o set_bench
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>

#include "binary_search_tree.hpp"

namespace {

constexpr int kRandomKeys = 100000;
constexpr int kSortedKeys = 10000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 88172645463325252ULL;   // xorshift64 state

std::uint64_t next_rand(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// A fixed-seed permutation of 0 to count - 1: both containers see the same
// insertion and lookup order on every run.
std::vector<int> shuffled_keys(int count)
{
    std::vector<int> keys(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
        keys[static_cast<std::size_t>(i)] = i;
    std::uint64_t state = kSeed;
    for (int i = count - 1; i > 0; --i) {
        const int j =
            static_cast<int>(next_rand(state) % (static_cast<std::uint64_t>(i) + 1));
        std::swap(keys[static_cast<std::size_t>(i)],
                  keys[static_cast<std::size_t>(j)]);
    }
    return keys;
}

std::vector<int> ascending_keys(int count)
{
    std::vector<int> keys(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
        keys[static_cast<std::size_t>(i)] = i;
    return keys;
}

// One lookup contributes to the checksum; a failed lookup ends the program.
std::uint64_t fold(std::uint64_t checksum, int key)
{
    checksum ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(key));
    checksum *= 1099511628211ULL;
    return checksum;
}

struct Result {
    double ms = 0.0;
    std::uint64_t checksum = 0;
};

Result run_custom_once(const std::vector<int>& keys)
{
    BinarySearchTree<int> tree;
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const int key : keys)
        tree.insert(key);
    for (const int key : keys) {
        if (!tree.contains(key)) {
            std::fprintf(stderr, "custom tree lost key %d\n", key);
            std::exit(EXIT_FAILURE);
        }
        checksum = fold(checksum, key);
    }
    const auto stop = std::chrono::steady_clock::now();
    return Result{std::chrono::duration<double, std::milli>(stop - start).count(),
                  checksum};
}

Result run_std_once(const std::vector<int>& keys)
{
    std::set<int> keys_set;
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const int key : keys)
        keys_set.insert(key);
    for (const int key : keys) {
        if (keys_set.find(key) == keys_set.end()) {
            std::fprintf(stderr, "std::set lost key %d\n", key);
            std::exit(EXIT_FAILURE);
        }
        checksum = fold(checksum, key);
    }
    const auto stop = std::chrono::steady_clock::now();
    return Result{std::chrono::duration<double, std::milli>(stop - start).count(),
                  checksum};
}

// Median of five runs; every run must produce the same checksum, so a lookup
// that silently missed a key fails here.
template <typename RunFunc>
Result median_run(RunFunc run_once)
{
    std::vector<double> times;
    times.reserve(kRuns);
    Result first;
    for (int run = 0; run < kRuns; ++run) {
        const Result result = run_once();
        if (run == 0) {
            first = result;
        } else if (result.checksum != first.checksum) {
            std::fprintf(stderr, "checksum changed between runs\n");
            std::exit(EXIT_FAILURE);
        }
        times.push_back(result.ms);
    }
    std::sort(times.begin(), times.end());
    first.ms = times[times.size() / 2];
    return first;
}

// One number from the two workload checksums, which the two containers must
// agree on separately.
std::uint64_t fold_checksums(std::uint64_t first, std::uint64_t second)
{
    first ^= second + 0x9e3779b97f4a7c15ULL + (first << 6) + (first >> 2);
    return first;
}

}  // namespace

int main()
{
    const std::vector<int> random_keys = shuffled_keys(kRandomKeys);
    const std::vector<int> sorted_keys = ascending_keys(kSortedKeys);

    const Result custom_random = median_run([&random_keys] {
        return run_custom_once(random_keys);
    });
    const Result std_random = median_run([&random_keys] {
        return run_std_once(random_keys);
    });
    const Result custom_sorted = median_run([&sorted_keys] {
        return run_custom_once(sorted_keys);
    });
    const Result std_sorted = median_run([&sorted_keys] {
        return run_std_once(sorted_keys);
    });

    if (custom_random.checksum != std_random.checksum ||
        custom_sorted.checksum != std_sorted.checksum) {
        std::fprintf(stderr, "checksum mismatch between the containers\n");
        return EXIT_FAILURE;
    }
    const std::uint64_t checksum =
        fold_checksums(custom_random.checksum, custom_sorted.checksum);

    std::printf("100,000 random inserts + lookups, median of 5 runs (ms)\n");
    std::printf("custom BST  %.1f\n", custom_random.ms);
    std::printf("std::set    %.1f\n", std_random.ms);
    std::printf("10,000 sorted inserts + lookups, median of 5 runs (ms)\n");
    std::printf("custom BST  %.1f\n", custom_sorted.ms);
    std::printf("std::set    %.1f\n", std_sorted.ms);
    std::printf("checksum: %llu\n",
                static_cast<unsigned long long>(checksum));
    return EXIT_SUCCESS;
}
