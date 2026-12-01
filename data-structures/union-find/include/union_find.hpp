// union_find.hpp - UnionFind: a disjoint-set forest over the ints 0..n-1.
// Each element has a parent index and a root is its own parent; a set is one
// tree and the forest is the collection of sets. find() returns the root with
// full path compression: the first walk finds the root, the second points every
// node on the path straight at it, so a later find of any of those nodes is one
// hop. union_sets() links two roots by rank: the lower rank hangs under the
// higher rank, and equal ranks hang the second root under the first and raise
// the first root's rank by one. A tree whose root has rank r holds at least 2^r
// elements, so the height is at most log2(n). The class also keeps each tree's
// element count (tree_size) and the number of disjoint sets (component_count).
// Indexes outside 0..n-1 are rejected: find, rank_of, tree_size and depth_of
// throw std::out_of_range, while the operations that answer a question with a
// bool (union_sets, connected) return false.
#ifndef MYCPLUS_UNION_FIND_HPP
#define MYCPLUS_UNION_FIND_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

class UnionFind {
public:
    // n singleton sets: parent[i] = i, rank 0, size 1, n components. n must be
    // at least 1; anything else throws std::invalid_argument.
    explicit UnionFind(int element_count)
        : component_count_(element_count)
    {
        if (element_count < 1)
            throw std::invalid_argument("UnionFind: element count must be at least 1");
        const std::size_t count = static_cast<std::size_t>(element_count);
        parent_.resize(count);
        rank_.assign(count, 0);
        size_.assign(count, 1);
        for (std::size_t i = 0; i < count; ++i)
            parent_[i] = static_cast<int>(i);
    }

    // Root of x with full path compression. Every node on the path from x to
    // the root points at the root afterwards.
    [[nodiscard]] int find(int x)
    {
        if (!in_range(x))
            throw std::out_of_range("UnionFind::find: element index out of range");
        int root = x;
        while (parent_[root] != root)
            root = parent_[root];
        // Second walk: flatten the path. The loop stops at the root, which
        // already points at itself.
        while (parent_[x] != x) {
            const int next = parent_[x];
            parent_[x] = root;
            x = next;
        }
        return root;
    }

    // Merges the sets that hold a and b and returns true; returns false when the
    // two elements are already in one set or either index is out of range.
    [[nodiscard]] bool union_sets(int a, int b)
    {
        if (!in_range(a) || !in_range(b))
            return false;
        int root_a = find(a);
        int root_b = find(b);
        if (root_a == root_b)
            return false;
        if (rank_[root_a] < rank_[root_b])
            std::swap(root_a, root_b);
        if (rank_[root_a] == rank_[root_b])
            ++rank_[root_a];
        parent_[root_b] = root_a;
        size_[root_a] += size_[root_b];
        --component_count_;
        return true;
    }

    // True when a and b are in one set; false when they are not or either index
    // is out of range.
    [[nodiscard]] bool connected(int a, int b)
    {
        if (!in_range(a) || !in_range(b))
            return false;
        return find(a) == find(b);
    }

    // Number of disjoint sets, maintained by union_sets.
    [[nodiscard]] int component_count() const noexcept { return component_count_; }

    // Rank of the root of x, the union-by-rank diagnostic.
    [[nodiscard]] int rank_of(int x)
    {
        if (!in_range(x))
            throw std::out_of_range("UnionFind::rank_of: element index out of range");
        return rank_[find(x)];
    }

    // Number of elements in the tree that holds x.
    [[nodiscard]] int tree_size(int x)
    {
        if (!in_range(x))
            throw std::out_of_range("UnionFind::tree_size: element index out of range");
        return size_[find(x)];
    }

    // Parent hops from x to its root, counted without compressing the path. The
    // tests use this diagnostic to check that find flattens the whole path; the
    // algorithms never call it.
    [[nodiscard]] int depth_of(int x) const
    {
        if (!in_range(x))
            throw std::out_of_range("UnionFind::depth_of: element index out of range");
        int hops = 0;
        while (parent_[x] != x) {
            x = parent_[x];
            ++hops;
        }
        return hops;
    }

private:
    // True when x names an element and not a negative index.
    [[nodiscard]] bool in_range(int x) const noexcept
    {
        return x >= 0 && static_cast<std::size_t>(x) < parent_.size();
    }

    std::vector<int> parent_;  // parent_[i] is the parent of i; a root is its own parent
    std::vector<int> rank_;    // rank_[root] is an upper bound on the tree height
    std::vector<int> size_;    // size_[root] is the number of elements in the tree
    int component_count_;      // number of disjoint sets
};

#endif
