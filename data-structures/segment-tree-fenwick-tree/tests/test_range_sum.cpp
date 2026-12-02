// test_range_sum.cpp - tests for range_sum.hpp: the single-value cases, the demo
// contract, the segment tree height and Fenwick slot count for a spread of sizes,
// every range on a small array, a 4,000-operation differential run of each
// structure against a plain long long array (with negative deltas), a rebuild
// that must not keep stale state, and a 64-bit sum that the int type could not
// hold.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_range_sum.cpp -o test_range_sum
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "range_sum.hpp"

namespace {

int failures = 0;

void check(bool ok, const char* expr, int line)
{
    if (!ok) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr << '\n';
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

// The deterministic generator the other examples share: a 64-bit xorshift,
// seeded once.
std::uint64_t rng_state = 88172645463325252ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

int random_int(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

// The sum of values[left..right] in a plain array, the model every structure is
// compared with.
long long naive_sum(const std::vector<long long>& values, std::size_t left, std::size_t right)
{
    long long result = 0;
    for (std::size_t i = left; i <= right; ++i)
        result += values[i];
    return result;
}

long long naive_total(const std::vector<long long>& values)
{
    long long result = 0;
    for (const long long value : values)
        result += value;
    return result;
}

// The height in edges of the smallest complete binary tree with n leaves: 0 for
// one leaf, then ceil(log2(n)).
int expected_height(std::size_t count)
{
    int height = 0;
    std::size_t leaves = 1;
    while (leaves < count) {
        leaves <<= 1;
        ++height;
    }
    return height;
}

// Every structure gets the same values and the same operations, compared against
// its own model array. The operations mix updates with negative deltas, range
// sums and whole-array totals.
template <typename Structure>
void check_differential(Structure structure, const std::vector<int>& source, int operations,
                        int range)
{
    std::vector<long long> model(source.begin(), source.end());
    structure.build(source);
    CHECK(structure.total() == naive_total(model));

    const std::size_t count = source.size();
    for (int operation = 0; operation < operations; ++operation) {
        const int choice = random_int(0, 2);
        if (choice == 0) {
            const std::size_t index = static_cast<std::size_t>(random_int(0, range));
            const long long delta = random_int(-100, 100);
            structure.add(index, delta);
            model[index] += delta;
        } else if (choice == 1) {
            std::size_t left = static_cast<std::size_t>(random_int(0, range));
            std::size_t right = static_cast<std::size_t>(random_int(0, range));
            if (left > right)
                std::swap(left, right);
            CHECK(structure.sum(left, right) == naive_sum(model, left, right));
        } else {
            CHECK(structure.total() == naive_total(model));
        }
    }
    CHECK(count == model.size());
    CHECK(structure.total() == naive_total(model));
}

void test_single_value()
{
    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    const std::vector<int> values = {7};
    prefix.build(values);
    fenwick.build(values);
    segment.build(values);

    CHECK(prefix.total() == 7);
    CHECK(fenwick.total() == 7);
    CHECK(segment.total() == 7);
    CHECK(prefix.sum(0, 0) == 7);
    CHECK(fenwick.sum(0, 0) == 7);
    CHECK(segment.sum(0, 0) == 7);
    CHECK(segment.height() == 0);
    CHECK(segment.leaf_count() == 1);
    CHECK(fenwick.slots() == 2);

    prefix.add(0, -5);
    fenwick.add(0, -5);
    segment.add(0, -5);
    CHECK(prefix.total() == 2);
    CHECK(fenwick.total() == 2);
    CHECK(segment.total() == 2);
    CHECK(prefix.sum(0, 0) == 2);
    CHECK(fenwick.sum(0, 0) == 2);
    CHECK(segment.sum(0, 0) == 2);
}

void test_demo_contract()
{
    const std::vector<int> values = {1, 2, 3, 4, 5, 6, 7, 8};
    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    prefix.build(values);
    fenwick.build(values);
    segment.build(values);

    CHECK(prefix.total() == 36);
    CHECK(fenwick.total() == 36);
    CHECK(segment.total() == 36);
    CHECK(prefix.sum(0, 4) == 15);
    CHECK(fenwick.sum(0, 4) == 15);
    CHECK(segment.sum(0, 4) == 15);

    prefix.add(2, 10);
    fenwick.add(2, 10);
    segment.add(2, 10);
    CHECK(prefix.sum(2, 2) == 13);
    CHECK(fenwick.sum(2, 2) == 13);
    CHECK(segment.sum(2, 2) == 13);
    CHECK(prefix.sum(0, 4) == 25);
    CHECK(fenwick.sum(0, 4) == 25);
    CHECK(segment.sum(0, 4) == 25);
    CHECK(prefix.sum(2, 5) == 28);
    CHECK(fenwick.sum(2, 5) == 28);
    CHECK(segment.sum(2, 5) == 28);
    CHECK(prefix.total() == 46);
    CHECK(fenwick.total() == 46);
    CHECK(segment.total() == 46);
    CHECK(segment.height() == 3);
    CHECK(segment.leaf_count() == 8);
    CHECK(fenwick.slots() == 9);
}

void test_height_and_slots()
{
    const int sizes[] = {1, 2, 3, 4, 5, 8, 9, 16, 17, 100, 1000};
    for (const int size : sizes) {
        std::vector<int> values(static_cast<std::size_t>(size), 1);
        PrefixArray prefix;
        Fenwick fenwick;
        SegmentTree segment;
        prefix.build(values);
        fenwick.build(values);
        segment.build(values);

        CHECK(segment.height() == expected_height(values.size()));
        CHECK(segment.leaf_count() >= values.size());
        CHECK(segment.leaf_count() < 2 * values.size());
        CHECK(fenwick.slots() == values.size() + 1);
        CHECK(prefix.total() == size);
        CHECK(fenwick.total() == size);
        CHECK(segment.total() == size);
        CHECK(prefix.sum(0, values.size() - 1) == size);
        CHECK(fenwick.sum(0, values.size() - 1) == size);
        CHECK(segment.sum(0, values.size() - 1) == size);
    }
}

void test_every_range_on_small_array()
{
    // Negative values make a wrong boundary or a missed element visible as a
    // signed difference, not just as a count.
    const std::vector<int> values = {3, -1, 4, -1, 5, -9, 2, 6};
    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    prefix.build(values);
    fenwick.build(values);
    segment.build(values);

    std::vector<long long> model(values.begin(), values.end());
    for (std::size_t left = 0; left < values.size(); ++left) {
        for (std::size_t right = left; right < values.size(); ++right) {
            const long long expected = naive_sum(model, left, right);
            CHECK(prefix.sum(left, right) == expected);
            CHECK(fenwick.sum(left, right) == expected);
            CHECK(segment.sum(left, right) == expected);
        }
    }
}

void test_differential_runs()
{
    std::vector<int> values(64);
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = random_int(1, 1000);

    check_differential(PrefixArray(), values, 4000, 63);
    check_differential(Fenwick(), values, 4000, 63);
    check_differential(SegmentTree(), values, 4000, 63);
}

void test_rebuild_clears_state()
{
    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    const std::vector<int> first = {1, 2, 3, 4};
    const std::vector<int> second = {5, 6, 7, 8};
    prefix.build(first);
    fenwick.build(first);
    segment.build(first);
    prefix.add(0, 100);
    fenwick.add(0, 100);
    segment.add(0, 100);
    CHECK(prefix.total() == 110);

    // A second build must replace every stored sum, not add to it.
    prefix.build(second);
    fenwick.build(second);
    segment.build(second);
    CHECK(prefix.total() == 26);
    CHECK(fenwick.total() == 26);
    CHECK(segment.total() == 26);
    CHECK(prefix.sum(0, 3) == 26);
    CHECK(fenwick.sum(0, 3) == 26);
    CHECK(segment.sum(0, 3) == 26);
    CHECK(prefix.sum(1, 2) == 13);
    CHECK(fenwick.sum(1, 2) == 13);
    CHECK(segment.sum(1, 2) == 13);
}

void test_sixty_four_bit_sums()
{
    // 50,000 values of 1,000 plus one added delta of 3,000,000,000 puts both the
    // single value and the whole total past the int range, so an int sum would
    // wrap. The structures store long long, so the answers are exact.
    constexpr std::size_t kCount = 50000;
    constexpr long long kDelta = 3000000000LL;
    std::vector<int> values(kCount, 1000);
    PrefixArray prefix;
    Fenwick fenwick;
    SegmentTree segment;
    prefix.build(values);
    fenwick.build(values);
    segment.build(values);

    prefix.add(0, kDelta);
    fenwick.add(0, kDelta);
    segment.add(0, kDelta);
    CHECK(prefix.sum(0, 0) == 1000 + kDelta);
    CHECK(fenwick.sum(0, 0) == 1000 + kDelta);
    CHECK(segment.sum(0, 0) == 1000 + kDelta);
    CHECK(prefix.total() == 50000LL * 1000 + kDelta);
    CHECK(fenwick.total() == 50000LL * 1000 + kDelta);
    CHECK(segment.total() == 50000LL * 1000 + kDelta);
}

}  // namespace

int main()
{
    test_single_value();
    test_demo_contract();
    test_height_and_slots();
    test_every_range_on_small_array();
    test_differential_runs();
    test_rebuild_clears_state();
    test_sixty_four_bit_sums();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "range_sum: all tests passed\n";
    return EXIT_SUCCESS;
}
