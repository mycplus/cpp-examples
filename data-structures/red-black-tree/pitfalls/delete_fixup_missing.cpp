// delete_fixup_missing.cpp - DO NOT COPY. This program builds a correct red-black
// tree with the CLRS insert fixup, then deletes a black leaf with a plain binary
// search tree unlink and skips RB-DELETE-FIXUP. Removing a black node takes one
// black node off every path through it while the rest of the tree keeps its black
// nodes, so property 5 ("equal black height on every root-to-nil path") fails.
// The tree is 10, 20, 30, 40, 50: its root is 20 and 10 is the first black leaf.
// The delete fixup is what would repaint and rotate the sibling subtree to give
// the missing black back; without it the left path has no black node below the
// root while the paths through 40 have one.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/delete_fixup_missing.cpp -o delete_fixup_missing
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

struct Node {
    int key;
    bool red;
    Node* parent;
    Node* left;
    Node* right;
};

bool is_red(const Node* node)
{
    return node != nullptr && node->red;
}

void destroy(Node* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void rotate_left(Node*& root, Node* x)
{
    Node* y = x->right;
    x->right = y->left;
    if (y->left != nullptr)
        y->left->parent = x;
    y->parent = x->parent;
    if (x->parent == nullptr)
        root = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;
    y->left = x;
    x->parent = y;
}

void rotate_right(Node*& root, Node* x)
{
    Node* y = x->left;
    x->left = y->right;
    if (y->right != nullptr)
        y->right->parent = x;
    y->parent = x->parent;
    if (x->parent == nullptr)
        root = y;
    else if (x == x->parent->right)
        x->parent->right = y;
    else
        x->parent->left = y;
    y->right = x;
    x->parent = y;
}

// The correct CLRS RB-INSERT-FIXUP, so this program breaks only the delete side.
void insert_fixup(Node*& root, Node* z)
{
    while (is_red(z->parent)) {
        Node* parent = z->parent;
        Node* grandparent = parent->parent;
        if (parent == grandparent->left) {
            Node* uncle = grandparent->right;
            if (is_red(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                z = grandparent;
            } else {
                if (z == parent->right) {
                    z = parent;
                    rotate_left(root, z);
                    parent = z->parent;
                    grandparent = parent->parent;
                }
                parent->red = false;
                grandparent->red = true;
                rotate_right(root, grandparent);
            }
        } else {
            Node* uncle = grandparent->left;
            if (is_red(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                z = grandparent;
            } else {
                if (z == parent->left) {
                    z = parent;
                    rotate_right(root, z);
                    parent = z->parent;
                    grandparent = parent->parent;
                }
                parent->red = false;
                grandparent->red = true;
                rotate_left(root, grandparent);
            }
        }
    }
    root->red = false;
}

void insert(Node*& root, int key)
{
    Node* parent = nullptr;
    Node* current = root;
    while (current != nullptr) {
        parent = current;
        if (key < current->key)
            current = current->left;
        else if (key > current->key)
            current = current->right;
        else
            return;
    }
    Node* node = new Node{key, true, parent, nullptr, nullptr};
    if (parent == nullptr)
        root = node;
    else if (key < parent->key)
        parent->left = node;
    else
        parent->right = node;
    insert_fixup(root, node);
}

// The broken delete: unlink the node like a plain binary search tree and never
// run RB-DELETE-FIXUP. This program only deletes a leaf, so the two-children
// successor transplant is not needed.
void erase_leaf_without_fixup(Node*& root, int key)
{
    Node* node = root;
    while (node != nullptr) {
        if (key < node->key)
            node = node->left;
        else if (key > node->key)
            node = node->right;
        else
            break;
    }
    if (node == nullptr)
        return;
    Node* parent = node->parent;
    if (parent == nullptr)
        root = nullptr;
    else if (node == parent->left)
        parent->left = nullptr;
    else
        parent->right = nullptr;
    delete node;
}

// Black nodes on every root-to-nil path, the root excluded and the null leaves
// not counted, in the order the paths reach a null child.
void collect_black_counts(const Node* node, int black, std::vector<int>& counts)
{
    if (node == nullptr) {
        counts.push_back(black);
        return;
    }
    if (!node->red)
        ++black;
    collect_black_counts(node->left, black, counts);
    collect_black_counts(node->right, black, counts);
}

// Every root-to-nil path below the root, left first.
void collect_path_counts(const Node* root, std::vector<int>& counts)
{
    if (root == nullptr) {
        counts.push_back(0);
        return;
    }
    collect_black_counts(root->left, 0, counts);
    collect_black_counts(root->right, 0, counts);
}

int size_of(const Node* node)
{
    if (node == nullptr)
        return 0;
    return 1 + size_of(node->left) + size_of(node->right);
}

}  // namespace

int main()
{
    std::cout << "delete_fixup_missing: deleting a black leaf without the delete fixup "
                 "leaves unequal black heights\n";

    Node* root = nullptr;
    for (const int key : {10, 20, 30, 40, 50})
        insert(root, key);
    std::cout << "before the delete: root " << root->key << ", size " << size_of(root)
              << '\n';

    erase_leaf_without_fixup(root, 10);
    std::cout << "after deleting black leaf 10: root " << root->key << ", size "
              << size_of(root) << '\n';

    std::vector<int> counts;
    collect_path_counts(root, counts);
    // The first value is the path that went left from the root (through the
    // removed 10), the others are the paths through the right child 40.
    std::cout << "black height on the left root-to-nil path: " << counts.front() << '\n';
    std::cout << "black height on the right root-to-nil path: " << counts.back() << '\n';
    std::cout << "black heights on every root-to-nil path:";
    for (const int count : counts)
        std::cout << ' ' << count;
    std::cout << '\n';
    std::cout << "violated property: equal black height on every root-to-nil path\n";

    destroy(root);
    return EXIT_SUCCESS;
}
