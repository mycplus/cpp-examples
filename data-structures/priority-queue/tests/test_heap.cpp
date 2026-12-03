// test_heap.cpp - tests for priority_queue.hpp: the demo sequence from the
// article, empty operations, a differential run against std::multiset<int>
// over 100,000 random push, pop, peek and change_priority operations with
// churn, a full drain and the heap property plus index map check after every
// 1,000 operations, invalid handles, bottom-up heapify against repeated push,
// duplicates, changes that raise and lower priority, a custom comparator and a
// std::string heap, and a queue of 1,000,000 live elements that is copied,
// drained and freed without failure.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_heap.cpp -o test_heap
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "priority_queue.hpp"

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

template <typename T>
T required(const std::optional<T>& value)
{
    if (!value) {
        check(false, "expected a value, found absence", __LINE__);
        return T{};
    }
    return *value;
}

std::uint64_t rng_state = 88172645463325252ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

int random_priority(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

using IntQueue = PriorityQueue<int>;
using Handle = IntQueue::handle_type;

// Pops every element, so the caller sees the order the contract promises:
// smallest first, whatever the heap's internal layout is.
std::vector<int> drain(IntQueue& queue)
{
    std::vector<int> priorities;
    while (const std::optional<int> next = queue.pop())
        priorities.push_back(*next);
    return priorities;
}

void check_empty(IntQueue& queue)
{
    CHECK(queue.empty());
    CHECK(queue.size() == 0);
    CHECK(!queue.peek().has_value());
    CHECK(!queue.pop().has_value());
    CHECK(queue.valid());
}

// A multiset is the model for the priorities and a vector of live handles lets
// the test pick an element without searching the heap. The differential test
// keeps every live priority unique, because with equal priorities the popped
// element is unspecified and the test could not tell which handle died; the
// duplicate tests check equal priorities separately and never depend on their
// order.
struct Model {
    struct Live {
        Handle handle;
        int priority;
    };

    std::multiset<int> priorities;
    std::vector<Live> live;
};

int unused_priority(const Model& model)
{
    int priority = random_priority(-1000000000, 1000000000);
    while (model.priorities.count(priority) > 0)
        priority = random_priority(-1000000000, 1000000000);
    return priority;
}

void remove_live(Model& model, int priority)
{
    for (std::size_t i = 0; i < model.live.size(); ++i) {
        if (model.live[i].priority == priority) {
            model.live[i] = model.live.back();
            model.live.pop_back();
            return;
        }
    }
    check(false, "the popped priority is not in the live model", __LINE__);
}

// The whole model: size, peek and the full drain order. valid() checks the heap
// property and the index map at the same time.
void check_against_model(IntQueue& queue, const Model& model)
{
    CHECK(queue.size() == model.priorities.size());
    CHECK(queue.empty() == model.priorities.empty());
    CHECK(queue.valid());
    if (model.priorities.empty()) {
        CHECK(!queue.peek().has_value());
        CHECK(!queue.pop().has_value());
        return;
    }
    CHECK(required(queue.peek()) == *model.priorities.begin());
    IntQueue copy = queue;
    const std::vector<int> ordered = drain(copy);
    CHECK(ordered
          == std::vector<int>(model.priorities.begin(), model.priorities.end()));
}

void test_empty_queue()
{
    IntQueue queue;
    check_empty(queue);
    CHECK(!queue.change_priority(0, 5));   // no handle exists yet
    CHECK(queue.valid());

    queue.push(42);
    CHECK(!queue.empty());
    CHECK(queue.size() == 1);
    CHECK(required(queue.peek()) == 42);
    CHECK(drain(queue) == std::vector<int>({42}));
    check_empty(queue);
}

void test_demo_sequence()
{
    IntQueue queue;
    for (const int priority : {42, 17, 93, 8, 55, 23, 71})
        queue.push(priority);
    CHECK(queue.size() == 7);
    CHECK(required(queue.peek()) == 8);
    CHECK(queue.valid());
    CHECK(drain(queue) == std::vector<int>({8, 17, 23, 42, 55, 71, 93}));
    CHECK(queue.valid());

    queue.push(4);
    const Handle handle_61 = queue.push(61);
    queue.push(19);
    queue.push(88);
    CHECK(required(queue.peek()) == 4);
    CHECK(queue.change_priority(handle_61, 2));
    CHECK(required(queue.peek()) == 2);
    CHECK(queue.size() == 4);
    CHECK(queue.valid());
    CHECK(drain(queue) == std::vector<int>({2, 4, 19, 88}));

    // heapify builds the same heap from an array in O(n) instead of pushing.
    queue.heapify({9, 3, 7, 1, 8, 2});
    CHECK(required(queue.peek()) == 1);
    CHECK(queue.size() == 6);
    CHECK(queue.valid());
    CHECK(drain(queue) == std::vector<int>({1, 2, 3, 7, 8, 9}));
    check_empty(queue);
}

void test_change_priority()
{
    IntQueue queue;
    std::vector<Handle> handles;
    for (const int priority : {5, 10, 15, 20, 25})
        handles.push_back(queue.push(priority));

    // 25 becomes the smallest: the element moves toward the root.
    CHECK(queue.change_priority(handles[4], 1));
    CHECK(required(queue.peek()) == 1);
    CHECK(queue.valid());
    // 5 becomes the largest: the element moves toward the leaves.
    CHECK(queue.change_priority(handles[0], 50));
    CHECK(required(queue.peek()) == 1);
    CHECK(queue.valid());
    // A change that needs no move still reports that the handle was valid.
    CHECK(queue.change_priority(handles[3], 20));
    CHECK(queue.change_priority(handles[2], 30));
    IntQueue copy = queue;
    CHECK(drain(copy) == std::vector<int>({1, 10, 20, 30, 50}));
    CHECK(queue.valid());

    // Equal priorities are allowed; the order between them is unspecified, so
    // the test only asks that the second 1 is on top and the size is unchanged.
    CHECK(queue.change_priority(handles[1], 1));
    CHECK(required(queue.peek()) == 1);
    CHECK(queue.size() == 5);
    CHECK(queue.valid());
}

void test_invalid_handles()
{
    IntQueue queue;
    const Handle first = queue.push(5);
    const Handle second = queue.push(3);
    CHECK(queue.change_priority(first, 1));
    CHECK(required(queue.pop()) == 1);

    // The popped element's handle is dead, so it is rejected and the queue is
    // untouched.
    CHECK(!queue.change_priority(first, 9));
    CHECK(queue.size() == 1);
    CHECK(required(queue.peek()) == 3);
    CHECK(queue.valid());

    // A handle that never came from push is rejected as well.
    CHECK(!queue.change_priority(1000000, 9));
    CHECK(queue.valid());

    CHECK(required(queue.pop()) == 3);
    CHECK(!queue.change_priority(second, 9));
    CHECK(!queue.change_priority(first, 9));
    CHECK(queue.valid());

    // A later push gets a new handle, so the dead ones stay dead.
    const Handle third = queue.push(7);
    CHECK(third != first && third != second);
    CHECK(!queue.change_priority(first, 1));
    CHECK(!queue.change_priority(second, 1));
    CHECK(required(queue.peek()) == 7);

    // heapify discards the old elements and numbers the new ones after every
    // handle issued so far, so no handle from before the build reaches them.
    const Handle base = queue.heapify({30, 10, 20});
    CHECK(base > third);
    CHECK(!queue.change_priority(third, 1));
    CHECK(!queue.change_priority(first, 1));
    CHECK(required(queue.peek()) == 10);
    CHECK(queue.change_priority(base, 5));   // 30 becomes 5
    CHECK(required(queue.peek()) == 5);
    CHECK(queue.valid());
    CHECK(drain(queue) == std::vector<int>({5, 10, 20}));
    check_empty(queue);
}

void test_heapify()
{
    std::vector<int> priorities;
    priorities.reserve(1000);
    for (int i = 0; i < 1000; ++i)
        priorities.push_back(random_priority(-200, 200));

    IntQueue built;
    built.heapify(priorities);
    CHECK(built.size() == priorities.size());
    CHECK(built.valid());
    CHECK(required(built.peek())
          == *std::min_element(priorities.begin(), priorities.end()));

    std::vector<int> expected = priorities;
    std::sort(expected.begin(), expected.end());
    IntQueue built_copy = built;
    CHECK(drain(built_copy) == expected);

    // Bottom-up build and repeated push must agree on the whole order.
    IntQueue pushed;
    for (const int priority : priorities)
        pushed.push(priority);
    CHECK(pushed.valid());
    IntQueue pushed_copy = pushed;
    CHECK(drain(pushed_copy) == expected);

    // heapify replaces the contents of a queue that already held elements.
    IntQueue replaced;
    replaced.push(50);
    replaced.push(-3);
    CHECK(replaced.valid());
    replaced.heapify({3, 1, 2});
    CHECK(replaced.size() == 3);
    CHECK(replaced.valid());
    CHECK(required(replaced.peek()) == 1);
    CHECK(drain(replaced) == std::vector<int>({1, 2, 3}));

    // An empty array builds an empty heap.
    replaced.heapify({});
    check_empty(replaced);
}

void test_duplicates()
{
    IntQueue queue;
    for (const int priority : {7, 7, 3, 3, 9, 3})
        queue.push(priority);
    CHECK(queue.size() == 6);
    CHECK(required(queue.peek()) == 3);
    CHECK(queue.valid());
    CHECK(drain(queue) == std::vector<int>({3, 3, 3, 7, 7, 9}));
    CHECK(queue.valid());

    // Changing one of two equal priorities still repairs the heap for that
    // element, and the remaining tie is left unspecified.
    IntQueue ties;
    ties.push(4);
    const Handle changed = ties.push(4);
    ties.push(2);
    CHECK(ties.size() == 3);
    CHECK(required(ties.peek()) == 2);
    CHECK(ties.change_priority(changed, 1));
    CHECK(required(ties.peek()) == 1);
    CHECK(ties.valid());
    CHECK(drain(ties) == std::vector<int>({1, 2, 4}));
    CHECK(ties.valid());
}

void test_custom_comparator_and_string()
{
    // std::greater reverses the priority: the largest priority is served first.
    PriorityQueue<int, std::greater<int>> max_queue;
    std::vector<PriorityQueue<int, std::greater<int>>::handle_type> handles;
    for (const int priority : {4, 9, 1, 7})
        handles.push_back(max_queue.push(priority));
    CHECK(required(max_queue.peek()) == 9);
    CHECK(max_queue.size() == 4);
    CHECK(max_queue.valid());

    // 1 becomes the largest priority, so it moves to the root of a max-heap.
    CHECK(max_queue.change_priority(handles[2], 20));
    CHECK(required(max_queue.peek()) == 20);
    CHECK(max_queue.valid());
    std::vector<int> descending;
    while (const std::optional<int> next = max_queue.pop())
        descending.push_back(*next);
    CHECK(descending == std::vector<int>({20, 9, 7, 4}));
    CHECK(max_queue.valid());

    // The template works with a non-int type and the default comparator.
    PriorityQueue<std::string> words;
    for (const char* word : {"pear", "apple", "fig", "kiwi"})
        words.push(word);
    CHECK(required(words.peek()) == "apple");
    CHECK(words.size() == 4);
    CHECK(words.valid());
    std::vector<std::string> sorted;
    while (const std::optional<std::string> next = words.pop())
        sorted.push_back(*next);
    CHECK(sorted == std::vector<std::string>({"apple", "fig", "kiwi", "pear"}));

    // A stateful comparator that has already been copied keeps working.
    PriorityQueue<std::string, std::greater<std::string>> reversed;
    for (const char* word : {"pear", "apple", "fig", "kiwi"})
        reversed.push(word);
    CHECK(required(reversed.peek()) == "pear");
    CHECK(reversed.valid());
}

void test_random_differential()
{
    constexpr int kOperations = 100000;
    IntQueue queue;
    Model model;
    const int specials[] = {std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(), 0, -1, 1};
    for (const int priority : specials) {
        model.live.push_back({queue.push(priority), priority});
        model.priorities.insert(priority);
    }

    for (int i = 0; i < kOperations; ++i) {
        switch (next_rand() % 10) {
        case 0:
        case 1:
        case 2:
        case 3: {
            const int priority = unused_priority(model);
            model.live.push_back({queue.push(priority), priority});
            model.priorities.insert(priority);
            break;
        }
        case 4:
        case 5:
        case 6: {
            if (model.priorities.empty()) {
                CHECK(!queue.pop().has_value());
                break;
            }
            const int expected = *model.priorities.begin();
            const std::optional<int> popped = queue.pop();
            CHECK(popped.has_value());
            if (popped)
                CHECK(*popped == expected);
            model.priorities.erase(model.priorities.begin());
            remove_live(model, expected);
            break;
        }
        case 7:
        case 8: {
            if (model.live.empty())
                break;
            const std::size_t index =
                static_cast<std::size_t>(next_rand() % model.live.size());
            const Handle handle = model.live[index].handle;
            const int old_priority = model.live[index].priority;
            const int new_priority = unused_priority(model);
            CHECK(queue.change_priority(handle, new_priority));
            model.priorities.erase(model.priorities.find(old_priority));
            model.priorities.insert(new_priority);
            model.live[index].priority = new_priority;
            break;
        }
        default: {
            if (model.priorities.empty())
                CHECK(!queue.peek().has_value());
            else
                CHECK(required(queue.peek()) == *model.priorities.begin());
            break;
        }
        }
        CHECK(queue.size() == model.priorities.size());
        if (i % 1000 == 0)
            check_against_model(queue, model);
    }
    check_against_model(queue, model);
}

void test_million_pushes()
{
    constexpr int kCount = 1000000;
    std::vector<int> priorities(static_cast<std::size_t>(kCount));
    std::iota(priorities.begin(), priorities.end(), 0);
    for (int i = kCount - 1; i > 0; --i) {
        const int j =
            static_cast<int>(next_rand() % (static_cast<std::uint64_t>(i) + 1));
        std::swap(priorities[static_cast<std::size_t>(i)],
                  priorities[static_cast<std::size_t>(j)]);
    }

    IntQueue queue;
    for (const int priority : priorities)
        queue.push(priority);
    CHECK(queue.size() == static_cast<std::size_t>(kCount));
    CHECK(queue.valid());
    CHECK(required(queue.peek()) == 0);

    {
        // A copy of a million live elements is destroyed at the end of this
        // scope: every slot is freed by std::vector, with nothing left for
        // LeakSanitizer to report.
        IntQueue full = queue;
        CHECK(full.size() == static_cast<std::size_t>(kCount));
        CHECK(full.valid());
    }

    const std::vector<int> ordered = drain(queue);
    CHECK(ordered.size() == static_cast<std::size_t>(kCount));
    CHECK(std::is_sorted(ordered.begin(), ordered.end()));
    CHECK(ordered.front() == 0);
    CHECK(ordered.back() == kCount - 1);
    CHECK(queue.valid());
    check_empty(queue);
}

}  // namespace

int main()
{
    test_empty_queue();
    test_demo_sequence();
    test_change_priority();
    test_invalid_handles();
    test_heapify();
    test_duplicates();
    test_custom_comparator_and_string();
    test_random_differential();
    test_million_pushes();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "priority queue: all tests passed\n";
    return EXIT_SUCCESS;
}
