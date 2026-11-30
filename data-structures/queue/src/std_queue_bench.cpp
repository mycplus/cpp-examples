// std_queue_bench.cpp - std::queue<int> over std::deque<int> and std::list<int>.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -pedantic src/std_queue_bench.cpp -o std_queue_bench
//
// Five timed runs of 5,000,000 push and pop pairs per backend, median reported.
// Heap bytes are measured with glibc's mallinfo2(), so the program builds on
// Linux only; the figures belong to glibc's allocator, not to the standard.
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <list>
#include <queue>
#include <vector>

#include <malloc.h>

namespace {

constexpr int kPairs = 5'000'000;
constexpr int kRuns = 5;
constexpr int kHeld = 1'000'000;
constexpr std::uint64_t kSeed = 88172645463325252ULL;   // xorshift64, as in the C programs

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

template <typename Container>
double run_ms(std::uint64_t seed, std::uint64_t& checksum)
{
    std::queue<int, Container> q;
    std::uint64_t state = seed;
    std::uint64_t sum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kPairs; ++i) {
        q.push(static_cast<int>(next_rand(state) % 1000001) - 500000);
        sum += static_cast<std::uint32_t>(q.front());
        q.pop();
    }
    const auto stop = std::chrono::steady_clock::now();
    checksum = sum;
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

template <typename Container>
double median_ms(std::uint64_t& checksum)
{
    std::vector<double> times;
    checksum = 0;
    for (int run = 0; run < kRuns; ++run) {
        std::uint64_t run_checksum = 0;
        times.push_back(run_ms<Container>(
            kSeed + static_cast<std::uint64_t>(run), run_checksum));
        checksum ^= run_checksum;   // same for both backends
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

template <typename Container>
std::size_t heap_holding(int count)
{
    const std::size_t before = heap_in_use();
    std::size_t held = 0;
    {
        std::queue<int, Container> q;
        for (int i = 0; i < count; ++i)
            q.push(i);
        held = heap_in_use() - before;
    }
    return held;
}

}  // namespace

int main()
{
    const std::size_t deque_bytes = heap_holding<std::deque<int>>(kHeld);
    const std::size_t list_bytes = heap_holding<std::list<int>>(kHeld);

    std::uint64_t deque_checksum = 0;
    std::uint64_t list_checksum = 0;
    const double deque_ms = median_ms<std::deque<int>>(deque_checksum);
    const double list_ms = median_ms<std::list<int>>(list_checksum);

    std::printf("std::queue<int>, 5,000,000 push + pop pairs, median of 5 runs (ms)\n");
    std::printf("deque backend  %.1f\n", deque_ms);
    std::printf("list backend   %.1f\n", list_ms);
    std::printf("heap while holding 1,000,000 ints (bytes)\n");
    std::printf("deque backend  %zu\n", deque_bytes);
    std::printf("list backend   %zu\n", list_bytes);
    if (deque_checksum != list_checksum) {
        std::fprintf(stderr, "checksum mismatch: deque %llu, list %llu\n",
                     static_cast<unsigned long long>(deque_checksum),
                     static_cast<unsigned long long>(list_checksum));
        return EXIT_FAILURE;
    }
    std::printf("checksum: %llu\n",
                static_cast<unsigned long long>(deque_checksum));
    return EXIT_SUCCESS;
}
