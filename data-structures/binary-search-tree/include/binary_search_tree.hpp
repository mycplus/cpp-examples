// binary_search_tree.hpp - BinarySearchTree<K, Compare>: a unique-key binary
// search tree whose nodes are owned by std::unique_ptr and whose augmented
// subtree sizes make rank() and select() O(height). Compare must be a strict
// weak ordering, like the comparator of std::set, and std::less is the default.
// Absent results are reported as std::optional. Height is counted in edges:
// -1 for an empty tree and 0 for a single node. Insertion, lookup, removal,
// height and destruction are iterative, so a degenerate tree cannot overflow
// the call stack.
#ifndef MYCPLUS_BINARY_SEARCH_TREE_HPP
#define MYCPLUS_BINARY_SEARCH_TREE_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

template <typename K, typename Compare = std::less<K>>
class BinarySearchTree {
    struct Node {
        explicit Node(K k) : key(std::move(k)) {}

        K key;
        std::unique_ptr<Node> left;    // keys that compare before key
        std::unique_ptr<Node> right;   // keys that compare after key
        std::size_t subtree_size = 1;  // nodes in this subtree, itself included
    };

public:
    using key_type = K;
    using size_type = std::size_t;

    BinarySearchTree() = default;
    explicit BinarySearchTree(Compare comp) : comp_(std::move(comp)) {}
    ~BinarySearchTree() { clear(); }

    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;

    BinarySearchTree(BinarySearchTree&& other) noexcept
        : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)),
          comp_(std::move(other.comp_))
    {
    }

    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept
    {
        if (this != &other) {
            clear();   // not root_ = ...: the old chain would be freed recursively
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
            comp_ = std::move(other.comp_);
        }
        return *this;
    }

    // Inserts key unless an equivalent key is already present. Returns true
    // only for a real insert; a duplicate leaves size() unchanged.
    bool insert(K key)
    {
        std::unique_ptr<Node>* link = &root_;
        while (*link) {
            if (comp_(key, (*link)->key))
                link = &(*link)->left;
            else if (comp_((*link)->key, key))
                link = &(*link)->right;
            else
                return false;   // neither key compares before the other
        }
        *link = std::make_unique<Node>(std::move(key));
        Node* inserted = link->get();
        // The ancestors are still above the new node: count it in each of them.
        Node* ancestor = root_.get();
        while (ancestor != inserted) {
            ++ancestor->subtree_size;
            ancestor = comp_(inserted->key, ancestor->key) ? ancestor->left.get()
                                                           : ancestor->right.get();
        }
        ++size_;
        return true;
    }

    [[nodiscard]] bool contains(const K& key) const
    {
        const Node* node = root_.get();
        while (node != nullptr) {
            if (comp_(key, node->key))
                node = node->left.get();
            else if (comp_(node->key, key))
                node = node->right.get();
            else
                return true;
        }
        return false;
    }

    // Removes key if present. Returns true when a key was removed. A node with
    // two children is replaced by its in-order successor, so the tree has the
    // same shape as in the C, Java, Python and C# companion programs.
    bool erase(const K& key)
    {
        std::vector<Node*> ancestors;
        std::unique_ptr<Node>* link = &root_;
        while (*link) {
            if (comp_(key, (*link)->key)) {
                ancestors.push_back(link->get());
                link = &(*link)->left;
            } else if (comp_((*link)->key, key)) {
                ancestors.push_back(link->get());
                link = &(*link)->right;
            } else {
                break;
            }
        }
        if (!*link)
            return false;   // the key is not in the tree

        for (Node* ancestor : ancestors)
            --ancestor->subtree_size;

        Node* node = link->get();
        if (!node->left || !node->right) {
            // A leaf, or one child: the child, if any, takes the node's place.
            // Move the child out first; assigning over the node frees it.
            std::unique_ptr<Node> child =
                std::move(node->left ? node->left : node->right);
            *link = std::move(child);
        } else {
            // Two children: copy the in-order successor's key into the node and
            // unlink the successor, which has no left child.
            std::unique_ptr<Node>* successor_link = &node->right;
            std::vector<Node*> successor_ancestors;
            while ((*successor_link)->left) {
                successor_ancestors.push_back(successor_link->get());
                successor_link = &(*successor_link)->left;
            }
            Node* successor = successor_link->get();
            node->key = std::move(successor->key);
            --node->subtree_size;
            for (Node* ancestor : successor_ancestors)
                --ancestor->subtree_size;
            std::unique_ptr<Node> right = std::move(successor->right);
            *successor_link = std::move(right);
        }
        --size_;
        return true;
    }

    // Smallest and largest key, in the tree's comparison order.
    [[nodiscard]] std::optional<K> min() const
    {
        if (!root_)
            return std::nullopt;
        const Node* node = root_.get();
        while (node->left)
            node = node->left.get();
        return std::optional<K>(node->key);
    }

    [[nodiscard]] std::optional<K> max() const
    {
        if (!root_)
            return std::nullopt;
        const Node* node = root_.get();
        while (node->right)
            node = node->right.get();
        return std::optional<K>(node->key);
    }

    // Smallest key strictly greater than key, absent when there is none. Works
    // for a key that is not in the tree, where it is the next larger key.
    [[nodiscard]] std::optional<K> successor(const K& key) const
    {
        const Node* node = root_.get();
        const Node* candidate = nullptr;
        while (node != nullptr) {
            if (comp_(key, node->key)) {
                candidate = node;
                node = node->left.get();
            } else {
                node = node->right.get();
            }
        }
        if (candidate == nullptr)
            return std::nullopt;
        return std::optional<K>(candidate->key);
    }

    // Largest key strictly less than key, absent when there is none.
    [[nodiscard]] std::optional<K> predecessor(const K& key) const
    {
        const Node* node = root_.get();
        const Node* candidate = nullptr;
        while (node != nullptr) {
            if (comp_(node->key, key)) {
                candidate = node;
                node = node->right.get();
            } else {
                node = node->left.get();
            }
        }
        if (candidate == nullptr)
            return std::nullopt;
        return std::optional<K>(candidate->key);
    }

    // Largest key less than or equal to key, absent when there is none.
    [[nodiscard]] std::optional<K> floor(const K& key) const
    {
        const Node* node = root_.get();
        const Node* candidate = nullptr;
        while (node != nullptr) {
            if (comp_(key, node->key)) {
                node = node->left.get();
            } else {
                candidate = node;
                node = node->right.get();
            }
        }
        if (candidate == nullptr)
            return std::nullopt;
        return std::optional<K>(candidate->key);
    }

    // Smallest key greater than or equal to key, absent when there is none.
    [[nodiscard]] std::optional<K> ceiling(const K& key) const
    {
        const Node* node = root_.get();
        const Node* candidate = nullptr;
        while (node != nullptr) {
            if (comp_(node->key, key)) {
                node = node->right.get();
            } else {
                candidate = node;
                node = node->left.get();
            }
        }
        if (candidate == nullptr)
            return std::nullopt;
        return std::optional<K>(candidate->key);
    }

    // Number of keys strictly less than key. O(height): each step adds the
    // whole left subtree of a node that compares before the key.
    [[nodiscard]] size_type rank(const K& key) const
    {
        size_type less = 0;
        const Node* node = root_.get();
        while (node != nullptr) {
            if (comp_(node->key, key)) {
                less += node_size(node->left.get()) + 1;
                node = node->right.get();
            } else {
                node = node->left.get();
            }
        }
        return less;
    }

    // The key with exactly k stored keys smaller than it: select(0) is the
    // minimum and select(size - 1) is the maximum, so rank(select(k)) == k.
    // Absent when k is outside 0 to size - 1.
    [[nodiscard]] std::optional<K> select(size_type k) const
    {
        if (k >= size_)
            return std::nullopt;
        const Node* node = root_.get();
        while (node != nullptr) {
            const size_type left = node_size(node->left.get());
            if (k < left) {
                node = node->left.get();
            } else if (k == left) {
                return std::optional<K>(node->key);
            } else {
                k -= left + 1;
                node = node->right.get();
            }
        }
        return std::nullopt;   // unreachable while the sizes are correct
    }

    // Height in edges: -1 for an empty tree, 0 for a single node. Counts one
    // level at a time, so a chain of any length needs no recursion.
    [[nodiscard]] long height() const
    {
        if (!root_)
            return -1;
        std::vector<const Node*> level;
        std::vector<const Node*> next;
        level.push_back(root_.get());
        long edges = -1;
        while (!level.empty()) {
            ++edges;
            next.clear();
            for (const Node* node : level) {
                if (node->left)
                    next.push_back(node->left.get());
                if (node->right)
                    next.push_back(node->right.get());
            }
            level.swap(next);
        }
        return edges;
    }

    [[nodiscard]] size_type size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    // Every key in ascending order, with an explicit stack instead of recursion.
    [[nodiscard]] std::vector<K> in_order() const
    {
        std::vector<K> keys;
        keys.reserve(size_);
        std::vector<const Node*> stack;
        const Node* node = root_.get();
        while (node != nullptr || !stack.empty()) {
            while (node != nullptr) {
                stack.push_back(node);
                node = node->left.get();
            }
            node = stack.back();
            stack.pop_back();
            keys.push_back(node->key);
            node = node->right.get();
        }
        return keys;
    }

    // Frees every node without recursion: rotate left children up until the
    // root has none, then drop the root, which is a leaf by then.
    void clear() noexcept
    {
        while (root_) {
            if (root_->left) {
                std::unique_ptr<Node> left = std::move(root_->left);
                root_->left = std::move(left->right);
                left->right = std::move(root_);
                root_ = std::move(left);
            } else {
                std::unique_ptr<Node> right = std::move(root_->right);
                root_ = std::move(right);   // frees the old root, which has no children
            }
        }
        size_ = 0;
    }

private:
    static size_type node_size(const Node* node) noexcept
    {
        return node == nullptr ? 0 : node->subtree_size;
    }

    std::unique_ptr<Node> root_;
    size_type size_ = 0;
    Compare comp_;
};

#endif
