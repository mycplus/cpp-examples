// avl_tree.hpp - AvlTree: an AVL tree over unique int keys.
// A node stores its key, its two children as std::unique_ptr<Node> and its
// height in edges, so a leaf has height 0 and an empty tree has height -1. The
// balance factor of a node is height(left) - height(right) and the AVL
// invariant is -1 <= balance <= 1 at every node. insert() and erase() retrace
// the search path back up, update every stored height and restore the invariant
// with one of four rotations: LL and RR are single rotations and LR and RL are
// double rotations. Every single left or right rotation increments the rotation
// counter, so a double rotation adds 2. erase() of a node with two children
// copies the in-order successor's key into the node and removes the successor,
// then retraces from the successor's old parent. A duplicate key is rejected by
// insert() and an absent key is rejected by erase(); both return false. keys()
// returns every key in ascending order. root_key(), height(), size(),
// rotations() and check_invariants() are diagnostics: the algorithms use the
// stored heights, and check_invariants() is the test-only walk that recomputes
// every height and balance factor.
#ifndef MYCPLUS_AVL_TREE_HPP
#define MYCPLUS_AVL_TREE_HPP

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class AvlTree {
    struct Node {
        explicit Node(int k) noexcept : key(k) {}

        int key;
        int height = 0;                  // edges below this node; a leaf has 0
        std::unique_ptr<Node> left;      // keys smaller than key
        std::unique_ptr<Node> right;     // keys larger than key
    };

public:
    AvlTree() = default;

    // The nodes are owned by unique_ptr links, and the tree is balanced, so the
    // implicitly recursive cleanup is at most about 1.44 log2(n + 2) levels.
    ~AvlTree() = default;

    AvlTree(const AvlTree&) = delete;
    AvlTree& operator=(const AvlTree&) = delete;

    // A move transfers the nodes and the counters and leaves the source empty.
    AvlTree(AvlTree&& other) noexcept
        : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)),
          rotations_(std::exchange(other.rotations_, 0))
    {
    }

    AvlTree& operator=(AvlTree&& other) noexcept
    {
        if (this != &other) {
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
            rotations_ = std::exchange(other.rotations_, 0);
        }
        return *this;
    }

    // Inserts key unless it is already present. Returns true only for a real
    // insert, which is the duplicate rule the demo and the tests share.
    bool insert(int key)
    {
        bool inserted = false;
        root_ = insert_node(std::move(root_), key, inserted, rotations_);
        if (inserted)
            ++size_;
        return inserted;
    }

    // Removes key if present. Returns true only when a key was removed. A node
    // with two children keeps its place and takes its in-order successor's key;
    // the successor is unlinked from the right subtree.
    bool erase(int key)
    {
        bool erased = false;
        root_ = erase_node(std::move(root_), key, erased, rotations_);
        if (erased)
            --size_;
        return erased;
    }

    // Search. The walk follows the same key order insert() uses.
    [[nodiscard]] bool contains(int key) const noexcept
    {
        const Node* node = root_.get();
        while (node != nullptr) {
            if (key < node->key)
                node = node->left.get();
            else if (key > node->key)
                node = node->right.get();
            else
                return true;
        }
        return false;
    }

    // Height of the root in edges: -1 for an empty tree, 0 for one node. The
    // stored heights are what the rotations maintain, so this is O(1).
    [[nodiscard]] int height() const noexcept
    {
        return root_ == nullptr ? -1 : root_->height;
    }

    // Number of nodes.
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    // Single rotations performed since construction. A double rotation adds 2.
    [[nodiscard]] long long rotations() const noexcept { return rotations_; }

    // Every key in ascending order, with an explicit stack instead of recursion.
    [[nodiscard]] std::vector<int> keys() const
    {
        std::vector<int> result;
        result.reserve(size_);
        std::vector<const Node*> stack;
        const Node* node = root_.get();
        while (node != nullptr || !stack.empty()) {
            while (node != nullptr) {
                stack.push_back(node);
                node = node->left.get();
            }
            node = stack.back();
            stack.pop_back();
            result.push_back(node->key);
            node = node->right.get();
        }
        return result;
    }

    // Key at the root, which is the node every rotation can move. Absent when
    // the tree is empty.
    [[nodiscard]] std::optional<int> root_key() const noexcept
    {
        if (root_ == nullptr)
            return std::nullopt;
        return root_->key;
    }

    // Test diagnostic: true when every stored height matches the real subtree
    // height and every balance factor is in -1..1. The algorithms never call it.
    [[nodiscard]] bool check_invariants() const noexcept
    {
        bool ok = true;
        validate_node(root_.get(), ok);
        return ok;
    }

private:
    // Height of a subtree as stored in the node: -1 for an empty tree.
    [[nodiscard]] static int height_of(const Node* node) noexcept
    {
        return node == nullptr ? -1 : node->height;
    }

    // height(left) - height(right) as stored. node must not be null.
    [[nodiscard]] static int balance_of(const Node* node) noexcept
    {
        return height_of(node->left.get()) - height_of(node->right.get());
    }

    // Recomputes one node's stored height from its two children.
    static void update_height(Node* node) noexcept
    {
        const int left = height_of(node->left.get());
        const int right = height_of(node->right.get());
        node->height = 1 + (left > right ? left : right);
    }

    // A single left rotation around node, which must have a right child. The
    // right child becomes the subtree root, node becomes its left child and the
    // right child's old left subtree becomes node's new right subtree. Both
    // stored heights are refreshed and the counter is raised by one.
    [[nodiscard]] static std::unique_ptr<Node> rotate_left(std::unique_ptr<Node> node,
                                                           long long& rotations) noexcept
    {
        std::unique_ptr<Node> new_root = std::move(node->right);
        node->right = std::move(new_root->left);
        update_height(node.get());
        new_root->left = std::move(node);
        update_height(new_root.get());
        ++rotations;
        return new_root;
    }

    // A single right rotation, the mirror image of rotate_left.
    [[nodiscard]] static std::unique_ptr<Node> rotate_right(std::unique_ptr<Node> node,
                                                            long long& rotations) noexcept
    {
        std::unique_ptr<Node> new_root = std::move(node->left);
        node->left = std::move(new_root->right);
        update_height(node.get());
        new_root->right = std::move(node);
        update_height(new_root.get());
        ++rotations;
        return new_root;
    }

    // Restores the invariant at one node after its subtree changed. A balance
    // of +2 is left heavy: the left child may itself be right heavy, which makes
    // the case LR instead of LL. A balance of -2 is the mirror image.
    [[nodiscard]] static std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node,
                                                        long long& rotations) noexcept
    {
        update_height(node.get());
        const int balance = balance_of(node.get());
        if (balance > 1) {
            if (balance_of(node->left.get()) < 0)
                node->left = rotate_left(std::move(node->left), rotations);
            return rotate_right(std::move(node), rotations);
        }
        if (balance < -1) {
            if (balance_of(node->right.get()) > 0)
                node->right = rotate_right(std::move(node->right), rotations);
            return rotate_left(std::move(node), rotations);
        }
        return node;
    }

    // Inserts key into the subtree and returns the subtree's new root. A
    // duplicate stops the descent with inserted left false.
    [[nodiscard]] static std::unique_ptr<Node> insert_node(std::unique_ptr<Node> node, int key,
                                                           bool& inserted, long long& rotations)
    {
        if (node == nullptr) {
            inserted = true;
            return std::make_unique<Node>(key);
        }
        if (key < node->key)
            node->left = insert_node(std::move(node->left), key, inserted, rotations);
        else if (key > node->key)
            node->right = insert_node(std::move(node->right), key, inserted, rotations);
        else
            return node;   // the key is already in the tree
        return rebalance(std::move(node), rotations);
    }

    // Removes key from the subtree and returns the subtree's new root. The
    // early return for a leaf or a one-child node hands its child to the caller,
    // which then rebalances: the removed node itself has no height to fix.
    [[nodiscard]] static std::unique_ptr<Node> erase_node(std::unique_ptr<Node> node, int key,
                                                          bool& erased, long long& rotations)
    {
        if (node == nullptr)
            return nullptr;
        if (key < node->key) {
            node->left = erase_node(std::move(node->left), key, erased, rotations);
        } else if (key > node->key) {
            node->right = erase_node(std::move(node->right), key, erased, rotations);
        } else {
            erased = true;
            if (node->left == nullptr || node->right == nullptr) {
                // A leaf, or a node with one child: the child takes its place.
                return node->left != nullptr ? std::move(node->left) : std::move(node->right);
            }
            // Two children: copy the in-order successor's key into this node,
            // then remove the successor, which has no left child.
            Node* successor = node->right.get();
            while (successor->left != nullptr)
                successor = successor->left.get();
            node->key = successor->key;
            node->right = erase_min(std::move(node->right), rotations);
        }
        return rebalance(std::move(node), rotations);
    }

    // Removes the smallest node of a non-empty subtree and returns the subtree's
    // new root. rebalance runs on the way back up, exactly as in erase_node.
    [[nodiscard]] static std::unique_ptr<Node> erase_min(std::unique_ptr<Node> node,
                                                         long long& rotations)
    {
        if (node->left == nullptr)
            return std::move(node->right);
        node->left = erase_min(std::move(node->left), rotations);
        return rebalance(std::move(node), rotations);
    }

    // Recomputes the real height of a subtree and reports whether the stored
    // height and the balance factor at every node agree with it.
    static int validate_node(const Node* node, bool& ok) noexcept
    {
        if (node == nullptr)
            return -1;
        const int left = validate_node(node->left.get(), ok);
        const int right = validate_node(node->right.get(), ok);
        const int real_height = 1 + (left > right ? left : right);
        if (node->height != real_height)
            ok = false;
        const int balance = left - right;
        if (balance < -1 || balance > 1)
            ok = false;
        return real_height;
    }

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
    long long rotations_ = 0;
};

#endif
