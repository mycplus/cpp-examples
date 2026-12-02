// range_sum_demo.cpp - the article's ordered demo for the three range-sum
// structures. It builds all three from the values 1..8, prints a prefix sum, adds
// 10 to the value at index 2 in all three, prints the three answers and the whole
// total side by side, and prints the segment tree's height beside the Fenwick
// array's slot count. The nine printed lines are checked byte for byte against
// tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/range_sum_demo.cpp -o range_sum_demo
#include <cstdlib>
#include <iostream>
#include <vector>

#include "range_sum.hpp"

namespace {

// True when the three structures report the same sum. The demo prints "all three
// agree", so a disagreement is a bug that has to stop the run instead of being
// hidden behind the contract.
bool agree(long long prefix, long long fenwick, long long segment) noexcept
{
    return prefix == fenwick && fenwick == segment;
}

}  // namespace

int main()
{
    const std::vector<int> values = {1, 2, 3, 4, 5, 6, 7, 8};

    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    prefix.build(values);
    fenwick.build(values);
    segment.build(values);

    std::cout << "range sums: prefix array, Fenwick tree and segment tree\n";

    if (!agree(prefix.total(), fenwick.total(), segment.total())) {
        std::cerr << "the three totals disagree after the build\n";
        return EXIT_FAILURE;
    }
    std::cout << "build 1..8 -> total " << prefix.total() << '\n';
    std::cout << "prefix sum 0..4 -> " << prefix.sum(0, 4) << '\n';

    // One update, applied to all three structures so their answers can be
    // compared for the rest of the demo.
    prefix.add(2, 10);
    fenwick.add(2, 10);
    segment.add(2, 10);

    std::cout << "update index 2 by +10 -> value " << prefix.sum(2, 2) << '\n';
    std::cout << "prefix sum 0..4 -> " << prefix.sum(0, 4) << '\n';
    std::cout << "Fenwick 0..4 -> " << fenwick.sum(0, 4)
              << ", segment tree 0..4 -> " << segment.sum(0, 4) << '\n';

    const long long range = prefix.sum(2, 5);
    if (!agree(range, fenwick.sum(2, 5), segment.sum(2, 5))) {
        std::cerr << "the three sums of 2..5 disagree\n";
        return EXIT_FAILURE;
    }
    std::cout << "range sum 2..5 -> " << range << '\n';

    if (!agree(prefix.total(), fenwick.total(), segment.total())) {
        std::cerr << "the three totals disagree after the update\n";
        return EXIT_FAILURE;
    }
    std::cout << "after the update total -> " << prefix.total() << ", all three agree\n";
    std::cout << "segment tree height " << segment.height() << ", Fenwick array "
              << fenwick.slots() << " slots\n";

    return EXIT_SUCCESS;
}
