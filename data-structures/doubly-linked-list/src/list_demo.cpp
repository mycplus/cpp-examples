// list_demo.cpp - the article's ordered demo for CircularList<int>. The printed
// lines are checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/list_demo.cpp -o list_demo
#include <cstdlib>
#include <iostream>
#include <vector>

#include "circular_list.hpp"

namespace {

// Prints a space separated sequence after its label, with no trailing space.
void print_sequence(const std::vector<int>& values)
{
    for (const int value : values)
        std::cout << ' ' << value;
}

}  // namespace

int main()
{
    CircularList<int> list;

    std::cout << "circular doubly linked list with a sentinel\n";

    list.push_back(30);
    list.push_back(10);
    list.push_back(20);
    std::cout << "push_back 30, 10, 20 -> size " << list.size() << ", forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    list.push_front(5);
    std::cout << "push_front 5 -> size " << list.size() << ", forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    std::cout << "front " << list.front() << ", back " << list.back() << '\n';

    list.remove(30);
    std::cout << "remove 30 -> size " << list.size() << ", forward:";
    print_sequence(list.forward());
    std::cout << ", reverse:";
    print_sequence(list.reverse());
    std::cout << '\n';

    list.insert_before(10, 7);
    std::cout << "insert_before 10 value 7 -> size " << list.size() << ", forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    const int front_value = list.pop_front();
    std::cout << "pop_front -> " << front_value << ", size " << list.size()
              << ", forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    const int back_value = list.pop_back();
    std::cout << "pop_back -> " << back_value << ", size " << list.size()
              << ", forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    list.rotate_left(1);
    std::cout << "rotate_left 1 -> forward:";
    print_sequence(list.forward());
    std::cout << '\n';

    list.clear();
    std::cout << "clear -> size " << list.size() << ", empty "
              << (list.empty() ? "true" : "false") << '\n';

    return EXIT_SUCCESS;
}
