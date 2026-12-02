// workload_experiment.cpp - the article's timed mixed workload. It builds the
// same deterministic array in all three structures, runs the same M operations
// against each one, times the build once and the whole workload once per
// structure with a monotonic clock, and prints the table from brief section 5.
// The three query checksums must agree, and every structure's final total is
// checked against a plain array model; the program exits non-zero otherwise.
//
// Deterministic input, shared with the Python version:
//   state = 88172645463325252 (uint64)
//   next(): state ^= state << 13; state ^= state >> 7; state ^= state << 17
//           (uint64 wraparound), return state
//   The first N draws fill the values: values[i] = next() % 1000 + 1 (1..1000).
//   The next draws form the M operations, two draws each, in step order:
//     step % 10 == 0  update: index = next() % N, delta = next() % 1000 + 1
//     otherwise       query:  a = next() % N, b = next() % N,
//                             left = min(a, b), right = max(a, b)
//   so M = 20,000 gives 2,000 updates and 18,000 inclusive range sums. The same
//   operations are replayed against every structure, each built from a fresh
//   copy of the values, so the only difference between the rows is the data
//   structure. The checksum is the sum of every query result.
//
// ops_per_second is M divided by the measured workload time in seconds,
// truncated to an integer; milliseconds are printed with three decimals.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/workload_experiment.cpp -o workload_experiment
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

#include "range_sum.hpp"

namespace {

// Fixed seed shared with the Python version, and the article's sizes.
constexpr std::uint64_t kSeed = 88172645463325252ULL;
constexpr std::size_t kValues = 100000;
constexpr std::size_t kOperations = 20000;
constexpr std::size_t kUpdateEvery = 10;   // step % kUpdateEvery == 0 is an update
constexpr int kValueRange = 1000;

std::uint64_t next_random(std::uint64_t& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// One workload step. Only the fields its kind needs are filled in.
struct Operation {
    bool update;
    std::size_t index;
    long long delta;
    std::size_t left;
    std::size_t right;
};

std::vector<int> make_values(std::uint64_t& state)
{
    std::vector<int> values(kValues);
    for (std::size_t i = 0; i < kValues; ++i)
        values[i] = static_cast<int>(next_random(state) % static_cast<std::uint64_t>(kValueRange)) + 1;
    return values;
}

std::vector<Operation> make_operations(std::uint64_t& state)
{
    std::vector<Operation> operations;
    operations.reserve(kOperations);
    for (std::size_t step = 0; step < kOperations; ++step) {
        Operation operation{false, 0, 0, 0, 0};
        if (step % kUpdateEvery == 0) {
            operation.update = true;
            operation.index = static_cast<std::size_t>(next_random(state) % kValues);
            operation.delta = static_cast<long long>(
                                  next_random(state) % static_cast<std::uint64_t>(kValueRange)) +
                              1;
        } else {
            const std::size_t a = static_cast<std::size_t>(next_random(state) % kValues);
            const std::size_t b = static_cast<std::size_t>(next_random(state) % kValues);
            operation.left = a < b ? a : b;
            operation.right = a < b ? b : a;
        }
        operations.push_back(operation);
    }
    return operations;
}

// One row of the table plus the fields the checks read.
struct Measurement {
    const char* name;
    double build_ms;
    double workload_ms;
    long long checksum;
    long long total;
};

// Build once, then run the whole workload once, timing both with the monotonic
// steady clock. The structure type is a template parameter, so the three rows
// share this measurement code.
template <typename Structure>
Measurement measure(const char* name, const std::vector<int>& values,
                    const std::vector<Operation>& operations)
{
    Structure structure;
    const auto build_start = std::chrono::steady_clock::now();
    structure.build(values);
    const auto build_stop = std::chrono::steady_clock::now();

    long long checksum = 0;
    const auto workload_start = std::chrono::steady_clock::now();
    for (const Operation& operation : operations) {
        if (operation.update)
            structure.add(operation.index, operation.delta);
        else
            checksum += structure.sum(operation.left, operation.right);
    }
    const auto workload_stop = std::chrono::steady_clock::now();

    const double build_ms =
        std::chrono::duration<double, std::milli>(build_stop - build_start).count();
    const double workload_ms =
        std::chrono::duration<double, std::milli>(workload_stop - workload_start).count();
    return Measurement{name, build_ms, workload_ms, checksum, structure.total()};
}

// The exact header of brief section 5: a width-17 name, width-10 build_ms,
// width-13 workload_ms, width-16 ops_per_second and an unpadded checksum.
void print_header()
{
    std::cout << std::left << std::setw(17) << "structure" << std::setw(10) << "build_ms"
              << std::setw(13) << "workload_ms" << std::setw(16) << "ops_per_second"
              << "checksum\n";
}

void print_row(const Measurement& row)
{
    const double workload_seconds = row.workload_ms / 1000.0;
    const long long ops_per_second =
        static_cast<long long>(static_cast<double>(kOperations) / workload_seconds);
    std::cout << std::left << std::setw(17) << row.name << std::fixed << std::setprecision(3)
              << std::setw(10) << row.build_ms << std::setw(13) << row.workload_ms
              << std::setprecision(0) << std::setw(16) << ops_per_second << row.checksum
              << '\n';
}

}  // namespace

int main()
{
    // One generator state fills the values, then the operations: the workload
    // stream is identical for all three structures because it is generated once
    // and replayed.
    std::uint64_t state = kSeed;
    const std::vector<int> values = make_values(state);
    const std::vector<Operation> operations = make_operations(state);

    const std::size_t updates = (kOperations + kUpdateEvery - 1) / kUpdateEvery;
    const std::size_t queries = kOperations - updates;

    const Measurement prefix = measure<PrefixArray>("prefix rebuild", values, operations);
    const Measurement fenwick = measure<Fenwick>("Fenwick", values, operations);
    const Measurement segment = measure<SegmentTree>("segment tree", values, operations);

    std::cout << "mixed workload: N=" << kValues << " M=" << kOperations
              << " updates=" << updates << " queries=" << queries << '\n';
    print_header();
    print_row(prefix);
    print_row(fenwick);
    print_row(segment);

    bool ok = true;
    if (!(prefix.checksum == fenwick.checksum && fenwick.checksum == segment.checksum)) {
        std::cerr << "the three query checksums disagree: " << prefix.checksum << ", "
                  << fenwick.checksum << ", " << segment.checksum << '\n';
        ok = false;
    }

    // A fourth, plain array model checks the final total, so an update that all
    // three structures happened to miss would still be caught.
    std::vector<long long> model(values.begin(), values.end());
    for (const Operation& operation : operations) {
        if (operation.update)
            model[operation.index] += operation.delta;
    }
    long long model_total = 0;
    for (const long long value : model)
        model_total += value;
    if (prefix.total != model_total || fenwick.total != model_total ||
        segment.total != model_total) {
        std::cerr << "the final totals disagree with the plain array model: "
                  << prefix.total << ", " << fenwick.total << ", " << segment.total << " against "
                  << model_total << '\n';
        ok = false;
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
