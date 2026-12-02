// prefix_update_forgets_suffix.cpp - DO NOT COPY. This program keeps one bug from
// the prefix-sum array: add() changes the single prefix entry at the updated index
// and never rebuilds the entries after it, so every later prefix entry is stale.
// A range sum that starts after the updated index is then wrong, and the whole
// total is wrong too. The program builds the prefix array from the values 1..8,
// adds 10 at index 2, prints the stale sums, then rebuilds the suffix and prints
// the correct sums.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/prefix_update_forgets_suffix.cpp -o prefix_update_forgets_suffix
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr std::size_t kCount = 8;

// The buggy update: only prefix[index] changes, every later entry keeps its old
// value.
void add_forgetting_suffix(std::vector<long long>& prefix, std::size_t index, long long delta)
{
    prefix[index] += delta;
}

// The correct update: prefix[index] changes and every later entry grows by the
// same delta, which is the suffix rebuild this article measures.
void add_rebuilding_suffix(std::vector<long long>& prefix, std::size_t index, long long delta)
{
    for (std::size_t i = index; i < prefix.size(); ++i)
        prefix[i] += delta;
}

long long range_sum(const std::vector<long long>& prefix, std::size_t left, std::size_t right)
{
    const long long before = left == 0 ? 0 : prefix[left - 1];
    return prefix[right] - before;
}

long long total(const std::vector<long long>& prefix)
{
    return prefix.back();
}

}  // namespace

int main()
{
    std::cout << "prefix_update_forgets_suffix: the update changes prefix[index] only, "
                 "later entries stay stale\n";

    std::vector<long long> stale(kCount, 0);
    long long running = 0;
    for (std::size_t i = 0; i < kCount; ++i) {
        running += static_cast<long long>(i) + 1;
        stale[i] = running;
    }
    std::vector<long long> correct = stale;

    add_forgetting_suffix(stale, 2, 10);
    add_rebuilding_suffix(correct, 2, 10);

    std::cout << "stale sum 3..7: " << range_sum(stale, 3, 7) << '\n';
    std::cout << "correct sum 3..7 after the suffix rebuild: " << range_sum(correct, 3, 7)
              << '\n';
    std::cout << "stale total: " << total(stale) << '\n';
    std::cout << "correct total after the suffix rebuild: " << total(correct) << '\n';
    std::cout << "violated invariant: every prefix entry after the updated index must grow "
                 "by the delta\n";

    return EXIT_SUCCESS;
}
