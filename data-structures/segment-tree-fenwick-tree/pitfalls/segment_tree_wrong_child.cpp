// segment_tree_wrong_child.cpp - DO NOT COPY. This program keeps one bug from the
// recursive segment tree query: the right child is handed the range [mid, right]
// instead of [mid + 1, right]. The two child ranges then overlap at mid, the walk
// tests stored nodes against bounds that are shifted one slot to the left, and it
// counts a slot that is outside the requested range. The tree is built correctly;
// only the query is broken. The program prints the sum of 2..5 from the correct
// query and from the broken one.
//
// The broken query also carries a leaf guard, `2 * node >= tree.size()`, which is
// not part of the bug but is needed so the pitfall prints instead of running: with
// the overlapping bounds a two-slot range splits into itself and a literal version
// would never reach a leaf. The correct walk never needs the guard because its
// child ranges line up with the stored tree.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/segment_tree_wrong_child.cpp -o segment_tree_wrong_child
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr std::size_t kCount = 8;

// The power-of-two leaf array over the values 1..8, with the internal nodes
// holding the sum of their subtree.
std::vector<long long> build_tree()
{
    std::vector<long long> tree(2 * kCount, 0);
    for (std::size_t i = 0; i < kCount; ++i)
        tree[kCount + i] = static_cast<long long>(i) + 1;
    for (std::size_t node = kCount - 1; node > 0; --node)
        tree[node] = tree[2 * node] + tree[2 * node + 1];
    return tree;
}

// Correct query: the right child covers [mid + 1, node_right].
long long query_correct(const std::vector<long long>& tree, std::size_t node,
                        std::size_t node_left, std::size_t node_right, std::size_t left,
                        std::size_t right)
{
    if (right < node_left || node_right < left)
        return 0;
    if (left <= node_left && node_right <= right)
        return tree[node];
    const std::size_t mid = node_left + (node_right - node_left) / 2;
    return query_correct(tree, 2 * node, node_left, mid, left, right) +
           query_correct(tree, 2 * node + 1, mid + 1, node_right, left, right);
}

// Broken query: the right child is passed [mid, node_right], so the boundary at
// mid is inside both child ranges.
long long query_wrong_child(const std::vector<long long>& tree, std::size_t node,
                            std::size_t node_left, std::size_t node_right, std::size_t left,
                            std::size_t right)
{
    if (right < node_left || node_right < left)
        return 0;
    if (left <= node_left && node_right <= right)
        return tree[node];
    if (2 * node >= tree.size())
        return tree[node];   // stops the broken walk from splitting below the leaves
    const std::size_t mid = node_left + (node_right - node_left) / 2;
    return query_wrong_child(tree, 2 * node, node_left, mid, left, right) +
           query_wrong_child(tree, 2 * node + 1, mid, node_right, left, right);
}

}  // namespace

int main()
{
    std::cout << "segment_tree_wrong_child: the right-child query is passed [mid, right] "
                 "instead of [mid + 1, right]\n";

    const std::vector<long long> tree = build_tree();

    long long naive = 0;
    for (std::size_t index = 2; index <= 5; ++index)
        naive += static_cast<long long>(index) + 1;

    const long long correct = query_correct(tree, 1, 0, kCount - 1, 2, 5);
    const long long wrong = query_wrong_child(tree, 1, 0, kCount - 1, 2, 5);

    std::cout << "correct sum 2..5: " << correct << '\n';
    std::cout << "wrong right-child sum 2..5: " << wrong << '\n';
    std::cout << "the naive sum 2..5: " << naive << '\n';
    std::cout << "violated invariant: the right child range must start at mid + 1\n";

    return EXIT_SUCCESS;
}
