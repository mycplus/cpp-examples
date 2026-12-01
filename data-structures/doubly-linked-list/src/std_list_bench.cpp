// std_list_bench.cpp - the custom sentinel list against std::list and std::deque:
// 1,000,000 push_back, a forward sum and 1,000,000 pop_front, median of five
// runs. Each run starts from a fixed seed and the values are summed in the order
// both walks read them, so the checksum is reproducible and all three containers
// must agree on it.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude src/std_list_bench.cpp -o std_list_bench
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <list>
#include <vector>

#include "circular_list.hpp"

namespace {

constexpr std::size_t kValues = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 88172645463325252ULL;

std::uint64_t next_rand(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

struct RunResult {
    double milliseconds = 0.0;
    std::uint64_t checksum = 0;
};

// One timed run: fill the container from the seed, sum the values in forward
// order, then pop every value from the front. The forward sum and the pop sum
// read the same values in the same order, so the checksum depends on the seed
// only, not on the container.
template <typename List>
RunResult run_once(std::uint64_t seed)
{
    List list;
    std::uint64_t state = seed;
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t index = 0; index < kValues; ++index) {
        const int value = static_cast<int>(next_rand(state) % 1000001ULL) - 500000;
        list.push_back(value);
        checksum += static_cast<std::uint32_t>(value);
    }
    for (const int value : list)
        checksum += static_cast<std::uint32_t>(value);
    for (std::size_t index = 0; index < kValues; ++index) {
        checksum += static_cast<std::uint32_t>(list.front());
        list.pop_front();
    }
    const auto stop = std::chrono::steady_clock::now();
    const std::chrono::duration<double, std::milli> elapsed = stop - start;
    return RunResult{elapsed.count(), checksum};
}

// Five runs, the median time and the five run checksums combined with XOR, which
// is the same for every container that produces the same values.
template <typename List>
RunResult median_of_runs()
{
    std::vector<double> times;
    times.reserve(kRuns);
    std::uint64_t checksum = 0;
    for (int run = 0; run < kRuns; ++run) {
        const RunResult result =
            run_once<List>(kSeed + static_cast<std::uint64_t>(run));
        times.push_back(result.milliseconds);
        checksum ^= result.checksum;
    }
    std::sort(times.begin(), times.end());
    return RunResult{times[times.size() / 2], checksum};
}

}  // namespace

int main()
{
    const RunResult custom = median_of_runs<CircularList<int>>();
    const RunResult standard_list = median_of_runs<std::list<int>>();
    const RunResult deque = median_of_runs<std::deque<int>>();

    std::printf(
        "1,000,000 push_back + forward sum + pop_front, median of 5 runs (ms)\n");
    std::printf("%-20s  %.1f\n", "custom sentinel list", custom.milliseconds);
    std::printf("%-20s  %.1f\n", "std::list", standard_list.milliseconds);
    std::printf("%-20s  %.1f\n", "std::deque", deque.milliseconds);
    std::printf("checksum: %llu\n",
                static_cast<unsigned long long>(custom.checksum));

    if (custom.checksum != standard_list.checksum ||
        custom.checksum != deque.checksum) {
        std::fprintf(stderr,
                     "checksum mismatch: custom %llu, std::list %llu, std::deque %llu\n",
                     static_cast<unsigned long long>(custom.checksum),
                     static_cast<unsigned long long>(standard_list.checksum),
                     static_cast<unsigned long long>(deque.checksum));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
