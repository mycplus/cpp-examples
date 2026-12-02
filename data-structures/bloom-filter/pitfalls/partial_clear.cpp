// partial_clear.cpp - DO NOT COPY. This program keeps one bug from the Bloom
// filter's clear function: it zeroes only the first byte of the bit array
// instead of every byte. The size drops to zero, so the filter looks empty, but
// the stale bits from the previous contents are still set and the filter keeps
// reporting probable presence for keys that were never inserted. A correct
// clear leaves a false-positive rate of exactly zero; the buggy clear leaves the
// rate it had before the clear.
//
// The program builds two filters from the same 200,000 keys, clears one
// correctly and one with the bug, and measures both false-positive rates over
// the same 1,000,000 absent keys. The last line prints the violated invariant.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/partial_clear.cpp -o partial_clear
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

constexpr std::uint64_t kHashSalt1 = 0x9E3779B97F4A7C15ULL;
constexpr std::uint64_t kHashSalt2 = 0xBF58476D1CE4E5B9ULL;

std::uint64_t mix(std::uint64_t z) noexcept
{
    z ^= z >> 30;
    z *= 0xBF58476D1CE4E5B9ULL;
    z ^= z >> 27;
    z *= 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return z;
}

std::uint64_t first_hash(int key) noexcept
{
    return mix(static_cast<std::uint64_t>(key) ^ kHashSalt1);
}

std::uint64_t second_hash(int key) noexcept
{
    return mix(static_cast<std::uint64_t>(key) ^ kHashSalt2) | 1ULL;
}

// A copy of the filter small enough to show the whole bug. The hash contract,
// the byte layout and the k indexes are the ones the header documents.
struct Filter {
    Filter(std::size_t bits, std::size_t hashes) noexcept
        : bytes((bits + 7) / 8, 0), bit_count(bits), hash_count(hashes)
    {
    }

    void insert(int key)
    {
        const std::uint64_t first = first_hash(key);
        const std::uint64_t step = second_hash(key);
        for (std::size_t i = 0; i < hash_count; ++i) {
            const std::size_t slot =
                static_cast<std::size_t>((first + static_cast<std::uint64_t>(i) * step) % bit_count);
            bytes[slot / 8] = static_cast<std::uint8_t>(
                bytes[slot / 8] | static_cast<std::uint8_t>(1u << (slot % 8)));
        }
        ++size;
    }

    [[nodiscard]] bool contains(int key) const noexcept
    {
        const std::uint64_t first = first_hash(key);
        const std::uint64_t step = second_hash(key);
        for (std::size_t i = 0; i < hash_count; ++i) {
            const std::size_t slot =
                static_cast<std::size_t>((first + static_cast<std::uint64_t>(i) * step) % bit_count);
            if ((bytes[slot / 8] & static_cast<std::uint8_t>(1u << (slot % 8))) == 0)
                return false;
        }
        return true;
    }

    // The correct clear: every byte goes to zero.
    void clear_all() noexcept
    {
        for (std::uint8_t& byte : bytes)
            byte = 0;
        size = 0;
    }

    // The bug: only the first byte goes to zero. The other bytes keep the bits
    // the last contents set.
    void clear_first_byte_only() noexcept
    {
        if (!bytes.empty())
            bytes[0] = 0;
        size = 0;
    }

    [[nodiscard]] std::size_t set_bits() const noexcept
    {
        std::size_t total = 0;
        for (const std::uint8_t byte : bytes) {
            std::uint8_t value = byte;
            while (value != 0) {
                value = static_cast<std::uint8_t>(value & static_cast<std::uint8_t>(value - 1));
                ++total;
            }
        }
        return total;
    }

    std::vector<std::uint8_t> bytes;
    std::size_t bit_count;
    std::size_t hash_count;
    std::size_t size = 0;
};

constexpr std::size_t kBits = 1024 * 1024;
constexpr std::size_t kHashes = 3;
constexpr std::size_t kInserted = 200000;    // keys 0..199999
constexpr std::size_t kQueries = 1000000;    // absent keys 1,000,000..1,999,999
constexpr std::size_t kFirstAbsentKey = 1000000;

std::size_t count_false_positives(const Filter& filter)
{
    std::size_t false_positives = 0;
    for (std::size_t query = 0; query < kQueries; ++query) {
        if (filter.contains(static_cast<int>(kFirstAbsentKey + query)))
            ++false_positives;
    }
    return false_positives;
}

}  // namespace

int main()
{
    Filter correct(kBits, kHashes);
    Filter buggy(kBits, kHashes);
    for (std::size_t key = 0; key < kInserted; ++key) {
        correct.insert(static_cast<int>(key));
        buggy.insert(static_cast<int>(key));
    }
    const std::size_t bits_before_clear = correct.set_bits();

    correct.clear_all();
    buggy.clear_first_byte_only();
    const std::size_t correct_bits_after_clear = correct.set_bits();
    const std::size_t buggy_bits_after_clear = buggy.set_bits();

    const std::size_t correct_false_positives = count_false_positives(correct);
    const std::size_t buggy_false_positives = count_false_positives(buggy);
    const double correct_rate =
        static_cast<double>(correct_false_positives) / static_cast<double>(kQueries);
    const double buggy_rate =
        static_cast<double>(buggy_false_positives) / static_cast<double>(kQueries);

    std::cout << "partial_clear: clear zeroes only the first byte of the bit array\n";
    std::cout << "bits " << kBits << ", hashes " << kHashes << ", inserted keys " << kInserted
              << ", absent queries " << kQueries << '\n';
    std::cout << "bit array bytes: " << correct.bytes.size()
              << ", zeroed by the buggy clear: 1\n";
    std::cout << "set bits before clear: " << bits_before_clear << '\n';
    std::cout << "set bits after clear: correct " << correct_bits_after_clear << ", buggy "
              << buggy_bits_after_clear << '\n';
    std::cout << "measured false positive rate after clear: correct " << std::fixed
              << std::setprecision(6) << correct_rate << ", buggy " << buggy_rate << '\n';
    std::cout << "violated invariant: clear must zero every byte of the bit array\n";

    if (bits_before_clear == 0 || correct_bits_after_clear != 0 || buggy_bits_after_clear == 0 ||
        correct_false_positives != 0 || buggy_false_positives == 0) {
        std::cerr << "the clear measurement did not show the stale bits\n";
        return EXIT_FAILURE;
    }
    std::cout.flush();
    return EXIT_SUCCESS;
}
