// range_sum.hpp - three range-sum structures over int values: PrefixArray,
// Fenwick (a binary indexed tree) and SegmentTree.
//
// All three answer the same questions over an array of n int values indexed
// 0..n-1:
//   build(values)     initialises from values; n >= 1
//   add(index, delta) values[index] += delta, 0 <= index < n
//   sum(left, right)  values[left] + ... + values[right], inclusive,
//                     0 <= left <= right < n
//   total()           the sum of the whole array
// Every stored sum is a long long, so a full range sum cannot overflow for the
// array sizes the article uses. Fenwick::slots() is the number of slots its
// 1-indexed array keeps (n + 1), and SegmentTree::height() is the height in
// edges of the power-of-two leaf array (0 for n = 1); both are the diagnostics
// the demo prints.
//
// PrefixArray stores prefix[i] = values[0] + ... + values[i]. A range sum is
// one subtraction, but add() has to add the delta to every prefix entry after
// the index, which is O(n) in the worst case. That rebuild is the cost the
// mixed workload measures against the two trees.
//
// Fenwick stores tree[i] = sum of the values in the block of length i & -i that
// ends at index i, on a 1-indexed array whose slot 0 is unused. add() walks
// up with i += i & -i and sum() walks down with i -= i & -i, so both cost
// O(log n) time and the array costs n + 1 slots. build() fills the leaves and
// folds them into their parents in O(n) instead of n adds.
//
// SegmentTree stores the n values in the leaves of a complete binary tree whose
// leaf count is the smallest power of two that is at least n; the extra leaves
// stay zero. Each internal node stores the sum of its subtree. add() updates
// the leaf and every ancestor, and sum() is the recursive walk that splits the
// requested inclusive range at the node's midpoint and stops at nodes that are
// fully inside the range, so both cost O(log n) and the array costs between 2n
// and 4n slots. height() reports the number of edges from the root to a leaf.
#ifndef MYCPLUS_RANGE_SUM_HPP
#define MYCPLUS_RANGE_SUM_HPP

#include <cstddef>
#include <vector>

namespace range_sum_detail {

// The low bit of a 1-indexed tree position: the size of the block that ends at
// i, normally written i & -i. For an unsigned type the two's complement negation
// is 0 - i, so the bits are the same and MSVC /W4 does not warn about a unary
// minus applied to an unsigned value.
[[nodiscard]] constexpr std::size_t low_bit(std::size_t i) noexcept
{
    return i & (0 - i);
}

}  // namespace range_sum_detail

class PrefixArray {
public:
    // Recomputes every prefix sum from values. values must not be empty.
    void build(const std::vector<int>& values)
    {
        prefix_.assign(values.size(), 0);
        long long running = 0;
        for (std::size_t i = 0; i < values.size(); ++i) {
            running += values[i];
            prefix_[i] = running;
        }
    }

    // values[index] += delta, then rebuilds every prefix entry after index.
    // The restart is what makes the update O(n) in the worst case.
    void add(std::size_t index, long long delta)
    {
        prefix_[index] += delta;
        for (std::size_t i = index + 1; i < prefix_.size(); ++i)
            prefix_[i] += delta;
    }

    // Prefix sums make an inclusive range sum two lookups and a subtraction.
    [[nodiscard]] long long sum(std::size_t left, std::size_t right) const
    {
        const long long before = left == 0 ? 0 : prefix_[left - 1];
        return prefix_[right] - before;
    }

    [[nodiscard]] long long total() const { return prefix_.empty() ? 0 : prefix_.back(); }

private:
    std::vector<long long> prefix_;
};

class Fenwick {
public:
    // O(n) build: the values land in slots 1..n, then each slot is folded into
    // the slot that covers its range, which is slot i + (i & -i).
    void build(const std::vector<int>& values)
    {
        tree_.assign(values.size() + 1, 0);
        for (std::size_t i = 0; i < values.size(); ++i)
            tree_[i + 1] = values[i];
        for (std::size_t i = 1; i < tree_.size(); ++i) {
            const std::size_t parent = i + range_sum_detail::low_bit(i);
            if (parent < tree_.size())
                tree_[parent] += tree_[i];
        }
    }

    // values[index] += delta. The walk visits every node whose block covers
    // index, which is why the low bit i & -i is the whole trick.
    void add(std::size_t index, long long delta)
    {
        for (std::size_t i = index + 1; i < tree_.size(); i += range_sum_detail::low_bit(i))
            tree_[i] += delta;
    }

    // Inclusive range sum from two prefix sums.
    [[nodiscard]] long long sum(std::size_t left, std::size_t right) const
    {
        return prefix_sum(right + 1) - prefix_sum(left);
    }

    [[nodiscard]] long long total() const { return prefix_sum(tree_.size() - 1); }

    // Number of slots in the 1-indexed array, n + 1; slot 0 is unused. The
    // demo prints it to show the tree's memory shape.
    [[nodiscard]] std::size_t slots() const noexcept { return tree_.size(); }

private:
    // Sum of the first count values, 0 <= count <= n.
    [[nodiscard]] long long prefix_sum(std::size_t count) const
    {
        long long result = 0;
        for (std::size_t i = count; i > 0; i -= range_sum_detail::low_bit(i))
            result += tree_[i];
        return result;
    }

    std::vector<long long> tree_;   // 1-indexed; slot 0 is never used
};

class SegmentTree {
public:
    // Lays the values out in the leaves of the smallest complete binary tree
    // that covers them and folds the leaves upwards into the internal nodes.
    void build(const std::vector<int>& values)
    {
        leaf_count_ = 1;
        height_ = 0;
        while (leaf_count_ < values.size()) {
            leaf_count_ <<= 1;
            ++height_;
        }
        tree_.assign(2 * leaf_count_, 0);
        for (std::size_t i = 0; i < values.size(); ++i)
            tree_[leaf_count_ + i] = values[i];
        for (std::size_t node = leaf_count_ - 1; node > 0; --node)
            tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
    }

    // values[index] += delta. Every ancestor of the leaf covers the index, so
    // each of them takes the delta too.
    void add(std::size_t index, long long delta)
    {
        for (std::size_t node = leaf_count_ + index; node > 0; node >>= 1)
            tree_[node] += delta;
    }

    // Inclusive range sum: the recursive partition over the leaf array.
    [[nodiscard]] long long sum(std::size_t left, std::size_t right) const
    {
        return query(1, 0, leaf_count_ - 1, left, right);
    }

    [[nodiscard]] long long total() const { return tree_[1]; }

    // Height in edges from the root down to a leaf: 0 for n = 1. The padded
    // leaves count, so the answer is ceil(log2(n)) for n > 1.
    [[nodiscard]] int height() const noexcept { return height_; }

    // Number of leaves including the padding to the next power of two.
    [[nodiscard]] std::size_t leaf_count() const noexcept { return leaf_count_; }

private:
    // Sum of the values in [left, right] that fall inside the node's inclusive
    // range [node_left, node_right]. A node that is fully inside the query
    // range answers from its stored sum; a node that is only partly inside is
    // split at mid, and the two halves are asked separately.
    [[nodiscard]] long long query(std::size_t node, std::size_t node_left,
                                  std::size_t node_right, std::size_t left,
                                  std::size_t right) const
    {
        if (right < node_left || node_right < left)
            return 0;
        if (left <= node_left && node_right <= right)
            return tree_[node];
        const std::size_t mid = node_left + (node_right - node_left) / 2;
        return query(2 * node, node_left, mid, left, right) +
               query(2 * node + 1, mid + 1, node_right, left, right);
    }

    std::vector<long long> tree_;
    std::size_t leaf_count_ = 0;
    int height_ = 0;
};

#endif
