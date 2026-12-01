// ring_demo.cpp - the article's ordered demo for RingBuffer<int, 4>. The printed
// lines are checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/ring_demo.cpp -o ring_demo
#include <cstdlib>
#include <iostream>
#include <optional>

#include "ring_buffer.hpp"

int main()
{
    RingBuffer<int, 4> ring;

    std::cout << "circular buffer, capacity " << ring.capacity() << ", mask indexing\n";

    ring.push(10);
    ring.push(20);
    ring.push(30);
    std::cout << "push 10, 20, 30 -> size " << ring.size() << ", front "
              << ring.front().value() << ", back " << ring.back().value() << '\n';

    const std::optional<int> first = ring.pop();
    std::cout << "pop -> " << first.value() << ", size " << ring.size() << ", front "
              << ring.front().value() << '\n';

    ring.push(40);
    ring.push(50);
    std::cout << "push 40, 50 -> size " << ring.size() << ", full "
              << (ring.full() ? "true" : "false") << '\n';

    if (!ring.push(60))
        std::cout << "push 60 -> rejected, size " << ring.size() << ", front "
                  << ring.front().value() << '\n';

    const std::optional<int> second = ring.pop();
    std::cout << "pop -> " << second.value() << ", size " << ring.size() << ", front "
              << ring.front().value() << '\n';

    ring.push(60);
    std::cout << "push 60 -> size " << ring.size() << ", back " << ring.back().value()
              << '\n';

    std::cout << "pop all:";
    while (const std::optional<int> value = ring.pop())
        std::cout << ' ' << value.value();
    std::cout << " -> size " << ring.size() << ", empty "
              << (ring.empty() ? "true" : "false") << '\n';

    return EXIT_SUCCESS;
}
