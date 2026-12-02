// lookup_experiment.cpp - the article's lookup comparison: a skip list against
// an insert-only AVL tree built from the same keys.
//
// For each N in 1,000, 10,000 and 100,000 the program builds a fresh skip list
// from the keys 0..N-1 with the generator and seed from skip_list.hpp, searches
// every key once and records the total number of key comparisons; then it grows
// an AVL tree with one insert per key, in the same ascending order, searches
// every key once with the same counting rule and records the AVL height. Both
// structures are measured after a counter reset, so the rows compare the
// searches only, not the builds. Averages print with three decimals.
//
// The AVL helper is local to this file on purpose: the article uses it as the
// balanced-tree reference, and the tree itself is not part of the skip list.
// Its height is in edges (a leaf is 0, an empty tree is -1), and its search
// counts one comparison per node visited, the same unit as the skip list's
// forward-pointer inspections.
//
// Every input is deterministic, so the C companion prints the same bytes. The
// program checks that every key was found in both structures and that the AVL
// height is inside the range a balanced tree can occupy, then exits non-zero
// otherwise.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/lookup_experiment.cpp -o lookup_experiment
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>

#include "skip_list.hpp"

namespace {

constexpr std::size_t kSizes[] = {1000, 10000, 100000};

// One AVL node: a key, its height in edges, and two owned children. The tree is
// insert-only in this experiment, so no parent pointer is needed.
struct AvlNode {
    explicit AvlNode(int value) noexcept : key(value) {}

    int key;
    int height = 0;
    std::unique_ptr<AvlNode> left;
    std::unique_ptr<AvlNode> right;
};

// Height of a subtree in edges: -1 for an empty subtree.
int subtree_height(const std::unique_ptr<AvlNode>& node) noexcept
{
    return node == nullptr ? -1 : node->height;
}

// Balance factor of a node, left height minus right height.
int balance_factor(const std::unique_ptr<AvlNode>& node) noexcept
{
    return subtree_height(node->left) - subtree_height(node->right);
}

void refresh_height(AvlNode& node) noexcept
{
    node.height = 1 + std::max(subtree_height(node.left), subtree_height(node.right));
}

// The four rotations and the rebalancing step. The insertions are 0..N-1 in
// ascending order, so only right-heavy nodes on the right spine can occur, but
// the helper implements all four cases like a general AVL tree.
std::unique_ptr<AvlNode> rotate_left(std::unique_ptr<AvlNode> root)
{
    std::unique_ptr<AvlNode> pivot = std::move(root->right);
    root->right = std::move(pivot->left);
    refresh_height(*root);
    pivot->left = std::move(root);
    refresh_height(*pivot);
    return pivot;
}

std::unique_ptr<AvlNode> rotate_right(std::unique_ptr<AvlNode> root)
{
    std::unique_ptr<AvlNode> pivot = std::move(root->left);
    root->left = std::move(pivot->right);
    refresh_height(*root);
    pivot->right = std::move(root);
    refresh_height(*pivot);
    return pivot;
}

std::unique_ptr<AvlNode> rebalance(std::unique_ptr<AvlNode> node)
{
    refresh_height(*node);
    const int factor = balance_factor(node);
    if (factor > 1) {
        if (balance_factor(node->left) < 0)
            node->left = rotate_left(std::move(node->left));
        return rotate_right(std::move(node));
    }
    if (factor < -1) {
        if (balance_factor(node->right) > 0)
            node->right = rotate_right(std::move(node->right));
        return rotate_left(std::move(node));
    }
    return node;
}

// Recursive insert. The keys are unique; a duplicate would be ignored. The
// recursion depth is the tree height, about 1.44 log2(N), so it is shallow.
std::unique_ptr<AvlNode> insert(std::unique_ptr<AvlNode> node, int key)
{
    if (node == nullptr)
        return std::make_unique<AvlNode>(key);
    if (key < node->key)
        node->left = insert(std::move(node->left), key);
    else if (key > node->key)
        node->right = insert(std::move(node->right), key);
    else
        return node;
    return rebalance(std::move(node));
}

// The one rule both structures are measured with: a successful search counts
// one comparison per node (skip list: forward pointer) visited. The descent
// below records one counter increment per loop iteration.
struct SearchResult {
    long long comparisons;
    bool found;
};

SearchResult avl_search(const AvlNode* root, int key) noexcept
{
    SearchResult result{0, false};
    const AvlNode* node = root;
    while (node != nullptr) {
        ++result.comparisons;
        if (key == node->key) {
            result.found = true;
            break;
        }
        node = key < node->key ? node->left.get() : node->right.get();
    }
    return result;
}

// Minimal height in edges of any binary tree with count nodes: the height of a
// complete tree. A correct AVL tree is never shorter than this and never taller
// than the AVL bound.
int floor_log2(std::size_t count) noexcept
{
    int result = 0;
    std::size_t power = 1;
    while (power * 2 <= count) {
        power *= 2;
        ++result;
    }
    return result;
}

void print_row(std::size_t count, double skip_average, double avl_average, int skip_max_level,
               int avl_height)
{
    std::cout << std::left << std::setw(9) << count << std::fixed << std::setprecision(3)
              << std::setw(10) << skip_average << std::setw(9) << avl_average << std::setw(16)
              << skip_max_level << avl_height << '\n';
}

}  // namespace

int main()
{
    bool ok = true;
    std::cout << "lookups: every key searched once\n";
    std::cout << "N        skip_cmp  avl_cmp  skip_max_level  avl_height\n";

    for (const std::size_t count : kSizes) {
        SkipList list;
        for (std::size_t key = 0; key < count; ++key)
            list.insert(static_cast<int>(key));
        if (list.size() != count) {
            std::cerr << "the skip list holds " << list.size() << " keys at N=" << count << '\n';
            ok = false;
        }

        list.reset_comparisons();
        std::size_t skip_found = 0;
        for (std::size_t key = 0; key < count; ++key) {
            if (list.contains(static_cast<int>(key)))
                ++skip_found;
        }
        const long long skip_comparisons = list.comparisons();
        const int skip_max_level = list.max_level();

        std::unique_ptr<AvlNode> root;
        for (std::size_t key = 0; key < count; ++key)
            root = insert(std::move(root), static_cast<int>(key));

        long long avl_comparisons = 0;
        std::size_t avl_found = 0;
        for (std::size_t key = 0; key < count; ++key) {
            const SearchResult result = avl_search(root.get(), static_cast<int>(key));
            avl_comparisons += result.comparisons;
            if (result.found)
                ++avl_found;
        }
        const int avl_height = root == nullptr ? -1 : root->height;

        if (skip_found != count || avl_found != count) {
            std::cerr << "a search missed a key at N=" << count << '\n';
            ok = false;
        }
        const int shortest = floor_log2(count);
        if (avl_height < shortest || avl_height > 2 * shortest + 1) {
            std::cerr << "the AVL height " << avl_height << " is outside the expected range at N="
                      << count << '\n';
            ok = false;
        }

        const double skip_average =
            static_cast<double>(skip_comparisons) / static_cast<double>(count);
        const double avl_average = static_cast<double>(avl_comparisons) / static_cast<double>(count);
        print_row(count, skip_average, avl_average, skip_max_level, avl_height);
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
