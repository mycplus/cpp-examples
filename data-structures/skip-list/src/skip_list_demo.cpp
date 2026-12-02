// skip_list_demo.cpp - the article's ordered demo for the skip list.
//
// It inserts 3, 1 and 2, prints the size with the min and max, searches for a
// key that is present and one that is absent, inserts 5 and 4, prints the
// in-order sequence, deletes a key that is present, prints the new size, the
// failed search and the new min and max, prints the in-order sequence again,
// and deletes a key that was never inserted. The nine printed lines are checked
// byte for byte against tests/expected/ordered.txt, and the C companion prints
// the same nine lines.
//
// The demo never prints a generated level: the fixed operation sequence makes
// the output independent of the level generator, so the same nine lines come
// out on every run and in both languages without pinning random draws.
//
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/skip_list_demo.cpp -o skip_list_demo
#include <cstdlib>
#include <iostream>
#include <vector>

#include "skip_list.hpp"

namespace {

// Prints the keys separated by one space, without a trailing space.
void print_keys(const std::vector<int>& keys)
{
    std::cout << "inorder:";
    for (const int key : keys)
        std::cout << ' ' << key;
    std::cout << '\n';
}

// The sequence the demo prints must match the contract exactly, so the checks
// stop the run with a non-zero status instead of printing a wrong line.
bool expect(bool condition, const char* message)
{
    if (!condition)
        std::cerr << "demo check failed: " << message << '\n';
    return condition;
}

}  // namespace

int main()
{
    SkipList list;
    std::cout << "skip list: insert, search and delete\n";

    bool ok = true;
    ok = expect(list.insert(3), "insert 3") && ok;
    ok = expect(list.insert(1), "insert 1") && ok;
    ok = expect(list.insert(2), "insert 2") && ok;
    ok = expect(list.size() == 3, "size 3") && ok;
    ok = expect(list.min() == 1 && list.max() == 3, "min 1 and max 3") && ok;
    std::cout << "insert 3, 1, 2 -> size " << list.size() << ", min " << list.min().value_or(0)
              << ", max " << list.max().value_or(0) << '\n';

    const bool found_two = list.contains(2);
    const bool found_four = list.contains(4);
    ok = expect(found_two && !found_four, "search 2 and 4") && ok;
    std::cout << "search 2 -> " << (found_two ? "true" : "false")
              << ", search 4 -> " << (found_four ? "true" : "false") << '\n';

    ok = expect(list.insert(5), "insert 5") && ok;
    ok = expect(list.insert(4), "insert 4") && ok;
    ok = expect(list.size() == 5, "size 5") && ok;
    std::cout << "insert 5, 4 -> size " << list.size() << '\n';

    const std::vector<int> first_order = {1, 2, 3, 4, 5};
    ok = expect(list.keys() == first_order, "in-order 1 2 3 4 5") && ok;
    print_keys(list.keys());

    const bool erased_three = list.erase(3);
    ok = expect(erased_three && list.size() == 4, "delete 3") && ok;
    std::cout << "delete 3 -> " << (erased_three ? "true" : "false")
              << ", size " << list.size() << '\n';

    const bool found_three = list.contains(3);
    ok = expect(!found_three, "search 3 after the delete") && ok;
    ok = expect(list.min() == 1 && list.max() == 5, "min 1 and max 5") && ok;
    std::cout << "search 3 -> " << (found_three ? "true" : "false")
              << ", min " << list.min().value_or(0) << ", max " << list.max().value_or(0)
              << '\n';

    const std::vector<int> second_order = {1, 2, 4, 5};
    ok = expect(list.keys() == second_order, "in-order 1 2 4 5") && ok;
    print_keys(list.keys());

    const bool erased_absent = list.erase(99);
    ok = expect(!erased_absent && list.size() == 4, "delete 99") && ok;
    if (!ok)
        return EXIT_FAILURE;
    std::cout << "delete 99 -> " << (erased_absent ? "true" : "false")
              << ", size " << list.size() << ", all checks pass\n";

    return EXIT_SUCCESS;
}
