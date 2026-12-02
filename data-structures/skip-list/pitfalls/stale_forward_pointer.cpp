// stale_forward_pointer.cpp - DO NOT COPY. This program keeps one bug from the
// skip list insertion: the new node is linked at every level it owns except
// level 0, where the predecessor keeps pointing at the old successor. The base
// list then still holds the old link, so the key is in the node count but not in
// the level-0 chain: an in-order walk never reaches it and a search, which
// always ends on level 0, reports it as absent.
//
// Both lists are built from the same five keys and the same fixed levels, so
// the only difference is the stale link. The buggy insert is called once with
// stale = true for key 4; its level-1 predecessor link is written correctly and
// only the level-0 link is left pointing at key 5.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/stale_forward_pointer.cpp -o stale_forward_pointer
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr int kMaxLevel = 32;

// The node layout the article uses: a key, the level it was promoted to, and
// the fixed forward pointer array.
struct Node {
    Node(int node_key, int node_level) noexcept : key(node_key), level(node_level)
    {
        for (int i = 0; i < kMaxLevel; ++i)
            forward[i] = nullptr;
    }

    int key;
    int level;
    Node* forward[kMaxLevel];
};

// A two-or-more-level stand-in with the same descent the article uses: move
// right while the next key is smaller, then drop one level, then test the last
// level-0 candidate for equality.
struct List {
    List() noexcept : head(0, kMaxLevel) {}

    ~List()
    {
        // The stale level-0 link makes one node unreachable from the chain, so
        // the destructor frees every allocation it recorded instead of walking
        // the links. A real list would not have the problem at all.
        for (Node* node : owned_)
            delete node;
    }

    List(const List&) = delete;
    List& operator=(const List&) = delete;

    // Correct insertion: record the last node before key on every level, then
    // link the new node into every level it owns. stale skips the level-0
    // predecessor link, which is the bug.
    void insert(int key, int new_level, bool stale)
    {
        Node* update[kMaxLevel];
        Node* node = &head;
        for (int level = level_ - 1; level >= 0; --level) {
            while (node->forward[level] != nullptr && node->forward[level]->key < key)
                node = node->forward[level];
            update[level] = node;
        }
        if (new_level > level_) {
            for (int level = level_; level < new_level; ++level)
                update[level] = &head;
            level_ = new_level;
        }
        Node* fresh = new Node(key, new_level);
        owned_.push_back(fresh);
        for (int level = 0; level < new_level; ++level) {
            fresh->forward[level] = update[level]->forward[level];
            if (!(stale && level == 0))
                update[level]->forward[level] = fresh;
        }
        ++size_;
    }

    [[nodiscard]] bool contains(int key) const noexcept
    {
        const Node* node = &head;
        for (int level = level_ - 1; level >= 0; --level) {
            while (node->forward[level] != nullptr && node->forward[level]->key < key)
                node = node->forward[level];
        }
        const Node* candidate = node->forward[0];
        return candidate != nullptr && candidate->key == key;
    }

    [[nodiscard]] std::vector<int> keys() const
    {
        std::vector<int> result;
        for (const Node* node = head.forward[0]; node != nullptr; node = node->forward[0])
            result.push_back(node->key);
        return result;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    Node head;
    int level_ = 1;
    std::size_t size_ = 0;
    std::vector<Node*> owned_;   // every allocated node, so the demo frees all of them
};

// Prints the keys with one space between them.
void print_keys(const char* label, const std::vector<int>& keys)
{
    std::cout << label;
    for (const int key : keys)
        std::cout << ' ' << key;
    std::cout << '\n';
}

}  // namespace

int main()
{
    std::cout << "stale_forward_pointer: the insert leaves the level-0 link at the old "
                 "successor\n";

    // Key 4 is promoted to level 2, key 2 is the level-1 predecessor and key 5 is
    // the old level-0 successor of key 3.
    const int keys[] = {1, 2, 3, 5, 4};
    const int levels[] = {1, 2, 1, 1, 2};

    List correct;
    List buggy;
    for (int i = 0; i < 5; ++i) {
        correct.insert(keys[i], levels[i], false);
        // Only the insert of key 4 is broken: it writes the level-1 link but
        // leaves the level-0 predecessor pointing at key 5.
        buggy.insert(keys[i], levels[i], keys[i] == 4);
    }

    print_keys("correct inorder:", correct.keys());
    print_keys("buggy inorder:", buggy.keys());
    std::cout << "correct size: " << correct.size() << ", buggy size: " << buggy.size() << '\n';
    std::cout << "correct search 4 -> " << (correct.contains(4) ? "true" : "false")
              << ", buggy search 4 -> " << (buggy.contains(4) ? "true" : "false") << '\n';
    std::cout << "correct search 5 -> " << (correct.contains(5) ? "true" : "false")
              << ", buggy search 5 -> " << (buggy.contains(5) ? "true" : "false") << '\n';
    std::cout << "violated invariant: every level must relink the predecessor to the new node\n";

    return EXIT_SUCCESS;
}
