// bloom_filter_demo.cpp - the article's nine-line ordered demo for the Bloom
// filter.
//
// It builds a 64-bit filter with 3 hashes, inserts 10, 20 and 30, prints the
// size and the three contains results, inserts 40, prints the new size and the
// contains result for 40, prints the bits, the hash count and the bits per key,
// counts false negatives over the four inserted keys, clears the filter, prints
// the empty size and bit count, and shows that 10 is no longer reported.
// Deletion is not supported, so the demo clears the whole filter instead.
//
// None of the nine printed lines depends on the hash values beyond the contract
// that an insert marks its bits and a clear zeroes every byte: the demo never
// prints a false-positive probe. The C companion prints the same nine lines,
// and tests/expected/ordered.txt is checked byte for byte.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/bloom_filter_demo.cpp -o bloom_filter_demo
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

#include "bloom_filter.hpp"

namespace {

// The sequence the demo prints must match the contract exactly, so a failed
// check stops the run with a non-zero status instead of printing a wrong line.
bool expect(bool condition, const char* message)
{
    if (!condition)
        std::cerr << "demo check failed: " << message << '\n';
    return condition;
}

const char* bool_text(bool value) noexcept
{
    return value ? "true" : "false";
}

}  // namespace

int main()
{
    BloomFilter filter(64, 3);
    std::cout << "bloom filter: " << filter.bits() << " bits, " << filter.hashes() << " hashes\n";

    filter.insert(10);
    filter.insert(20);
    filter.insert(30);

    bool ok = true;
    ok = expect(filter.size() == 3, "size 3") && ok;
    std::cout << "insert 10, 20, 30 -> size " << filter.size() << '\n';

    const bool has_10 = filter.contains(10);
    const bool has_20 = filter.contains(20);
    const bool has_30 = filter.contains(30);
    ok = expect(has_10 && has_20 && has_30, "contains 10, 20 and 30") && ok;
    std::cout << "contains 10 -> " << bool_text(has_10) << ", contains 20 -> " << bool_text(has_20)
              << ", contains 30 -> " << bool_text(has_30) << '\n';

    filter.insert(40);
    ok = expect(filter.size() == 4, "size 4") && ok;
    std::cout << "insert 40 -> size " << filter.size() << '\n';

    const bool has_40 = filter.contains(40);
    ok = expect(has_40 && filter.size() == 4, "contains 40 and size 4") && ok;
    std::cout << "contains 40 -> " << bool_text(has_40) << ", size " << filter.size() << '\n';

    ok = expect(filter.bits() == 64 && filter.hashes() == 3, "bits 64 and hashes 3") && ok;
    const double bits_per_key =
        static_cast<double>(filter.bits()) / static_cast<double>(filter.size());
    std::cout << "bits " << filter.bits() << ", hashes " << filter.hashes() << ", bits per key "
              << std::fixed << std::setprecision(2) << bits_per_key << '\n';

    const std::vector<int> inserted = {10, 20, 30, 40};
    std::size_t false_negatives = 0;
    for (const int key : inserted) {
        if (!filter.contains(key))
            ++false_negatives;
    }
    ok = expect(false_negatives == 0, "no false negatives") && ok;
    std::cout << "false negatives: " << false_negatives << " of " << inserted.size()
              << " inserted keys\n";

    filter.clear();
    ok = expect(filter.size() == 0 && filter.set_bits() == 0, "clear empties the filter") && ok;
    std::cout << "clear -> size " << filter.size() << ", bits set " << filter.set_bits() << '\n';

    const bool after_clear = filter.contains(10);
    ok = expect(!after_clear, "contains 10 after clear") && ok;
    std::cout << "after clear contains 10 -> " << bool_text(after_clear) << '\n';

    if (!ok)
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
