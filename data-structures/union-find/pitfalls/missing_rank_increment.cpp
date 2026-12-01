// missing_rank_increment.cpp - DO NOT COPY. Union by rank only works when the
// chosen root's rank is raised after an equal-rank merge. This program forgets
// that increment, so every root keeps rank 0, every merge looks like a tie and
// the second root is attached under the first. Ordered unions then build a
// chain of 10,000 nodes and the deepest find walks 9,999 parent hops. The
// correct version adds one ++rank[root_a] and keeps the tree one hop deep.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/missing_rank_increment.cpp -o missing_rank_increment
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr int kElements = 10000;

int find_root(const std::vector<int>& parent, int x)
{
    while (parent[static_cast<std::size_t>(x)] != x)
        x = parent[static_cast<std::size_t>(x)];
    return x;
}

// The broken merge: rank is compared but never raised, so the equal-rank branch
// is taken on every later merge as well.
void unite_missing_increment(std::vector<int>& parent, const std::vector<int>& rank,
                             int a, int b)
{
    int root_a = find_root(parent, a);
    int root_b = find_root(parent, b);
    if (root_a == root_b)
        return;
    if (rank[static_cast<std::size_t>(root_a)]
        < rank[static_cast<std::size_t>(root_b)]) {
        const int swap = root_a;
        root_a = root_b;
        root_b = swap;
    }
    // BUG: the increment of root_a's rank is missing. Every rank stays 0.
    parent[static_cast<std::size_t>(root_b)] = root_a;
}

// The correct merge: equal ranks raise the rank of the root that keeps the set.
void unite_by_rank(std::vector<int>& parent, std::vector<int>& rank, int a, int b)
{
    int root_a = find_root(parent, a);
    int root_b = find_root(parent, b);
    if (root_a == root_b)
        return;
    if (rank[static_cast<std::size_t>(root_a)]
        < rank[static_cast<std::size_t>(root_b)]) {
        const int swap = root_a;
        root_a = root_b;
        root_b = swap;
    }
    if (rank[static_cast<std::size_t>(root_a)]
        == rank[static_cast<std::size_t>(root_b)]) {
        ++rank[static_cast<std::size_t>(root_a)];
    }
    parent[static_cast<std::size_t>(root_b)] = root_a;
}

// The deepest final find: the largest number of parent hops over all elements.
int max_depth(const std::vector<int>& parent)
{
    int deepest = 0;
    for (int x = 0; x < kElements; ++x) {
        int hops = 0;
        int current = x;
        while (parent[static_cast<std::size_t>(current)] != current) {
            current = parent[static_cast<std::size_t>(current)];
            ++hops;
        }
        if (hops > deepest)
            deepest = hops;
    }
    return deepest;
}

std::vector<int> identity_parents()
{
    std::vector<int> parent(static_cast<std::size_t>(kElements));
    for (int i = 0; i < kElements; ++i)
        parent[static_cast<std::size_t>(i)] = i;
    return parent;
}

}  // namespace

int main()
{
    std::cout << "missing_rank_increment: rank is never incremented, so every merge "
                 "looks like a tie\n";
    std::cout << "ordered unions: union(i, i - 1) for i = 1 to 9999\n";

    // The ordered case: each new element joins the set built before it, and the
    // new element is the first argument. With rank frozen at 0 every merge is a
    // tie, so the new element becomes the root and the set becomes a chain.
    std::vector<int> parent = identity_parents();
    const std::vector<int> frozen_rank(static_cast<std::size_t>(kElements), 0);
    for (int i = 1; i < kElements; ++i)
        unite_missing_increment(parent, frozen_rank, i, i - 1);
    std::cout << "max depth with the missing increment: " << max_depth(parent) << '\n';

    // The same union order with the rank increment restores the star.
    parent = identity_parents();
    std::vector<int> rank(static_cast<std::size_t>(kElements), 0);
    for (int i = 1; i < kElements; ++i)
        unite_by_rank(parent, rank, i, i - 1);
    std::cout << "max depth with union by rank: " << max_depth(parent) << '\n';

    return EXIT_SUCCESS;
}
