// Tests for ArrayQueue and LinkedQueue: random operations checked against
// std::queue, the fixed-capacity RingQueue against a std::deque model,
// wrap-then-grow order, move-only element types, empty-queue errors, and
// destruction and clearing of a queue of a million nodes, and moved-from
// queues that stay empty and usable.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>

#include "array_queue.hpp"
#include "linked_queue.hpp"
#include "ring_queue.hpp"

static int failures = 0;
static void check(bool ok, const char* expr, int line)
{
    if (!ok) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr << '\n';
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

static std::uint64_t rng_state = 88172645463325252ULL;
static std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

template <typename Queue>
void differential_against_std_queue()
{
    Queue q;
    std::queue<int> model;
    for (int i = 0; i < 100000; ++i) {
        const std::uint64_t r = next_rand();
        if (r % 3 != 0) {
            int value = static_cast<int>(r % 1000001) - 500000;
            if (i % 1000 == 0) {
                const int specials[] = {std::numeric_limits<int>::min(),
                                        std::numeric_limits<int>::max(), 0};
                value = specials[(i / 1000) % 3];
            }
            q.push(value);
            model.push(value);
        } else if (!model.empty()) {
            if (r % 2 == 0) {
                CHECK(q.pop() == model.front());
            } else {
                int out = 0;
                CHECK(q.try_pop(out));
                CHECK(out == model.front());
            }
            model.pop();
        } else {
            int out = 424242;
            CHECK(!q.try_pop(out));
            CHECK(out == 424242);               // untouched on an empty queue
        }
        CHECK(q.size() == model.size());
        CHECK(q.empty() == model.empty());
        if (!model.empty())
            CHECK(q.front() == model.front());
    }
}

// Fill a small growable queue, pop from the head, let the tail wrap past the
// end of the buffer, then push past the capacity to force a growth. The C
// version of this test is the one that catches a growth that copies the buffer
// in physical order instead of in FIFO order.
static void array_queue_wrap_then_grow()
{
    ArrayQueue<int> q;
    std::queue<int> model;
    for (int value = 1; value <= 5; ++value) {
        q.push(value);
        model.push(value);
    }
    for (int i = 0; i < 3; ++i) {
        CHECK(q.pop() == model.front());
        model.pop();
    }
    for (int value = 6; value <= 20; ++value) {
        q.push(value);
        model.push(value);
    }
    CHECK(q.size() == model.size());
    while (!model.empty()) {
        CHECK(q.front() == model.front());
        CHECK(q.pop() == model.front());
        model.pop();
    }
    CHECK(q.empty());
}

static void array_queue_clear()
{
    ArrayQueue<int> q;
    for (int value = 0; value < 10; ++value)
        q.push(value);
    for (int value = 0; value < 4; ++value)
        CHECK(q.pop() == value);                // the head is no longer at slot 0
    q.clear();
    CHECK(q.empty() && q.size() == 0);
    q.push(99);
    CHECK(q.size() == 1 && q.front() == 99);
}

// 10,000 operations at capacity 8, checked against a std::deque model: push
// returns false exactly when the model is full, and the ring wraps many times.
static void ring_queue_fifo()
{
    constexpr std::size_t kCapacity = 8;
    RingQueue<int> q(kCapacity);
    std::deque<int> model;
    for (int i = 0; i < 10000; ++i) {
        const std::uint64_t r = next_rand();
        if (r % 2 == 0) {
            const bool pushed = q.push(i);
            const bool room = model.size() < kCapacity;
            CHECK(pushed == room);
            if (pushed)
                model.push_back(i);
        } else if (!model.empty()) {
            CHECK(q.pop() == model.front());
            model.pop_front();
        } else {
            int out = -1;
            CHECK(!q.try_pop(out));
            CHECK(out == -1);
        }
        CHECK(q.size() == model.size());
        CHECK(q.full() == (model.size() == kCapacity));
        if (!model.empty())
            CHECK(q.front() == model.front());
    }
}

static void ring_queue_wrap()
{
    RingQueue<int> q(4);
    q.push(1);
    q.push(2);
    q.push(3);
    q.push(4);
    CHECK(q.full());
    CHECK(q.pop() == 1);
    CHECK(q.pop() == 2);
    q.push(5);                                  // wraps past the end of the slots
    q.push(6);
    CHECK(q.full());
    CHECK(q.pop() == 3);
    CHECK(q.pop() == 4);
    CHECK(q.pop() == 5);
    CHECK(q.pop() == 6);
    CHECK(q.empty());
}

static void ring_queue_zero_capacity()
{
    RingQueue<int> q(0);
    CHECK(q.empty());
    CHECK(q.full());
    CHECK(q.size() == 0);
    CHECK(!q.push(1));
    int out = 0;
    CHECK(!q.try_pop(out));
}

template <typename Queue>
void move_only_elements()
{
    Queue q;
    q.push(std::make_unique<int>(1));
    q.push(std::make_unique<int>(2));
    CHECK(q.front() != nullptr && *q.front() == 1);
    std::unique_ptr<int> first = q.pop();
    CHECK(first && *first == 1);
    q.push(std::make_unique<int>(3));
    std::unique_ptr<int> value = std::make_unique<int>(4);
    q.push(std::move(value));
    CHECK(!value);                              // NOLINT: moved-from is valid
    CHECK(q.size() == 3);
    int expected = 2;
    while (!q.empty()) {
        std::unique_ptr<int> item = q.pop();
        CHECK(item && *item == expected);
        ++expected;
    }
}

static void ring_queue_move_only()
{
    RingQueue<std::unique_ptr<int>> q(2);
    CHECK(q.push(std::make_unique<int>(1)));
    CHECK(q.push(std::make_unique<int>(2)));
    CHECK(!q.push(std::make_unique<int>(3)));   // full; the temporary is freed
    std::unique_ptr<int> first = q.pop();
    CHECK(first && *first == 1);
    CHECK(q.push(std::make_unique<int>(3)));
    CHECK(q.size() == 2 && *q.front() == 2);
}

template <typename Queue>
void empty_queue_errors(Queue& q, const std::string& name)
{
    CHECK(q.empty());
    CHECK(q.size() == 0);
    int out = 7;
    CHECK(!q.try_pop(out));
    CHECK(out == 7);                            // untouched
    bool threw = false;
    try {
        q.pop();
    } catch (const std::out_of_range& e) {
        threw = std::string(e.what()) == name + "::pop on an empty queue";
    }
    CHECK(threw);
    threw = false;
    try {
        (void)q.front();
    } catch (const std::out_of_range& e) {
        threw = std::string(e.what()) == name + "::front on an empty queue";
    }
    CHECK(threw);
}

static void linked_queue_large()
{
    constexpr int n = 1000000;
    {
        LinkedQueue<int> q;
        for (int i = 0; i < n; ++i)
            q.push(i);
        CHECK(q.size() == static_cast<std::size_t>(n));
        CHECK(q.front() == 0);
    }                                           // destructor: must not recurse
    LinkedQueue<int> q;
    for (int i = 0; i < n; ++i)
        q.push(i);
    q.clear();                                  // iterative, like the destructor
    CHECK(q.empty() && q.size() == 0);
    q.push(42);
    CHECK(q.size() == 1 && q.front() == 42);
}

static void linked_queue_move()
{
    constexpr int n = 1000;
    LinkedQueue<int> a;
    for (int i = 0; i < n; ++i)
        a.push(i);
    LinkedQueue<int> b(std::move(a));
    CHECK(a.empty() && a.size() == 0);          // NOLINT: moved-from is valid
    CHECK(b.size() == static_cast<std::size_t>(n));
    CHECK(b.front() == 0);

    LinkedQueue<int> c;
    c.push(-1);
    c = std::move(b);                           // frees the old chain iteratively
    CHECK(c.size() == static_cast<std::size_t>(n));
    CHECK(c.front() == 0);
    CHECK(b.empty() && b.size() == 0);          // NOLINT
}

static void array_queue_move()
{
    ArrayQueue<int> a;
    for (int i = 0; i < 100; ++i)
        a.push(i);
    a.pop();                                    // head no longer at slot 0
    ArrayQueue<int> b(std::move(a));
    CHECK(a.empty() && a.size() == 0);          // NOLINT: moved-from is valid
    CHECK(b.size() == 99 && b.front() == 1);
    a.push(7);                                  // must regrow from an empty buffer
    CHECK(a.size() == 1 && a.front() == 7);

    ArrayQueue<int> c;
    c.push(-1);
    c = std::move(b);
    CHECK(c.size() == 99 && c.front() == 1);
    CHECK(b.empty() && b.size() == 0);          // NOLINT
    for (int i = 0; i < 10; ++i)
        b.push(i);
    CHECK(b.size() == 10 && b.pop() == 0);

    ArrayQueue<int> d(c);                       // copies stay independent
    CHECK(d.pop() == 1 && c.front() == 1);
}

static void ring_queue_move()
{
    RingQueue<int> a(4);
    a.push(1);
    a.push(2);
    RingQueue<int> b(std::move(a));
    CHECK(a.empty() && a.size() == 0);          // NOLINT: moved-from is valid
    CHECK(a.capacity() == 0 && a.full());       // NOLINT
    CHECK(!a.push(3));                          // NOLINT: refused, no % 0
    CHECK(b.size() == 2 && b.front() == 1 && b.capacity() == 4);

    RingQueue<int> c(1);
    c = std::move(b);
    CHECK(c.size() == 2 && c.pop() == 1);
    CHECK(b.empty() && b.capacity() == 0);      // NOLINT
}

int main()
{
    differential_against_std_queue<ArrayQueue<int>>();
    differential_against_std_queue<LinkedQueue<int>>();
    array_queue_wrap_then_grow();
    array_queue_clear();
    ring_queue_fifo();
    ring_queue_wrap();
    ring_queue_zero_capacity();
    move_only_elements<ArrayQueue<std::unique_ptr<int>>>();
    move_only_elements<LinkedQueue<std::unique_ptr<int>>>();
    ring_queue_move_only();
    ArrayQueue<int> array_queue;
    empty_queue_errors(array_queue, "ArrayQueue");
    LinkedQueue<int> linked_queue;
    empty_queue_errors(linked_queue, "LinkedQueue");
    RingQueue<int> ring_queue(4);
    empty_queue_errors(ring_queue, "RingQueue");
    linked_queue_large();
    linked_queue_move();
    array_queue_move();
    ring_queue_move();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "queues: all tests passed\n";
    return EXIT_SUCCESS;
}
