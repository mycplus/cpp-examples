// open_map.hpp - OpenMap<K, V, Hash>: a hash map that resolves collisions by
// open addressing with linear probing and tombstones. Slots start at 8 and
// double when the next insert would push live entries / capacity above 0.75.
// Tombstones count toward the same threshold: when live entries plus
// tombstones would pass it, the table is rebuilt at the same size.
// A removed slot becomes a tombstone, never an empty slot: an insert may reuse
// the first tombstone it meets, a lookup stops only at an empty slot, and a
// rehash drops every tombstone.
//
// Keys and values live in parallel std::vector arrays that are sized at
// construction, so K and V must be default constructible and movable.
#ifndef MYCPLUS_OPEN_MAP_HPP
#define MYCPLUS_OPEN_MAP_HPP

#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

template <typename K, typename V, typename Hash = std::hash<K>>
class OpenMap {
    enum class State : unsigned char { empty, occupied, tombstone };

public:
    using key_type = K;
    using mapped_type = V;
    using hash_type = Hash;

    OpenMap()
        : slots_(kInitialCapacity, State::empty),
          keys_(kInitialCapacity),
          values_(kInitialCapacity)
    {
    }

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
        std::size_t index = 0;
        if (!find_existing(key, index))
            return nullptr;
        return &values_[index];
    }

    // Returns true if the key was present and is now removed. The slot becomes
    // a tombstone and its key and value are reset.
    bool remove(const K& key)
    {
        std::size_t index = 0;
        if (!find_existing(key, index))
            return false;
        slots_[index] = State::tombstone;
        keys_[index] = K{};
        values_[index] = V{};
        --size_;
        ++tombstones_;
        return true;
    }

    [[nodiscard]] bool contains(const K& key) const { return find(key) != nullptr; }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return slots_.size(); }

    // Instrumentation: the number of tombstoned slots and the longest probe
    // sequence seen so far by a lookup, insert or rehash.
    [[nodiscard]] std::size_t tombstones() const noexcept { return tombstones_; }
    [[nodiscard]] std::size_t max_probe() const noexcept { return max_probe_; }

private:
    static constexpr std::size_t kInitialCapacity = 8;
    static constexpr std::size_t kNoSlot = static_cast<std::size_t>(-1);

    [[nodiscard]] std::size_t slot_index(const K& key) const
    {
        return hash_(key) % slots_.size();
    }

    // Linear probe for an occupied slot whose key equals `key`. Stops only at
    // an empty slot, which also proves the key is absent; tombstones are walked
    // past. Bounded by one full wrap of the table.
    bool find_existing(const K& key, std::size_t& index) const
    {
        const std::size_t capacity = slots_.size();
        std::size_t slot = slot_index(key);
        std::size_t probes = 0;
        for (std::size_t step = 0; step < capacity; ++step) {
            ++probes;
            if (slots_[slot] == State::occupied && keys_[slot] == key) {
                note_probe(probes);
                index = slot;
                return true;
            }
            if (slots_[slot] == State::empty) {
                note_probe(probes);
                return false;
            }
            slot = (slot + 1) % capacity;
        }
        note_probe(probes);
        return false;
    }

    // Finds the slot a new key belongs in: the first tombstone on the probe
    // path if there is one, otherwise the empty slot that ends it. Returns
    // false when every slot is occupied or a tombstone, which the caller must
    // resolve with a rehash.
    bool find_insert_slot(const K& key, std::size_t& target) const
    {
        const std::size_t capacity = slots_.size();
        std::size_t slot = slot_index(key);
        std::size_t first_tombstone = kNoSlot;
        std::size_t probes = 0;
        for (std::size_t step = 0; step < capacity; ++step) {
            ++probes;
            if (slots_[slot] == State::empty) {
                note_probe(probes);
                target = (first_tombstone == kNoSlot) ? slot : first_tombstone;
                return true;
            }
            if (slots_[slot] == State::tombstone && first_tombstone == kNoSlot)
                first_tombstone = slot;
            slot = (slot + 1) % capacity;
        }
        note_probe(probes);
        return false;
    }

    template <typename ValueArg>
    void put_impl(const K& key, ValueArg&& value)
    {
        std::size_t index = 0;
        if (find_existing(key, index)) {
            values_[index] = std::forward<ValueArg>(value);
            return;
        }
        // The contract, in integer arithmetic: grow before inserting a new key
        // when the insert would push live entries / capacity above 0.75.
        // Tombstones count toward the threshold too: double when the live
        // entries need it, otherwise rebuild at the same size to drop them.
        const std::size_t limit = (capacity() * 3) / 4;
        if (size_ + 1 > limit)
            rehash(capacity() * 2);
        else if (size_ + tombstones_ + 1 > limit)
            rehash(capacity());
        // With tombstones counted this cannot fail; the loop is a safety net.
        std::size_t target = 0;
        while (!find_insert_slot(key, target))
            rehash(capacity() * 2);
        if (slots_[target] == State::tombstone)
            --tombstones_;                        // the insert reused the tombstone
        slots_[target] = State::occupied;
        keys_[target] = key;
        values_[target] = std::forward<ValueArg>(value);
        ++size_;
    }

    // Rehashes every live entry into fresh arrays of the new capacity and drops
    // every tombstone with the old arrays.
    void rehash(std::size_t new_capacity)
    {
        std::vector<State> new_slots(new_capacity, State::empty);
        std::vector<K> new_keys(new_capacity);
        std::vector<V> new_values(new_capacity);
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            if (slots_[i] != State::occupied)
                continue;
            const std::size_t index = hash_(keys_[i]) % new_capacity;
            std::size_t slot = index;
            std::size_t probes = 1;
            while (new_slots[slot] != State::empty) {
                slot = (slot + 1) % new_capacity;
                ++probes;
            }
            note_probe(probes);
            new_slots[slot] = State::occupied;
            new_keys[slot] = std::move(keys_[i]);
            new_values[slot] = std::move(values_[i]);
        }
        slots_.swap(new_slots);
        keys_.swap(new_keys);
        values_.swap(new_values);
        tombstones_ = 0;
    }

    void note_probe(std::size_t probes) const noexcept
    {
        if (probes > max_probe_)
            max_probe_ = probes;
    }

    Hash hash_;
    std::vector<State> slots_;
    std::vector<K> keys_;
    std::vector<V> values_;
    std::size_t size_ = 0;
    std::size_t tombstones_ = 0;
    mutable std::size_t max_probe_ = 0;
};

#endif
