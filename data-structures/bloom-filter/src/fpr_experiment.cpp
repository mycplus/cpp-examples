// fpr_experiment.cpp - the article's false-positive table.
//
// It inserts the keys 0..N-1 into a fresh filter and queries the absent keys
// 1,000,000..1,099,999 for N = Q = 100,000, then prints the measured
// false-positive rate, the theoretical (1 - e^(-k n / m))^k rate and their
// ratio. The rows are bits-per-key 4, 8, 12 and 16 with k = round(bits per key
// * ln 2) = 3, 6, 8 and 11, then bits-per-key 8 with k = 1..8, the sweep that
// shows the cost of too few hashes and of too many: the rate falls to the
// optimum near k = 5.545 and rises again at k = 7 and k = 8.
//
// Every row builds a new filter, so the measured rate is the rate of a filter
// with exactly n inserts. Integer hashing and integer counters make every
// number deterministic, and the C companion prints the same bytes. The program
// exits non-zero when the derived k values, a no-false-negative scan, a
// measured rate outside its sanity band, a repeated row or the fall and rise of
// the k sweep disagrees.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/fpr_experiment.cpp -o fpr_experiment
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>

#include "bloom_filter.hpp"

namespace {

constexpr std::size_t kInserted = 100000;      // keys 0..N-1
constexpr std::size_t kQueries = 100000;       // absent keys 1,000,000..
constexpr std::size_t kFirstAbsentKey = 1000000;

struct Row {
    std::size_t bits_per_key;
    std::size_t hashes;
};

// Brief section 5: the four bits-per-key rows with the derived k, then the
// bits-per-key 8 sweep with k = 1..8. The 8/6 row appears twice, once in the
// size block and once as the sixth sweep row, so a repeated row also checks the
// run is deterministic.
constexpr Row kRows[] = {
    {4, 3},  {8, 6},  {12, 8}, {16, 11},
    {8, 1},  {8, 2},  {8, 3},  {8, 4},  {8, 5},  {8, 6},  {8, 7},  {8, 8},
};

// round(bits per key * ln 2): 3, 6, 8 and 11 for the four sizes.
std::size_t optimal_hashes(std::size_t bits_per_key)
{
    return static_cast<std::size_t>(
        std::lround(static_cast<double>(bits_per_key) * std::log(2.0)));
}

// (1 - e^(-k n / m))^k, the textbook Bloom filter false-positive rate. The
// expression order matches the C companion so the printed doubles agree.
double theory_rate(std::size_t bits_per_key, std::size_t hashes)
{
    const double bits = static_cast<double>(bits_per_key) * static_cast<double>(kInserted);
    return std::pow(1.0 - std::exp(-(static_cast<double>(hashes) * static_cast<double>(kInserted)) /
                                   bits),
                    static_cast<double>(hashes));
}

std::size_t count_false_positives(const BloomFilter& filter)
{
    std::size_t false_positives = 0;
    for (std::size_t query = 0; query < kQueries; ++query) {
        if (filter.contains(static_cast<int>(kFirstAbsentKey + query)))
            ++false_positives;
    }
    return false_positives;
}

}  // namespace

int main()
{
    bool ok = true;
    if (optimal_hashes(4) != 3 || optimal_hashes(8) != 6 || optimal_hashes(12) != 8 ||
        optimal_hashes(16) != 11) {
        std::cerr << "the derived hash counts are not 3, 6, 8 and 11\n";
        ok = false;
    }

    std::cout << "false positives: N=" << kInserted << " inserted, Q=" << kQueries
              << " absent queries\n";
    std::cout << std::left << std::setw(10) << "bits/key" << std::setw(4) << "k" << std::setw(10)
              << "measured" << std::setw(10) << "theory" << "ratio\n";

    std::size_t previous_false_positives = 0;
    bool have_previous = false;
    std::size_t sweep_first = 0;
    std::size_t sweep_last = 0;
    for (const Row& row : kRows) {
        const std::size_t bits = row.bits_per_key * kInserted;
        BloomFilter filter(bits, row.hashes);
        for (std::size_t key = 0; key < kInserted; ++key)
            filter.insert(static_cast<int>(key));

        // A Bloom filter must never report a false negative for an inserted key.
        for (std::size_t key = 0; key < kInserted; ++key) {
            if (!filter.contains(static_cast<int>(key))) {
                std::cerr << "false negative for inserted key " << key << " at " << row.bits_per_key
                          << " bits/key and " << row.hashes << " hashes\n";
                ok = false;
                break;
            }
        }

        const std::size_t false_positives = count_false_positives(filter);
        const double measured =
            static_cast<double>(false_positives) / static_cast<double>(kQueries);
        const double theory = theory_rate(row.bits_per_key, row.hashes);
        const double ratio = measured / theory;
        if (!(ratio > 0.5 && ratio < 2.0)) {
            std::cerr << "measured/theory ratio " << ratio << " is outside the sanity band at "
                      << row.bits_per_key << " bits/key and " << row.hashes << " hashes\n";
            ok = false;
        }

        // The 8/6 row appears in the size block and again in the sweep, so its
        // count must repeat, and the sweep must fall to the optimum and rise
        // again past k = 6.
        if (row.bits_per_key == 8 && row.hashes == 6) {
            if (have_previous && false_positives != previous_false_positives) {
                std::cerr << "the repeated 8/6 row measured " << false_positives << " false positives, not "
                          << previous_false_positives << '\n';
                ok = false;
            }
            previous_false_positives = false_positives;
            have_previous = true;
        }
        if (row.bits_per_key == 8 && row.hashes == 1)
            sweep_first = false_positives;
        if (row.bits_per_key == 8 && row.hashes == 8)
            sweep_last = false_positives;

        std::cout << std::left << std::setw(10) << row.bits_per_key << std::setw(4) << row.hashes
                  << std::setw(10) << std::fixed << std::setprecision(6) << measured
                  << std::setw(10) << theory << std::setprecision(3) << ratio << '\n';
    }

    if (have_previous && !(sweep_first > sweep_last && sweep_last > previous_false_positives)) {
        std::cerr << "the k sweep does not fall to the optimum and rise again past k = 6\n";
        ok = false;
    }

    if (!ok)
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
