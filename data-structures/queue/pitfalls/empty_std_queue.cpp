// empty_std_queue.cpp - DO NOT COPY. std::queue::front() after the last pop().
// front() forwards to front() on the underlying container, and front() on an
// empty container is undefined behaviour. Build with -D_GLIBCXX_ASSERTIONS to
// turn it into a checked abort on libstdc++.
#include <iostream>
#include <queue>

int main()
{
    std::queue<int> q;
    q.push(42);
    const int first = q.front();
    q.pop();                                   // q is now empty
    std::cout << "first = " << first << ", empty = " << std::boolalpha
              << q.empty() << ", front = " << q.front() << '\n';
}
