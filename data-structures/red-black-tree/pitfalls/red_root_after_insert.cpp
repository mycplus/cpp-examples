// red_root_after_insert.cpp - DO NOT COPY. This program keeps one bug from the
// CLRS insert fixup: the loop that recolours a grandparent red stops when it
// reaches the top of the tree, and the very last line of RB-INSERT-FIXUP, which
// paints the root black, is missing. A recolouring that climbs to the root then
// leaves the root red, so property 2 ("the root is black") fails. The program
// builds 10, 20, 30, 40 twice: once with the correct fixup and once without the
// final root-black assignment. The ascending sequence is enough because inserting
// 40 recolours 20 red and the loop ends at the root. The tree shape is the same
// in both builds, so the height is not what the missing line breaks.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/red_root_after_insert.cpp -o red_root_after_insert
#include <cstdlib>
#include <iostream>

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

// CLRS LEFT-ROTATE. The parent links are kept so the fixup can walk upwards.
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

// CLRS RIGHT-ROTATE, the mirror image of rotate_left.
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

// CLRS RB-INSERT-FIXUP. force_root_black is false only in the broken build: the
// opening comment names the bug, and the last two lines of the loop body are the
// recolouring cases that can end at the root. Both builds carry the same
// defensive parent checks on the loop, so the missing root-black line is the one
// and only difference between them.
void insert_fixup(Node*& root, Node* z, bool force_root_black)
{
    while (is_red(z->parent) && z->parent->parent != nullptr) {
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
    if (force_root_black)
        root->red = false;
}

void insert(Node*& root, int key, bool force_root_black)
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
    insert_fixup(root, node, force_root_black);
}

}  // namespace

int main()
{
    std::cout << "red_root_after_insert: the insert fixup recolours the grandparent "
                 "but never forces the root black\n";

    Node* correct = nullptr;
    for (const int key : {10, 20, 30, 40})
        insert(correct, key, true);
    std::cout << "correct fixup after 10, 20, 30, 40: root " << correct->key
              << ", height " << height_of(correct) << ", root colour "
              << (correct->red ? "red" : "black") << '\n';

    Node* broken = nullptr;
    for (const int key : {10, 20, 30, 40})
        insert(broken, key, false);
    std::cout << "missing root-black line after 10, 20, 30, 40: root " << broken->key
              << ", height " << height_of(broken) << ", root colour "
              << (broken->red ? "red" : "black") << '\n';
    std::cout << "violated property: the root of a red-black tree must be black\n";

    destroy(correct);
    destroy(broken);
    return EXIT_SUCCESS;
}
