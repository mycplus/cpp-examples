// test_union_find.cpp - tests for union_find.hpp: the single-element and
// constructor validation cases, the demo sequence, the union-by-rank convention,
// full path compression through the depth diagnostic, out-of-range rejection,
// the rank and size invariants, a 20,000-operation differential run against a
// relabelled-vector model with a full check after every batch, and a balanced
// 10,000-element build that reaches rank 13 and is flattened by one find pass.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_union_find.cpp -o test_union_find
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "union_find.hpp"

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

template <typename Exception, typename Callable>
void check_throws(Callable call, const char* expr, int line)
{
    try {
        call();
    } catch (const Exception&) {
        return;
    } catch (...) {
        std::cerr << __FILE__ << ':' << line << ": CHECK_THROWS failed: " << expr
                  << " threw the wrong type\n";
        ++failures;
        return;
    }
    std::cerr << __FILE__ << ':' << line << ": CHECK_THROWS failed: " << expr
              << " did not throw\n";
    ++failures;
}
#define CHECK_THROWS(type, call) check_throws<type>([&] { (void)(call); }, #call, __LINE__)

std::uint64_t rng_state = 88172645463325252ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

// An inclusive range of ints.
int random_int(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

void test_single_element()
{
    UnionFind sets(1);
    CHECK(sets.component_count() == 1);
    CHECK(sets.find(0) == 0);
    CHECK(sets.connected(0, 0));
    CHECK(!sets.union_sets(0, 0));
    CHECK(sets.component_count() == 1);
    CHECK(sets.rank_of(0) == 0);
    CHECK(sets.tree_size(0) == 1);
    CHECK(sets.depth_of(0) == 0);
}

void test_constructor_validation()
{
    CHECK_THROWS(std::invalid_argument, UnionFind(0));
    CHECK_THROWS(std::invalid_argument, UnionFind(-7));
}

void test_demo_sequence()
{
    UnionFind sets(6);
    CHECK(sets.component_count() == 6);
    CHECK(sets.union_sets(0, 1));
    CHECK(sets.component_count() == 5);
    CHECK(sets.union_sets(2, 3));
    CHECK(sets.component_count() == 4);
    CHECK(sets.union_sets(1, 3));
    CHECK(sets.component_count() == 3);
    CHECK(!sets.union_sets(0, 3));
    CHECK(sets.component_count() == 3);
    CHECK(sets.union_sets(4, 5));
    CHECK(sets.component_count() == 2);
    CHECK(sets.connected(0, 2));
    CHECK(!sets.connected(0, 4));
    CHECK(sets.union_sets(0, 5));
    CHECK(sets.component_count() == 1);
    CHECK(sets.find(0) == 0);
    CHECK(sets.find(5) == 0);
    CHECK(sets.rank_of(0) == 2);
    CHECK(sets.tree_size(0) == 6);
    CHECK(sets.depth_of(0) == 0);
}

void test_rank_convention()
{
    // Two rank-1 trees. Equal ranks attach the second root (2) under the first
    // root (0) and raise the first root's rank from 1 to 2.
    UnionFind sets(4);
    CHECK(sets.union_sets(0, 1));
    CHECK(sets.rank_of(0) == 1);
    CHECK(sets.find(1) == 0);
    CHECK(sets.union_sets(2, 3));
    CHECK(sets.rank_of(2) == 1);
    CHECK(sets.find(3) == 2);
    CHECK(sets.union_sets(1, 3));
    CHECK(sets.find(2) == 0);
    CHECK(sets.find(3) == 0);
    CHECK(sets.rank_of(0) == 2);
    CHECK(sets.tree_size(0) == 4);

    // The lower-rank tree hangs under the higher-rank tree, whichever argument
    // order names the lower one.
    UnionFind lower(4);
    CHECK(lower.union_sets(0, 1));
    CHECK(lower.rank_of(0) == 1);
    CHECK(lower.union_sets(2, 0));  // root 2, rank 0, under root 0, rank 1
    CHECK(lower.find(2) == 0);
    CHECK(lower.rank_of(0) == 1);
    CHECK(lower.union_sets(0, 3));  // the rank-1 root stays the root
    CHECK(lower.find(3) == 0);
    CHECK(lower.rank_of(0) == 1);
    CHECK(lower.depth_of(0) == 0);
    CHECK(lower.depth_of(2) == 1);
    CHECK(lower.depth_of(3) == 1);
}

void test_path_compression()
{
    // A two-hop path, built by two equal-rank merges: 3 -> 2 -> 0.
    UnionFind sets(4);
    CHECK(sets.union_sets(0, 1));
    CHECK(sets.union_sets(2, 3));
    CHECK(sets.union_sets(1, 3));
    CHECK(sets.depth_of(3) == 2);
    CHECK(sets.depth_of(2) == 1);
    CHECK(sets.find(3) == 0);
    // Full compression: both nodes on the path now point straight at the root.
    CHECK(sets.depth_of(3) == 1);
    CHECK(sets.depth_of(2) == 1);
    CHECK(sets.find(3) == 0);
    CHECK(sets.depth_of(3) == 1);
}

void test_out_of_range()
{
    UnionFind sets(4);
    CHECK_THROWS(std::out_of_range, sets.find(-1));
    CHECK_THROWS(std::out_of_range, sets.find(4));
    CHECK_THROWS(std::out_of_range, sets.rank_of(-1));
    CHECK_THROWS(std::out_of_range, sets.tree_size(4));
    CHECK_THROWS(std::out_of_range, sets.depth_of(-1));
    CHECK(!sets.union_sets(-1, 0));
    CHECK(!sets.union_sets(0, 4));
    CHECK(!sets.connected(-1, 0));
    CHECK(!sets.connected(0, 4));
    CHECK(sets.component_count() == 4);
}

void test_differential()
{
    constexpr int kElements = 1000;
    constexpr int kOperations = 20000;
    constexpr int kBatch = 500;

    UnionFind sets(kElements);

    // A deliberately naive model: one group number per element, relabelled on
    // every merge, plus the size of each group. It shares no code with the
    // forest, so agreement is independent evidence.
    std::vector<int> group(static_cast<std::size_t>(kElements));
    std::vector<int> group_size(static_cast<std::size_t>(kElements), 1);
    for (int i = 0; i < kElements; ++i)
        group[static_cast<std::size_t>(i)] = i;
    int groups = kElements;

    for (int operation = 0; operation < kOperations; ++operation) {
        const int a = random_int(0, kElements - 1);
        const int b = random_int(0, kElements - 1);
        const std::size_t index_a = static_cast<std::size_t>(a);
        const std::size_t index_b = static_cast<std::size_t>(b);
        const bool same = group[index_a] == group[index_b];

        CHECK(sets.connected(a, b) == same);
        CHECK(sets.union_sets(a, b) == !same);
        // A second call on the same pair merges nothing.
        CHECK(!sets.union_sets(a, b));

        if (!same) {
            const int old_group = group[index_b];
            const int new_group = group[index_a];
            int moved = 0;
            for (int i = 0; i < kElements; ++i) {
                const std::size_t index = static_cast<std::size_t>(i);
                if (group[index] == old_group) {
                    group[index] = new_group;
                    ++moved;
                }
            }
            group_size[static_cast<std::size_t>(new_group)] += moved;
            --groups;
        }

        CHECK(sets.component_count() == groups);
        CHECK(sets.find(a) == sets.find(b));

        // Every batch checks the whole forest through the public API. The
        // connected() calls below also run a find of every element, so after
        // this loop every node must be at most one hop from its root.
        if ((operation + 1) % kBatch == 0) {
            for (int i = 0; i < kElements; ++i) {
                const std::size_t index = static_cast<std::size_t>(i);
                CHECK(sets.connected(0, i) == (group[index] == group[0]));
                CHECK(sets.tree_size(i) == group_size[static_cast<std::size_t>(group[index])]);
                CHECK(sets.depth_of(i) <= 1);
                const int rank = sets.rank_of(i);
                const int size = sets.tree_size(i);
                CHECK(rank >= 0);
                CHECK(rank < 31);
                CHECK((1L << rank) <= static_cast<long>(size));
                CHECK(size <= kElements);
            }
        }
    }
    CHECK(sets.component_count() == groups);
}

void test_logarithmic_depth()
{
    // Balanced merges build the deepest tree union by rank allows: 10,000
    // elements merged pairwise, then the pairs, and so on. The rank of the final
    // root is floor(log2(10,000)) = 13 and the tree is a perfect binary tree of
    // 8,192 nodes plus a smaller tree, so the deepest leaf sits 13 hops down.
    constexpr int kElements = 10000;
    UnionFind sets(kElements);
    for (int step = 1; step < kElements; step *= 2) {
        for (int i = 0; i + step < kElements; i += 2 * step)
            CHECK(sets.union_sets(i, i + step));
    }
    CHECK(sets.component_count() == 1);

    // Measure depth before any rank_of call, because rank_of runs a find and the
    // find compresses the path it reads.
    int deepest = 0;
    for (int i = 0; i < kElements; ++i)
        deepest = std::max(deepest, sets.depth_of(i));
    int max_rank = 0;
    for (int i = 0; i < kElements; ++i)
        max_rank = std::max(max_rank, sets.rank_of(i));
    CHECK(max_rank == 13);
    CHECK(deepest == 13);

    // One find pass flattens the whole forest: after it every node is one hop
    // from the root, which is the full-compression invariant.
    for (int i = 0; i < kElements; ++i)
        CHECK(sets.find(i) == 0);
    for (int i = 0; i < kElements; ++i)
        CHECK(sets.depth_of(i) <= 1);
    CHECK(sets.tree_size(0) == kElements);
}

}  // namespace

int main()
{
    test_single_element();
    test_constructor_validation();
    test_demo_sequence();
    test_rank_convention();
    test_path_compression();
    test_out_of_range();
    test_differential();
    test_logarithmic_depth();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "union_find: all tests passed\n";
    return EXIT_SUCCESS;
}
