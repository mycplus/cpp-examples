// heap_demo.cpp - the article's ordered demo for PriorityQueue<int>. The
// printed lines are checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/heap_demo.cpp -o heap_demo
#include <cstdlib>
#include <iostream>
#include <optional>
#include <vector>

#include "priority_queue.hpp"

namespace {

// The demo only asks for values that are present, so dereferencing is safe;
// the helper keeps the calls readable.
int value_of(const std::optional<int>& value)
{
    return *value;
}

// Pops every element and prints the priorities in the order the article's
// contract promises: smallest first, whatever the heap's internal layout is.
void pop_until_empty(PriorityQueue<int>& queue)
{
    std::cout << "pop until empty:";
    while (const std::optional<int> next = queue.pop())
        std::cout << ' ' << *next;
    std::cout << " -> size " << queue.size() << '\n';
}

}  // namespace

int main()
{
    std::cout << "binary heap priority queue, smaller number is higher priority\n";

    PriorityQueue<int> queue;
    for (const int priority : {42, 17, 93, 8, 55, 23, 71})
        queue.push(priority);
    std::cout << "push 42, 17, 93, 8, 55, 23, 71 -> size " << queue.size()
              << ", peek " << value_of(queue.peek()) << '\n';

    pop_until_empty(queue);

    // 61 is the one priority the demo changes, so its handle is kept: the
    // change never searches the heap for the value.
    queue.push(4);
    const PriorityQueue<int>::handle_type handle_61 = queue.push(61);
    queue.push(19);
    queue.push(88);
    std::cout << "push 4, 61, 19, 88 -> peek " << value_of(queue.peek()) << '\n';

    if (!queue.change_priority(handle_61, 2)) {
        std::cerr << "change_priority rejected a live handle\n";
        return EXIT_FAILURE;
    }
    std::cout << "change 61 to 2 -> peek " << value_of(queue.peek()) << ", size "
              << queue.size() << '\n';

    pop_until_empty(queue);

    // heapify builds the heap in O(n) from an existing array instead of
    // pushing one priority at a time.
    queue.heapify({9, 3, 7, 1, 8, 2});
    std::cout << "heapify 9, 3, 7, 1, 8, 2 -> peek " << value_of(queue.peek())
              << ", size " << queue.size() << '\n';

    pop_until_empty(queue);
    return EXIT_SUCCESS;
}
