// duplicate_insert.cpp - DO NOT COPY. This program keeps one bug from the skip
// list insertion: the duplicate check is missing, so inserting a key that is
// already present creates a second node with the same key. The key invariant of
// the article's list is that keys are unique, and the contract says insert
// returns false for a duplicate; the broken insert returns true and the list
// grows.
//
// Both lists get the same four inserts, 2, 1, 2 and 3. The correct insert
// rejects the second 2, so the sequence is 1 2 3 and the size is 3. The broken
// insert accepts it, so the level-0 chain is 1 2 2 3 and the size is 4.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/duplicate_insert.cpp -o duplicate_insert
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr int kMaxLevel = 32;

// The node layout the article uses. Every insert in this pitfall stays on
// level 1, so the forward array is the fixed 32-slot one and level 0 is the
// only list that matters.
struct Node {
    explicit Node(int node_key) noexcept : key(node_key)
    {
        for (int i = 0; i < kMaxLevel; ++i)
            forward[i] = nullptr;
    }

    int key;
    Node* forward[kMaxLevel];
};

struct List {
    List() noexcept : head(0) {}

    ~List()
    {
        Node* node = head.forward[0];
        while (node != nullptr) {
            Node* next = node->forward[0];
            delete node;
            node = next;
        }
    }

    List(const List&) = delete;
    List& operator=(const List&) = delete;

    // Inserts key after every smaller key. With reject_duplicates the equal key
    // is refused; without it a second node with the same key is linked in.
    bool insert(int key, bool reject_duplicates)
    {
        Node* node = &head;
        while (node->forward[0] != nullptr && node->forward[0]->key < key)
            node = node->forward[0];
        if (reject_duplicates && node->forward[0] != nullptr && node->forward[0]->key == key)
            return false;
        Node* fresh = new Node(key);
        fresh->forward[0] = node->forward[0];
        node->forward[0] = fresh;
        ++size_;
        return true;
    }

    [[nodiscard]] std::vector<int> keys() const
    {
        std::vector<int> result;
        for (const Node* node = head.forward[0]; node != nullptr; node = node->forward[0])
            result.push_back(node->key);
        return result;
    }

    // Number of nodes on level 0 that carry key.
    [[nodiscard]] std::size_t count(int key) const
    {
        std::size_t occurrences = 0;
        for (const Node* node = head.forward[0]; node != nullptr; node = node->forward[0]) {
            if (node->key == key)
                ++occurrences;
        }
        return occurrences;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    Node head;
    std::size_t size_ = 0;
};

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
    std::cout << "duplicate_insert: the insert does not reject a key that is already present\n";

    const int keys[] = {2, 1, 2, 3};

    List correct;
    List buggy;
    for (const int key : keys) {
        correct.insert(key, true);
        buggy.insert(key, false);   // the missing duplicate check
    }

    print_keys("correct inorder:", correct.keys());
    print_keys("buggy inorder:", buggy.keys());
    std::cout << "correct size: " << correct.size() << ", buggy size: " << buggy.size() << '\n';
    std::cout << "correct key 2 count: " << correct.count(2)
              << ", buggy key 2 count: " << buggy.count(2) << '\n';
    std::cout << "violated invariant: insert must reject a key that is already present\n";

    return EXIT_SUCCESS;
}
