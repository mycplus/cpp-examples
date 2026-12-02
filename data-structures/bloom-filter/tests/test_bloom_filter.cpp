// test_bloom_filter.cpp - tests for bloom_filter.hpp: the empty filter, the
// demo contract, insert and contains, the byte and mask layout against an
// independent replay of the documented hashes, the size counter, clear, the
// constructor validation, no false negatives over a large insert, the
// false-positive rate against the formula, and a randomized differential run
// against a model bit array written from the contract.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_bloom_filter.cpp -o test_bloom_filter
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "bloom_filter.hpp"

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

// A model bit array written from the contract in the header comment, not shared
// with the class. Every byte, mask and hash is recomputed here, so a deviation
// in the header shows up as a mismatch.
class Model {
public:
    Model(std::size_t bits, std::size_t hashes)
        : bytes_((bits + 7) / 8, 0), bit_count_(bits), hash_count_(hashes)
    {
    }

    static std::uint64_t mix(std::uint64_t z) noexcept
    {
        z ^= z >> 30;
        z *= 0xBF58476D1CE4E5B9ULL;
        z ^= z >> 27;
        z *= 0x94D049BB133111EBULL;
        z ^= z >> 31;
        return z;
    }

    static std::uint64_t first(int key) noexcept
    {
        return mix(static_cast<std::uint64_t>(key) ^ 0x9E3779B97F4A7C15ULL);
    }

    static std::uint64_t second(int key) noexcept
    {
        return mix(static_cast<std::uint64_t>(key) ^ 0xBF58476D1CE4E5B9ULL) | 1ULL;
    }

    [[nodiscard]] std::size_t index(std::uint64_t first_hash, std::uint64_t step,
                                    std::size_t i) const noexcept
    {
        return static_cast<std::size_t>((first_hash + static_cast<std::uint64_t>(i) * step) %
                                        static_cast<std::uint64_t>(bit_count_));
    }

    void insert(int key)
    {
        const std::uint64_t first_hash = first(key);
        const std::uint64_t step = second(key);
        for (std::size_t i = 0; i < hash_count_; ++i) {
            const std::size_t slot = index(first_hash, step, i);
            bytes_[slot / 8] = static_cast<std::uint8_t>(
                bytes_[slot / 8] | static_cast<std::uint8_t>(1u << (slot % 8)));
        }
        ++size_;
    }

    [[nodiscard]] bool contains(int key) const noexcept
    {
        const std::uint64_t first_hash = first(key);
        const std::uint64_t step = second(key);
        for (std::size_t i = 0; i < hash_count_; ++i) {
            const std::size_t slot = index(first_hash, step, i);
            if ((bytes_[slot / 8] & static_cast<std::uint8_t>(1u << (slot % 8))) == 0)
                return false;
        }
        return true;
    }

    [[nodiscard]] bool bit(std::size_t index) const noexcept
    {
        return (bytes_[index / 8] & static_cast<std::uint8_t>(1u << (index % 8))) != 0;
    }

    [[nodiscard]] std::size_t set_bits() const noexcept
    {
        std::size_t total = 0;
        for (const std::uint8_t byte : bytes_) {
            std::uint8_t value = byte;
            while (value != 0) {
                value = static_cast<std::uint8_t>(value & static_cast<std::uint8_t>(value - 1));
                ++total;
            }
        }
        return total;
    }

    [[nodiscard]] std::size_t bit_count() const noexcept { return bit_count_; }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }

private:
    std::vector<std::uint8_t> bytes_;
    std::size_t bit_count_;
    std::size_t hash_count_;
    std::size_t size_ = 0;
};

void test_empty_filter()
{
    BloomFilter filter(64, 3);
    CHECK(filter.bits() == 64);
    CHECK(filter.hashes() == 3);
    CHECK(filter.size() == 0);
    CHECK(filter.set_bits() == 0);
    CHECK(!filter.contains(10));
    CHECK(!filter.contains(0));
    CHECK(!filter.contains(-1));

    // A clear on an empty filter is harmless.
    filter.clear();
    CHECK(filter.size() == 0);
    CHECK(filter.set_bits() == 0);
}

void test_insert_and_contains()
{
    BloomFilter filter(4096, 4);
    CHECK(!filter.insert(5));
    CHECK(filter.size() == 1);
    CHECK(filter.contains(5));
    CHECK(filter.set_bits() > 0);
    CHECK(filter.set_bits() <= 4);

    CHECK(filter.insert(5));   // a second insert reports probable presence
    CHECK(filter.size() == 2);
    CHECK(filter.contains(5));

    CHECK(!filter.insert(-7));   // negative keys are allowed
    CHECK(filter.contains(-7));
    CHECK(filter.size() == 3);
}

void test_bit_layout_matches_model()
{
    // 137 bits is not a multiple of 8, so the last byte's unused high bits are
    // covered too.
    constexpr std::size_t kBits = 137;
    constexpr std::size_t kHashes = 4;
    BloomFilter filter(kBits, kHashes);
    Model model(kBits, kHashes);

    for (int key = -20; key < 80; key += 3) {
        filter.insert(key);
        model.insert(key);
        for (std::size_t index = 0; index < kBits; ++index)
            CHECK(filter.bit(index) == model.bit(index));
        CHECK(filter.set_bits() == model.set_bits());
        CHECK(filter.contains(key) == model.contains(key));
    }
    for (int key = -100; key < 200; ++key)
        CHECK(filter.contains(key) == model.contains(key));
}

void test_demo_contract()
{
    BloomFilter filter(64, 3);
    filter.insert(10);
    filter.insert(20);
    filter.insert(30);
    CHECK(filter.size() == 3);
    CHECK(filter.contains(10));
    CHECK(filter.contains(20));
    CHECK(filter.contains(30));

    filter.insert(40);
    CHECK(filter.size() == 4);
    CHECK(filter.contains(40));

    const std::vector<int> inserted = {10, 20, 30, 40};
    for (const int key : inserted)
        CHECK(filter.contains(key));

    CHECK(filter.bits() == 64);
    CHECK(filter.hashes() == 3);

    filter.clear();
    CHECK(filter.size() == 0);
    CHECK(filter.set_bits() == 0);
    CHECK(!filter.contains(10));
    CHECK(!filter.contains(20));
    CHECK(!filter.contains(30));
    CHECK(!filter.contains(40));
}

void test_size_counts_insert_calls()
{
    BloomFilter filter(1024, 3);
    CHECK(!filter.insert(7));
    const std::size_t bits_after_first = filter.set_bits();
    CHECK(filter.insert(7));
    CHECK(filter.insert(7));
    CHECK(filter.insert(7));
    CHECK(filter.insert(7));
    CHECK(filter.size() == 5);
    CHECK(filter.set_bits() == bits_after_first);   // the indexes are the same
    CHECK(filter.contains(7));

    filter.clear();
    CHECK(filter.size() == 0);
    CHECK(filter.set_bits() == 0);
}

void construct_bits_zero()
{
    BloomFilter filter(0, 3);
    (void)filter;
}

void construct_hashes_zero()
{
    BloomFilter filter(64, 0);
    (void)filter;
}

void test_constructor_validation()
{
    bool bits_threw = false;
    try {
        construct_bits_zero();
    } catch (const std::invalid_argument&) {
        bits_threw = true;
    }
    CHECK(bits_threw);

    bool hashes_threw = false;
    try {
        construct_hashes_zero();
    } catch (const std::invalid_argument&) {
        hashes_threw = true;
    }
    CHECK(hashes_threw);
}

void test_hashes_match_the_contract()
{
    // The documented salts, the splitmix64 steps and the forced odd h2.
    for (int key = -50; key < 50; ++key) {
        CHECK(BloomFilter::first_hash(key) == Model::first(key));
        CHECK(BloomFilter::second_hash(key) == Model::second(key));
        CHECK((BloomFilter::second_hash(key) & 1ULL) == 1ULL);
    }
    CHECK(BloomFilter::first_hash(0) == Model::mix(0x9E3779B97F4A7C15ULL));
    CHECK(BloomFilter::second_hash(0) == (Model::mix(0xBF58476D1CE4E5B9ULL) | 1ULL));
}

void test_no_false_negatives()
{
    constexpr std::size_t kBits = 20000;
    constexpr std::size_t kHashes = 3;
    constexpr std::size_t kKeys = 2000;
    BloomFilter filter(kBits, kHashes);
    for (std::size_t key = 0; key < kKeys; ++key)
        filter.insert(static_cast<int>(key));
    for (std::size_t key = 0; key < kKeys; ++key)
        CHECK(filter.contains(static_cast<int>(key)));
    CHECK(filter.size() == kKeys);
}

void test_false_positive_rate()
{
    // 8,192 bits and 1,000 keys is about 8.2 bits per key, so the formula
    // expects (1 - e^(-3 * 1000 / 8192))^3 = 0.0306. The band is wide because
    // this is one fixed run, not an average.
    constexpr std::size_t kBits = 8192;
    constexpr std::size_t kHashes = 3;
    constexpr std::size_t kKeys = 1000;
    constexpr std::size_t kQueries = 5000;
    BloomFilter filter(kBits, kHashes);
    for (std::size_t key = 0; key < kKeys; ++key)
        filter.insert(static_cast<int>(key));

    std::size_t false_positives = 0;
    for (std::size_t query = 0; query < kQueries; ++query) {
        if (filter.contains(static_cast<int>(1000000 + query)))
            ++false_positives;
    }
    const double measured = static_cast<double>(false_positives) / static_cast<double>(kQueries);
    const double theory =
        std::pow(1.0 - std::exp(-(static_cast<double>(kHashes) * static_cast<double>(kKeys)) /
                                static_cast<double>(kBits)),
                 static_cast<double>(kHashes));
    CHECK(measured > 0.5 * theory);
    CHECK(measured < 2.0 * theory);
}

void test_tiny_filters()
{
    // One bit and one hash: every key maps to bit 0, so the first insert fills
    // the filter and every query is a probable presence.
    BloomFilter one_bit(1, 1);
    CHECK(one_bit.set_bits() == 0);
    CHECK(!one_bit.contains(1));
    one_bit.insert(1);
    CHECK(one_bit.set_bits() == 1);
    CHECK(one_bit.contains(1));
    CHECK(one_bit.contains(2));
    one_bit.clear();
    CHECK(!one_bit.contains(1));

    // A 1-byte array with 8 bits and 3 hashes.
    BloomFilter one_byte(8, 3);
    one_byte.insert(42);
    CHECK(one_byte.contains(42));
    CHECK(one_byte.set_bits() > 0);
    CHECK(one_byte.set_bits() <= 3);
}

// A deterministic 64-bit xorshift stream for the differential test.
std::uint64_t rng_state = 0x243F6A8885A308D3ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

int random_int(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

void test_against_model()
{
    constexpr std::size_t kBits = 1000;
    constexpr std::size_t kHashes = 5;
    BloomFilter filter(kBits, kHashes);
    Model model(kBits, kHashes);

    // Fixed points around the byte boundaries of the layout.
    const std::vector<int> boundary_keys = {0, 1, 7, 8, 9, 63, 64, 255, 256, -1, -64};
    for (const int key : boundary_keys) {
        filter.insert(key);
        model.insert(key);
        CHECK(filter.contains(key));
    }

    for (int step = 0; step < 4000; ++step) {
        const int key = random_int(-500, 500);
        if (step % 2 == 0) {
            filter.insert(key);
            model.insert(key);
        } else {
            CHECK(filter.contains(key) == model.contains(key));
        }
        if (step % 250 == 0) {
            CHECK(filter.set_bits() == model.set_bits());
            CHECK(filter.size() == model.size());
        }
    }
    for (std::size_t index = 0; index < kBits; ++index)
        CHECK(filter.bit(index) == model.bit(index));
    CHECK(filter.set_bits() == model.set_bits());
}

}  // namespace

int main()
{
    test_empty_filter();
    test_insert_and_contains();
    test_bit_layout_matches_model();
    test_demo_contract();
    test_size_counts_insert_calls();
    test_constructor_validation();
    test_hashes_match_the_contract();
    test_no_false_negatives();
    test_false_positive_rate();
    test_tiny_filters();
    test_against_model();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "bloom_filter: all tests passed\n";
    return EXIT_SUCCESS;
}
