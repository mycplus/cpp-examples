// skip_list.hpp - a skip list over unique int keys: a sorted linked list with
// probabilistic express lanes.
//
// A skip list keeps the keys in ascending order on level 0. Every node owns a
// fixed array of kMaxLevel = 32 forward pointers and a generated level L, so a
// node with level L also appears in the lists on levels 1..L-1. A search starts
// at the highest level of the head sentinel, moves right while the next key is
// smaller than the target, then drops one level and repeats; the final check on
// level 0 decides whether the key is present. The expected search cost is
// O(log n) with a small constant because the promoted levels skip over most of
// the list, and no rotation or rebalancing is ever needed.
//
// The level generator is a 64-bit xorshift stream seeded with kSeed, the seed
// the other examples use. Each successful insert draws one level:
//   level = 1; while (level < 32 && (next() & 3) == 0) ++level;
// so a node is promoted with probability 1/4 per extra level, the promotion
// probability Redis uses for the skip list behind its sorted sets.
//
// The fixed 32-pointer array is deliberate. A node costs the same memory
// whether it uses one level or twelve, the code needs no variable-length
// allocation, and the level generator is the only source of randomness. The
// head sentinel has the same layout as a node and owns every forward pointer at
// level 0 and above. A node costs 264 bytes here, so N = 100,000 nodes cost
// about 25 MiB with this layout.
//
// Operations:
//   insert(key)          adds a key; false when the key is already present
//   contains(key)        true when the key is present
//   erase(key)           removes a key; false when it is absent
//   size()               number of keys
//   max_level()          current level of the list, 1 when empty
//   min()/max()          smallest/largest key as std::optional, nullopt when empty
//   keys()               every key in ascending order
//   comparisons()        key comparisons since the last reset
//   reset_comparisons()  sets the counter to zero
//   level_counts()       nodes with level >= k for k = 1..32 (diagnostic)
// The comparison counter increments once per existing forward pointer inspected
// during a descent, which is the statistic the lookup experiment reports. It is
// mutable so the const queries can maintain it.
#ifndef MYCPLUS_SKIP_LIST_HPP
#define MYCPLUS_SKIP_LIST_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

class SkipList {
public:
    static constexpr int kMaxLevel = 32;
    static constexpr std::uint64_t kSeed = 88172645463325252ULL;

private:
    struct Node {
        int key;
        unsigned char level;
        Node* forward[kMaxLevel];

        Node(int node_key, int node_level) noexcept
            : key(node_key), level(static_cast<unsigned char>(node_level))
        {
            for (int i = 0; i < kMaxLevel; ++i)
                forward[i] = nullptr;
        }
    };

public:
    // Empty list: level 1, size 0. The seed may be replaced for tests, but the
    // article's generator uses kSeed.
    explicit SkipList(std::uint64_t seed = kSeed) noexcept
        : head_(0, kMaxLevel), state_(seed)
    {
    }

    // The nodes are owned through level-0 links, so the destructor walks that
    // chain and deletes every node. The head sentinel is a member.
    ~SkipList()
    {
        Node* node = head_.forward[0];
        while (node != nullptr) {
            Node* next = node->forward[0];
            delete node;
            node = next;
        }
    }

    // Copying would need a deep clone that nothing in the article uses, so the
    // ownership rule is kept obvious and the compiler checks it.
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    // Inserts a unique key with a freshly generated level, updating the forward
    // pointers of every level the node owns. Returns false for a duplicate.
    bool insert(int key)
    {
        Node* update[kMaxLevel];
        Node* node = record_update_path(key, update);
        if (node->forward[0] != nullptr && node->forward[0]->key == key)
            return false;   // duplicate: the level stream is not consumed

        const int new_level = generate_level();
        if (new_level > level_) {
            for (int level = level_; level < new_level; ++level)
                update[level] = &head_;
            level_ = new_level;
        }

        Node* fresh = new Node(key, new_level);
        for (int level = 0; level < new_level; ++level) {
            fresh->forward[level] = update[level]->forward[level];
            update[level]->forward[level] = fresh;
        }
        ++size_;
        return true;
    }

    // Searches from the current top level down; true when the key is present.
    // The equality test at level 0 is not added to the comparison counter; the
    // counter counts the forward pointers inspected during the descent.
    [[nodiscard]] bool contains(int key) const noexcept
    {
        const Node* node = find_predecessor(key);
        const Node* candidate = node->forward[0];
        return candidate != nullptr && candidate->key == key;
    }

    // Unlinks the node from every level it owns, frees it, and lowers the list
    // level while the top levels are empty. Returns false when the key is
    // absent.
    bool erase(int key)
    {
        Node* update[kMaxLevel];
        Node* node = record_update_path(key, update);
        Node* target = node->forward[0];
        if (target == nullptr || target->key != key)
            return false;

        for (int level = 0; level < static_cast<int>(target->level); ++level)
            update[level]->forward[level] = target->forward[level];
        delete target;
        --size_;
        while (level_ > 1 && head_.forward[level_ - 1] == nullptr)
            --level_;
        return true;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    [[nodiscard]] int max_level() const noexcept { return level_; }

    // Smallest key, or nullopt when the list is empty. Level 0 starts with it.
    [[nodiscard]] std::optional<int> min() const noexcept
    {
        const Node* node = head_.forward[0];
        if (node == nullptr)
            return std::nullopt;
        return node->key;
    }

    // Largest key, or nullopt when the list is empty. Each level gives the last
    // node it can reach, then the walk continues from there on the level below.
    [[nodiscard]] std::optional<int> max() const noexcept
    {
        if (size_ == 0)
            return std::nullopt;
        const Node* node = &head_;
        for (int level = level_ - 1; level >= 0; --level) {
            while (node->forward[level] != nullptr)
                node = node->forward[level];
        }
        return node->key;
    }

    // Every key in ascending order.
    [[nodiscard]] std::vector<int> keys() const
    {
        std::vector<int> result;
        result.reserve(size_);
        for (const Node* node = head_.forward[0]; node != nullptr;
             node = node->forward[0])
            result.push_back(node->key);
        return result;
    }

    [[nodiscard]] long long comparisons() const noexcept { return comparisons_; }

    void reset_comparisons() noexcept { comparisons_ = 0; }

    // Number of nodes whose generated level is at least k, for k = 1..kMaxLevel:
    // level_counts()[0] is the node count and the array is non-increasing. The
    // head sentinel is not a node and is not counted. The level experiment uses
    // this to compare the measured promotion distribution with p^(k-1).
    [[nodiscard]] std::array<std::size_t, kMaxLevel> level_counts() const noexcept
    {
        std::array<std::size_t, kMaxLevel> counts{};
        for (const Node* node = head_.forward[0]; node != nullptr;
             node = node->forward[0]) {
            for (int level = 0; level < static_cast<int>(node->level); ++level)
                ++counts[level];
        }
        return counts;
    }

private:
    // Last node before key on level 0, counting one comparison per existing
    // forward pointer inspected on the way down.
    [[nodiscard]] const Node* find_predecessor(int key) const noexcept
    {
        const Node* node = &head_;
        for (int level = level_ - 1; level >= 0; --level) {
            while (node->forward[level] != nullptr) {
                ++comparisons_;
                if (node->forward[level]->key < key)
                    node = node->forward[level];
                else
                    break;
            }
        }
        return node;
    }

    // Same descent as find_predecessor, but records for every level the last
    // node whose forward pointer to the next node is not smaller than key.
    // Returns the level-0 predecessor. The caller must pass an array of
    // kMaxLevel pointers; entries level_..kMaxLevel-1 are left untouched.
    Node* record_update_path(int key, Node* update[kMaxLevel]) noexcept
    {
        Node* node = &head_;
        for (int level = level_ - 1; level >= 0; --level) {
            while (node->forward[level] != nullptr) {
                ++comparisons_;
                if (node->forward[level]->key < key)
                    node = node->forward[level];
                else
                    break;
            }
            update[level] = node;
        }
        return node;
    }

    // One xorshift64 step: the state is the output, so the generator needs no
    // separate return value.
    [[nodiscard]] std::uint64_t next_random() noexcept
    {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 7;
        state_ ^= state_ << 17;
        return state_;
    }

    // Level for a new node: one, plus one extra level for every draw whose low
    // two bits are zero. The loop stops at kMaxLevel.
    [[nodiscard]] int generate_level() noexcept
    {
        int level = 1;
        while (level < kMaxLevel && (next_random() & 3) == 0)
            ++level;
        return level;
    }

    Node head_;
    int level_ = 1;
    std::size_t size_ = 0;
    std::uint64_t state_;
    mutable long long comparisons_ = 0;
};

#endif
