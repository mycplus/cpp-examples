// std_bench.cpp - the article's standard library benchmark: PriorityQueue<int>
// against std::priority_queue with std::greater<int>, a min-heap, and against
// the default std::priority_queue<int>, a max-heap. Each configuration inserts
// 1,000,000 priorities and extracts them all, and every figure is the median of
// five runs in milliseconds. The second part builds the same 1,000,000
// priorities with std::make_heap, the O(n) bottom-up repair, and with a push
// loop into the default std::priority_queue, the O(n log n) route. The
// extracted priorities are folded into a checksum: the custom heap and the
// std::priority_queue min run must agree on the ascending one, the default max
// run has its own descending one, so a run is reproducible even though its
// timings are not.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude src/std_bench.cpp -o std_bench
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>
#include <queue>
#include <vector>

#include "priority_queue.hpp"

namespace {

constexpr int kCount = 1000000;
constexpr int kRuns = 5;
constexpr std::uint64_t kSeed = 88172645463325252ULL;   // xorshift64 state

std::uint64_t next_rand(std::uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// A fixed-seed permutation of 0 to count - 1: every container and every run
// sees the same priorities, so the checksums are reproducible.
std::vector<int> shuffled_priorities(int count)
{
    std::vector<int> priorities(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
        priorities[static_cast<std::size_t>(i)] = i;
    std::uint64_t state = kSeed;
    for (int i = count - 1; i > 0; --i) {
        const int j =
            static_cast<int>(next_rand(state) % (static_cast<std::uint64_t>(i) + 1));
        std::swap(priorities[static_cast<std::size_t>(i)],
                  priorities[static_cast<std::size_t>(j)]);
    }
    return priorities;
}

std::uint64_t fold(std::uint64_t checksum, int priority)
{
    checksum ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(priority));
    checksum *= 1099511628211ULL;
    return checksum;
}

// Folds the extracted priorities and checks the order on the way out:
// ascending for a min-heap and descending for a max-heap, so a heap that lost
// the property fails the run instead of printing a plausible number.
struct Extraction {
    std::uint64_t checksum = 0;
    bool has_previous = false;
    int previous = 0;

    void take(int priority, bool ascending)
    {
        if (has_previous && (ascending ? priority < previous : priority > previous)) {
            std::fprintf(stderr, "extracted priorities came out of order\n");
            std::exit(EXIT_FAILURE);
        }
        has_previous = true;
        previous = priority;
        checksum = fold(checksum, priority);
    }
};

struct Result {
    double ms = 0.0;
    std::uint64_t checksum = 0;
};

Result run_custom_min(const std::vector<int>& priorities)
{
    PriorityQueue<int> queue;
    Extraction extraction;
    const auto start = std::chrono::steady_clock::now();
    for (const int priority : priorities)
        queue.push(priority);
    while (const std::optional<int> next = queue.pop())
        extraction.take(*next, true);
    const auto stop = std::chrono::steady_clock::now();
    return Result{std::chrono::duration<double, std::milli>(stop - start).count(),
                  extraction.checksum};
}

Result run_std_min(const std::vector<int>& priorities)
{
    std::priority_queue<int, std::vector<int>, std::greater<int>> queue;
    Extraction extraction;
    const auto start = std::chrono::steady_clock::now();
    for (const int priority : priorities)
        queue.push(priority);
    while (!queue.empty()) {
        extraction.take(queue.top(), true);
        queue.pop();
    }
    const auto stop = std::chrono::steady_clock::now();
    return Result{std::chrono::duration<double, std::milli>(stop - start).count(),
                  extraction.checksum};
}

Result run_std_max(const std::vector<int>& priorities)
{
    std::priority_queue<int> queue;
    Extraction extraction;
    const auto start = std::chrono::steady_clock::now();
    for (const int priority : priorities)
        queue.push(priority);
    while (!queue.empty()) {
        extraction.take(queue.top(), false);
        queue.pop();
    }
    const auto stop = std::chrono::steady_clock::now();
    return Result{std::chrono::duration<double, std::milli>(stop - start).count(),
                  extraction.checksum};
}

// Median of five runs; every run must produce the same checksum, so a container
// that silently lost a priority fails here instead of in the printed table.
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

double run_make_heap(const std::vector<int>& priorities)
{
    std::vector<int> heap = priorities;
    const auto start = std::chrono::steady_clock::now();
    std::make_heap(heap.begin(), heap.end());
    const auto stop = std::chrono::steady_clock::now();
    if (heap.front() != kCount - 1) {
        std::fprintf(stderr, "std::make_heap did not put the largest first\n");
        std::exit(EXIT_FAILURE);
    }
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

double run_push_loop(const std::vector<int>& priorities)
{
    std::priority_queue<int> heap;
    const auto start = std::chrono::steady_clock::now();
    for (const int priority : priorities)
        heap.push(priority);
    const auto stop = std::chrono::steady_clock::now();
    if (heap.top() != kCount - 1) {
        std::fprintf(stderr, "the push loop did not put the largest first\n");
        std::exit(EXIT_FAILURE);
    }
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

template <typename RunFunc>
double median_time(RunFunc run_once)
{
    std::vector<double> times;
    times.reserve(kRuns);
    for (int run = 0; run < kRuns; ++run)
        times.push_back(run_once());
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

}  // namespace

int main()
{
    const std::vector<int> priorities = shuffled_priorities(kCount);

    const Result custom_min = median_run([&priorities] {
        return run_custom_min(priorities);
    });
    const Result std_min = median_run([&priorities] {
        return run_std_min(priorities);
    });
    const Result std_max = median_run([&priorities] {
        return run_std_max(priorities);
    });
    if (custom_min.checksum != std_min.checksum) {
        std::fprintf(stderr, "the two min-heaps extracted different checksums\n");
        return EXIT_FAILURE;
    }

    const double make_heap_ms = median_time([&priorities] {
        return run_make_heap(priorities);
    });
    const double push_loop_ms = median_time([&priorities] {
        return run_push_loop(priorities);
    });

    std::printf("1,000,000 inserts + extracts, median of 5 runs (ms)\n");
    std::printf("custom min-heap              %.1f\n", custom_min.ms);
    std::printf("std::priority_queue min      %.1f\n", std_min.ms);
    std::printf("std::priority_queue max      %.1f\n", std_max.ms);
    std::printf("1,000,000 build only, median of 5 runs (ms)\n");
    std::printf("std::make_heap               %.1f\n", make_heap_ms);
    std::printf("push loop                    %.1f\n", push_loop_ms);
    std::printf("checksum min: %llu\n",
                static_cast<unsigned long long>(custom_min.checksum));
    std::printf("checksum max: %llu\n",
                static_cast<unsigned long long>(std_max.checksum));
    return EXIT_SUCCESS;
}
