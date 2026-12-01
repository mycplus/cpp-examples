// test_list.cpp - tests for circular_list.hpp: the ring invariants through the
// public handles only, push and pop at both ends, insert and remove by value,
// find handles and O(1) removal by handle, rotation against single rotations, an
// empty list, deep copies and moves, a differential run of 100,000 random
// operations against a std::vector model, and a 1,000,000-node list destroyed
// without recursive calls.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_list.cpp -o test_list
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "circular_list.hpp"

namespace {

using IntList = CircularList<int>;
using Handle = IntList::iterator;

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

// An inclusive range of ints.
int random_int(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

// An inclusive range of sizes.
std::size_t random_size(std::size_t low, std::size_t high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<std::size_t>(next_rand() % span);
}

// A plain std::vector<int> model of the same operations, written without any
// code from circular_list.hpp. "The first node holding value" is std::find, so
// the model shares the definition of the contract, not the list code.
struct Model {
    std::vector<int> values;

    void push_back(int value) { values.push_back(value); }
    void push_front(int value) { values.insert(values.begin(), value); }

    int pop_front()
    {
        const int value = values.front();
        values.erase(values.begin());
        return value;
    }

    int pop_back()
    {
        const int value = values.back();
        values.pop_back();
        return value;
    }

    bool insert_before(int value, int new_value)
    {
        const std::vector<int>::iterator position =
            std::find(values.begin(), values.end(), value);
        if (position == values.end())
            return false;
        values.insert(position, new_value);
        return true;
    }

    bool insert_after(int value, int new_value)
    {
        const std::vector<int>::iterator position =
            std::find(values.begin(), values.end(), value);
        if (position == values.end())
            return false;
        values.insert(position + 1, new_value);
        return true;
    }

    bool remove(int value)
    {
        const std::vector<int>::iterator position =
            std::find(values.begin(), values.end(), value);
        if (position == values.end())
            return false;
        values.erase(position);
        return true;
    }

    void rotate_left(std::size_t k)
    {
        if (values.empty())
            return;
        k %= values.size();
        std::rotate(values.begin(),
                    values.begin() + static_cast<std::vector<int>::difference_type>(k),
                    values.end());
    }

    void clear() { values.clear(); }
};

// Every ring invariant, reached only through the public handles: size steps
// forward from begin() land on end(), size steps back from end() land on
// begin(), begin()-- is end(), end()++ is begin(), and for every node ++ then --
// returns the same handle and -- then ++ returns it too. Those identities are
// sentinel.next.prev == sentinel, sentinel.prev.next == sentinel and
// node->next->prev == node, node->prev->next == node, without reading a private
// field from the test.
void check_ring(IntList& list)
{
    const std::size_t count = list.size();
    Handle position = list.begin();
    for (std::size_t step = 0; step < count; ++step) {
        CHECK(position != list.end());
        ++position;
    }
    CHECK(position == list.end());

    position = list.end();
    for (std::size_t step = 0; step < count; ++step) {
        CHECK(position != list.begin());
        --position;
    }
    CHECK(position == list.begin());

    position = list.begin();
    --position;
    CHECK(position == list.end());
    ++position;
    CHECK(position == list.begin());
    position = list.end();
    --position;
    ++position;
    CHECK(position == list.end());

    if (count == 0)
        CHECK(list.begin() == list.end());

    for (position = list.begin(); position != list.end(); ++position) {
        Handle next = position;
        ++next;
        if (next != list.end()) {
            Handle back = next;
            --back;
            CHECK(back == position);
        }
        Handle previous = position;
        --previous;
        if (previous != list.end()) {
            Handle forward = previous;
            ++forward;
            CHECK(forward == position);
        }
    }
}

// front(), back() and both pops throw std::out_of_range on an empty list; the
// helper keeps the four call sites short.
template <typename Operation>
void check_throws(Operation operation, const char* what)
{
    bool threw = false;
    try {
        operation();
    } catch (const std::out_of_range&) {
        threw = true;
    }
    if (!threw)
        std::cerr << "CHECK failed: " << what << " did not throw std::out_of_range\n";
    failures += threw ? 0 : 1;
}

void test_empty_list()
{
    IntList list;
    CHECK(list.empty());
    CHECK(list.size() == 0);
    CHECK(list.begin() == list.end());
    CHECK(list.find(7) == list.end());
    CHECK(list.forward().empty());
    CHECK(list.reverse().empty());
    CHECK(!list.remove(7));
    CHECK(!list.remove_node(list.end()));
    CHECK(!list.insert_before(7, 8));
    CHECK(!list.insert_after(7, 8));
    list.rotate_left(0);
    list.rotate_left(5);
    CHECK(list.empty());
    list.clear();
    CHECK(list.empty());

    check_throws([&list] { static_cast<void>(list.front()); }, "front");
    check_throws([&list] { static_cast<void>(list.back()); }, "back");
    check_throws([&list] { static_cast<void>(list.pop_front()); }, "pop_front");
    check_throws([&list] { static_cast<void>(list.pop_back()); }, "pop_back");
    CHECK(list.empty());
    CHECK(list.size() == 0);
    check_ring(list);

    // One value in and out through each end returns to the empty ring.
    list.push_back(1);
    CHECK(list.front() == 1);
    CHECK(list.back() == 1);
    CHECK(list.pop_front() == 1);
    CHECK(list.empty());
    list.push_back(2);
    CHECK(list.pop_back() == 2);
    CHECK(list.empty());
    list.push_front(3);
    CHECK(list.back() == 3);
    CHECK(list.pop_front() == 3);
    CHECK(list.empty());
    list.push_front(4);
    CHECK(list.pop_back() == 4);
    CHECK(list.empty());
    check_ring(list);
}

void test_ends()
{
    IntList list;
    list.push_back(2);
    list.push_front(1);
    list.push_back(3);
    list.push_front(0);
    CHECK(list.forward() == std::vector<int>({0, 1, 2, 3}));
    CHECK(list.reverse() == std::vector<int>({3, 2, 1, 0}));
    CHECK(list.front() == 0);
    CHECK(list.back() == 3);
    CHECK(list.size() == 4);
    CHECK(list.pop_front() == 0);
    CHECK(list.pop_back() == 3);
    CHECK(list.forward() == std::vector<int>({1, 2}));
    CHECK(list.size() == 2);
    CHECK(list.front() == 1);
    CHECK(list.back() == 2);
    check_ring(list);
}

void test_insert_by_value()
{
    IntList list;
    list.push_back(10);
    list.push_back(20);
    list.push_back(30);

    CHECK(list.insert_before(20, 15));
    CHECK(list.forward() == std::vector<int>({10, 15, 20, 30}));
    CHECK(list.insert_after(30, 35));
    CHECK(list.forward() == std::vector<int>({10, 15, 20, 30, 35}));
    CHECK(list.insert_before(10, 5));
    CHECK(list.forward() == std::vector<int>({5, 10, 15, 20, 30, 35}));
    CHECK(list.insert_after(10, 12));
    CHECK(list.forward() == std::vector<int>({5, 10, 12, 15, 20, 30, 35}));
    CHECK(!list.insert_before(99, 1));
    CHECK(!list.insert_after(99, 1));
    CHECK(list.forward() == std::vector<int>({5, 10, 12, 15, 20, 30, 35}));
    CHECK(list.size() == 7);
    check_ring(list);
}

void test_remove_by_value()
{
    IntList list;
    for (int value = 1; value <= 5; ++value)
        list.push_back(value);
    list.push_back(3);
    CHECK(list.forward() == std::vector<int>({1, 2, 3, 4, 5, 3}));

    // remove() takes the first node holding the value, not every one.
    CHECK(list.remove(3));
    CHECK(list.forward() == std::vector<int>({1, 2, 4, 5, 3}));
    CHECK(list.remove(3));
    CHECK(list.forward() == std::vector<int>({1, 2, 4, 5}));
    CHECK(!list.remove(3));
    CHECK(list.size() == 4);
    check_ring(list);
}

void test_iterator_handles()
{
    IntList list;
    for (int value = 10; value <= 40; value += 10)
        list.push_back(value);
    list.push_back(20);
    CHECK(list.forward() == std::vector<int>({10, 20, 30, 40, 20}));

    // find() returns a handle to the first node holding the value.
    Handle found = list.find(20);
    CHECK(found != list.end());
    CHECK(*found == 20);
    Handle next = found;
    ++next;
    CHECK(*next == 30);
    Handle previous = found;
    --previous;
    CHECK(*previous == 10);

    // remove_node() takes that handle and removes it in O(1); the second 20
    // stays, so the handle named the node it was found at.
    CHECK(list.remove_node(found));
    CHECK(list.forward() == std::vector<int>({10, 30, 40, 20}));
    CHECK(list.size() == 4);
    Handle second_20 = list.find(20);
    CHECK(second_20 != list.end());
    ++second_20;
    CHECK(second_20 == list.end());
    CHECK(!list.remove_node(list.end()));

    // A handle walks the stored values, and the ring wraps: begin()-- is end()
    // and end()++ is begin().
    Handle wrap = list.begin();
    --wrap;
    CHECK(wrap == list.end());
    ++wrap;
    CHECK(wrap == list.begin());
    std::vector<int> walked;
    for (Handle walk = list.begin(); walk != list.end(); ++walk)
        walked.push_back(*walk);
    CHECK(walked == list.forward());

    // Insert around a found node, then remove the new node by its own handle.
    CHECK(list.insert_after(30, 35));
    CHECK(list.forward() == std::vector<int>({10, 30, 35, 40, 20}));
    Handle handle_35 = list.find(35);
    CHECK(list.remove_node(handle_35));
    CHECK(list.forward() == std::vector<int>({10, 30, 40, 20}));

    // Drain the list through begin() handles, one O(1) removal at a time.
    std::vector<int> removed;
    while (!list.empty()) {
        Handle first = list.begin();
        removed.push_back(*first);
        CHECK(list.remove_node(first));
    }
    CHECK(removed == std::vector<int>({10, 30, 40, 20}));
    CHECK(list.empty());
    CHECK(list.begin() == list.end());
    check_ring(list);
}

void test_rotation()
{
    IntList list;
    for (int value = 1; value <= 5; ++value)
        list.push_back(value);
    list.rotate_left(2);
    CHECK(list.forward() == std::vector<int>({3, 4, 5, 1, 2}));
    list.rotate_left(0);
    CHECK(list.forward() == std::vector<int>({3, 4, 5, 1, 2}));
    list.rotate_left(5);
    CHECK(list.forward() == std::vector<int>({3, 4, 5, 1, 2}));
    list.rotate_left(7);
    CHECK(list.forward() == std::vector<int>({5, 1, 2, 3, 4}));
    check_ring(list);

    // rotate_left(k) equals k single rotations, for every k of a 100-value list.
    IntList base;
    for (int value = 0; value < 100; ++value)
        base.push_back(value);
    for (std::size_t k = 0; k <= 100; ++k) {
        IntList direct = base;
        IntList stepped = base;
        direct.rotate_left(k);
        for (std::size_t step = 0; step < k; ++step)
            stepped.rotate_left(1);
        CHECK(direct.forward() == stepped.forward());
    }
    IntList empty;
    empty.rotate_left(0);
    empty.rotate_left(3);
    CHECK(empty.empty());
    IntList single;
    single.push_back(42);
    single.rotate_left(1);
    single.rotate_left(7);
    CHECK(single.forward() == std::vector<int>({42}));
    check_ring(single);
}

void test_copy_and_move()
{
    IntList original;
    for (int value = 1; value <= 4; ++value)
        original.push_back(value);

    // A copy is deep: growing the copy leaves the original alone.
    IntList copy(original);
    CHECK(copy.forward() == original.forward());
    copy.push_back(5);
    CHECK(original.size() == 4);
    CHECK(copy.size() == 5);
    check_ring(original);
    check_ring(copy);

    // Copy assignment replaces the old contents, and self assignment is safe.
    // The alias keeps clang's -Wself-assign-overloaded quiet while the operator
    // still receives the same object on both sides.
    IntList assigned;
    assigned.push_back(99);
    assigned = original;
    CHECK(assigned.forward() == original.forward());
    IntList* const assigned_alias = &assigned;
    assigned = *assigned_alias;
    CHECK(assigned.forward() == original.forward());
    CHECK(assigned.size() == 4);
    check_ring(assigned);

    // A move leaves the source empty and keeps the values in the target.
    IntList moved(std::move(copy));
    CHECK(moved.forward() == std::vector<int>({1, 2, 3, 4, 5}));
    CHECK(copy.empty());
    CHECK(copy.begin() == copy.end());
    check_ring(copy);
    check_ring(moved);

    IntList move_assigned;
    move_assigned.push_back(7);
    move_assigned = std::move(moved);
    CHECK(move_assigned.forward() == std::vector<int>({1, 2, 3, 4, 5}));
    CHECK(moved.empty());
    check_ring(move_assigned);
    check_ring(moved);

    // Moving a list into itself is a no-op, not a self-destruction. The alias
    // keeps clang's -Wself-move quiet while the operator still receives the same
    // object on both sides.
    IntList* const move_alias = &move_assigned;
    move_assigned = std::move(*move_alias);
    CHECK(move_assigned.forward() == std::vector<int>({1, 2, 3, 4, 5}));
}

void test_differential()
{
    constexpr int kOperations = 100000;
    constexpr int kValueRange = 40;
    constexpr std::size_t kMaxSize = 400;

    IntList list;
    Model model;
    for (int operation = 0; operation < kOperations; ++operation) {
        int kind = 0;
        if (model.values.empty())
            kind = random_int(0, 1) == 0 ? 0 : 2;   // only a push can succeed
        else if (model.values.size() >= kMaxSize)
            kind = random_int(4, 11);               // only a removal can shrink
        else
            kind = random_int(0, 11);

        switch (kind) {
        case 0:
        case 1: {
            const int value = random_int(0, kValueRange - 1);
            list.push_back(value);
            model.push_back(value);
            break;
        }
        case 2:
        case 3: {
            const int value = random_int(0, kValueRange - 1);
            list.push_front(value);
            model.push_front(value);
            break;
        }
        case 4: {
            if (model.values.empty()) {
                check_throws([&list] { static_cast<void>(list.pop_front()); },
                             "pop_front on an empty list");
            } else {
                CHECK(list.pop_front() == model.pop_front());
            }
            break;
        }
        case 5: {
            if (model.values.empty()) {
                check_throws([&list] { static_cast<void>(list.pop_back()); },
                             "pop_back on an empty list");
            } else {
                CHECK(list.pop_back() == model.pop_back());
            }
            break;
        }
        case 6: {
            const int value = random_int(0, kValueRange - 1);
            const int new_value = random_int(0, kValueRange - 1);
            CHECK(list.insert_before(value, new_value) ==
                  model.insert_before(value, new_value));
            break;
        }
        case 7: {
            const int value = random_int(0, kValueRange - 1);
            const int new_value = random_int(0, kValueRange - 1);
            CHECK(list.insert_after(value, new_value) ==
                  model.insert_after(value, new_value));
            break;
        }
        case 8: {
            const int value = random_int(0, kValueRange - 1);
            CHECK(list.remove(value) == model.remove(value));
            break;
        }
        case 9: {
            const int value = random_int(0, kValueRange - 1);
            Handle handle = list.find(value);
            const std::vector<int>::iterator position =
                std::find(model.values.begin(), model.values.end(), value);
            CHECK((handle == list.end()) == (position == model.values.end()));
            if (handle != list.end()) {
                // The handle must name the first node holding the value.
                std::size_t index = 0;
                for (Handle walk = list.begin(); walk != handle; ++walk)
                    ++index;
                CHECK(index ==
                      static_cast<std::size_t>(position - model.values.begin()));
                CHECK(list.remove_node(handle));
                model.values.erase(position);
            }
            break;
        }
        case 10: {
            const std::size_t k = random_size(0, model.values.size() + 3);
            list.rotate_left(k);
            model.rotate_left(k);
            break;
        }
        default: {
            list.clear();
            model.clear();
            break;
        }
        }

        CHECK(list.size() == model.values.size());
        CHECK(list.empty() == model.values.empty());
        if (operation % 1000 == 0) {
            CHECK(list.forward() == model.values);
            const std::vector<int> reversed(model.values.rbegin(),
                                            model.values.rend());
            CHECK(list.reverse() == reversed);
            check_ring(list);
        }
    }
    CHECK(list.forward() == model.values);
    CHECK(list.size() == model.values.size());

    // Drain the list through handles; the count follows one removal at a time.
    while (!list.empty()) {
        const std::size_t before = list.size();
        CHECK(list.remove_node(list.begin()));
        CHECK(list.size() == before - 1);
    }
    CHECK(list.empty());
    CHECK(list.begin() == list.end());
    check_ring(list);
}

void test_million_nodes_destroyed_without_recursion()
{
    // A destructor that recursed through next would need a million stack frames
    // and overflow the stack here; clear() and the destructor unlink one node per
    // loop iteration, so the stack stays flat.
    constexpr std::size_t kNodes = 1000000;
    {
        IntList list;
        for (std::size_t index = 0; index < kNodes; ++index)
            list.push_back(static_cast<int>(index % 1000));
        CHECK(list.size() == kNodes);
        CHECK(list.front() == 0);
        CHECK(list.back() == static_cast<int>((kNodes - 1) % 1000));
    }

    // The same again through clear() on a live list, then the list is reused.
    IntList list;
    for (std::size_t index = 0; index < kNodes; ++index)
        list.push_back(static_cast<int>(index % 1000));
    CHECK(list.size() == kNodes);
    list.clear();
    CHECK(list.empty());
    CHECK(list.begin() == list.end());
    check_ring(list);
    list.push_back(1);
    CHECK(list.front() == 1);
    CHECK(list.back() == 1);
}

}  // namespace

int main()
{
    test_empty_list();
    test_ends();
    test_insert_by_value();
    test_remove_by_value();
    test_iterator_handles();
    test_rotation();
    test_copy_and_move();
    test_differential();
    test_million_nodes_destroyed_without_recursion();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "circular_list: all tests passed\n";
    return EXIT_SUCCESS;
}
