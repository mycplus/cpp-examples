// union_find_demo.cpp - the article's ordered demo for UnionFind over six
// elements. The printed lines are checked byte for byte against
// tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/union_find_demo.cpp -o union_find_demo
#include <cstdlib>
#include <iostream>

#include "union_find.hpp"

namespace {

const char* truth(bool value) noexcept
{
    return value ? "true" : "false";
}

}  // namespace

int main()
{
    constexpr int kElements = 6;
    UnionFind sets(kElements);

    std::cout << "union-find with " << kElements << " elements\n";

    std::cout << "union 0,1 -> " << truth(sets.union_sets(0, 1)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "union 2,3 -> " << truth(sets.union_sets(2, 3)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "union 1,3 -> " << truth(sets.union_sets(1, 3)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "union 0,3 -> " << truth(sets.union_sets(0, 3)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "union 4,5 -> " << truth(sets.union_sets(4, 5)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "connected 0,2 -> " << truth(sets.connected(0, 2))
              << ", connected 0,4 -> " << truth(sets.connected(0, 4)) << '\n';
    std::cout << "union 0,5 -> " << truth(sets.union_sets(0, 5)) << ", components "
              << sets.component_count() << '\n';
    std::cout << "find 0 -> " << sets.find(0) << ", find 5 -> " << sets.find(5) << '\n';
    std::cout << "root 0: rank " << sets.rank_of(0) << ", size " << sets.tree_size(0)
              << '\n';

    return EXIT_SUCCESS;
}
