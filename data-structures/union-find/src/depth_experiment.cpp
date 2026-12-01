// depth_experiment.cpp - measures how deep the final find is for four
// union-find policies on the same adversarial input: 10,000 elements joined by
// the chain unions union(i, i + 1) for i = 0..9,998, then one find of every
// element. A policy uses path compression only when its name says compression
// and union by rank only when its name says rank. The union sequence and the
// union convention are shared, so the printed numbers depend on the heuristics
// alone and are deterministic and identical in C, C++ and Python.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic src/depth_experiment.cpp -o depth_experiment
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

namespace {

constexpr int kElements = 10000;

// A disjoint-set forest whose two heuristics are switchable, so one class covers
// all four policies. The convention is the article's: without rank the first
// root hangs under the second; with rank the lower rank hangs under the higher
// rank, and equal ranks hang the second root under the first.
class Forest {
public:
    Forest(int element_count, bool use_rank, bool compress)
        : parent_(static_cast<std::size_t>(element_count)),
          rank_(static_cast<std::size_t>(element_count), 0),
          use_rank_(use_rank),
          compress_(compress)
    {
        for (std::size_t i = 0; i < parent_.size(); ++i)
            parent_[i] = static_cast<int>(i);
    }

    // Root of x. A policy compresses every path or none, so there is no mixture
    // of the two behaviours inside one forest.
    int find(int x)
    {
        int root = x;
        while (parent_[root] != root)
            root = parent_[root];
        if (compress_) {
            while (parent_[x] != x) {
                const int next = parent_[x];
                parent_[x] = root;
                x = next;
            }
        }
        return root;
    }

    // Merges the sets that hold a and b. The two elements are always distinct
    // roots when the experiment calls this, so it returns nothing.
    void unite(int a, int b)
    {
        int root_a = find(a);
        int root_b = find(b);
        if (root_a == root_b)
            return;
        if (use_rank_) {
            if (rank_[root_a] < rank_[root_b])
                std::swap(root_a, root_b);
            if (rank_[root_a] == rank_[root_b])
                ++rank_[root_a];
            parent_[root_b] = root_a;
        } else {
            parent_[root_a] = root_b;
        }
    }

    // Parent hops from x to its root, counted without changing the forest.
    int depth(int x) const
    {
        int hops = 0;
        while (parent_[x] != x) {
            x = parent_[x];
            ++hops;
        }
        return hops;
    }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
    bool use_rank_;
    bool compress_;
};

struct Result {
    long long total_hops;
    int max_depth;
};

// One find per element in increasing order. The hop count is taken on the tree
// as it stands, and the find then compresses the path for the compression
// policies, exactly like a real find call.
Result measure(Forest& forest)
{
    Result result{0, 0};
    for (int x = 0; x < kElements; ++x) {
        const int hops = forest.depth(x);
        result.total_hops += hops;
        if (hops > result.max_depth)
            result.max_depth = hops;
        forest.find(x);
    }
    return result;
}

void print_row(const char* policy, const Result& result)
{
    const double average = static_cast<double>(result.total_hops) / kElements;
    std::cout << std::left << std::setw(18) << policy << std::right << std::setw(10)
              << result.total_hops << "  " << std::setw(9) << result.max_depth << "  "
              << std::fixed << std::setprecision(2) << std::setw(9) << average << '\n';
}

}  // namespace

int main()
{
    struct Policy {
        const char* name;
        bool use_rank;
        bool compress;
    };
    const Policy policies[] = {
        {"neither", false, false},
        {"compression only", false, true},
        {"rank only", true, false},
        {"both", true, true},
    };

    std::cout << "10,000 elements, chain unions i with i+1\n";
    std::cout << "policy            total_hops  max_depth  avg_depth\n";
    for (const Policy& policy : policies) {
        Forest forest(kElements, policy.use_rank, policy.compress);
        for (int i = 0; i + 1 < kElements; ++i)
            forest.unite(i, i + 1);
        print_row(policy.name, measure(forest));
    }

    return EXIT_SUCCESS;
}
