// unordered_map_bench.cpp - four int-to-int hash maps over 1,000,000 distinct
// keys: std::unordered_map with its defaults, with reserve(2'000'000), with
// max_load_factor(0.5f) and reserve(2'000'000), and the custom OpenMap<int,
// int>. Each configuration inserts every key and then looks every key up; the
// median of five runs is reported in milliseconds. Heap bytes while holding the
// entries are measured with glibc's mallinfo2(), so the program builds on Linux
// only. The checksum must agree across all four maps.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude src/unordered_map_bench.cpp -o unordered_map_bench
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <unordered_map>
#include <vector>

#include <malloc.h>

#include "open_map.hpp"

namespace {

constexpr int kEntries = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 88172645463325252ULL;   // xorshift64, as in the C programs

// The three std::unordered_map configurations, so each one can be set up
// differently even though all three are the same type.
enum class Config { plain, reserved, load_half };

std::uint64_t next_rand(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

std::size_t heap_in_use()
{
    const struct mallinfo2 info = mallinfo2();
    return info.uordblks + info.hblkhd;   // arena bytes in use + mmapped bytes
}

// 1,000,000 distinct non-negative int keys from xorshift64. A drawn value that
// repeats is redrawn; the set is the same on every run.
std::vector<int> make_keys()
{
    std::vector<int> keys;
    keys.reserve(kEntries);
    std::unordered_map<int, char> seen;
    seen.reserve(2 * static_cast<std::size_t>(kEntries));
    std::uint64_t state = kSeed;
    while (keys.size() < static_cast<std::size_t>(kEntries)) {
        const int key = static_cast<int>(next_rand(state) & 0x7fffffffU);
        if (seen.emplace(key, 1).second)
            keys.push_back(key);
    }
    return keys;
}

struct Result {
    double ms = 0.0;
    std::uint64_t checksum = 0;
    std::size_t buckets = 0;        // std::unordered_map only
    double load = 0.0;              // std::unordered_map only
    std::size_t capacity = 0;       // OpenMap only
    std::size_t max_probe = 0;      // OpenMap only
};

template <Config C>
void prepare(std::unordered_map<int, int>& map)
{
    if constexpr (C == Config::reserved) {
        map.reserve(2 * static_cast<std::size_t>(kEntries));
    } else if constexpr (C == Config::load_half) {
        map.max_load_factor(0.5f);
        map.reserve(2 * static_cast<std::size_t>(kEntries));
    } else {
        (void)map;   // the default configuration keeps the default policy
    }
}

// One timed run of one std::unordered_map configuration: insert every key,
// then look every key up.
template <Config C>
Result run_std_once(const std::vector<int>& keys)
{
    std::unordered_map<int, int> map;
    prepare<C>(map);
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const int key : keys)
        map[key] = key;
    for (const int key : keys) {
        const auto it = map.find(key);
        if (it == map.end()) {
            std::fprintf(stderr, "std::unordered_map lost key %d\n", key);
            std::exit(EXIT_FAILURE);
        }
        checksum += static_cast<std::uint64_t>(static_cast<std::uint32_t>(it->second));
    }
    const auto stop = std::chrono::steady_clock::now();
    Result result;
    result.ms = std::chrono::duration<double, std::milli>(stop - start).count();
    result.checksum = checksum;
    result.buckets = map.bucket_count();
    result.load = static_cast<double>(map.load_factor());
    return result;
}

// One timed run of the custom map, with the same insert-then-lookup workload.
Result run_custom_once(const std::vector<int>& keys)
{
    OpenMap<int, int> map;
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const int key : keys)
        map.put(key, key);
    for (const int key : keys) {
        const std::optional<int> value = map.get(key);
        if (!value) {
            std::fprintf(stderr, "custom map lost key %d\n", key);
            std::exit(EXIT_FAILURE);
        }
        checksum += static_cast<std::uint64_t>(static_cast<std::uint32_t>(*value));
    }
    const auto stop = std::chrono::steady_clock::now();
    Result result;
    result.ms = std::chrono::duration<double, std::milli>(stop - start).count();
    result.checksum = checksum;
    result.capacity = map.capacity();
    result.max_probe = map.max_probe();
    return result;
}

// Median of five runs, keeping the checksum and the structural figures from the
// first run. The checksum of every run must agree.
template <typename RunFunc>
Result median_run(RunFunc run_once)
{
    std::vector<double> times;
    times.reserve(kRuns);
    Result first;
    for (int run = 0; run < kRuns; ++run) {
        const Result result = run_once();
        if (run == 0)
            first = result;
        else if (result.checksum != first.checksum) {
            std::fprintf(stderr, "checksum changed between runs of one map\n");
            std::exit(EXIT_FAILURE);
        }
        times.push_back(result.ms);
    }
    std::sort(times.begin(), times.end());
    first.ms = times[times.size() / 2];
    return first;
}

std::size_t heap_holding_default(const std::vector<int>& keys)
{
    const std::size_t before = heap_in_use();
    std::size_t held = 0;
    {
        std::unordered_map<int, int> map;
        for (const int key : keys)
            map[key] = key;
        held = heap_in_use();
    }
    return held - before;
}

std::size_t heap_holding_custom(const std::vector<int>& keys)
{
    const std::size_t before = heap_in_use();
    std::size_t held = 0;
    {
        OpenMap<int, int> map;
        for (const int key : keys)
            map.put(key, key);
        held = heap_in_use();
    }
    return held - before;
}

}  // namespace

int main()
{
    const std::vector<int> keys = make_keys();

    const std::size_t default_heap = heap_holding_default(keys);
    const std::size_t custom_heap = heap_holding_custom(keys);

    const Result default_result =
        median_run([&keys] { return run_std_once<Config::plain>(keys); });
    const Result reserved_result =
        median_run([&keys] { return run_std_once<Config::reserved>(keys); });
    const Result low_load_result =
        median_run([&keys] { return run_std_once<Config::load_half>(keys); });
    const Result custom_result =
        median_run([&keys] { return run_custom_once(keys); });

    if (default_result.checksum != reserved_result.checksum ||
        default_result.checksum != low_load_result.checksum ||
        default_result.checksum != custom_result.checksum) {
        std::fprintf(stderr, "checksum mismatch across the four maps\n");
        return EXIT_FAILURE;
    }

    std::printf("1,000,000 inserts + lookups, median of 5 runs (ms)\n");
    std::printf("%-31s%.1f  buckets %zu  load %.2f\n",
                "std::unordered_map, default", default_result.ms,
                default_result.buckets, default_result.load);
    std::printf("%-31s%.1f  buckets %zu  load %.2f\n",
                "std::unordered_map, reserved", reserved_result.ms,
                reserved_result.buckets, reserved_result.load);
    std::printf("%-31s%.1f  buckets %zu  load %.2f\n",
                "std::unordered_map, load 0.5", low_load_result.ms,
                low_load_result.buckets, low_load_result.load);
    std::printf("%-31s%.1f  capacity %zu  max_probe %zu\n",
                "custom open addressing", custom_result.ms,
                custom_result.capacity, custom_result.max_probe);
    std::printf("heap while holding 1,000,000 entries (bytes)\n");
    std::printf("std::unordered_map  %zu\n", default_heap);
    std::printf("custom open addressing  %zu\n", custom_heap);
    std::printf("checksum: %llu\n",
                static_cast<unsigned long long>(default_result.checksum));
    return EXIT_SUCCESS;
}
