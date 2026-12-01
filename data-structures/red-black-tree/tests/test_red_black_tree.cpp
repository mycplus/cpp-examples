// test_red_black_tree.cpp - tests for red_black_tree.hpp: the empty and
// single-key cases, the demo contract, the CLRS rotation cases, the black-height
// diagnostic, duplicate rejection, the three deletion shapes (a red leaf, a black
// leaf that runs the delete fixup, a one-child node and a two-children node that
// takes its in-order successor's key), a deletion that rotates, the comparison
// counter, a 5,000-operation differential run against std::set with a full
// invariant, key-order and height-bound check after every operation, and a
// 10,000-key ascending stress run that deletes the tree empty.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_red_black_tree.cpp -o test_red_black_tree
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <set>
#include <vector>

#include "red_black_tree.hpp"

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

// The deterministic generator the differential test shares with the other
// examples: a 64-bit xorshift, seeded once.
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

// The red-black height bound: a red-black tree with n nodes has height at most
// 2 log2(n + 1) in edges.
double height_bound(std::size_t n)
{
    return 2.0 * std::log2(static_cast<double>(n) + 1.0);
}

void test_empty_tree()
{
    RedBlackTree tree;
    CHECK(tree.height() == -1);
    CHECK(tree.black_height() == 0);
    CHECK(tree.size() == 0);
    CHECK(tree.empty());
    CHECK(tree.rotations() == 0);
    CHECK(tree.comparisons() == 0);
    CHECK(!tree.contains(42));
    CHECK(tree.keys().empty());
    CHECK(!tree.root_key().has_value());
    CHECK(!tree.erase(42));
    CHECK(tree.check_invariants());
}

void test_single_key()
{
    RedBlackTree tree;
    CHECK(tree.insert(5));
    CHECK(!tree.insert(5));   // a duplicate is rejected
    CHECK(tree.size() == 1);
    CHECK(tree.height() == 0);
    CHECK(tree.black_height() == 0);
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
    CHECK(tree.black_height() == 0);
    CHECK(!tree.root_key().has_value());
    CHECK(tree.check_invariants());
}

void test_demo_contract()
{
    RedBlackTree tree;

    CHECK(tree.insert(10));
    CHECK(tree.insert(20));
    CHECK(tree.insert(30));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 1);
    CHECK(tree.rotations() == 1);
    CHECK(tree.black_height() == 0);
    CHECK(tree.check_invariants());

    CHECK(tree.insert(40));
    CHECK(tree.insert(50));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 2);
    CHECK(tree.rotations() == 2);
    CHECK(tree.black_height() == 1);
    CHECK(tree.check_invariants());

    CHECK(tree.insert(25));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 3);
    CHECK(tree.rotations() == 2);
    CHECK(tree.black_height() == 1);
    CHECK(tree.keys() == (std::vector<int>{10, 20, 25, 30, 40, 50}));
    CHECK(!tree.insert(25));
    CHECK(tree.size() == 6);
    CHECK(tree.check_invariants());

    CHECK(tree.erase(25));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 5);
    CHECK(tree.rotations() == 2);
    CHECK(tree.black_height() == 1);

    CHECK(tree.erase(50));
    CHECK(tree.root_key().value() == 20);
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 4);
    CHECK(tree.rotations() == 2);
    CHECK(tree.black_height() == 1);

    CHECK(tree.keys() == (std::vector<int>{10, 20, 30, 40}));
    CHECK(tree.contains(30));
    CHECK(!tree.contains(25));
    CHECK(tree.height() == 2);
    CHECK(tree.size() == 4);
    CHECK(tree.rotations() == 2);
    CHECK(tree.check_invariants());
}

void test_rotation_cases()
{
    // Three ascending keys are the straight left rotation: 10 becomes the red
    // left child of the new black root 20.
    RedBlackTree three;
    CHECK(three.insert(10));
    CHECK(three.insert(20));
    CHECK(three.insert(30));
    CHECK(three.root_key().value() == 20);
    CHECK(three.height() == 1);
    CHECK(three.rotations() == 1);
    CHECK(three.black_height() == 0);
    CHECK(three.check_invariants());

    // Four ascending keys add the recolouring case: 1 and 3 turn black under the
    // root 2, and 4 is red.
    RedBlackTree four;
    for (const int key : {1, 2, 3, 4})
        CHECK(four.insert(key));
    CHECK(four.root_key().value() == 2);
    CHECK(four.height() == 2);
    CHECK(four.rotations() == 1);
    CHECK(four.black_height() == 1);
    CHECK(four.keys() == (std::vector<int>{1, 2, 3, 4}));
    CHECK(four.check_invariants());

    // Seven ascending keys keep the tree inside the height bound and cost more
    // single rotations.
    RedBlackTree seven;
    for (int key = 1; key <= 7; ++key)
        CHECK(seven.insert(key));
    CHECK(seven.height() == 3);
    CHECK(seven.rotations() == 3);
    CHECK(seven.black_height() == 1);
    CHECK(seven.keys() == (std::vector<int>{1, 2, 3, 4, 5, 6, 7}));
    CHECK(seven.check_invariants());
}

void test_black_height()
{
    RedBlackTree tree;
    CHECK(tree.black_height() == 0);

    CHECK(tree.insert(10));
    CHECK(tree.black_height() == 0);
    CHECK(tree.insert(20));
    CHECK(tree.insert(30));
    CHECK(tree.black_height() == 0);   // the only black node is the root

    CHECK(tree.insert(40));
    CHECK(tree.black_height() == 1);   // 10 and the new root 20 are black
    CHECK(tree.insert(50));
    CHECK(tree.black_height() == 1);
    CHECK(tree.check_invariants());

    // The empty tree reports 0 again after every key is gone.
    for (const int key : {10, 20, 30, 40, 50} )
        CHECK(tree.erase(key));
    CHECK(tree.black_height() == 0);
    CHECK(tree.height() == -1);
    CHECK(tree.check_invariants());
}

void test_duplicate_insert()
{
    RedBlackTree tree;
    CHECK(tree.insert(10));
    CHECK(tree.insert(20));
    CHECK(tree.insert(30));
    const std::vector<int> before = tree.keys();
    const long long rotations = tree.rotations();
    const int height = tree.height();

    CHECK(!tree.insert(20));
    CHECK(!tree.insert(10));
    CHECK(!tree.insert(30));
    CHECK(tree.size() == 3);
    CHECK(tree.keys() == before);
    CHECK(tree.rotations() == rotations);
    CHECK(tree.height() == height);
    CHECK(tree.check_invariants());
}

void test_erase_cases()
{
    // A red leaf comes out without touching the fixup and without a rotation.
    RedBlackTree red_leaf;
    for (const int key : {10, 20, 30, 40, 50, 25})
        CHECK(red_leaf.insert(key));
    CHECK(red_leaf.rotations() == 2);
    CHECK(red_leaf.erase(25));
    CHECK(red_leaf.size() == 5);
    CHECK(red_leaf.rotations() == 2);
    CHECK(red_leaf.height() == 2);
    CHECK(red_leaf.keys() == (std::vector<int>{10, 20, 30, 40, 50}));
    CHECK(red_leaf.check_invariants());

    // A black leaf runs the delete fixup: 50 goes and 40 turns black.
    CHECK(red_leaf.erase(50));
    CHECK(red_leaf.size() == 4);
    CHECK(red_leaf.rotations() == 2);
    CHECK(red_leaf.height() == 2);
    CHECK(red_leaf.black_height() == 1);
    CHECK(red_leaf.keys() == (std::vector<int>{10, 20, 30, 40}));
    CHECK(red_leaf.check_invariants());

    // An absent key changes nothing.
    CHECK(!red_leaf.erase(99));
    CHECK(red_leaf.size() == 4);
    CHECK(red_leaf.keys() == (std::vector<int>{10, 20, 30, 40}));

    // A one-child node: 30 has the left child 25, which takes its place. The
    // removed node is black, so the delete fixup paints the red child black.
    RedBlackTree one_child;
    for (const int key : {10, 20, 30, 40, 50, 25})
        CHECK(one_child.insert(key));
    CHECK(one_child.erase(30));
    CHECK(one_child.root_key().value() == 20);
    CHECK(one_child.height() == 2);
    CHECK(one_child.size() == 5);
    CHECK(one_child.rotations() == 2);
    CHECK(one_child.black_height() == 1);
    CHECK(one_child.keys() == (std::vector<int>{10, 20, 25, 40, 50}));
    CHECK(one_child.check_invariants());

    // A two-children node: the in-order successor 25 replaces the root 20 and
    // keeps the red-black properties.
    RedBlackTree two_children;
    for (const int key : {10, 20, 30, 40, 50, 25})
        CHECK(two_children.insert(key));
    CHECK(two_children.erase(20));
    CHECK(two_children.root_key().value() == 25);
    CHECK(two_children.height() == 2);
    CHECK(two_children.size() == 5);
    CHECK(two_children.rotations() == 2);
    CHECK(two_children.black_height() == 1);
    CHECK(two_children.keys() == (std::vector<int>{10, 25, 30, 40, 50}));
    CHECK(two_children.check_invariants());
}

void test_erase_rotation()
{
    // Keys 1, 2, 3, 4 build a tree that needs one insert rotation. Erasing the
    // black leaf 1 makes the root's sibling subtree right heavy, so the delete
    // fixup runs its one rotation case and 3 becomes the new root.
    RedBlackTree tree;
    for (const int key : {1, 2, 3, 4})
        CHECK(tree.insert(key));
    CHECK(tree.rotations() == 1);
    CHECK(tree.root_key().value() == 2);

    CHECK(tree.erase(1));
    CHECK(tree.rotations() == 2);
    CHECK(tree.root_key().value() == 3);
    CHECK(tree.height() == 1);
    CHECK(tree.size() == 3);
    CHECK(tree.black_height() == 1);
    CHECK(tree.keys() == (std::vector<int>{2, 3, 4}));
    CHECK(tree.check_invariants());

    CHECK(tree.erase(2));
    CHECK(tree.erase(3));
    CHECK(tree.erase(4));
    CHECK(tree.empty());
    CHECK(tree.height() == -1);
    CHECK(tree.black_height() == 0);
    CHECK(tree.rotations() == 2);
    CHECK(tree.check_invariants());
}

void test_comparison_counter()
{
    // One three-way comparison per node visited: the empty insert visits no
    // node, the second key visits the root, the third key visits two nodes.
    RedBlackTree tree;
    CHECK(tree.insert(10));
    CHECK(tree.comparisons() == 0);
    CHECK(tree.insert(20));
    CHECK(tree.comparisons() == 1);
    CHECK(tree.insert(30));
    CHECK(tree.comparisons() == 3);   // 2 for this insert, 3 in total

    tree.reset_comparisons();
    CHECK(tree.comparisons() == 0);
    CHECK(tree.contains(30));         // 20, then 30
    CHECK(tree.comparisons() == 2);
    CHECK(!tree.contains(99));        // 20, 30, then the sentinel
    CHECK(tree.comparisons() == 4);
    CHECK(!tree.insert(10));          // 20, then the equal 10
    CHECK(tree.comparisons() == 6);
}

void test_random_operations()
{
    constexpr int kKeys = 500;
    constexpr int kOperations = 5000;

    RedBlackTree tree;
    std::set<int> model;
    long long last_rotations = tree.rotations();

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
        CHECK(tree.black_height() >= 0);
        CHECK(tree.rotations() >= last_rotations);
        last_rotations = tree.rotations();
    }
    CHECK(tree.check_invariants());
}

void test_ascending_stress()
{
    constexpr int kCount = 10000;

    RedBlackTree tree;
    for (int key = 1; key <= kCount; ++key)
        CHECK(tree.insert(key));
    CHECK(tree.size() == static_cast<std::size_t>(kCount));
    CHECK(tree.height() <= height_bound(tree.size()));
    CHECK(tree.check_invariants());
    CHECK(tree.rotations() > 0);
    CHECK(tree.black_height() >= 1);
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
    CHECK(tree.black_height() == 0);
    CHECK(tree.check_invariants());
}

}  // namespace

int main()
{
    test_empty_tree();
    test_single_key();
    test_demo_contract();
    test_rotation_cases();
    test_black_height();
    test_duplicate_insert();
    test_erase_cases();
    test_erase_rotation();
    test_comparison_counter();
    test_random_operations();
    test_ascending_stress();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "red_black_tree: all tests passed\n";
    return EXIT_SUCCESS;
}
