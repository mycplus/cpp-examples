// level_experiment.cpp - the article's level distribution table.
//
// It inserts the keys 0..N-1 into an empty skip list with the generator and seed
// from skip_list.hpp (xorshift64, seed 88172645463325252, promotion probability
// 1/4 per extra level) and counts, for k = 1..12, how many nodes have a
// generated level of at least k. The table prints the measured fraction
// nodes / N and the theoretical promotion probability p^(k-1) = 0.25^(k-1) with
// six decimals, so the measured column can be read against the theory column
// directly.
//
// Every per-node level comes from one generator draw per insert, so the table
// is deterministic: the C companion prints the same bytes. The program checks
// that every key was inserted and that the counts are non-increasing, and exits
// non-zero otherwise.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/level_experiment.cpp -o level_experiment
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>

#include "skip_list.hpp"

namespace {

constexpr std::size_t kNodes = 100000;   // keys 0..N-1, one insert each
constexpr int kReportedLevels = 12;      // rows k = 1..12
constexpr double kPromotion = 0.25;      // p, the Redis promotion probability

}  // namespace

int main()
{
    SkipList list;
    for (std::size_t key = 0; key < kNodes; ++key)
        list.insert(static_cast<int>(key));

    bool ok = true;
    if (list.size() != kNodes) {
        std::cerr << "the level experiment inserted " << list.size() << " keys, expected "
                  << kNodes << '\n';
        ok = false;
    }

    const auto counts = list.level_counts();
    for (int level = 2; level <= SkipList::kMaxLevel; ++level) {
        if (counts[level - 1] > counts[level - 2]) {
            std::cerr << "the level counts are not non-increasing at level " << level << '\n';
            ok = false;
            break;
        }
    }

    std::cout << "level distribution: N=" << kNodes << ", p=0.25, max level "
              << SkipList::kMaxLevel << '\n';
    std::cout << "level  nodes    measured  theory\n";

    for (int level = 1; level <= kReportedLevels; ++level) {
        const std::size_t nodes = counts[level - 1];
        const double measured = static_cast<double>(nodes) / static_cast<double>(kNodes);
        const double theory = std::pow(kPromotion, static_cast<double>(level - 1));
        std::cout << std::left << std::setw(7) << level << std::setw(9) << nodes << std::fixed
                  << std::setprecision(6) << std::setw(10) << measured << theory << '\n';
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
