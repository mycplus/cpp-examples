// even_step_hash.cpp - DO NOT COPY. This program keeps one bug from the Bloom
// filter's double hashing: the second hash is forced even while the bit count
// is a power of two. With m = 2^20 and an even step, every index of a key has
// the same parity as h1, so only m / 2 = 524,288 of the 1,048,576 bit positions
// can ever be reached from that key's probe sequence. The filter still has no
// false negatives, and at this scale its measured false-positive rate barely
// moves from the formula, so only a reachability check catches the defect.
//
// The program builds two filters over the same 20,000 keys: one with the
// contract's odd step and one with the even step. It measures how many distinct
// bit indexes one key's probe sequence can reach, then measures the two
// false-positive rates over the same 1,000,000 absent keys. The last line prints
// the violated invariant.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/even_step_hash.cpp -o even_step_hash
#include <cmath>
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

// The contract keeps h2 odd. force_even clears the low bit, which is the bug.
std::uint64_t second_hash(int key, bool force_even) noexcept
{
    std::uint64_t step = mix(static_cast<std::uint64_t>(key) ^ kHashSalt2) | 1ULL;
    if (force_even)
        step &= ~1ULL;
    return step;
}

// A copy of the filter small enough to show the whole bug. The hash contract,
// the byte layout and the k indexes are the ones the header documents.
struct Filter {
    Filter(std::size_t bits, std::size_t hashes, bool force_even) noexcept
        : bytes((bits + 7) / 8, 0), bit_count(bits), hash_count(hashes), even(force_even)
    {
    }

    void insert(int key)
    {
        const std::uint64_t first = first_hash(key);
        const std::uint64_t step = second_hash(key, even);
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
        const std::uint64_t step = second_hash(key, even);
        for (std::size_t i = 0; i < hash_count; ++i) {
            const std::size_t slot =
                static_cast<std::size_t>((first + static_cast<std::uint64_t>(i) * step) % bit_count);
            if ((bytes[slot / 8] & static_cast<std::uint8_t>(1u << (slot % 8))) == 0)
                return false;
        }
        return true;
    }

    // Distinct bit positions the probe sequence of key can reach when every
    // possible i is tried, not just the k = 3 indexes an insert uses.
    [[nodiscard]] std::size_t reachable_count(int key) const
    {
        std::vector<std::uint8_t> seen(bit_count, 0);
        const std::uint64_t first = first_hash(key);
        const std::uint64_t step = second_hash(key, even);
        std::size_t count = 0;
        for (std::size_t i = 0; i < bit_count; ++i) {
            const std::size_t slot =
                static_cast<std::size_t>((first + static_cast<std::uint64_t>(i) * step) % bit_count);
            if (seen[slot] == 0) {
                seen[slot] = 1;
                ++count;
            }
        }
        return count;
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
    bool even;
    std::size_t size = 0;
};

constexpr std::size_t kBits = 1024 * 1024;   // a power of two, the precondition of the bug
constexpr std::size_t kHashes = 3;
constexpr std::size_t kInserted = 20000;     // keys 0..19999
constexpr std::size_t kQueries = 1000000;    // absent keys 1,000,000..1,999,999
constexpr std::size_t kFirstAbsentKey = 1000000;
constexpr int kProbeKey = 0;

double false_positive_rate(const Filter& filter, std::size_t& false_positives)
{
    false_positives = 0;
    for (std::size_t query = 0; query < kQueries; ++query) {
        if (filter.contains(static_cast<int>(kFirstAbsentKey + query)))
            ++false_positives;
    }
    return static_cast<double>(false_positives) / static_cast<double>(kQueries);
}

}  // namespace

int main()
{
    Filter correct(kBits, kHashes, false);
    Filter buggy(kBits, kHashes, true);
    for (std::size_t key = 0; key < kInserted; ++key) {
        correct.insert(static_cast<int>(key));
        buggy.insert(static_cast<int>(key));
    }

    const std::size_t correct_reachable = correct.reachable_count(kProbeKey);
    const std::size_t buggy_reachable = buggy.reachable_count(kProbeKey);
    std::size_t correct_false_positives = 0;
    std::size_t buggy_false_positives = 0;
    const double correct_rate = false_positive_rate(correct, correct_false_positives);
    const double buggy_rate = false_positive_rate(buggy, buggy_false_positives);
    const double theory =
        std::pow(1.0 - std::exp(-(static_cast<double>(kHashes) * static_cast<double>(kInserted)) /
                                static_cast<double>(kBits)),
                 static_cast<double>(kHashes));

    std::cout << "even_step_hash: a power-of-two bit count with an even second hash\n";
    std::cout << "bits " << kBits << ", hashes " << kHashes << ", inserted keys " << kInserted
              << ", absent queries " << kQueries << '\n';
    std::cout << "reachable bit indexes for key " << kProbeKey << ": correct " << correct_reachable
              << ", buggy " << buggy_reachable << " of " << kBits << '\n';
    std::cout << "set bits: correct " << correct.set_bits() << ", buggy " << buggy.set_bits()
              << " of " << kBits << '\n';
    std::cout << "measured false positive rate: correct " << std::fixed << std::setprecision(6)
              << correct_rate << ", buggy " << buggy_rate << '\n';
    std::cout << "theory false positive rate: " << theory << '\n';
    std::cout << "violated invariant: an even step keeps every key in one parity class, so half "
                 "the bit space is unreachable\n";

    if (correct_reachable != kBits || buggy_reachable != kBits / 2) {
        std::cerr << "the reachability measurement did not show the halved bit space\n";
        return EXIT_FAILURE;
    }
    if (correct.set_bits() == 0 || buggy.set_bits() == 0 || buggy_false_positives == 0) {
        std::cerr << "the filters did not produce the expected set bits and false positives\n";
        return EXIT_FAILURE;
    }
    std::cout.flush();
    return EXIT_SUCCESS;
}
