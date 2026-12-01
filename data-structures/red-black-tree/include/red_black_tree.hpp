// red_black_tree.hpp - RedBlackTree: a red-black tree over unique int keys.
//
// The implementation follows CLRS, Introduction to Algorithms, chapter 13. One
// sentinel node nil_ is shared by every missing child and by the root's parent,
// and it is black. Every real node stores a key, a colour, and parent, left and
// right links. The five red-black properties are:
//   1. every node is red or black;
//   2. the root is black;
//   3. every leaf (the sentinel) is black;
//   4. a red node has two black children, so no red node has a red child;
//   5. every root-to-nil path contains the same number of black nodes.
// insert() searches like a binary search tree, links a new red node with two
// sentinel children, then insert_fixup() restores properties 2 and 4 with the
// CLRS recolouring and rotation cases. erase() transplants the CLRS way, using
// the in-order successor when the removed node has two children, then
// erase_fixup() restores properties 2 and 5 when the removed node was black.
// A single left or right rotation relinks three pointers and increments the
// rotation counter, so a double rotation adds 2. height() counts edges on the
// longest root-to-nil path and is -1 for an empty tree. black_height() counts
// the black nodes on the root-to-nil path below the root, so the root and the
// sentinel are not counted and an empty tree reports 0. keys() returns the
// ascending key sequence. check_invariants() is the test-only walk that
// rechecks every property, the binary search order, the parent links and the
// node count. comparisons() counts the three-way key comparisons made by the
// searches, one per node visited, which is the unit the map comparison
// experiment weighs against std::map's counting comparator.
#ifndef MYCPLUS_RED_BLACK_TREE_HPP
#define MYCPLUS_RED_BLACK_TREE_HPP

#include <cstddef>
#include <optional>
#include <vector>

class RedBlackTree {
    enum class Color { Red, Black };

    struct Node {
        explicit Node(int k) noexcept : key(k) {}

        int key;
        Color color = Color::Red;
        Node* parent = nullptr;
        Node* left = nullptr;    // points at nil_ when there is no left child
        Node* right = nullptr;   // points at nil_ when there is no right child
    };

public:
    RedBlackTree() noexcept : nil_(0) { reset_nil(); }

    // The destructor deletes every real node. The sentinel is a member and is
    // not deleted; the tree is balanced, so this walk is at most about
    // 2 log2(n + 1) levels deep.
    ~RedBlackTree() { destroy(root_); }

    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    // Inserts key unless it is already present. Returns true only for a real
    // insert. The new node is red and insert_fixup() restores the properties.
    bool insert(int key)
    {
        Node* parent = &nil_;
        Node* current = root_;
        int last_compare = 0;
        while (current != &nil_) {
            parent = current;
            last_compare = compare(key, current->key);
            if (last_compare < 0)
                current = current->left;
            else if (last_compare > 0)
                current = current->right;
            else
                return false;   // the key is already in the tree
        }

        Node* node = new Node(key);
        node->parent = parent;
        node->left = &nil_;
        node->right = &nil_;
        if (parent == &nil_)
            root_ = node;
        else if (last_compare < 0)
            parent->left = node;
        else
            parent->right = node;

        insert_fixup(node);
        ++size_;
        return true;
    }

    // Removes key if present. Returns true only when a key was removed. A node
    // with two children is replaced by its in-order successor, which keeps the
    // key order; when the removed node was black, erase_fixup() restores the
    // black-height property.
    bool erase(int key)
    {
        Node* node = root_;
        while (node != &nil_) {
            const int cmp = compare(key, node->key);
            if (cmp < 0)
                node = node->left;
            else if (cmp > 0)
                node = node->right;
            else
                break;
        }
        if (node == &nil_)
            return false;

        erase_node(node);
        --size_;
        return true;
    }

    // Search. The walk follows the same key order insert() uses and stops at
    // the first equal key.
    [[nodiscard]] bool contains(int key) const noexcept
    {
        const Node* node = root_;
        while (node != &nil_) {
            const int cmp = compare(key, node->key);
            if (cmp < 0)
                node = node->left;
            else if (cmp > 0)
                node = node->right;
            else
                return true;
        }
        return false;
    }

    // Height of the root in edges: -1 for an empty tree, 0 for one node. The
    // red-black properties bound it by 2 log2(n + 1), so the recursion is
    // shallow for every valid tree.
    [[nodiscard]] int height() const noexcept { return subtree_height(root_); }

    // Black nodes on the root-to-nil path, excluding the root and the
    // sentinel: 0 for an empty tree, then the black count of every path below
    // the root. Property 5 makes every path agree, so one left-spine walk is
    // enough.
    [[nodiscard]] int black_height() const noexcept
    {
        if (root_ == &nil_)
            return 0;
        int black = 0;
        for (const Node* node = root_; node != &nil_; node = node->left) {
            if (!is_red(node))
                ++black;
        }
        return black - 1;   // do not count the root itself
    }

    // Number of nodes.
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    // Single rotations performed since construction. A double rotation adds 2.
    [[nodiscard]] long long rotations() const noexcept { return rotations_; }

    // Three-way key comparisons made since construction or the last reset, one
    // per node visited by insert, erase or contains.
    [[nodiscard]] long long comparisons() const noexcept { return comparisons_; }

    void reset_comparisons() noexcept { comparisons_ = 0; }

    // Every key in ascending order, with an explicit stack instead of
    // recursion.
    [[nodiscard]] std::vector<int> keys() const
    {
        std::vector<int> result;
        result.reserve(size_);
        std::vector<const Node*> stack;
        const Node* node = root_;
        while (node != &nil_ || !stack.empty()) {
            while (node != &nil_) {
                stack.push_back(node);
                node = node->left;
            }
            node = stack.back();
            stack.pop_back();
            result.push_back(node->key);
            node = node->right;
        }
        return result;
    }

    // Key at the root, which every rotation can change. Absent when the tree is
    // empty.
    [[nodiscard]] std::optional<int> root_key() const noexcept
    {
        if (root_ == &nil_)
            return std::nullopt;
        return root_->key;
    }

    // Test diagnostic: true when the root is black, no red node has a red
    // child, every root-to-nil path has the same black count, the binary search
    // order and the parent links hold, and the stored node count matches. The
    // algorithms never call it.
    [[nodiscard]] bool check_invariants() const noexcept
    {
        if (root_ == &nil_)
            return size_ == 0 && nil_.color == Color::Black;
        if (root_->parent != &nil_ || root_->color != Color::Black)
            return false;
        bool ok = true;
        std::size_t count = 0;
        (void)validate(root_, nullptr, nullptr, count, ok);
        return ok && count == size_;
    }

private:
    // Points the sentinel at itself and paints it black, then makes it the root
    // of the empty tree.
    void reset_nil() noexcept
    {
        nil_.color = Color::Black;
        nil_.parent = &nil_;
        nil_.left = &nil_;
        nil_.right = &nil_;
        root_ = &nil_;
    }

    [[nodiscard]] static bool is_red(const Node* node) noexcept
    {
        return node->color == Color::Red;
    }

    // One three-way key comparison, counted for the map comparison experiment.
    // The search walks one node per comparison, which is the same unit as one
    // std::map comparator call.
    [[nodiscard]] int compare(int lhs, int rhs) const noexcept
    {
        ++comparisons_;
        if (lhs < rhs)
            return -1;
        if (lhs > rhs)
            return 1;
        return 0;
    }

    // Height of a subtree in edges, -1 for the sentinel.
    [[nodiscard]] int subtree_height(const Node* node) const noexcept
    {
        if (node == &nil_)
            return -1;
        const int left = subtree_height(node->left);
        const int right = subtree_height(node->right);
        return 1 + (left > right ? left : right);
    }

    // Deletes every real node of a subtree, leaving the sentinel alone.
    void destroy(Node* node) noexcept
    {
        if (node == &nil_)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    // CLRS LEFT-ROTATE: x's right child y takes x's place, x becomes y's left
    // child and y's old left subtree becomes x's right subtree.
    void rotate_left(Node* x) noexcept
    {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != &nil_)
            y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == &nil_)
            root_ = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;
        y->left = x;
        x->parent = y;
        ++rotations_;
    }

    // CLRS RIGHT-ROTATE, the mirror image of rotate_left.
    void rotate_right(Node* x) noexcept
    {
        Node* y = x->left;
        x->left = y->right;
        if (y->right != &nil_)
            y->right->parent = x;
        y->parent = x->parent;
        if (x->parent == &nil_)
            root_ = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;
        y->right = x;
        x->parent = y;
        ++rotations_;
    }

    // CLRS RB-TRANSPLANT: replaces the subtree rooted at u by the subtree
    // rooted at v. The sentinel's parent link is written when v is the
    // sentinel, which is how erase_fixup() finds the parent of a nil leaf.
    void transplant(Node* u, Node* v) noexcept
    {
        if (u->parent == &nil_)
            root_ = v;
        else if (u == u->parent->left)
            u->parent->left = v;
        else
            u->parent->right = v;
        v->parent = u->parent;
    }

    // CLRS RB-INSERT-FIXUP. The loop stops at the root because the sentinel is
    // black; the last line forces the root black, which is the step that repairs
    // a recolouring that reached the top of the tree.
    void insert_fixup(Node* node) noexcept
    {
        while (is_red(node->parent)) {
            Node* parent = node->parent;
            Node* grandparent = parent->parent;
            if (parent == grandparent->left) {
                Node* uncle = grandparent->right;
                if (is_red(uncle)) {
                    parent->color = Color::Black;
                    uncle->color = Color::Black;
                    grandparent->color = Color::Red;
                    node = grandparent;
                } else {
                    if (node == parent->right) {
                        node = parent;
                        rotate_left(node);
                        parent = node->parent;
                        grandparent = parent->parent;
                    }
                    parent->color = Color::Black;
                    grandparent->color = Color::Red;
                    rotate_right(grandparent);
                }
            } else {
                Node* uncle = grandparent->left;
                if (is_red(uncle)) {
                    parent->color = Color::Black;
                    uncle->color = Color::Black;
                    grandparent->color = Color::Red;
                    node = grandparent;
                } else {
                    if (node == parent->left) {
                        node = parent;
                        rotate_right(node);
                        parent = node->parent;
                        grandparent = parent->parent;
                    }
                    parent->color = Color::Black;
                    grandparent->color = Color::Red;
                    rotate_left(grandparent);
                }
            }
        }
        root_->color = Color::Black;
    }

    // CLRS RB-DELETE-FIXUP: pushes an extra black up the tree until a red node
    // or the root absorbs it.
    void erase_fixup(Node* node) noexcept
    {
        while (node != root_ && !is_red(node)) {
            if (node == node->parent->left) {
                Node* sibling = node->parent->right;
                if (is_red(sibling)) {
                    sibling->color = Color::Black;
                    node->parent->color = Color::Red;
                    rotate_left(node->parent);
                    sibling = node->parent->right;
                }
                if (!is_red(sibling->left) && !is_red(sibling->right)) {
                    sibling->color = Color::Red;
                    node = node->parent;
                } else {
                    if (!is_red(sibling->right)) {
                        sibling->left->color = Color::Black;
                        sibling->color = Color::Red;
                        rotate_right(sibling);
                        sibling = node->parent->right;
                    }
                    sibling->color = node->parent->color;
                    node->parent->color = Color::Black;
                    sibling->right->color = Color::Black;
                    rotate_left(node->parent);
                    node = root_;
                }
            } else {
                Node* sibling = node->parent->left;
                if (is_red(sibling)) {
                    sibling->color = Color::Black;
                    node->parent->color = Color::Red;
                    rotate_right(node->parent);
                    sibling = node->parent->left;
                }
                if (!is_red(sibling->left) && !is_red(sibling->right)) {
                    sibling->color = Color::Red;
                    node = node->parent;
                } else {
                    if (!is_red(sibling->left)) {
                        sibling->right->color = Color::Black;
                        sibling->color = Color::Red;
                        rotate_left(sibling);
                        sibling = node->parent->left;
                    }
                    sibling->color = node->parent->color;
                    node->parent->color = Color::Black;
                    sibling->left->color = Color::Black;
                    rotate_right(node->parent);
                    node = root_;
                }
            }
        }
        node->color = Color::Black;
        nil_.color = Color::Black;
    }

    // CLRS RB-DELETE: unlinks node and runs the fixup when the removed colour
    // was black. y is the node actually removed from its position, which is the
    // in-order successor when node has two children.
    void erase_node(Node* node) noexcept
    {
        Node* y = node;
        bool y_was_red = is_red(y);
        Node* x = nullptr;
        if (node->left == &nil_) {
            x = node->right;
            transplant(node, node->right);
        } else if (node->right == &nil_) {
            x = node->left;
            transplant(node, node->left);
        } else {
            y = minimum(node->right);
            y_was_red = is_red(y);
            x = y->right;
            if (y->parent == node) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = node->right;
                y->right->parent = y;
            }
            transplant(node, y);
            y->left = node->left;
            y->left->parent = y;
            y->color = node->color;
        }
        delete node;
        if (!y_was_red)
            erase_fixup(x);
    }

    // Smallest node of a non-empty subtree.
    [[nodiscard]] Node* minimum(Node* node) noexcept
    {
        while (node->left != &nil_)
            node = node->left;
        return node;
    }

    // Recomputes the real black count of a subtree and reports every property
    // violation it can see. Returns the black count including the subtree root
    // and excluding the sentinel.
    [[nodiscard]] int validate(const Node* node, const Node* low, const Node* high,
                               std::size_t& count, bool& ok) const noexcept
    {
        if (node == &nil_)
            return 0;
        ++count;
        if (node->left == nullptr || node->right == nullptr || node->parent == nullptr) {
            ok = false;
            return 0;
        }
        if ((node->left != &nil_ && node->left->parent != node) ||
            (node->right != &nil_ && node->right->parent != node))
            ok = false;
        if (is_red(node) && (is_red(node->left) || is_red(node->right)))
            ok = false;
        if ((low != nullptr && node->key <= low->key) || (high != nullptr && node->key >= high->key))
            ok = false;
        const int left = validate(node->left, low, node, count, ok);
        const int right = validate(node->right, node, high, count, ok);
        if (left != right)
            ok = false;
        return left + (is_red(node) ? 0 : 1);
    }

    Node nil_;
    Node* root_ = nullptr;
    std::size_t size_ = 0;
    long long rotations_ = 0;
    mutable long long comparisons_ = 0;
};

#endif
