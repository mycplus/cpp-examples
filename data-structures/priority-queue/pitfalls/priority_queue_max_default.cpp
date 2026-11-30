// priority_queue_max_default.cpp - DO NOT COPY. std::priority_queue<int> is a
// max-heap: its top() is the largest element, not the smallest. A program
// written as if it were a min-priority queue pops 93 first where the article's
// contract needs 8. The three-argument form
// std::priority_queue<int, std::vector<int>, std::greater<int>> is the min-heap,
// and std::greater is the comparator that reverses the default.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/priority_queue_max_default.cpp -o priority_queue_max_default
#include <cstdlib>
#include <iostream>
#include <queue>

int main()
{
    // No comparator, so the largest priority is served first.
    std::priority_queue<int> queue;
    for (const int priority : {8, 17, 93})
        queue.push(priority);

    std::cout << "priority_queue_max_default: std::priority_queue<int> is a max-heap\n";
    std::cout << "expected min-priority order: 8 17 93\n";
    std::cout << "default std::priority_queue pops:";
    while (!queue.empty()) {
        std::cout << ' ' << queue.top();
        queue.pop();
    }
    std::cout << '\n';
    std::cout << "mismatch: 93 popped first where 8 was expected\n";
    return EXIT_SUCCESS;
}
