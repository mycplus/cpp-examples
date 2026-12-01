// map_compare.cpp - counts key comparisons inside std::map and inside the
// article's RedBlackTree for the same sorted insertion and the same lookups.
//
// For N = 100, 1,000, 10,000 and 100,000 the program inserts the keys 1..N in
// ascending order into std::map<int, bool, CountingLess>, where CountingLess
// counts every comparator call, then looks up every key with find(). The same
// insertion and lookup runs through RedBlackTree, whose comparisons() counter
// records one three-way key comparison per node visited, the same unit as one
// comparator call. The build columns are the raw totals for the N inserts; the
// lookup columns are the totals for one lookup of every key divided by N, so
// they are average comparisons per successful search, printed with two
// decimals.
//
// Both containers are red-black trees, so the columns should be close. The
// std::map numbers are the real libstdc++ comparator calls: libstdc++ adds one
// equivalence comparison after the search in the unique-insert path and its
// find() is a lower_bound walk with a closing comparison, so the library
// container spends a few comparisons more than the explicit tree. The
// difference is the container's, not the tree's.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/map_compare.cpp -o map_compare
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <utility>

#include "red_black_tree.hpp"

namespace {

// A std::map comparator that records every call. std::map stores the comparator
// by value, so the counter lives outside and the comparator holds its address.
struct CountingLess {
    long long* comparisons = nullptr;

    bool operator()(int lhs, int rhs) const noexcept
    {
        ++*comparisons;
        return lhs < rhs;
    }
};

}  // namespace

int main()
{
    const int sizes[] = {100, 1000, 10000, 100000};
    bool ok = true;

    std::cout << "std::map and the red-black tree, sorted insertion, lookup comparisons\n";
    std::cout << std::left << std::setw(9) << "N" << std::setw(15) << "map_build_cmp"
              << std::setw(16) << "map_lookup_cmp" << std::setw(14) << "rb_build_cmp"
              << "rb_lookup_cmp" << '\n';

    for (const int n : sizes) {
        // Build both trees from the ascending keys 1..N.
        long long map_comparisons = 0;
        std::map<int, bool, CountingLess> map(CountingLess{&map_comparisons});
        for (int key = 1; key <= n; ++key)
            map.insert(std::pair<int, bool>(key, true));
        const long long map_build = map_comparisons;

        RedBlackTree tree;
        for (int key = 1; key <= n; ++key)
            tree.insert(key);
        const long long rb_build = tree.comparisons();

        // One successful lookup of every key, counted separately.
        map_comparisons = 0;
        for (int key = 1; key <= n; ++key) {
            if (map.find(key) == map.end()) {
                std::cerr << "N=" << n << ": std::map lost key " << key << '\n';
                ok = false;
            }
        }
        const long long map_lookup = map_comparisons;

        tree.reset_comparisons();
        for (int key = 1; key <= n; ++key) {
            if (!tree.contains(key)) {
                std::cerr << "N=" << n << ": the red-black tree lost key " << key << '\n';
                ok = false;
            }
        }
        const long long rb_lookup = tree.comparisons();

        const double divisor = static_cast<double>(n);
        const double map_average = static_cast<double>(map_lookup) / divisor;
        const double rb_average = static_cast<double>(rb_lookup) / divisor;

        std::cout << std::left << std::setw(9) << n << std::setw(15) << map_build
                  << std::fixed << std::setprecision(2) << std::setw(16) << map_average
                  << std::setw(14) << rb_build << rb_average << '\n';
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
