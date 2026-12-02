// fenwick_wrong_lowbit.cpp - DO NOT COPY. This program keeps one bug from the
// Fenwick tree: the low bit is computed as i & (i - 1), which clears the lowest
// set bit instead of isolating it (the correct expression is i & -i). The update
// walk then visits the wrong nodes, so an update lands inside ranges it does not
// belong to and misses ranges it does belong to. The program builds the tree
// correctly, applies the same two updates (+10 at index 2 and +10 at index 6) with
// the correct walk and with the wrong one, and prints both sums for two ranges.
//
// The two update indices are even, so the broken 1-based walk starts on an odd
// node: i & (i - 1) is then i - 1 and the walk always moves. A power-of-two node
// would make the step zero and the loop would never end, which is the same bug's
// hung version. This program only needs deterministic wrong numbers, so it picks
// the two indices that walk and stop.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/fenwick_wrong_lowbit.cpp -o fenwick_wrong_lowbit
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr std::size_t kCount = 8;

// The low bit of a 1-indexed tree position, normally written i & -i. For an
// unsigned type the two's complement negation is 0 - i, so the bits are the same
// and MSVC /W4 does not warn about a unary minus applied to an unsigned value.
[[nodiscard]] constexpr std::size_t low_bit(std::size_t i) noexcept
{
    return i & (0 - i);
}

// Correct update walk: i += i & -i.
void add_correct(std::vector<long long>& tree, std::size_t index, long long delta)
{
    for (std::size_t i = index + 1; i < tree.size(); i += low_bit(i))
        tree[i] += delta;
}

// Broken update walk: i += i & (i - 1). The increment clears the low bit, so the
// visited nodes are the wrong ones.
void add_broken(std::vector<long long>& tree, std::size_t index, long long delta)
{
    for (std::size_t i = index + 1; i < tree.size(); i += i & (i - 1))
        tree[i] += delta;
}

// Correct query walk: i -= i & -i. The query walk is not the bug, so both trees
// use it; only the stored nodes differ.
long long prefix_sum(const std::vector<long long>& tree, std::size_t count)
{
    long long result = 0;
    for (std::size_t i = count; i > 0; i -= low_bit(i))
        result += tree[i];
    return result;
}

long long range_sum(const std::vector<long long>& tree, std::size_t left, std::size_t right)
{
    return prefix_sum(tree, right + 1) - prefix_sum(tree, left);
}

}  // namespace

int main()
{
    std::cout << "fenwick_wrong_lowbit: i & (i - 1) clears the low bit instead of isolating it\n";

    std::vector<int> values(kCount);
    for (std::size_t i = 0; i < kCount; ++i)
        values[i] = static_cast<int>(i) + 1;

    // Build both trees with the correct walk, then copy one: the base data is
    // identical and only the two updates differ.
    std::vector<long long> base(kCount + 1, 0);
    for (std::size_t i = 0; i < kCount; ++i)
        add_correct(base, i, values[i]);
    std::vector<long long> correct = base;
    std::vector<long long> broken = base;

    add_correct(correct, 2, 10);
    add_correct(correct, 6, 10);
    add_broken(broken, 2, 10);
    add_broken(broken, 6, 10);

    std::cout << "correct sum 0..7 after updates at 2 and 6: "
              << range_sum(correct, 0, kCount - 1) << '\n';
    std::cout << "wrong lowbit sum 0..7 after updates at 2 and 6: "
              << range_sum(broken, 0, kCount - 1) << '\n';
    std::cout << "correct sum 0..3 after updates at 2 and 6: " << range_sum(correct, 0, 3) << '\n';
    std::cout << "wrong lowbit sum 0..3 after updates at 2 and 6: " << range_sum(broken, 0, 3) << '\n';
    std::cout << "violated invariant: the update walk must follow i + (i & -i)\n";

    return EXIT_SUCCESS;
}
