// test_skip_list.cpp - tests for skip_list.hpp: the empty list, the demo
// contract, duplicate rejection, the min and max accessors, erasing every key
// and collapsing the level, the comparison counter, the level generator and its
// distribution against an independent replay, and a 4,000-operation
// differential run against std::set.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_skip_list.cpp -o test_skip_list
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <set>
#include <vector>

#include "skip_list.hpp"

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

// A 64-bit xorshift stream for the differential test, independent of the list's
// own generator.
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

void test_empty_list()
{
    SkipList list;
    CHECK(list.size() == 0);
    CHECK(list.max_level() == 1);
    CHECK(!list.min().has_value());
    CHECK(!list.max().has_value());
    CHECK(list.keys().empty());
    CHECK(!list.contains(0));
    CHECK(!list.erase(0));
    CHECK(list.comparisons() == 0);
    CHECK(list.level_counts()[0] == 0);
    CHECK(list.level_counts()[SkipList::kMaxLevel - 1] == 0);
}

void test_insert_and_search()
{
    SkipList list;
    CHECK(list.insert(5));
    CHECK(list.insert(1));
    CHECK(list.insert(3));
    CHECK(list.size() == 3);
    CHECK(list.contains(1));
    CHECK(list.contains(3));
    CHECK(list.contains(5));
    CHECK(!list.contains(0));
    CHECK(!list.contains(2));
    CHECK(!list.contains(4));
    CHECK(!list.contains(6));
    CHECK(list.min() == 1);
    CHECK(list.max() == 5);
    CHECK(list.max_level() >= 1);
    CHECK(list.max_level() <= SkipList::kMaxLevel);

    const std::vector<int> expected = {1, 3, 5};
    CHECK(list.keys() == expected);
}

void test_demo_contract()
{
    SkipList list;
    CHECK(list.insert(3));
    CHECK(list.insert(1));
    CHECK(list.insert(2));
    CHECK(list.size() == 3);
    CHECK(list.min() == 1);
    CHECK(list.max() == 3);
    CHECK(list.contains(2));
    CHECK(!list.contains(4));

    CHECK(list.insert(5));
    CHECK(list.insert(4));
    CHECK(list.size() == 5);
    const std::vector<int> first_order = {1, 2, 3, 4, 5};
    CHECK(list.keys() == first_order);

    CHECK(list.erase(3));
    CHECK(list.size() == 4);
    CHECK(!list.contains(3));
    CHECK(list.min() == 1);
    CHECK(list.max() == 5);
    const std::vector<int> second_order = {1, 2, 4, 5};
    CHECK(list.keys() == second_order);

    CHECK(!list.erase(99));
    CHECK(list.size() == 4);
}

void test_duplicates_rejected()
{
    SkipList list;
    CHECK(list.insert(7));
    CHECK(!list.insert(7));
    CHECK(list.size() == 1);
    const std::vector<int> expected = {7};
    CHECK(list.keys() == expected);

    CHECK(list.insert(2));
    CHECK(list.insert(9));
    CHECK(!list.insert(2));
    CHECK(!list.insert(9));
    CHECK(list.size() == 3);
    const std::vector<int> three = {2, 7, 9};
    CHECK(list.keys() == three);
}

void test_min_and_max()
{
    SkipList list;
    CHECK(!list.min().has_value());
    CHECK(!list.max().has_value());

    for (int key = 20; key >= -10; key -= 2)
        CHECK(list.insert(key));
    CHECK(list.min() == -10);
    CHECK(list.max() == 20);
    CHECK(list.erase(-10));
    CHECK(list.min() == -8);
    CHECK(list.erase(20));
    CHECK(list.max() == 18);
}

void test_erase_and_level_collapse()
{
    SkipList list;
    for (int key = 1; key <= 50; ++key)
        CHECK(list.insert(key));
    CHECK(list.size() == 50);
    const int highest = list.max_level();
    CHECK(highest >= 1);

    for (int key = 2; key <= 50; key += 2)
        CHECK(list.erase(key));
    CHECK(list.size() == 25);
    CHECK(list.min() == 1);
    CHECK(list.max() == 49);

    for (int key = 1; key <= 49; key += 2)
        CHECK(list.erase(key));
    CHECK(list.size() == 0);
    CHECK(list.max_level() == 1);
    CHECK(list.keys().empty());
    CHECK(!list.min().has_value());
    CHECK(!list.max().has_value());
    CHECK(!list.erase(1));
}

void test_comparison_counter()
{
    SkipList empty;
    CHECK(!empty.contains(1));
    CHECK(empty.comparisons() == 0);

    SkipList list;
    for (int key = 0; key < 64; ++key)
        list.insert(key);
    list.reset_comparisons();
    CHECK(list.comparisons() == 0);
    CHECK(list.contains(32));
    const long long once = list.comparisons();
    CHECK(once > 0);
    CHECK(list.contains(32));
    CHECK(list.comparisons() == 2 * once);
    list.reset_comparisons();
    CHECK(list.comparisons() == 0);
    CHECK(!list.contains(1000));
    CHECK(list.comparisons() > 0);
}

// Replays the documented generator from the seed: one draw per successful
// insert, and a promotion for every draw whose low two bits are zero.
void test_level_generator()
{
    constexpr std::size_t kCount = 10000;
    std::array<std::size_t, SkipList::kMaxLevel> expected{};
    int expected_max = 1;
    std::uint64_t state = SkipList::kSeed;
    for (std::size_t i = 0; i < kCount; ++i) {
        int level = 1;
        while (level < SkipList::kMaxLevel) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            if ((state & 3) != 0)
                break;
            ++level;
        }
        for (int slot = 0; slot < level; ++slot)
            ++expected[slot];
        expected_max = std::max(expected_max, level);
    }

    SkipList list;
    for (std::size_t key = 0; key < kCount; ++key)
        CHECK(list.insert(static_cast<int>(key)));
    CHECK(list.size() == kCount);
    CHECK(list.max_level() == expected_max);
    CHECK(list.level_counts() == expected);

    // A rejected duplicate must not consume a draw: build the same key set with
    // every key offered twice and the histogram must stay the same.
    SkipList duplicated;
    for (std::size_t key = 0; key < kCount; ++key)
        duplicated.insert(static_cast<int>(key));
    for (std::size_t key = 0; key < kCount; ++key)
        CHECK(!duplicated.insert(static_cast<int>(key)));
    CHECK(duplicated.size() == kCount);
    CHECK(duplicated.level_counts() == expected);
    CHECK(duplicated.max_level() == expected_max);
}

void test_against_std_set()
{
    SkipList list;
    std::set<int> model;
    for (int step = 0; step < 4000; ++step) {
        const int key = random_int(0, 199);
        const int action = random_int(0, 2);
        if (action == 0) {
            const bool inserted = list.insert(key);
            const bool expected = model.insert(key).second;
            CHECK(inserted == expected);
        } else if (action == 1) {
            const bool erased = list.erase(key);
            const bool expected = model.erase(key) != 0;
            CHECK(erased == expected);
        } else {
            const bool found = list.contains(key);
            const bool expected = model.count(key) != 0;
            CHECK(found == expected);
        }

        if (step % 50 == 0) {
            CHECK(list.size() == model.size());
            const std::vector<int> expected(model.begin(), model.end());
            CHECK(list.keys() == expected);
            if (model.empty()) {
                CHECK(!list.min().has_value());
                CHECK(!list.max().has_value());
            } else {
                CHECK(list.min() == *model.begin());
                CHECK(list.max() == *model.rbegin());
            }
            CHECK(list.level_counts()[0] == model.size());
        }
    }
    CHECK(list.size() == model.size());
    const std::vector<int> expected(model.begin(), model.end());
    CHECK(list.keys() == expected);
}

}  // namespace

int main()
{
    test_empty_list();
    test_insert_and_search();
    test_demo_contract();
    test_duplicates_rejected();
    test_min_and_max();
    test_erase_and_level_collapse();
    test_comparison_counter();
    test_level_generator();
    test_against_std_set();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "skip_list: all tests passed\n";
    return EXIT_SUCCESS;
}
