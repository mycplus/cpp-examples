// height_experiment.cpp - compares the height of an unbalanced BST with the
// height of the AVL tree on the same keys, for N = 100, 1,000, 10,000 and
// 100,000. The sorted BST inserts 1..N in ascending order and is a chain of
// height N-1. The random BST inserts the same keys in a deterministic
// pseudo-random permutation: a 64-bit xorshift seeded with 88172645463325252
// (0x0139408D3F1C3A44) and a Fisher-Yates shuffle, the same seed and generator
// as the C version, so the two programs print identical numbers. The AVL tree
// inserts the ascending keys and its height is checked against the AVL bound
// ceil(1.4405 * log2(N + 2) - 0.3277). Heights are counted in edges by tracking
// each insertion's depth, so no recursive height walks are needed.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/height_experiment.cpp -o height_experiment
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

#include "avl_tree.hpp"

namespace {

// Fixed seed shared with the C version. The generator is a 64-bit xorshift.
constexpr std::uint64_t kSeed = 88172645463325252ULL;

std::uint64_t next_random(std::uint64_t& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// An unbalanced BST held in three parallel arrays, one slot per node. Building
// 100,000 nodes costs one allocation, and insert() returns the depth at which
// the key landed, so the height is the largest depth seen.
class PlainBst {
public:
    explicit PlainBst(int capacity)
    {
        keys_.reserve(static_cast<std::size_t>(capacity));
        left_.reserve(static_cast<std::size_t>(capacity));
        right_.reserve(static_cast<std::size_t>(capacity));
    }

    // Inserts a key that is not in the tree yet.
    void insert(int key)
    {
        const int index = static_cast<int>(keys_.size());
        keys_.push_back(key);
        left_.push_back(kNone);
        right_.push_back(kNone);
        if (root_ == kNone) {
            root_ = index;
            return;
        }
        int current = root_;
        int depth = 0;
        while (true) {
            ++depth;
            if (key < keys_[static_cast<std::size_t>(current)]) {
                const int child = left_[static_cast<std::size_t>(current)];
                if (child == kNone) {
                    left_[static_cast<std::size_t>(current)] = index;
                    break;
                }
                current = child;
            } else {
                const int child = right_[static_cast<std::size_t>(current)];
                if (child == kNone) {
                    right_[static_cast<std::size_t>(current)] = index;
                    break;
                }
                current = child;
            }
        }
        if (depth > height_)
            height_ = depth;
    }

    [[nodiscard]] int height() const noexcept { return height_; }
    [[nodiscard]] int size() const noexcept { return static_cast<int>(keys_.size()); }

private:
    static constexpr int kNone = -1;

    std::vector<int> keys_;
    std::vector<int> left_;
    std::vector<int> right_;
    int root_ = kNone;
    int height_ = -1;
};

// The keys 1..N in the deterministic pseudo-random order both versions share.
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

// ceil(1.4405 * log2(N + 2) - 0.3277): the AVL height bound this experiment
// checks the measured height against.
long long avl_bound(int n)
{
    const double value = 1.4405 * std::log2(static_cast<double>(n) + 2.0) - 0.3277;
    return static_cast<long long>(std::ceil(value));
}

// One row of the table.
struct Row {
    int n;
    int bst_sorted;
    int bst_random;
    int avl_height;
    long long avl_bound;
    long long avl_rotations;
};

void print_header()
{
    std::cout << std::left << std::setw(9) << "N" << std::setw(12) << "bst_sorted"
              << std::setw(12) << "bst_random" << std::setw(12) << "avl_height"
              << std::setw(11) << "avl_bound" << "avl_rotations" << '\n';
}

void print_row(const Row& row)
{
    std::cout << std::left << std::setw(9) << row.n << std::setw(12) << row.bst_sorted
              << std::setw(12) << row.bst_random << std::setw(12) << row.avl_height
              << std::setw(11) << row.avl_bound << row.avl_rotations << '\n';
}

}  // namespace

int main()
{
    const int sizes[] = {100, 1000, 10000, 100000};

    std::uint64_t state = kSeed;
    std::vector<Row> rows;
    bool ok = true;

    for (const int n : sizes) {
        PlainBst sorted_bst(n);
        for (int key = 1; key <= n; ++key)
            sorted_bst.insert(key);

        PlainBst random_bst(n);
        const std::vector<int> order = shuffled_keys(n, state);
        for (const int key : order)
            random_bst.insert(key);

        AvlTree avl;
        for (int key = 1; key <= n; ++key)
            avl.insert(key);

        const Row row{n, sorted_bst.height(), random_bst.height(), avl.height(),
                      avl_bound(n), avl.rotations()};
        rows.push_back(row);

        if (row.bst_sorted != n - 1) {
            std::cerr << "N=" << n << ": sorted BST height " << row.bst_sorted
                      << " is not N-1\n";
            ok = false;
        }
        if (sorted_bst.size() != n || random_bst.size() != n) {
            std::cerr << "N=" << n << ": an unbalanced BST lost keys\n";
            ok = false;
        }
        if (avl.size() != static_cast<std::size_t>(n)) {
            std::cerr << "N=" << n << ": the AVL tree lost keys\n";
            ok = false;
        }
        if (!avl.check_invariants()) {
            std::cerr << "N=" << n << ": the AVL invariants do not hold\n";
            ok = false;
        }
        if (row.avl_height > row.avl_bound) {
            std::cerr << "N=" << n << ": AVL height " << row.avl_height
                      << " exceeds the bound " << row.avl_bound << '\n';
            ok = false;
        }
    }

    print_header();
    for (const Row& row : rows)
        print_row(row);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
