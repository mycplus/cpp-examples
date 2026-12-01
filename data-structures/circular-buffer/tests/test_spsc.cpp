// test_spsc.cpp - tests for spsc_ring.hpp: single-threaded FIFO order, the full
// and empty refusals, free-running counters across thousands of wraps of a
// one-slot ring, and one producer thread plus one consumer thread passing
// 1,000,000 values through the ring while the consumer checks the order and the
// checksum. Compile with -fsanitize=thread -pthread under ThreadSanitizer: the
// test and the header must produce no data-race report.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -pthread -Iinclude tests/test_spsc.cpp -o test_spsc
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <thread>

#include "spsc_ring.hpp"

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

void test_single_threaded()
{
    SpscRing<int, 4> ring;
    CHECK(ring.capacity() == 4);
    CHECK(ring.size() == 0);
    CHECK_ABSENT(ring.pop());

    CHECK(ring.push(1));
    CHECK(ring.push(2));
    CHECK(ring.push(3));
    CHECK(ring.push(4));
    CHECK(ring.size() == 4);
    CHECK(!ring.push(5));
    CHECK_VALUE(ring.pop(), 1);
    CHECK(ring.push(5));
    CHECK_VALUE(ring.pop(), 2);
    CHECK(ring.push(6));
    CHECK_VALUE(ring.pop(), 3);
    CHECK_VALUE(ring.pop(), 4);
    CHECK_VALUE(ring.pop(), 5);
    CHECK_VALUE(ring.pop(), 6);
    CHECK_ABSENT(ring.pop());
    CHECK(ring.size() == 0);
}

void test_free_running_counters()
{
    // A one-slot ring still works after ten thousand pushes and pops. head and
    // tail are free-running counters, not indexes wrapped on every step, so
    // both pass the array length thousands of times while the mask keeps each
    // access inside the array.
    SpscRing<int, 1> ring;
    for (int value = 0; value < 10000; ++value) {
        CHECK(ring.push(value));
        CHECK(ring.size() == 1);
        CHECK_VALUE(ring.pop(), value);
    }
    CHECK(ring.size() == 0);
    CHECK_ABSENT(ring.pop());
}

void test_one_producer_one_consumer()
{
    constexpr std::size_t kItems = 1000000;
    constexpr std::size_t kCapacity = 1024;
    SpscRing<std::size_t, kCapacity> ring;

    // Written by the consumer thread only and read by the main thread after
    // join(), which is the synchronisation, so plain variables are enough.
    std::size_t consumed = 0;
    std::size_t checksum = 0;
    int order_failures = 0;

    std::thread consumer([&] {
        std::size_t expected = 0;
        std::size_t sum = 0;
        int failures_here = 0;
        while (expected < kItems) {
            const std::optional<std::size_t> value = ring.pop();
            if (!value) {
                std::this_thread::yield();
                continue;
            }
            if (*value != expected)
                ++failures_here;
            sum += *value;
            ++expected;
        }
        consumed = expected;
        checksum = sum;
        order_failures = failures_here;
    });

    std::thread producer([&] {
        for (std::size_t value = 0; value < kItems; ++value) {
            while (!ring.push(value))
                std::this_thread::yield();
        }
    });

    producer.join();
    consumer.join();

    constexpr std::size_t kExpectedChecksum = (kItems - 1) * kItems / 2;
    CHECK(consumed == kItems);
    CHECK(order_failures == 0);
    CHECK(checksum == kExpectedChecksum);
    CHECK(ring.size() == 0);
    std::cout << "spsc_ring: " << consumed << " items, checksum " << checksum << '\n';
}

}  // namespace

int main()
{
    test_single_threaded();
    test_free_running_counters();
    test_one_producer_one_consumer();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "spsc_ring: all tests passed\n";
    return EXIT_SUCCESS;
}
