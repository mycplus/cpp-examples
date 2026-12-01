// double_decrement.cpp - DO NOT COPY. The component count must drop only when
// two different roots are merged. This program decrements the count after every
// union call, including calls whose two elements already share a root, so the
// count falls below the real number of sets and then below zero while every set
// still holds its elements. The fix is to return before the decrement when the
// two roots are equal.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/double_decrement.cpp -o double_decrement
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

// Root of x. The bug is not in find, so this is the plain non-compressing walk.
int find_root(const std::vector<int>& parent, int x)
{
    while (parent[static_cast<std::size_t>(x)] != x)
        x = parent[static_cast<std::size_t>(x)];
    return x;
}

// The brute-force truth: count one root per set by walking every element.
int count_sets(const std::vector<int>& parent)
{
    int sets = 0;
    for (int x = 0; x < static_cast<int>(parent.size()); ++x) {
        if (find_root(parent, x) == x)
            ++sets;
    }
    return sets;
}

// BUG: --components runs even when a and b already share a root, where the
// union merges nothing.
bool union_with_double_decrement(std::vector<int>& parent, int& components, int a, int b)
{
    const int root_a = find_root(parent, a);
    const int root_b = find_root(parent, b);
    const bool merged = root_a != root_b;
    if (merged)
        parent[static_cast<std::size_t>(root_a)] = root_b;
    --components;
    return merged;
}

}  // namespace

int main()
{
    constexpr int kElements = 4;
    std::vector<int> parent(static_cast<std::size_t>(kElements));
    for (int i = 0; i < kElements; ++i)
        parent[static_cast<std::size_t>(i)] = i;
    int components = kElements;

    std::cout << "double_decrement: a union of an already connected pair decrements "
                 "the count again\n";
    union_with_double_decrement(parent, components, 0, 1);
    union_with_double_decrement(parent, components, 1, 2);
    union_with_double_decrement(parent, components, 2, 3);
    std::cout << "component count before the double union: " << components << '\n';

    // 0, 1, 2 and 3 are one set now, so this call merges nothing and must not
    // change the count. The broken function decrements it anyway.
    const bool merged = union_with_double_decrement(parent, components, 0, 2);
    std::cout << "union 0,2 returned " << (merged ? "true" : "false")
              << ", component count after the double union: " << components << '\n';
    std::cout << "the real number of sets: " << count_sets(parent) << '\n';

    union_with_double_decrement(parent, components, 1, 3);
    std::cout << "component count after a second double union: " << components << '\n';

    return EXIT_SUCCESS;
}
