// bloom_filter.hpp - a Bloom filter over int keys: a byte array of m bits and k
// indexes per key by double hashing with splitmix64.
//
// A Bloom filter answers "is this key probably present?" with no false
// negatives and a controlled false-positive rate, at a cost of a few bits per
// key. It cannot list its members and it cannot delete a key: clearing a bit
// would turn every other key that shares that bit into a false negative.
//
// The bit array stores bit index i in byte i / 8 with mask 1u << (i % 8),
// LSB-first, so the array is (m + 7) / 8 bytes and the last byte may have
// unused high bits. The k indexes of a key come from double hashing:
//
//   h1 = mix((std::uint64_t)key ^ 0x9E3779B97F4A7C15)
//   h2 = mix((std::uint64_t)key ^ 0xBF58476D1CE4E5B9) | 1
//   index(i) = (h1 + i * h2) % m   for i in 0..k-1
//
// mix() is the splitmix64 finalizer: z ^= z >> 30; z *= 0xBF58476D1CE4E5B9;
// z ^= z >> 27; z *= 0x94D049BB133111EB; z ^= z >> 31. The OR with 1 makes h2
// odd: with a power-of-two m an odd step visits every position, while an even
// step would keep the whole probe sequence in the parity class of h1.
//
// insert() reports whether the key was probably present before the insert,
// then marks its k bits and adds one to size(). size() counts insert calls, not
// distinct keys, because a Bloom filter cannot tell a duplicate from a false
// positive. contains() ANDs the k bits. set_bits() is the popcount of the array
// and bit() is a single-bit diagnostic; the tests and the pitfalls use both.
//
// The false-positive rate after n inserts is about (1 - e^(-k n / m))^k, which
// the experiment measures against this formula for several bits-per-key values
// and hash counts.
#ifndef MYCPLUS_BLOOM_FILTER_HPP
#define MYCPLUS_BLOOM_FILTER_HPP

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

class BloomFilter {
public:
    static constexpr std::uint64_t kHashSalt1 = 0x9E3779B97F4A7C15ULL;
    static constexpr std::uint64_t kHashSalt2 = 0xBF58476D1CE4E5B9ULL;

    // m bits and k hashes; both must be at least 1. The bit array starts
    // zeroed and the size starts at 0.
    BloomFilter(std::size_t bits, std::size_t hashes)
        : bytes_((bits + 7) / 8, 0), bit_count_(bits), hash_count_(hashes), size_(0)
    {
        if (bits == 0 || hashes == 0)
            throw std::invalid_argument("BloomFilter needs at least one bit and one hash");
    }

    // True when the key was probably present before this call. The k bits are
    // marked and size() grows by one whether the answer was true or false,
    // because the filter cannot tell a duplicate from a false positive.
    bool insert(int key)
    {
        const std::uint64_t first = first_hash(key);
        const std::uint64_t step = second_hash(key);
        const bool probably_present = has_indexes(first, step);
        for (std::size_t i = 0; i < hash_count_; ++i)
            set(index(first, step, i));
        ++size_;
        return probably_present;
    }

    // True when all k bits of the key are set. A false positive is possible; a
    // false negative is not.
    [[nodiscard]] bool contains(int key) const noexcept
    {
        return has_indexes(first_hash(key), second_hash(key));
    }

    // Zeroes every byte and resets size(). The filter is empty again.
    void clear() noexcept
    {
        for (std::uint8_t& byte : bytes_)
            byte = 0;
        size_ = 0;
    }

    // Number of insert calls since construction or the last clear().
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    // m, the number of bits.
    [[nodiscard]] std::size_t bits() const noexcept { return bit_count_; }

    // k, the number of hashes per key.
    [[nodiscard]] std::size_t hashes() const noexcept { return hash_count_; }

    // Popcount of the whole bit array: how many of the m bits are set.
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

    // Single-bit diagnostic: is bit index set? The caller passes 0 <= index <
    // bits(); the byte and mask are exactly the contract layout.
    [[nodiscard]] bool bit(std::size_t index) const noexcept
    {
        return (bytes_[index / 8] & static_cast<std::uint8_t>(1u << (index % 8))) != 0;
    }

    // The splitmix64 finalizer the contract uses.
    [[nodiscard]] static std::uint64_t mix(std::uint64_t z) noexcept
    {
        z ^= z >> 30;
        z *= 0xBF58476D1CE4E5B9ULL;
        z ^= z >> 27;
        z *= 0x94D049BB133111EBULL;
        z ^= z >> 31;
        return z;
    }

    // h1, the first hash of a key.
    [[nodiscard]] static std::uint64_t first_hash(int key) noexcept
    {
        return mix(static_cast<std::uint64_t>(key) ^ kHashSalt1);
    }

    // h2, the odd second hash of a key.
    [[nodiscard]] static std::uint64_t second_hash(int key) noexcept
    {
        return mix(static_cast<std::uint64_t>(key) ^ kHashSalt2) | 1ULL;
    }

private:
    // The AND of the k bits for an already computed hash pair.
    [[nodiscard]] bool has_indexes(std::uint64_t first, std::uint64_t step) const noexcept
    {
        for (std::size_t i = 0; i < hash_count_; ++i) {
            if (!bit(index(first, step, i)))
                return false;
        }
        return true;
    }

    // Sets one bit with the contract layout: byte index / 8, mask 1 << (index % 8).
    void set(std::size_t index) noexcept
    {
        const std::size_t byte = index / 8;
        bytes_[byte] = static_cast<std::uint8_t>(bytes_[byte] |
                                                 static_cast<std::uint8_t>(1u << (index % 8)));
    }

    // The i-th index of the double-hash sequence, (h1 + i * h2) % m.
    [[nodiscard]] std::size_t index(std::uint64_t first, std::uint64_t step,
                                    std::size_t i) const noexcept
    {
        return static_cast<std::size_t>((first + static_cast<std::uint64_t>(i) * step) %
                                        static_cast<std::uint64_t>(bit_count_));
    }

    std::vector<std::uint8_t> bytes_;
    std::size_t bit_count_;
    std::size_t hash_count_;
    std::size_t size_;
};

#endif
