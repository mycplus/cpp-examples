// delete_without_rebalance.cpp - DO NOT COPY. Every deletion must retrace the
// path to the root, refresh the stored heights and rebalance. This program
// unlinks the node and skips the retrace, so the tree keeps the heights it had
// before the deletions. After deleting the five largest keys from an AVL tree of
// 1..10 the broken tree reports height 3 while its real height is 2; the
// reference tree, which retraces, reports 2. The fix is the rebalance call on
// the way back up, exactly as in insert.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/delete_without_rebalance.cpp -o delete_without_rebalance
#include <cstdlib>
#include <iostream>

namespace {

struct Node {
    int key;
    int height = 0;
    Node* left = nullptr;
    Node* right = nullptr;
};

int height_of(const Node* node)
{
    return node == nullptr ? -1 : node->height;
}

void update_height(Node* node)
{
    const int left = height_of(node->left);
    const int right = height_of(node->right);
    node->height = 1 + (left > right ? left : right);
}

void destroy(Node* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

Node* rotate_left(Node* node)
{
    Node* new_root = node->right;
    node->right = new_root->left;
    new_root->left = node;
    update_height(node);
    update_height(new_root);
    return new_root;
}

Node* rotate_right(Node* node)
{
    Node* new_root = node->left;
    node->left = new_root->right;
    new_root->right = node;
    update_height(node);
    update_height(new_root);
    return new_root;
}

Node* rebalance(Node* node)
{
    update_height(node);
    const int balance = height_of(node->left) - height_of(node->right);
    if (balance > 1) {
        if (height_of(node->left->left) - height_of(node->left->right) < 0)
            node->left = rotate_left(node->left);
        return rotate_right(node);
    }
    if (balance < -1) {
        if (height_of(node->right->left) - height_of(node->right->right) > 0)
            node->right = rotate_right(node->right);
        return rotate_left(node);
    }
    return node;
}

Node* insert(Node* node, int key)
{
    if (node == nullptr)
        return new Node{key, 0, nullptr, nullptr};
    if (key < node->key)
        node->left = insert(node->left, key);
    else if (key > node->key)
        node->right = insert(node->right, key);
    else
        return node;
    return rebalance(node);
}

// retrace false is the bug: the caller's height is never refreshed and no
// rotation runs on the way back up.
Node* erase(Node* node, int key, bool retrace)
{
    if (node == nullptr)
        return nullptr;
    if (key < node->key) {
        node->left = erase(node->left, key, retrace);
    } else if (key > node->key) {
        node->right = erase(node->right, key, retrace);
    } else {
        if (node->left == nullptr || node->right == nullptr) {
            Node* child = node->left != nullptr ? node->left : node->right;
            delete node;
            return child;
        }
        Node* successor = node->right;
        while (successor->left != nullptr)
            successor = successor->left;
        node->key = successor->key;
        node->right = erase(node->right, successor->key, retrace);
    }
    return retrace ? rebalance(node) : node;
}

// The real height in edges, computed from the links instead of the stored field.
int real_height(const Node* node)
{
    if (node == nullptr)
        return -1;
    const int left = real_height(node->left);
    const int right = real_height(node->right);
    return 1 + (left > right ? left : right);
}

Node* build()
{
    Node* root = nullptr;
    for (int key = 1; key <= 10; ++key)
        root = insert(root, key);
    return root;
}

}  // namespace

int main()
{
    std::cout << "delete_without_rebalance: a delete that unlinks without retracing "
                 "leaves stale heights behind\n";

    Node* broken = build();
    std::cout << "build 1..10 ascending: root " << broken->key << ", height "
              << broken->height << '\n';
    for (int key = 10; key >= 6; --key)
        broken = erase(broken, key, false);
    std::cout << "delete 10 down to 6 without retracing: root " << broken->key
              << ", reported height " << broken->height << ", real height "
              << real_height(broken) << '\n';

    Node* reference = build();
    for (int key = 10; key >= 6; --key)
        reference = erase(reference, key, true);
    std::cout << "delete the same keys with retracing: root " << reference->key
              << ", height " << reference->height << '\n';

    destroy(broken);
    destroy(reference);
    return EXIT_SUCCESS;
}
