// bst_demo.cpp - the article's ordered demo for BinarySearchTree<int>. The
// printed lines are checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/bst_demo.cpp -o bst_demo
#include <cstddef>
#include <iostream>
#include <optional>
#include <vector>

#include "binary_search_tree.hpp"

namespace {

// The demo only asks for values that are present, so dereferencing is safe;
// the helper keeps the calls readable.
int value_of(const std::optional<int>& value)
{
    return *value;
}

void print_keys(const std::vector<int>& keys)
{
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i != 0)
            std::cout << ' ';
        std::cout << keys[i];
    }
    std::cout << '\n';
}

}  // namespace

int main()
{
    std::cout << "binary search tree, ordered operations\n";

    BinarySearchTree<int> tree;
    for (const int key : {50, 30, 70, 20, 40, 60, 80, 25})
        tree.insert(key);
    std::cout << "insert 50, 30, 70, 20, 40, 60, 80, 25 -> size " << tree.size()
              << ", height " << tree.height() << '\n';

    std::cout << "min " << value_of(tree.min()) << ", max "
              << value_of(tree.max()) << '\n';

    std::cout << "contains 40 -> " << (tree.contains(40) ? "true" : "false")
              << ", contains 45 -> " << (tree.contains(45) ? "true" : "false")
              << '\n';

    std::cout << "floor 45 -> " << value_of(tree.floor(45)) << ", ceiling 45 -> "
              << value_of(tree.ceiling(45)) << '\n';

    std::cout << "rank 40 -> " << tree.rank(40) << ", select 3 -> "
              << value_of(tree.select(3)) << '\n';

    std::cout << "in-order: ";
    print_keys(tree.in_order());

    std::cout << "successor 40 -> " << value_of(tree.successor(40))
              << ", predecessor 40 -> " << value_of(tree.predecessor(40))
              << '\n';

    // 20 has one child, its right child 25, which takes its place.
    tree.erase(20);
    std::cout << "delete 20 (one child) -> size " << tree.size()
              << ", in-order: ";
    print_keys(tree.in_order());

    tree.erase(25);
    std::cout << "delete 25 (leaf) -> size " << tree.size() << ", in-order: ";
    print_keys(tree.in_order());

    // 50 has two children; its in-order successor is 60.
    tree.erase(50);
    std::cout << "delete 50 (two children) -> size " << tree.size()
              << ", in-order: ";
    print_keys(tree.in_order());

    tree.insert(60);
    std::cout << "insert 60 -> size " << tree.size() << '\n';

    return 0;
}
