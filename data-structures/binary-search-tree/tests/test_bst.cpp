// test_bst.cpp - tests for binary_search_tree.hpp: the demo sequence from the
// article, an empty tree, systematic successor/predecessor/floor/ceiling
// queries, a differential run against std::set<int> over 100,000 random
// insert, erase, contains and ordered operations with periodic subtree size
// and rank/select cross-checks, INT_MIN and INT_MAX, a custom comparator and a
// std::string tree, move construction and move assignment, a 5,000-node chain,
// and a one-million-node tree that is cleared and then destroyed without
// recursion.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_bst.cpp -o test_bst
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "binary_search_tree.hpp"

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

template <typename T>
T required(const std::optional<T>& value)
{
    if (!value) {
        check(false, "expected a value, found absence", __LINE__);
        return T{};
    }
    return *value;
}

std::uint64_t rng_state = 88172645463325252ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

int random_key(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

// Everything the model can state directly: size, in-order keys, rank and
// select. select() is rank-indexed, so select(k) is the key with exactly k
// smaller keys and rank(select(k)) == k. The checks run over the whole model,
// so a wrong subtree size anywhere is caught by some rank or select answer.
void check_model(const BinarySearchTree<int>& tree, const std::set<int>& model)
{
    CHECK(tree.size() == model.size());
    CHECK(tree.empty() == model.empty());
    const std::vector<int> ordered = tree.in_order();
    CHECK(ordered.size() == model.size());
    CHECK(std::equal(ordered.begin(), ordered.end(), model.begin(), model.end()));
    std::size_t k = 0;
    for (const int key : model) {
        CHECK(tree.rank(key) == k);
        CHECK(tree.contains(key));
        CHECK(required(tree.select(k)) == key);
        ++k;
    }
    if (!model.empty()) {
        CHECK(required(tree.min()) == *model.begin());
        CHECK(required(tree.max()) == *model.rbegin());
        CHECK(!tree.select(model.size()).has_value());
    }
}

void test_empty_tree()
{
    BinarySearchTree<int> tree;
    CHECK(tree.empty());
    CHECK(tree.size() == 0);
    CHECK(tree.height() == -1);
    CHECK(!tree.contains(0));
    CHECK(!tree.min().has_value());
    CHECK(!tree.max().has_value());
    CHECK(!tree.successor(0).has_value());
    CHECK(!tree.predecessor(0).has_value());
    CHECK(!tree.floor(0).has_value());
    CHECK(!tree.ceiling(0).has_value());
    CHECK(tree.rank(0) == 0);
    CHECK(!tree.select(0).has_value());
    CHECK(tree.in_order().empty());
    CHECK(!tree.erase(0));
    tree.clear();
    CHECK(tree.empty());
    CHECK(tree.height() == -1);

    CHECK(tree.insert(42));
    CHECK(!tree.insert(42));
    CHECK(tree.size() == 1);
    CHECK(tree.height() == 0);
    CHECK(required(tree.min()) == 42);
    CHECK(required(tree.max()) == 42);
    CHECK(tree.rank(42) == 0);
    CHECK(required(tree.select(0)) == 42);
    CHECK(!tree.select(1).has_value());
    CHECK(tree.erase(42));
    CHECK(tree.empty());
    CHECK(tree.height() == -1);
}

void test_demo_sequence()
{
    BinarySearchTree<int> tree;
    for (const int key : {50, 30, 70, 20, 40, 60, 80, 25})
        CHECK(tree.insert(key));
    CHECK(!tree.insert(40));   // duplicate: no change
    CHECK(tree.size() == 8);
    CHECK(tree.height() == 3);

    CHECK(required(tree.min()) == 20);
    CHECK(required(tree.max()) == 80);
    CHECK(tree.contains(40));
    CHECK(!tree.contains(45));
    CHECK(required(tree.floor(45)) == 40);
    CHECK(required(tree.ceiling(45)) == 50);
    CHECK(tree.rank(40) == 3);
    CHECK(required(tree.select(3)) == 40);
    CHECK(tree.in_order()
          == std::vector<int>({20, 25, 30, 40, 50, 60, 70, 80}));
    CHECK(required(tree.successor(40)) == 50);
    CHECK(required(tree.predecessor(40)) == 30);

    CHECK(tree.erase(20));   // one child: 25 takes its place
    CHECK(tree.size() == 7);
    CHECK(tree.in_order()
          == std::vector<int>({25, 30, 40, 50, 60, 70, 80}));

    CHECK(tree.erase(25));   // leaf
    CHECK(tree.size() == 6);
    CHECK(tree.in_order()
          == std::vector<int>({30, 40, 50, 60, 70, 80}));

    CHECK(tree.erase(50));   // two children: the in-order successor 60 moves up
    CHECK(tree.size() == 5);
    CHECK(tree.in_order() == std::vector<int>({30, 40, 60, 70, 80}));
    CHECK(tree.height() == 2);
    CHECK(required(tree.min()) == 30);
    CHECK(required(tree.max()) == 80);
    CHECK(!tree.erase(50));

    CHECK(!tree.insert(60));   // still present after the delete
    CHECK(tree.size() == 5);
}

void test_successor_predecessor_floor_ceiling()
{
    BinarySearchTree<int> tree;
    std::set<int> model;
    for (int key = 0; key <= 1000; key += 2) {
        CHECK(tree.insert(key));
        model.insert(key);
    }
    for (int query = -3; query <= 1003; ++query) {
        const auto next = model.upper_bound(query);
        const std::optional<int> successor = tree.successor(query);
        CHECK(successor.has_value() == (next != model.end()));
        if (successor && next != model.end())
            CHECK(*successor == *next);

        const auto below = model.lower_bound(query);
        const std::optional<int> predecessor = tree.predecessor(query);
        CHECK(predecessor.has_value() == (below != model.begin()));
        if (predecessor && below != model.begin())
            CHECK(*predecessor == *std::prev(below));

        const auto at_or_below = model.upper_bound(query);
        const std::optional<int> floor_value = tree.floor(query);
        CHECK(floor_value.has_value() == (at_or_below != model.begin()));
        if (floor_value && at_or_below != model.begin())
            CHECK(*floor_value == *std::prev(at_or_below));

        const auto at_or_above = model.lower_bound(query);
        const std::optional<int> ceiling_value = tree.ceiling(query);
        CHECK(ceiling_value.has_value() == (at_or_above != model.end()));
        if (ceiling_value && at_or_above != model.end())
            CHECK(*ceiling_value == *at_or_above);

        CHECK(tree.rank(query)
              == static_cast<std::size_t>(
                     std::distance(model.begin(), model.lower_bound(query))));
    }
    CHECK(tree.rank(-100) == 0);
    CHECK(tree.rank(1001) == model.size());
    CHECK(!tree.select(model.size()).has_value());
    CHECK(required(tree.select(0)) == 0);
    CHECK(required(tree.select(model.size() - 1)) == 1000);
}

void test_random_differential()
{
    constexpr int kOperations = 100000;
    BinarySearchTree<int> tree;
    std::set<int> model;
    const int specials[] = {std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), 0, -1, 1};
    for (const int key : specials) {
        CHECK(tree.insert(key));
        CHECK(model.insert(key).second);
    }

    for (int i = 0; i < kOperations; ++i) {
        const int key = random_key(-1500, 1500);
        switch (next_rand() % 12) {
        case 0:
        case 1:
        case 2:
        case 3: {
            const bool inserted = tree.insert(key);
            CHECK(inserted == model.insert(key).second);
            break;
        }
        case 4:
        case 5:
        case 6: {
            const bool erased = tree.erase(key);
            CHECK(erased == (model.erase(key) > 0));
            break;
        }
        case 7:
            CHECK(tree.contains(key) == (model.count(key) > 0));
            break;
        case 8: {
            const auto next = model.upper_bound(key);
            const std::optional<int> successor = tree.successor(key);
            CHECK(successor.has_value() == (next != model.end()));
            if (successor && next != model.end())
                CHECK(*successor == *next);
            const auto below = model.lower_bound(key);
            const std::optional<int> predecessor = tree.predecessor(key);
            CHECK(predecessor.has_value() == (below != model.begin()));
            if (predecessor && below != model.begin())
                CHECK(*predecessor == *std::prev(below));
            break;
        }
        case 9: {
            const auto at_or_below = model.upper_bound(key);
            const std::optional<int> floor_value = tree.floor(key);
            CHECK(floor_value.has_value() == (at_or_below != model.begin()));
            if (floor_value && at_or_below != model.begin())
                CHECK(*floor_value == *std::prev(at_or_below));
            const auto at_or_above = model.lower_bound(key);
            const std::optional<int> ceiling_value = tree.ceiling(key);
            CHECK(ceiling_value.has_value() == (at_or_above != model.end()));
            if (ceiling_value && at_or_above != model.end())
                CHECK(*ceiling_value == *at_or_above);
            break;
        }
        case 10: {
            CHECK(tree.rank(key)
                  == static_cast<std::size_t>(
                         std::distance(model.begin(), model.lower_bound(key))));
            if (model.empty()) {
                CHECK(!tree.select(0).has_value());
            } else {
                const std::size_t k =
                    static_cast<std::size_t>(next_rand() % model.size());
                const auto it =
                    std::next(model.begin(), static_cast<std::ptrdiff_t>(k));
                CHECK(required(tree.select(k)) == *it);
                CHECK(!tree.select(model.size()).has_value());
            }
            break;
        }
        default: {
            if (model.empty()) {
                CHECK(!tree.min().has_value());
                CHECK(!tree.max().has_value());
            } else {
                CHECK(required(tree.min()) == *model.begin());
                CHECK(required(tree.max()) == *model.rbegin());
            }
            break;
        }
        }
        CHECK(tree.size() == model.size());
        if (i % 1000 == 0)
            check_model(tree, model);
    }
    check_model(tree, model);
}

void test_churn()
{
    BinarySearchTree<int> tree;
    std::set<int> model;
    for (int key = 0; key < 2000; ++key) {
        CHECK(tree.insert(key));
        model.insert(key);
    }
    // Delete every other key, then reinsert it, three times. The subtree sizes
    // must survive the alternating removals and inserts.
    for (int round = 0; round < 3; ++round) {
        for (int key = round; key < 2000; key += 2) {
            CHECK(tree.erase(key));
            CHECK(model.erase(key) > 0);
        }
        check_model(tree, model);
        for (int key = round; key < 2000; key += 2) {
            CHECK(tree.insert(key));
            CHECK(model.insert(key).second);
        }
        check_model(tree, model);
    }
    CHECK(tree.size() == model.size());
}

void test_boundaries()
{
    const int lowest = std::numeric_limits<int>::min();
    const int highest = std::numeric_limits<int>::max();
    BinarySearchTree<int> tree;
    CHECK(tree.insert(lowest));
    CHECK(tree.insert(highest));
    CHECK(tree.insert(0));
    CHECK(tree.size() == 3);
    CHECK(tree.rank(lowest) == 0);
    CHECK(tree.rank(0) == 1);
    CHECK(tree.rank(highest) == 2);
    CHECK(required(tree.select(0)) == lowest);
    CHECK(required(tree.select(1)) == 0);
    CHECK(required(tree.select(2)) == highest);
    CHECK(!tree.select(3).has_value());
    CHECK(required(tree.floor(lowest)) == lowest);
    CHECK(required(tree.floor(highest)) == highest);
    CHECK(required(tree.ceiling(lowest)) == lowest);
    CHECK(required(tree.ceiling(highest)) == highest);
    CHECK(required(tree.successor(lowest)) == 0);
    CHECK(required(tree.successor(0)) == highest);
    CHECK(!tree.successor(highest).has_value());
    CHECK(required(tree.predecessor(highest)) == 0);
    CHECK(required(tree.predecessor(0)) == lowest);
    CHECK(!tree.predecessor(lowest).has_value());
    CHECK(tree.height() == 2);
}

void test_custom_comparator_and_move()
{
    BinarySearchTree<int, std::greater<int>> descending;
    for (const int key : {3, 1, 4, 5, 9, 2, 6})
        CHECK(descending.insert(key));
    CHECK(!descending.insert(4));
    CHECK(descending.in_order()
          == std::vector<int>({9, 6, 5, 4, 3, 2, 1}));
    CHECK(required(descending.min()) == 9);
    CHECK(required(descending.max()) == 1);
    CHECK(descending.rank(4) == 3);
    CHECK(required(descending.select(3)) == 4);
    CHECK(required(descending.successor(4)) == 3);
    CHECK(required(descending.predecessor(4)) == 5);

    BinarySearchTree<std::string, std::greater<std::string>> words;
    for (const char* word : {"pear", "apple", "fig", "kiwi"})
        CHECK(words.insert(word));
    CHECK(words.in_order()
          == std::vector<std::string>({"pear", "kiwi", "fig", "apple"}));
    CHECK(required(words.min()) == "pear");
    CHECK(required(words.max()) == "apple");

    BinarySearchTree<int> original;
    for (int key = 0; key < 100; ++key)
        original.insert(key);
    BinarySearchTree<int> moved(std::move(original));
    CHECK(original.empty());
    CHECK(original.height() == -1);
    CHECK(moved.size() == 100);
    CHECK(required(moved.min()) == 0);
    CHECK(required(moved.max()) == 99);

    BinarySearchTree<int> assigned;
    CHECK(assigned.insert(-5));
    assigned = std::move(moved);
    CHECK(moved.empty());
    CHECK(assigned.size() == 100);
    CHECK(!assigned.contains(-5));
    CHECK(assigned.contains(50));
    assigned.clear();
    CHECK(assigned.empty());
}

void test_chain_height_and_clear()
{
    BinarySearchTree<int> tree;
    for (int key = 0; key < 5000; ++key)
        CHECK(tree.insert(key));
    CHECK(tree.size() == 5000);
    CHECK(tree.height() == 4999);
    CHECK(required(tree.min()) == 0);
    CHECK(required(tree.max()) == 4999);
    CHECK(tree.rank(2500) == 2500);
    CHECK(required(tree.select(2500)) == 2500);
    CHECK(required(tree.successor(2500)) == 2501);
    CHECK(required(tree.floor(2500)) == 2500);
    CHECK(required(tree.ceiling(2500)) == 2500);
    tree.clear();
    CHECK(tree.empty());
    CHECK(tree.height() == -1);
    CHECK(tree.in_order().empty());
}

void test_million_nodes()
{
    constexpr int kNodes = 1000000;
    std::vector<int> keys(static_cast<std::size_t>(kNodes));
    std::iota(keys.begin(), keys.end(), 0);
    for (int i = kNodes - 1; i > 0; --i) {
        const int j =
            static_cast<int>(next_rand() % (static_cast<std::uint64_t>(i) + 1));
        std::swap(keys[static_cast<std::size_t>(i)],
                  keys[static_cast<std::size_t>(j)]);
    }

    {
        BinarySearchTree<int> tree;
        for (const int key : keys)
            tree.insert(key);
        CHECK(tree.size() == static_cast<std::size_t>(kNodes));
        CHECK(tree.height() > 20);
        CHECK(tree.height() < 200);
        CHECK(required(tree.min()) == 0);
        CHECK(required(tree.max()) == kNodes - 1);
        CHECK(required(tree.select(0)) == 0);
        CHECK(required(tree.select(static_cast<std::size_t>(kNodes) - 1))
              == kNodes - 1);
        tree.clear();
        CHECK(tree.empty());
        CHECK(tree.height() == -1);

        // Rebuild the full tree and let the destructor free it in the next
        // scope: a recursive destructor would overflow the stack here.
        for (const int key : keys)
            tree.insert(key);
        CHECK(tree.size() == static_cast<std::size_t>(kNodes));
    }
}

}  // namespace

int main()
{
    test_empty_tree();
    test_demo_sequence();
    test_successor_predecessor_floor_ceiling();
    test_random_differential();
    test_churn();
    test_boundaries();
    test_custom_comparator_and_move();
    test_chain_height_and_clear();
    test_million_nodes();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "binary search tree: all tests passed\n";
    return EXIT_SUCCESS;
}
