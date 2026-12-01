// test_ring.cpp - tests for ring_buffer.hpp: empty and single-slot rings, FIFO
// order, the count-based full and empty states, front and back returning
// std::optional, clear, wraparound of both indexes, a 100,000-operation
// differential run against a bounded std::deque<int> model, a non-trivial T,
// and the compile-time power-of-two rule.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_ring.cpp -o test_ring
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <optional>
#include <string>
#include <utility>

#include "ring_buffer.hpp"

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

// Compares an optional with a value without calling value(), which would throw
// once the check is already failing.
template <typename T>
void check_value(const std::optional<T>& actual, const T& expected, const char* expr,
                 int line)
{
    if (!actual.has_value() || *actual != expected) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr << " expected "
                  << expected << '\n';
        ++failures;
    }
}
#define CHECK_VALUE(actual, expected) check_value((actual), (expected), #actual, __LINE__)

template <typename T>
void check_absent(const std::optional<T>& actual, const char* expr, int line)
{
    if (actual.has_value()) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr
                  << " is present but should be absent\n";
        ++failures;
    }
}
#define CHECK_ABSENT(actual) check_absent((actual), #actual, __LINE__)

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

void test_empty_ring()
{
    RingBuffer<int, 4> ring;
    CHECK(ring.capacity() == 4);
    CHECK(ring.size() == 0);
    CHECK(ring.empty());
    CHECK(!ring.full());
    CHECK_ABSENT(ring.front());
    CHECK_ABSENT(ring.back());
    CHECK_ABSENT(ring.pop());

    ring.clear();
    CHECK(ring.empty());
    CHECK(ring.size() == 0);
    CHECK_ABSENT(ring.pop());
}

void test_single_slot()
{
    // Capacity 1 is a power of two, so it is allowed and the mask is 0.
    RingBuffer<int, 1> ring;
    CHECK(ring.capacity() == 1);
    CHECK(ring.empty());
    CHECK(ring.push(7));
    CHECK(ring.full());
    CHECK(ring.size() == 1);
    CHECK_VALUE(ring.front(), 7);
    CHECK_VALUE(ring.back(), 7);
    CHECK(!ring.push(8));
    CHECK(ring.size() == 1);
    CHECK_VALUE(ring.front(), 7);
    CHECK_VALUE(ring.pop(), 7);
    CHECK(ring.empty());
    CHECK_ABSENT(ring.pop());
    CHECK(ring.push(9));
    CHECK_VALUE(ring.pop(), 9);
}

void test_full_and_fifo()
{
    RingBuffer<int, 8> ring;
    for (int value = 1; value <= 8; ++value)
        CHECK(ring.push(value));
    CHECK(ring.size() == 8);
    CHECK(ring.full());
    CHECK(!ring.push(99));
    CHECK(ring.size() == 8);
    CHECK_VALUE(ring.front(), 1);
    CHECK_VALUE(ring.back(), 8);
    for (int value = 1; value <= 8; ++value)
        CHECK_VALUE(ring.pop(), value);
    CHECK(ring.empty());
    CHECK_ABSENT(ring.pop());
}

void test_wraparound()
{
    // Every cycle moves both indexes past the end of the four-slot array, so
    // the mask has to wrap them many times.
    RingBuffer<int, 4> ring;
    for (int value = 1; value <= 1000; ++value) {
        CHECK(ring.push(value));
        CHECK_VALUE(ring.front(), value);
        CHECK_VALUE(ring.back(), value);
        CHECK_VALUE(ring.pop(), value);
        CHECK(ring.empty());
    }

    // Fill, pop from the front, then push again so head wraps to slot 0 while
    // tail is still inside the array. The stored order is 3, 4, 5, 6.
    CHECK(ring.push(1));
    CHECK(ring.push(2));
    CHECK(ring.push(3));
    CHECK_VALUE(ring.pop(), 1);
    CHECK(ring.push(4));
    CHECK_VALUE(ring.pop(), 2);
    CHECK(ring.push(5));
    CHECK(ring.push(6));
    CHECK(ring.full());
    CHECK_VALUE(ring.front(), 3);
    CHECK_VALUE(ring.back(), 6);
    CHECK_VALUE(ring.pop(), 3);
    CHECK_VALUE(ring.pop(), 4);
    CHECK_VALUE(ring.pop(), 5);
    CHECK_VALUE(ring.pop(), 6);
    CHECK_ABSENT(ring.pop());
}

void test_clear()
{
    RingBuffer<int, 4> ring;
    CHECK(ring.push(1));
    CHECK(ring.push(2));
    CHECK(ring.push(3));
    CHECK_VALUE(ring.pop(), 1);
    ring.clear();
    CHECK(ring.empty());
    CHECK(ring.size() == 0);
    CHECK(!ring.full());
    CHECK_ABSENT(ring.front());
    CHECK_ABSENT(ring.back());
    CHECK(ring.push(10));
    CHECK(ring.push(20));
    CHECK(ring.size() == 2);
    CHECK_VALUE(ring.front(), 10);
    CHECK_VALUE(ring.back(), 20);
    CHECK_VALUE(ring.pop(), 10);
    CHECK_VALUE(ring.pop(), 20);
}

void test_optional_semantics()
{
    RingBuffer<int, 2> ring;
    const std::optional<int> absent = ring.pop();
    CHECK(!absent.has_value());
    CHECK(absent.value_or(-1) == -1);

    CHECK(ring.push(5));
    const std::optional<int> present = ring.pop();
    CHECK(present.has_value());
    CHECK(present.value() == 5);
    CHECK(*present == 5);
    CHECK(present.value_or(-1) == 5);

    // front() and back() return copies, so the optional keeps its value after
    // the ring moves on.
    CHECK(ring.push(7));
    const std::optional<int> oldest = ring.front();
    CHECK_VALUE(ring.pop(), 7);
    CHECK(oldest.has_value());
    CHECK(oldest.value() == 7);
}

void test_string_values()
{
    // T is not an int: the same ring stores strings, and front() and back()
    // copy the value they return.
    RingBuffer<std::string, 4> ring;
    CHECK(ring.push(std::string("alpha")));
    CHECK(ring.push(std::string("beta")));
    CHECK(ring.size() == 2);
    CHECK(ring.front().value() == "alpha");
    CHECK(ring.back().value() == "beta");
    CHECK(ring.pop().value() == "alpha");
    CHECK(ring.pop().value() == "beta");
    CHECK(!ring.pop().has_value());
}

void test_compile_time_rule()
{
    // The header's static_asserts reject Capacity 0 and every non-power-of-two
    // capacity, so RingBuffer<int, 3> does not compile. These are the capacities
    // the tests use; each must compile and report its capacity.
    static_assert(RingBuffer<int, 1>::capacity() == 1, "capacity 1");
    static_assert(RingBuffer<int, 2>::capacity() == 2, "capacity 2");
    static_assert(RingBuffer<int, 4>::capacity() == 4, "capacity 4");
    static_assert(RingBuffer<int, 8>::capacity() == 8, "capacity 8");
    CHECK((RingBuffer<long, 256>::capacity() == 256));
}

void test_differential()
{
    constexpr std::size_t kCapacity = 256;
    constexpr int kOperations = 100000;
    constexpr int kValueRange = 100;

    RingBuffer<int, kCapacity> ring;
    std::deque<int> model;

    for (int operation = 0; operation < kOperations; ++operation) {
        const int kind = random_int(0, 99);
        if (kind < 60) {
            const int value = random_int(0, kValueRange - 1);
            const bool stored = ring.push(value);
            if (model.size() < kCapacity) {
                CHECK(stored);
                model.push_back(value);
            } else {
                CHECK(!stored);
            }
        } else if (kind < 95) {
            const std::optional<int> value = ring.pop();
            if (model.empty()) {
                CHECK_ABSENT(value);
            } else {
                CHECK_VALUE(value, model.front());
                model.pop_front();
            }
        } else {
            ring.clear();
            model.clear();
        }

        CHECK(ring.size() == model.size());
        CHECK(ring.empty() == model.empty());
        CHECK(ring.full() == (model.size() == kCapacity));
        if (model.empty()) {
            CHECK_ABSENT(ring.front());
            CHECK_ABSENT(ring.back());
        } else {
            CHECK_VALUE(ring.front(), model.front());
            CHECK_VALUE(ring.back(), model.back());
        }

        // Every 1,000 operations drain the ring and compare the whole order, so
        // the test checks FIFO across wraparound and not only its ends.
        if (operation % 1000 == 0) {
            while (!model.empty()) {
                CHECK_VALUE(ring.pop(), model.front());
                model.pop_front();
            }
            CHECK(ring.empty());
            CHECK_ABSENT(ring.pop());
        }
    }
    CHECK(ring.size() == model.size());
}

}  // namespace

int main()
{
    test_empty_ring();
    test_single_slot();
    test_full_and_fifo();
    test_wraparound();
    test_clear();
    test_optional_semantics();
    test_string_values();
    test_compile_time_rule();
    test_differential();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "ring_buffer: all tests passed\n";
    return EXIT_SUCCESS;
}
