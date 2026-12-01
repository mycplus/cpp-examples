// stale_height.cpp - DO NOT COPY. A rotation must refresh the stored heights of
// the two nodes it moves. This program has the classic bug: rotate_left and
// rotate_right relink the nodes but skip the two update_height calls. insert()
// still recomputes the height of every node on the way back up, but it reads the
// stale heights of the two rotated nodes, so a later insert sees a wrong balance
// factor, rotates when it should not and the tree stops being an AVL tree. The
// fix is the two update_height calls at the end of each rotation. The program
// builds the same keys twice: once with the updates (the reference) and once
// without them (the bug). After 1..10 the broken tree claims a height of 5, its
// real height is 4, the root's real balance factor is -2, and 9 rotations were
// performed where the correct tree needs 6 and stands 3 levels tall.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/stale_height.cpp -o stale_height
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

// A single left rotation. fix_heights is false only in the broken build.
Node* rotate_left(Node* node, bool fix_heights)
{
    Node* new_root = node->right;
    node->right = new_root->left;
    new_root->left = node;
    if (fix_heights) {
        update_height(node);
        update_height(new_root);
    }
    // BUG when fix_heights is false: node and new_root keep their old heights.
    return new_root;
}

// A single right rotation, the mirror image.
Node* rotate_right(Node* node, bool fix_heights)
{
    Node* new_root = node->left;
    node->left = new_root->right;
    new_root->right = node;
    if (fix_heights) {
        update_height(node);
        update_height(new_root);
    }
    return new_root;
}

Node* insert(Node* node, int key, bool fix_heights, int& rotations)
{
    if (node == nullptr)
        return new Node{key, 0, nullptr, nullptr};
    if (key < node->key)
        node->left = insert(node->left, key, fix_heights, rotations);
    else if (key > node->key)
        node->right = insert(node->right, key, fix_heights, rotations);
    else
        return node;

    update_height(node);
    const int balance = height_of(node->left) - height_of(node->right);
    if (balance > 1) {
        const int left_balance = height_of(node->left->left) - height_of(node->left->right);
        if (left_balance < 0) {
            node->left = rotate_left(node->left, fix_heights);
            ++rotations;
        }
        node = rotate_right(node, fix_heights);
        ++rotations;
    } else if (balance < -1) {
        const int right_balance = height_of(node->right->left) - height_of(node->right->right);
        if (right_balance > 0) {
            node->right = rotate_right(node->right, fix_heights);
            ++rotations;
        }
        node = rotate_left(node, fix_heights);
        ++rotations;
    }
    return node;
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

// The first node in in-order whose real balance factor is outside -1..1.
bool find_violation(const Node* node, int& key, int& balance)
{
    if (node == nullptr)
        return false;
    if (find_violation(node->left, key, balance))
        return true;
    const int node_balance = real_height(node->left) - real_height(node->right);
    if (node_balance < -1 || node_balance > 1) {
        key = node->key;
        balance = node_balance;
        return true;
    }
    return find_violation(node->right, key, balance);
}

}  // namespace

int main()
{
    constexpr int kLastKey = 10;

    std::cout << "stale_height: rotations that skip their height updates leave the "
                 "next insert with a stale balance factor\n";

    Node* reference = nullptr;
    int reference_rotations = 0;
    for (int key = 1; key <= kLastKey; ++key)
        reference = insert(reference, key, true, reference_rotations);
    std::cout << "insert 1..10 with correct height updates: root " << reference->key
              << ", height " << reference->height << ", rotations " << reference_rotations
              << '\n';

    Node* broken = nullptr;
    int broken_rotations = 0;
    for (int key = 1; key <= kLastKey; ++key)
        broken = insert(broken, key, false, broken_rotations);
    std::cout << "insert 1..10 with stale rotation heights: root " << broken->key
              << ", height " << broken->height << ", rotations " << broken_rotations << '\n';
    std::cout << "real height of the stale tree: " << real_height(broken) << '\n';

    int key = 0;
    int balance = 0;
    if (find_violation(broken, key, balance))
        std::cout << "first balance-invariant violation: key " << key << " has balance "
                  << balance << '\n';

    destroy(reference);
    destroy(broken);
    return EXIT_SUCCESS;
}
