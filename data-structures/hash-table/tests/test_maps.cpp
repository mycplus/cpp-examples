// Tests for ChainMap and OpenMap: differential runs against std::unordered_map
// over 100,000 random put, get and remove operations with string and int keys,
// duplicate updates, the exact capacity policy, tombstone behaviour, resizes,
// empty maps, a move-only value type, a constant hash functor, and a
// million-entry churn. The demo outputs are checked separately by CTest.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

#include "chain_map.hpp"
#include "open_map.hpp"

namespace {

int failures = 0;

void check(bool ok, const char* expr, int line)
{
    if (!ok) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr << '\n';
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

std::uint64_t rng_state = 88172645463325252ULL;
std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

constexpr int kOperations = 100000;

std::string random_string_key()
{
    return std::string("key") + std::to_string(next_rand() % 2000);
}

int random_int_key()
{
    return static_cast<int>(next_rand() % 2001) - 1000;
}

// The capacity the shared policy should reach after `live` inserts with no
// removals: start at 8, double before an insert that would push live / capacity
// above 0.75.
std::size_t expected_capacity(std::size_t live)
{
    std::size_t capacity = 8;
    for (std::size_t inserted = 0; inserted < live; ++inserted) {
        if (inserted + 1 > (capacity * 3) / 4)
            capacity *= 2;
    }
    return capacity;
}

void differential_chain_map()
{
    ChainMap<std::string, int> map;
    std::unordered_map<std::string, int> model;
    const std::string specials[] = {"alice", "", std::string(4096, 'a')};
    for (const std::string& key : specials) {
        const int value = static_cast<int>(key.size());
        map.put(key, value);
        model[key] = value;
        CHECK(map.size() == model.size());
        const std::optional<int> got = map.get(key);
        CHECK(got.has_value() && *got == value);
    }

    for (int i = 0; i < kOperations; ++i) {
        const std::uint64_t r = next_rand();
        const std::string key = random_string_key();
        const std::uint64_t op = r % 10;
        if (op < 5) {
            const int value = static_cast<int>(r % 2001) - 1000;
            map.put(key, value);
            model[key] = value;
        } else if (op < 8) {
            const std::optional<int> got = map.get(key);
            const auto it = model.find(key);
            CHECK((it == model.end()) == !got.has_value());
            if (it != model.end() && got)
                CHECK(*got == it->second);
        } else {
            const bool removed = map.remove(key);
            CHECK(removed == (model.erase(key) > 0));
        }
        CHECK(map.size() == model.size());
        CHECK(map.capacity() >= 8);
        CHECK((map.capacity() * 3) / 4 >= map.size());
        if (i % 251 == 0) {
            const std::string probe = random_string_key();
            CHECK(map.contains(probe) == (model.count(probe) > 0));
        }
    }

    for (const std::pair<const std::string, int>& entry : model) {
        const std::optional<int> got = map.get(entry.first);
        CHECK(got.has_value() && *got == entry.second);
    }
    CHECK(map.size() == model.size());
}

void differential_open_map()
{
    OpenMap<int, int> map;
    std::unordered_map<int, int> model;
    const int specials[] = {std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), 0, -1};
    for (const int key : specials) {
        map.put(key, key);
        model[key] = key;
        CHECK(map.size() == model.size());
        const std::optional<int> got = map.get(key);
        CHECK(got.has_value() && *got == key);
    }

    for (int i = 0; i < kOperations; ++i) {
        const std::uint64_t r = next_rand();
        const int key = random_int_key();
        const std::uint64_t op = r % 10;
        if (op < 5) {
            const int value = static_cast<int>(r % 2001) - 1000;
            map.put(key, value);
            model[key] = value;
        } else if (op < 8) {
            const std::optional<int> got = map.get(key);
            const auto it = model.find(key);
            CHECK((it == model.end()) == !got.has_value());
            if (it != model.end() && got)
                CHECK(*got == it->second);
        } else {
            const bool removed = map.remove(key);
            CHECK(removed == (model.erase(key) > 0));
        }
        CHECK(map.size() == model.size());
        CHECK(map.capacity() >= 8);
        CHECK((map.capacity() * 3) / 4 >= map.size());
        if (i % 251 == 0) {
            const int probe = random_int_key();
            CHECK(map.contains(probe) == (model.count(probe) > 0));
        }
    }

    for (const std::pair<const int, int>& entry : model) {
        const std::optional<int> got = map.get(entry.first);
        CHECK(got.has_value() && *got == entry.second);
    }
    CHECK(map.size() == model.size());
}

void duplicate_updates()
{
    ChainMap<std::string, int> chain;
    chain.put("bob", 2);
    const std::size_t chain_capacity = chain.capacity();
    chain.put("bob", 20);
    chain.put("bob", 200);
    CHECK(chain.size() == 1);
    CHECK(chain.capacity() == chain_capacity);
    const std::optional<int> chain_value = chain.get("bob");
    CHECK(chain_value.has_value() && *chain_value == 200);

    OpenMap<int, int> open;
    open.put(7, 7);
    const std::size_t open_capacity = open.capacity();
    open.put(7, 70);
    open.put(7, 700);
    CHECK(open.size() == 1);
    CHECK(open.capacity() == open_capacity);
    const std::optional<int> open_value = open.get(7);
    CHECK(open_value.has_value() && *open_value == 700);
}

void empty_maps()
{
    ChainMap<std::string, int> chain;
    OpenMap<int, int> open;
    CHECK(chain.size() == 0);
    CHECK(open.size() == 0);
    CHECK(chain.capacity() == 8);
    CHECK(open.capacity() == 8);
    CHECK(!chain.contains("missing"));
    CHECK(!chain.get("missing").has_value());
    CHECK(!chain.remove("missing"));
    CHECK(chain.find("missing") == nullptr);
    CHECK(!open.contains(42));
    CHECK(!open.get(42).has_value());
    CHECK(!open.remove(42));
    CHECK(open.find(42) == nullptr);
    CHECK(open.tombstones() == 0);

    chain.put("only", 1);
    open.put(1, 1);
    CHECK(chain.remove("only"));
    CHECK(open.remove(1));
    CHECK(chain.size() == 0);
    CHECK(open.size() == 0);
    CHECK(!chain.contains("only"));
    CHECK(!open.contains(1));
}

void capacity_policy()
{
    ChainMap<int, int> chain;
    OpenMap<int, int> open;
    for (int key = 0; key < 1000; ++key) {
        chain.put(key, key);
        open.put(key, key);
        CHECK(chain.capacity() == expected_capacity(chain.size()));
        CHECK(open.capacity() == expected_capacity(open.size()));
    }
    CHECK(chain.size() == 1000);
    CHECK(open.size() == 1000);
    CHECK(chain.capacity() == 2048);
    CHECK(open.capacity() == 2048);

    const std::size_t chain_capacity = chain.capacity();
    const std::size_t open_capacity = open.capacity();
    for (int key = 0; key < 1000; ++key) {
        chain.put(key, -key);
        open.put(key, -key);
    }
    CHECK(chain.capacity() == chain_capacity);
    CHECK(open.capacity() == open_capacity);
    CHECK(chain.size() == 1000);
    CHECK(open.size() == 1000);
}

// The two sequences the demos run, with the sizes and capacities the article's
// contract requires: both end at capacity 256.
void demo_sequences()
{
    ChainMap<std::string, int> chain;
    chain.put("alice", 1);
    chain.put("bob", 2);
    chain.put("carol", 3);
    chain.put("dave", 4);
    chain.put("eve", 5);
    CHECK(chain.remove("carol"));
    chain.put("bob", 20);                    // an update, not an insert
    CHECK(chain.size() == 4);
    for (int i = 0; i < 100; ++i)
        chain.put("key" + std::to_string(i), i);
    CHECK(chain.size() == 104);
    CHECK(chain.capacity() == 256);

    OpenMap<int, int> open;
    open.put(3, 3);
    open.put(11, 11);
    open.put(19, 19);
    open.put(4, 4);
    open.put(12, 12);
    CHECK(open.remove(11));
    open.put(27, 27);
    for (int i = 0; i < 100; ++i)
        open.put(i, i);
    CHECK(open.size() == 100);
    CHECK(open.capacity() == 256);
    const std::optional<int> value = open.get(42);
    CHECK(value.has_value() && *value == 42);
}

void tombstone_correctness()
{
    // A removed key leaves a tombstone instead of an empty slot, so a lookup
    // that hashes behind the removed key still finds its value, and the first
    // tombstone on an insert's probe path is reused.
    OpenMap<int, int> map;
    map.put(3, 3);
    map.put(11, 11);
    map.put(19, 19);
    CHECK(map.size() == 3);
    CHECK(map.remove(11));
    CHECK(map.tombstones() == 1);
    const std::optional<int> behind = map.get(19);
    CHECK(behind.has_value() && *behind == 19);
    CHECK(!map.get(11).has_value());
    map.put(27, 27);
    CHECK(map.size() == 3);
    CHECK(map.tombstones() == 0);
    const std::optional<int> reused = map.get(27);
    CHECK(reused.has_value() && *reused == 27);

    // A growth rehash drops every tombstone.
    OpenMap<int, int> growing;
    for (int key = 0; key < 6; ++key)
        growing.put(key, key);
    CHECK(growing.size() == 6);
    CHECK(growing.capacity() == 8);
    CHECK(growing.remove(3));
    CHECK(growing.tombstones() == 1);
    growing.put(100, 100);
    CHECK(growing.size() == 6);
    CHECK(growing.capacity() == 8);
    growing.put(101, 101);
    CHECK(growing.size() == 7);
    CHECK(growing.capacity() == 16);
    CHECK(growing.tombstones() == 0);
    const int surviving[] = {0, 1, 2, 4, 5, 100, 101};
    for (const int key : surviving) {
        const std::optional<int> value = growing.get(key);
        CHECK(value.has_value() && *value == key);
    }
    CHECK(!growing.contains(3));
    CHECK(!growing.contains(102));

    // Tombstones count toward the threshold: with 7 live entries and 5
    // tombstones in 16 slots, a new key would make 13 > 12, so the table is
    // rebuilt at the same size and the tombstones are dropped.
    OpenMap<int, int> crowded;
    for (int key = 0; key < 12; ++key)
        crowded.put(key, key);
    CHECK(crowded.size() == 12);
    CHECK(crowded.capacity() == 16);
    for (int key = 0; key < 5; ++key)
        CHECK(crowded.remove(key));
    CHECK(crowded.size() == 7);
    CHECK(crowded.tombstones() == 5);
    crowded.put(28, 28);
    CHECK(crowded.size() == 8);
    CHECK(crowded.capacity() == 16);
    CHECK(crowded.tombstones() == 0);
    for (int key = 29; key < 33; ++key)
        crowded.put(key, key);
    CHECK(crowded.size() == 12);
    CHECK(crowded.capacity() == 16);
    crowded.put(33, 33);
    CHECK(crowded.size() == 13);
    CHECK(crowded.capacity() == 32);
    const int crowded_keys[] = {5, 6, 7, 8, 9, 10, 11, 28, 29, 30, 31, 32, 33};
    for (const int key : crowded_keys) {
        const std::optional<int> value = crowded.get(key);
        CHECK(value.has_value() && *value == key);
    }
    for (int key = 0; key < 5; ++key)
        CHECK(!crowded.contains(key));

    // Removing one key and inserting a different one, 10,000 times at a fixed
    // live count, keeps live entries plus tombstones at or under 3/4, so an
    // empty slot always ends a probe.
    OpenMap<int, int> churn;
    for (int key = 0; key < 5; ++key)
        churn.put(key, key);
    for (int key = 5; key < 10005; ++key) {
        CHECK(churn.remove(key - 5));
        churn.put(key, key);
        CHECK((churn.size() + churn.tombstones()) * 4 <= churn.capacity() * 3);
    }
    CHECK(churn.capacity() == 8);
    CHECK(churn.size() == 5);
    CHECK(!churn.contains(0));
}

void resize_correctness()
{
    ChainMap<int, int> chain;
    OpenMap<int, int> open;
    for (int key = 0; key < 1000; ++key) {
        chain.put(key, key * 2);
        open.put(key, key * 2);
    }
    CHECK(chain.capacity() == 2048);
    CHECK(open.capacity() == 2048);
    for (int key = 0; key < 1000; ++key) {
        const std::optional<int> chain_value = chain.get(key);
        CHECK(chain_value.has_value() && *chain_value == key * 2);
        const std::optional<int> open_value = open.get(key);
        CHECK(open_value.has_value() && *open_value == key * 2);
    }
    CHECK(!chain.contains(-1));
    CHECK(!open.contains(-1));
}

void move_only_values()
{
    ChainMap<std::string, std::unique_ptr<int>> chain;
    chain.put("one", std::make_unique<int>(1));
    chain.put("two", std::make_unique<int>(2));
    CHECK(chain.size() == 2);
    CHECK(chain.contains("one"));
    const std::unique_ptr<int>* first = chain.find("one");
    CHECK(first != nullptr && *first != nullptr && **first == 1);
    std::unique_ptr<int> replacement = std::make_unique<int>(20);
    chain.put("two", std::move(replacement));
    CHECK(replacement == nullptr);                  // NOLINT: moved-from is valid
    const std::unique_ptr<int>* second = chain.find("two");
    CHECK(second != nullptr && *second != nullptr && **second == 20);
    CHECK(chain.remove("one"));
    CHECK(chain.size() == 1);
    CHECK(chain.find("one") == nullptr);

    OpenMap<int, std::unique_ptr<int>> open;
    open.put(1, std::make_unique<int>(10));
    CHECK(open.size() == 1);
    const std::unique_ptr<int>* stored = open.find(1);
    CHECK(stored != nullptr && *stored != nullptr && **stored == 10);
    open.put(1, std::make_unique<int>(11));         // overwrite frees the old value
    const std::unique_ptr<int>* overwritten = open.find(1);
    CHECK(overwritten != nullptr && *overwritten != nullptr && **overwritten == 11);
    CHECK(open.remove(1));
    CHECK(open.size() == 0);
    CHECK(open.find(1) == nullptr);
}

struct ConstantHash {
    std::size_t operator()(int) const noexcept { return 0; }
};

void constant_hash()
{
    ChainMap<int, int, ConstantHash> chain;
    OpenMap<int, int, ConstantHash> open;
    for (int key = 0; key < 500; ++key) {
        chain.put(key, key * 2);
        open.put(key, key * 2);
    }
    CHECK(chain.size() == 500);
    CHECK(open.size() == 500);
    for (int key = 0; key < 500; ++key) {
        const std::optional<int> chain_value = chain.get(key);
        CHECK(chain_value.has_value() && *chain_value == key * 2);
        const std::optional<int> open_value = open.get(key);
        CHECK(open_value.has_value() && *open_value == key * 2);
    }
    CHECK(!chain.contains(500));
    CHECK(!open.contains(500));
}

void million_entry_churn()
{
    constexpr int kEntries = 1000000;
    ChainMap<int, int> chain;
    OpenMap<int, int> open;
    for (int key = 0; key < kEntries; ++key) {
        chain.put(key, key);
        open.put(key, key);
    }
    CHECK(chain.size() == static_cast<std::size_t>(kEntries));
    CHECK(open.size() == static_cast<std::size_t>(kEntries));

    // An update never grows the table.
    const std::size_t chain_capacity = chain.capacity();
    const std::size_t open_capacity = open.capacity();
    for (int key = 0; key < kEntries; key += 3) {
        chain.put(key, -key);
        open.put(key, -key);
    }
    CHECK(chain.capacity() == chain_capacity);
    CHECK(open.capacity() == open_capacity);

    // Churn: remove every third key and insert the same number of fresh keys.
    for (int key = 0; key < kEntries; key += 3) {
        CHECK(chain.remove(key));
        CHECK(open.remove(key));
    }
    for (int key = 0; key < kEntries; key += 3) {
        chain.put(kEntries + key, kEntries + key);
        open.put(kEntries + key, kEntries + key);
    }
    CHECK(chain.size() == static_cast<std::size_t>(kEntries));
    CHECK(open.size() == static_cast<std::size_t>(kEntries));
    CHECK((chain.capacity() * 3) / 4 >= chain.size());
    CHECK((open.capacity() * 3) / 4 >= open.size());

    for (int key = 0; key < kEntries; key += 997) {
        const std::optional<int> chain_value = chain.get(key);
        const std::optional<int> open_value = open.get(key);
        if (key % 3 == 0) {
            CHECK(!chain_value.has_value());
            CHECK(!open_value.has_value());
        } else {
            CHECK(chain_value.has_value() && *chain_value == key);
            CHECK(open_value.has_value() && *open_value == key);
        }
    }
    for (int key = 0; key < kEntries; key += 3) {
        const int fresh = kEntries + key;
        const std::optional<int> chain_value = chain.get(fresh);
        CHECK(chain_value.has_value() && *chain_value == fresh);
        const std::optional<int> open_value = open.get(fresh);
        CHECK(open_value.has_value() && *open_value == fresh);
    }
}

}  // namespace

int main()
{
    differential_chain_map();
    differential_open_map();
    duplicate_updates();
    empty_maps();
    capacity_policy();
    demo_sequences();
    tombstone_correctness();
    resize_correctness();
    move_only_values();
    constant_hash();
    million_entry_churn();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "hash tables: all tests passed\n";
    return EXIT_SUCCESS;
}
