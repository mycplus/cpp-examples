// linked_queue_demo.cpp - LinkedQueue<int> running the array queue's sequence.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/linked_queue_demo.cpp -o linked_queue_demo
#include <iostream>

#include "linked_queue.hpp"

int main()
{
    std::cout << std::boolalpha;

    std::cout << "linked queue\n";
    LinkedQueue<int> q;
    q.push(10);
    q.push(20);
    q.push(30);
    std::cout << "push 10, 20, 30 -> front " << q.front() << ", size "
              << q.size() << '\n';

    const int first = q.pop();
    std::cout << "pop -> " << first << ", front " << q.front() << '\n';

    q.push(40);
    std::cout << "push 40 -> front " << q.front() << ", size " << q.size()
              << '\n';

    std::cout << "drain ->";
    while (!q.empty()) {
        std::cout << ' ' << q.front();
        q.pop();
    }
    std::cout << '\n';
    std::cout << "empty -> " << q.empty() << '\n';
}
