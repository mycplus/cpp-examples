// test_avl_tree.cpp - tests for avl_tree.hpp: the empty and single-key cases,
// the demo contract, the four rotation cases, duplicate rejection, erasure of a
// leaf, a one-child node, a two-child node with the successor replacement, an
// erasure that rotates, a 5,000-operation differential run against std::set with
// a full invariant, height-bound and key-order check after every operation, a
// 10,000-key ascending stress run, and the move operations.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_avl_tree.cpp -o test_avl_tree
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <set>
#include <utility>
#include <vector>

#include "avl_tree.hpp"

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

// The deterministic generator the differential test and the union-find example
// share: a 64-bit xorshift, seeded once.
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

// The AVL height bound the height experiment measures against.
long long height_bound(std::size_t n)
{
    const double value = 1.4405 * std::log2(static_cast<double>(n) + 2.0) - 0.3277;
    return static_cast<long long>(std::ceil(value));
}

void test_empty_tree()
{
    AvlTree tree;
    CHECK(tree.height() == -1);
    CHECK(tree.size() == 0);
    CHECK(tree.empty());
    CHECK(tree.rotations() == 0);
    CHECK(!tree.contains(42));
    CHECK(tree.keys().empty());
    CHECK(!tree.root_key().has_value());
    CHECK(!tree.erase(42));
    CHECK(tree.check_invariants());
}

void test_single_key()
{
    AvlTree tree;
    CHECK(tree.insert(5));
    CHECK(!tree.insert(5));   // a duplicate is rejected
    CHECK(tree.size() == 1);
    CHECK(tree.height() == 0);
    CHECK(tree.rotations() == 0);
    CHECK(tree.contains(5));
    CHECK(!tree.contains(4));
    CHECK(tree.root_key().has_value());
    CHECK(tree.root_key().value() == 5);
    CHECK(tree.keys() == std::vector<int>{5});
    CHECK(tree.check_invariants());

    CHECK(tree.erase(5));
    CHECK(!tree.erase(5));
    CHECK(tree.empty());
    CHECK(tree.height() == -1);
    CHECK(!tree.root_key().has_value());
    CHECK(tree.check_invariants());
}

void test_demo_contract()
{
    AvlTree tree;

    CHECK(tree.insert(10));
    CHECK(tree.insert(20));
    CHECK(tree.insert(30));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 1);
    CHECK(tree.rotations() == 1);

    CHECK(tree.insert(40));
    CHECK(tree.insert(50));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 2);
    CHECK(tree.rotations() == 2);

    CHECK(tree.insert(25));
    CHECK(tree.root_key().value() == 30);
    CHECK(tree.height() == 2);
    CHECK(tree.rotations() == 4);
    CHECK(tree.keys() == (std::vector<int>{10, 20, 25, 30, 40, 50}));
    CHECK(!tree.insert(25));
    CHECK(tree.size() == 6);
    CHECK(tree.check_invariants());

    CHECK(tree.erase(10));
    CHECK(tree.root_key().value() == 30);
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 5);

    CHECK(tree.erase(50));
    CHECK(tree.root_key().value() == 30);
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 4);

    CHECK(tree.keys() == (std::vector<int>{20, 25, 30, 40}));
    CHECK(tree.contains(25));
    CHECK(!tree.contains(10));
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 4);
    CHECK(tree.rotations() == 4);
    CHECK(tree.check_invariants());
}

void test_rotation_cases()
{
    // LL: one right rotation at 30 around its left child 20.
    AvlTree ll;
    CHECK(ll.insert(30));
    CHECK(ll.insert(20));
    CHECK(ll.insert(10));
    CHECK(ll.root_key().value() == 20);
    CHECK(ll.height() == 1);
    CHECK(ll.rotations() == 1);
    CHECK(ll.keys() == (std::vector<int>{10, 20, 30}));
    CHECK(ll.check_invariants());

    // RR: one left rotation at 10 around its right child 20.
    AvlTree rr;
    CHECK(rr.insert(10));
    CHECK(rr.insert(20));
    CHECK(rr.insert(30));
    CHECK(rr.root_key().value() == 20);
    CHECK(rr.height() == 1);
    CHECK(rr.rotations() == 1);
    CHECK(rr.keys() == (std::vector<int>{10, 20, 30}));
    CHECK(rr.check_invariants());

    // LR: a left rotation at 10 first, then a right rotation at 30, so 2.
    AvlTree lr;
    CHECK(lr.insert(30));
    CHECK(lr.insert(10));
    CHECK(lr.insert(20));
    CHECK(lr.root_key().value() == 20);
    CHECK(lr.height() == 1);
    CHECK(lr.rotations() == 2);
    CHECK(lr.keys() == (std::vector<int>{10, 20, 30}));
    CHECK(lr.check_invariants());

    // RL: the mirror image of LR, also 2 single rotations.
    AvlTree rl;
    CHECK(rl.insert(10));
    CHECK(rl.insert(30));
    CHECK(rl.insert(20));
    CHECK(rl.root_key().value() == 20);
    CHECK(rl.height() == 1);
    CHECK(rl.rotations() == 2);
    CHECK(rl.keys() == (std::vector<int>{10, 20, 30}));
    CHECK(rl.check_invariants());
}

void test_erase_cases()
{
    AvlTree tree;
    const int keys[] = {20, 10, 30, 5, 15, 25, 35};
    for (const int key : keys)
        CHECK(tree.insert(key));
    CHECK(tree.height() == 2);
    CHECK(tree.rotations() == 0);
    CHECK(tree.check_invariants());

    // A leaf.
    CHECK(tree.erase(5));
    CHECK(tree.keys() == (std::vector<int>{10, 15, 20, 25, 30, 35}));
    CHECK(tree.check_invariants());

    // A node with one child: 15 takes 10's place.
    CHECK(tree.erase(10));
    CHECK(tree.keys() == (std::vector<int>{15, 20, 25, 30, 35}));
    CHECK(tree.check_invariants());

    // A node with two children: the in-order successor 25 replaces the root 20.
    CHECK(tree.erase(20));
    CHECK(tree.root_key().value() == 25);
    CHECK(tree.height() == 2);
    CHECK(tree.keys() == (std::vector<int>{15, 25, 30, 35}));
    CHECK(tree.check_invariants());

    // An absent key changes nothing.
    CHECK(!tree.erase(20));
    CHECK(tree.size() == 4);
    CHECK(tree.keys() == (std::vector<int>{15, 25, 30, 35}));

    while (!tree.empty()) {
        const std::vector<int> remaining = tree.keys();
        CHECK(tree.erase(remaining.front()));
        CHECK(tree.check_invariants());
    }
    CHECK(tree.height() == -1);
}

void test_erase_rotation()
{
    // Erasing 30 makes the root 20 left heavy with a balanced left child, so it
    // is the LL case and one right rotation restores the invariant.
    AvlTree tree;
    CHECK(tree.insert(20));
    CHECK(tree.insert(10));
    CHECK(tree.insert(30));
    CHECK(tree.insert(5));
    CHECK(tree.rotations() == 0);

    CHECK(tree.erase(30));
    CHECK(tree.rotations() == 1);
    CHECK(tree.root_key().value() == 10);
    CHECK(tree.height() == 1);
    CHECK(tree.size() == 3);
    CHECK(tree.keys() == (std::vector<int>{5, 10, 20}));
    CHECK(tree.check_invariants());

    // Two more erasures empty the tree without any more rotations.
    CHECK(tree.erase(5));
    CHECK(tree.erase(10));
    CHECK(tree.erase(20));
    CHECK(tree.empty());
    CHECK(tree.rotations() == 1);
}

void test_random_operations()
{
    constexpr int kKeys = 500;
    constexpr int kOperations = 5000;

    AvlTree tree;
    std::set<int> model;

    for (int operation = 0; operation < kOperations; ++operation) {
        const int key = random_int(0, kKeys - 1);
        const int choice = random_int(0, 2);
        if (choice == 0) {
            const bool expected = model.insert(key).second;
            CHECK(tree.insert(key) == expected);
        } else if (choice == 1) {
            const bool expected = model.erase(key) != 0;
            CHECK(tree.erase(key) == expected);
        } else {
            CHECK(tree.contains(key) == (model.find(key) != model.end()));
        }

        CHECK(tree.size() == model.size());
        CHECK(tree.check_invariants());
        CHECK(tree.keys() == std::vector<int>(model.begin(), model.end()));
        CHECK(tree.height() <= height_bound(model.size()));
        CHECK(tree.height() == (model.empty() ? -1 : tree.height()));
    }
    CHECK(tree.check_invariants());
}

void test_ascending_stress()
{
    constexpr int kCount = 10000;

    AvlTree tree;
    for (int key = 1; key <= kCount; ++key)
        CHECK(tree.insert(key));
    CHECK(tree.size() == static_cast<std::size_t>(kCount));
    CHECK(tree.height() <= height_bound(tree.size()));
    CHECK(tree.check_invariants());
    CHECK(tree.rotations() > 0);
    CHECK(!tree.insert(1));
    CHECK(!tree.insert(kCount));

    const std::vector<int> keys = tree.keys();
    CHECK(keys.size() == static_cast<std::size_t>(kCount));
    CHECK(std::is_sorted(keys.begin(), keys.end()));
    CHECK(keys.front() == 1);
    CHECK(keys.back() == kCount);

    // Delete the lower half in ascending order, the upper half descending.
    for (int key = 1; key <= kCount / 2; ++key)
        CHECK(tree.erase(key));
    CHECK(tree.size() == static_cast<std::size_t>(kCount - kCount / 2));
    CHECK(tree.height() <= height_bound(tree.size()));
    CHECK(tree.check_invariants());

    for (int key = kCount; key > kCount / 2; --key)
        CHECK(tree.erase(key));
    CHECK(tree.empty());
    CHECK(tree.height() == -1);
    CHECK(tree.check_invariants());
}

void test_move()
{
    AvlTree source;
    CHECK(source.insert(2));
    CHECK(source.insert(1));
    CHECK(source.insert(3));

    AvlTree moved(std::move(source));
    CHECK(moved.size() == 3);
    CHECK(moved.height() == 1);
    CHECK(moved.keys() == (std::vector<int>{1, 2, 3}));
    CHECK(moved.check_invariants());
    CHECK(source.size() == 0);
    CHECK(source.height() == -1);
    CHECK(source.empty());
    CHECK(source.rotations() == 0);
    CHECK(source.check_invariants());

    AvlTree assigned;
    CHECK(assigned.insert(9));
    assigned = std::move(moved);
    CHECK(assigned.size() == 3);
    CHECK(assigned.keys() == (std::vector<int>{1, 2, 3}));
    CHECK(assigned.check_invariants());
    CHECK(moved.empty());
    CHECK(moved.check_invariants());
}

}  // namespace

int main()
{
    test_empty_tree();
    test_single_key();
    test_demo_contract();
    test_rotation_cases();
    test_erase_cases();
    test_erase_rotation();
    test_random_operations();
    test_ascending_stress();
    test_move();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "avl_tree: all tests passed\n";
    return EXIT_SUCCESS;
}
