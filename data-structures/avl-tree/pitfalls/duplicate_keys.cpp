// duplicate_keys.cpp - DO NOT COPY. A unique-key tree must stop when the search
// key equals the node key. This program has the classic bug: insert() compares
// with < only, so an equal key is treated as larger and becomes a right child.
// Nothing crashes and the in-order walk is still sorted, which is why a shallow
// test passes, but the tree stores the duplicate and grows without need. The fix
// is the equality branch that returns before the recursive call.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/duplicate_keys.cpp -o duplicate_keys
#include <cstdlib>
#include <iostream>

namespace {

struct Node {
    int key;
    Node* left = nullptr;
    Node* right = nullptr;
};

void destroy(Node* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

// BUG: there is no equality check, so key == node->key goes to the right.
Node* insert_duplicates(Node* node, int key)
{
    if (node == nullptr)
        return new Node{key, nullptr, nullptr};
    if (key < node->key)
        node->left = insert_duplicates(node->left, key);
    else
        node->right = insert_duplicates(node->right, key);
    return node;
}

// The correct unique-key insert: a key equal to the node key is rejected.
Node* insert_unique(Node* node, int key)
{
    if (node == nullptr)
        return new Node{key, nullptr, nullptr};
    if (key < node->key)
        node->left = insert_unique(node->left, key);
    else if (key > node->key)
        node->right = insert_unique(node->right, key);
    return node;   // key == node->key: nothing is inserted
}

int size_of(const Node* node)
{
    if (node == nullptr)
        return 0;
    return 1 + size_of(node->left) + size_of(node->right);
}

void print_inorder(const Node* node, bool& first)
{
    if (node == nullptr)
        return;
    print_inorder(node->left, first);
    std::cout << (first ? "" : " ") << node->key;
    first = false;
    print_inorder(node->right, first);
}

void print_tree(const char* label, const Node* node)
{
    std::cout << label << ' ';
    bool first = true;
    print_inorder(node, first);
    std::cout << '\n';
}

}  // namespace

int main()
{
    const int keys[] = {10, 20, 10, 20, 10};

    std::cout << "duplicate_keys: insert() compares with < only, so an equal key "
                 "becomes a right child\n";

    Node* duplicates = nullptr;
    for (const int key : keys)
        duplicates = insert_duplicates(duplicates, key);
    print_tree("inorder with duplicates:", duplicates);
    std::cout << "size with duplicates: " << size_of(duplicates) << '\n';

    Node* unique = nullptr;
    for (const int key : keys)
        unique = insert_unique(unique, key);
    print_tree("inorder with the equality check:", unique);
    std::cout << "size with the equality check: " << size_of(unique) << '\n';

    destroy(duplicates);
    destroy(unique);
    return EXIT_SUCCESS;
}
