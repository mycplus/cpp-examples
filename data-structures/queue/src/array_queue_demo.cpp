// array_queue_demo.cpp - ArrayQueue<int> and RingQueue<int>: the growable
// circular queue and the fixed-capacity ring, printing the article's demo.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/array_queue_demo.cpp -o array_queue_demo
#include <iostream>

#include "array_queue.hpp"
#include "ring_queue.hpp"

int main()
{
    std::cout << std::boolalpha;

    std::cout << "growable array queue\n";
    ArrayQueue<int> q;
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

    RingQueue<int> ring(8);
    std::cout << "ring queue, capacity " << ring.capacity() << '\n';
    for (int value = 1; value <= 8; ++value)
        ring.push(value);
    std::cout << "push 1 to 8 -> full " << ring.full() << ", size "
              << ring.size() << ", front " << ring.front() << '\n';

    const int ring_first = ring.pop();
    std::cout << "pop -> " << ring_first << ", front " << ring.front()
              << ", size " << ring.size() << '\n';

    ring.push(9);
    std::cout << "push 9 -> full " << ring.full() << ", size " << ring.size()
              << ", front " << ring.front() << '\n';

    std::cout << "drain ->";
    while (!ring.empty()) {
        std::cout << ' ' << ring.front();
        ring.pop();
    }
    std::cout << '\n';
    std::cout << "empty -> " << ring.empty() << '\n';
}
