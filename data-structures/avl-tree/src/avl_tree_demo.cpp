// avl_tree_demo.cpp - the article's ordered demo for AvlTree: the three insert
// batches that cause the four rotations, two deletions, and the final shape.
// The printed lines are checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/avl_tree_demo.cpp -o avl_tree_demo
#include <cstdlib>
#include <iostream>
#include <vector>

#include "avl_tree.hpp"

namespace {

// The demo prints booleans as true and false, not as 1 and 0.
const char* truth(bool value) noexcept
{
    return value ? "true" : "false";
}

// The root key, which every rotation can change.
int root_of(const AvlTree& tree)
{
    return *tree.root_key();
}

// The keys in ascending order, space separated after the label.
void print_inorder(const AvlTree& tree)
{
    const std::vector<int> keys = tree.keys();
    std::cout << "inorder:";
    for (int key : keys)
        std::cout << ' ' << key;
    std::cout << '\n';
}

// The three shape fields every insert and delete line reports.
void print_shape(const AvlTree& tree)
{
    std::cout << "root " << root_of(tree) << ", height " << tree.height()
              << ", rotations " << tree.rotations() << '\n';
}

}  // namespace

int main()
{
    AvlTree tree;

    std::cout << "AVL tree: insert, delete and rotations\n";

    tree.insert(10);
    tree.insert(20);
    tree.insert(30);
    std::cout << "insert 10, 20, 30 -> ";
    print_shape(tree);

    tree.insert(40);
    tree.insert(50);
    std::cout << "insert 40, 50 -> ";
    print_shape(tree);

    tree.insert(25);
    std::cout << "insert 25 -> ";
    print_shape(tree);

    print_inorder(tree);

    tree.erase(10);
    std::cout << "delete 10 -> root " << root_of(tree) << ", height " << tree.height()
              << ", size " << tree.size() << '\n';

    tree.erase(50);
    std::cout << "delete 50 -> root " << root_of(tree) << ", height " << tree.height()
              << ", size " << tree.size() << '\n';

    print_inorder(tree);

    std::cout << "search 25 -> " << truth(tree.contains(25)) << ", search 10 -> "
              << truth(tree.contains(10)) << '\n';

    std::cout << "final height " << tree.height() << ", size " << tree.size()
              << ", rotations " << tree.rotations() << '\n';

    return EXIT_SUCCESS;
}
