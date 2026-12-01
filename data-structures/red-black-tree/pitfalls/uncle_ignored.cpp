// uncle_ignored.cpp - DO NOT COPY. This program keeps the insert fixup's three
// rotation cases but drops the recolouring case: every red parent is treated as
// if the uncle were black, so the fixup rotates where CLRS would recolour the
// parent, the uncle and the grandparent. The result is a red node with a red
// child, which breaks property 4. The program inserts 10, 20, 30, 40; the last
// insert is the recolouring case in a correct tree and the rotation case here,
// so the misplaced rotation leaves 20 red above the red 10. The black counts on
// the root-to-nil paths are also printed: a rotation preserves them, which is
// why the uncle check is there to protect the red-red rule rather than the
// black-height rule.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/uncle_ignored.cpp -o uncle_ignored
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

int height_of(const Node* node)
{
    if (node == nullptr)
        return -1;
    const int left = height_of(node->left);
    const int right = height_of(node->right);
    return 1 + (left > right ? left : right);
}

// CLRS LEFT-ROTATE and RIGHT-ROTATE, with parent links kept for the walk up.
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

// The broken RB-INSERT-FIXUP: the red-uncle case is gone, so a red parent always
// takes the straight rotation. The root-black line is kept, because the root
// colour is not the property this program breaks.
void insert_fixup(Node*& root, Node* z)
{
    while (is_red(z->parent)) {
        Node* parent = z->parent;
        Node* grandparent = parent->parent;
        if (parent == grandparent->left) {
            if (z == parent->right) {
                z = parent;
                rotate_left(root, z);
                parent = z->parent;
                grandparent = parent->parent;
            }
            parent->red = false;
            grandparent->red = true;
            rotate_right(root, grandparent);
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

// The first red-red pair in in-order order, which is the leftmost violation.
bool find_red_red(const Node* node, int& parent_key, int& child_key)
{
    if (node == nullptr)
        return false;
    if (find_red_red(node->left, parent_key, child_key))
        return true;
    if (node->red && node->left != nullptr && node->left->red) {
        parent_key = node->key;
        child_key = node->left->key;
        return true;
    }
    if (node->red && node->right != nullptr && node->right->red) {
        parent_key = node->key;
        child_key = node->right->key;
        return true;
    }
    return find_red_red(node->right, parent_key, child_key);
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

}  // namespace

int main()
{
    std::cout << "uncle_ignored: the insert fixup rotates on every red parent without "
                 "checking whether the uncle is red\n";

    Node* root = nullptr;
    for (const int key : {10, 20, 30, 40})
        insert(root, key);
    std::cout << "after 10, 20, 30, 40: root " << root->key << ", height "
              << height_of(root) << ", root colour " << (root->red ? "red" : "black")
              << '\n';

    int parent_key = 0;
    int child_key = 0;
    if (find_red_red(root, parent_key, child_key))
        std::cout << "first red-red violation: parent " << parent_key << " has red child "
                  << child_key << '\n';

    std::vector<int> counts;
    collect_path_counts(root, counts);
    std::cout << "black counts on the root-to-nil paths:";
    for (const int count : counts)
        std::cout << ' ' << count;
    std::cout << " (a rotation keeps them equal)\n";
    std::cout << "violated property: a red node must have two black children\n";

    destroy(root);
    return EXIT_SUCCESS;
}
