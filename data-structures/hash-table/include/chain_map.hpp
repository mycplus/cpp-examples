// chain_map.hpp - ChainMap<K, V, Hash>: a hash map that resolves collisions by
// separate chaining, with one singly linked list of std::unique_ptr nodes per
// bucket. Buckets start at 8 and double when the next insert would push live
// entries / capacity above 0.75; that capacity policy is exact, so the demo
// output does not depend on the hash function.
#ifndef MYCPLUS_CHAIN_MAP_HPP
#define MYCPLUS_CHAIN_MAP_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

template <typename K, typename V, typename Hash = std::hash<K>>
class ChainMap {
    struct Node {
        Node(const K& k, const V& v) : key(k), value(v) {}
        Node(const K& k, V&& v) : key(k), value(std::move(v)) {}

        K key;
        V value;
        std::unique_ptr<Node> next;
    };

public:
    using key_type = K;
    using mapped_type = V;
    using hash_type = Hash;

    ChainMap() : buckets_(kInitialCapacity) {}

    // Inserts the key, or overwrites the value if the key is already present.
    // An update never grows the table.
    void put(const K& key, const V& value) { put_impl(key, value); }
    void put(const K& key, V&& value) { put_impl(key, std::move(value)); }

    // Returns the value, or std::nullopt when the key is absent. This copies
    // the value, so it is available only when V is copy constructible; use
    // find() for move-only values.
    [[nodiscard]] std::optional<V> get(const K& key) const
    {
        const V* value = find(key);
        if (value == nullptr)
            return std::nullopt;
        return std::optional<V>(*value);
    }

    // Returns a pointer to the stored value, or nullptr when the key is absent.
    // The pointer is invalidated by the next put(), remove() or rehash.
    [[nodiscard]] const V* find(const K& key) const
    {
        for (const Node* node = buckets_[bucket_index(key)].get(); node != nullptr;
             node = node->next.get()) {
            if (node->key == key)
                return &node->value;
        }
        return nullptr;
    }

    // Returns true if the key was present and is now removed.
    bool remove(const K& key)
    {
        std::unique_ptr<Node>* link = &buckets_[bucket_index(key)];
        while (*link) {
            Node* node = link->get();
            if (node->key == key) {
                *link = std::move(node->next);
                --size_;
                return true;
            }
            link = &node->next;
        }
        return false;
    }

    [[nodiscard]] bool contains(const K& key) const { return find(key) != nullptr; }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return buckets_.size(); }

private:
    static constexpr std::size_t kInitialCapacity = 8;

    [[nodiscard]] std::size_t bucket_index(const K& key) const
    {
        return hash_(key) % buckets_.size();
    }

    template <typename ValueArg>
    void put_impl(const K& key, ValueArg&& value)
    {
        for (Node* node = buckets_[bucket_index(key)].get(); node != nullptr;
             node = node->next.get()) {
            if (node->key == key) {
                node->value = std::forward<ValueArg>(value);
                return;
            }
        }
        // The contract, in integer arithmetic: grow before inserting a new key
        // when the insert would push live entries / capacity above 0.75.
        if (size_ + 1 > (capacity() * 3) / 4)
            rehash(capacity() * 2);
        auto node = std::make_unique<Node>(key, std::forward<ValueArg>(value));
        const std::size_t index = bucket_index(key);
        node->next = std::move(buckets_[index]);
        buckets_[index] = std::move(node);
        ++size_;
    }

    // Recomputes every bucket index for the new capacity. Moves nodes, so the
    // old lists are unlinked one node at a time and never recursed through.
    void rehash(std::size_t new_capacity)
    {
        std::vector<std::unique_ptr<Node>> new_buckets(new_capacity);
        for (std::unique_ptr<Node>& head : buckets_) {
            while (head) {
                std::unique_ptr<Node> node = std::move(head);
                head = std::move(node->next);
                const std::size_t index = hash_(node->key) % new_capacity;
                node->next = std::move(new_buckets[index]);
                new_buckets[index] = std::move(node);
            }
        }
        buckets_.swap(new_buckets);
    }

    Hash hash_;
    std::vector<std::unique_ptr<Node>> buckets_;
    std::size_t size_ = 0;
};

#endif
