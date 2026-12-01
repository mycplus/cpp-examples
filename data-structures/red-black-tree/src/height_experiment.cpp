// height_experiment.cpp - builds the red-black tree and an insert-only AVL tree
// from the same key sequence for N = 100, 1,000, 10,000 and 100,000, once in
// ascending order and once in a fixed pseudo-random permutation. It prints the
// heights in edges and the single-rotation counts for both trees.
//
// The permutation is a Fisher-Yates shuffle driven by a 64-bit xorshift seeded
// with 88172645463325252 (0x0139408D3F1C3A44), the same seed and generator the
// AVL and C versions use, so every language prints identical bytes. One state
// value is carried across the four sizes in ascending N order: for each N the
// sorted row is built first, then the random row draws its shuffle from the
// carried state.
//
// The AVL helper is deliberately local: this experiment only inserts, so it
// keeps a stored height in each node, rebalances on the way back up and counts
// one rotation per single rotation, exactly like the AVL article's AvlTree, and
// the sorted AVL heights and rotation counts must match that article. The
// red-black side is the article's RedBlackTree, so the rotation counter is the
// CLRS rotation count. Both trees are checked before a row is printed: the
// red-black tree must satisfy all five properties and the height bound
// 2 log2(n + 1), and the AVL helper must satisfy the balance rule.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/height_experiment.cpp -o height_experiment
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

#include "red_black_tree.hpp"

namespace {

// Fixed seed shared with the AVL and C versions. The generator is a 64-bit
// xorshift and the state is passed by reference so it carries across sizes.
constexpr std::uint64_t kSeed = 88172645463325252ULL;

std::uint64_t next_random(std::uint64_t& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// The keys 1..N in the deterministic pseudo-random order every version shares.
std::vector<int> shuffled_keys(int n, std::uint64_t& state)
{
    std::vector<int> values(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        values[static_cast<std::size_t>(i)] = i + 1;
    for (int i = n - 1; i > 0; --i) {
        const std::uint64_t span = static_cast<std::uint64_t>(i + 1);
        const int j = static_cast<int>(next_random(state) % span);
        std::swap(values[static_cast<std::size_t>(i)], values[static_cast<std::size_t>(j)]);
    }
    return values;
}

// An insert-only AVL tree held in raw nodes. Only what this experiment needs:
// insert, the height in edges, the single-rotation count and a balance check.
class InsertOnlyAvl {
    struct Node {
        int key;
        int height;
        Node* left;
        Node* right;
    };

public:
    InsertOnlyAvl() = default;
    ~InsertOnlyAvl() { destroy(root_); }

    InsertOnlyAvl(const InsertOnlyAvl&) = delete;
    InsertOnlyAvl& operator=(const InsertOnlyAvl&) = delete;

    // Inserts a key that is not already in the tree.
    void insert(int key) { root_ = insert_node(root_, key); }

    [[nodiscard]] int height() const noexcept
    {
        return root_ == nullptr ? -1 : root_->height;
    }

    [[nodiscard]] long long rotations() const noexcept { return rotations_; }

    // True when every stored height is the real subtree height and every
    // balance factor is in -1..1.
    [[nodiscard]] bool check_invariants() const noexcept
    {
        bool ok = true;
        (void)validate(root_, ok);
        return ok;
    }

private:
    [[nodiscard]] static int height_of(const Node* node) noexcept
    {
        return node == nullptr ? -1 : node->height;
    }

    static void update_height(Node* node) noexcept
    {
        const int left = height_of(node->left);
        const int right = height_of(node->right);
        node->height = 1 + (left > right ? left : right);
    }

    static int balance_of(const Node* node) noexcept
    {
        return height_of(node->left) - height_of(node->right);
    }

    // A single left rotation, the mirror image of rotate_right, plus one on the
    // rotation counter.
    Node* rotate_left(Node* node) noexcept
    {
        Node* new_root = node->right;
        node->right = new_root->left;
        update_height(node);
        new_root->left = node;
        update_height(new_root);
        ++rotations_;
        return new_root;
    }

    Node* rotate_right(Node* node) noexcept
    {
        Node* new_root = node->left;
        node->left = new_root->right;
        update_height(node);
        new_root->right = node;
        update_height(new_root);
        ++rotations_;
        return new_root;
    }

    // Recursive insert with the AVL article's four rotation cases: a double
    // rotation costs 2 because each single rotation counts once.
    Node* insert_node(Node* node, int key)
    {
        if (node == nullptr)
            return new Node{key, 0, nullptr, nullptr};
        if (key < node->key)
            node->left = insert_node(node->left, key);
        else
            node->right = insert_node(node->right, key);

        update_height(node);
        const int balance = balance_of(node);
        if (balance > 1) {
            if (balance_of(node->left) < 0)
                node->left = rotate_left(node->left);
            return rotate_right(node);
        }
        if (balance < -1) {
            if (balance_of(node->right) > 0)
                node->right = rotate_right(node->right);
            return rotate_left(node);
        }
        return node;
    }

    // Recomputes the real height of a subtree and reports whether the stored
    // height and the balance factor at every node agree with it.
    static int validate(const Node* node, bool& ok) noexcept
    {
        if (node == nullptr)
            return -1;
        const int left = validate(node->left, ok);
        const int right = validate(node->right, ok);
        const int real_height = 1 + (left > right ? left : right);
        if (node->height != real_height)
            ok = false;
        if (left - right < -1 || left - right > 1)
            ok = false;
        return real_height;
    }

    void destroy(Node* node) noexcept
    {
        if (node == nullptr)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    Node* root_ = nullptr;
    long long rotations_ = 0;
};

// One row of the table.
struct Row {
    int n;
    const char* order;
    int rb_height;
    long long rb_rotations;
    int avl_height;
    long long avl_rotations;
};

void print_header()
{
    std::cout << std::left << std::setw(9) << "N" << std::setw(8) << "order"
              << std::setw(11) << "rb_height" << std::setw(14) << "rb_rotations"
              << std::setw(12) << "avl_height" << "avl_rotations" << '\n';
}

void print_row(const Row& row)
{
    std::cout << std::left << std::setw(9) << row.n << std::setw(8) << row.order
              << std::setw(11) << row.rb_height << std::setw(14) << row.rb_rotations
              << std::setw(12) << row.avl_height << row.avl_rotations << '\n';
}

}  // namespace

int main()
{
    const int sizes[] = {100, 1000, 10000, 100000};
    // The AVL article's measured sorted-order results, repeated here as a check
    // that this helper really is the same tree the AVL article describes.
    const int expected_avl_heights[] = {6, 9, 13, 16};
    const long long expected_avl_rotations[] = {93, 990, 9986, 99983};

    std::uint64_t state = kSeed;
    std::vector<Row> rows;
    bool ok = true;

    for (std::size_t index = 0; index < 4; ++index) {
        const int n = sizes[index];

        // The two orders: ascending 1..N and the shared pseudo-random
        // permutation drawn from the carried generator state.
        std::vector<int> sorted_keys(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i)
            sorted_keys[static_cast<std::size_t>(i)] = i + 1;
        const std::vector<int> random_keys = shuffled_keys(n, state);

        const std::vector<int>* orders[] = {&sorted_keys, &random_keys};
        const char* order_names[] = {"sorted", "random"};
        for (std::size_t order_index = 0; order_index < 2; ++order_index) {
            const std::vector<int>& keys = *orders[order_index];

            RedBlackTree tree;
            for (const int key : keys)
                tree.insert(key);

            InsertOnlyAvl avl;
            for (const int key : keys)
                avl.insert(key);

            rows.push_back(Row{n, order_names[order_index], tree.height(),
                               tree.rotations(), avl.height(), avl.rotations()});

            if (tree.size() != static_cast<std::size_t>(n)) {
                std::cerr << "N=" << n << " " << order_names[order_index]
                          << ": the red-black tree lost keys\n";
                ok = false;
            }
            if (!tree.check_invariants()) {
                std::cerr << "N=" << n << " " << order_names[order_index]
                          << ": the red-black invariants do not hold\n";
                ok = false;
            }
            const double rb_bound = 2.0 * std::log2(static_cast<double>(n) + 1.0);
            if (static_cast<double>(tree.height()) > rb_bound) {
                std::cerr << "N=" << n << " " << order_names[order_index]
                          << ": red-black height " << tree.height()
                          << " exceeds 2 log2(n + 1) = " << rb_bound << '\n';
                ok = false;
            }
            if (tree.black_height() < 0) {
                std::cerr << "N=" << n << " " << order_names[order_index]
                          << ": the black-height diagnostic is negative\n";
                ok = false;
            }
            if (!avl.check_invariants()) {
                std::cerr << "N=" << n << " " << order_names[order_index]
                          << ": the AVL invariants do not hold\n";
                ok = false;
            }

            if (order_index == 0) {
                if (avl.height() != expected_avl_heights[index]) {
                    std::cerr << "N=" << n << " sorted: AVL height " << avl.height()
                              << " does not match the AVL article's "
                              << expected_avl_heights[index] << '\n';
                    ok = false;
                }
                if (avl.rotations() != expected_avl_rotations[index]) {
                    std::cerr << "N=" << n << " sorted: AVL rotations "
                              << avl.rotations() << " do not match the AVL article's "
                              << expected_avl_rotations[index] << '\n';
                    ok = false;
                }
            }
        }
    }

    print_header();
    for (const Row& row : rows)
        print_row(row);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
