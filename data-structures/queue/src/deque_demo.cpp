// deque_demo.cpp - std::deque as a double-ended queue, then the monotonic
// deque that answers sliding-window maximum in one pass.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic src/deque_demo.cpp -o deque_demo
#include <cstddef>
#include <deque>
#include <iostream>
#include <vector>

// For every window of k values, keep the indices whose values are decreasing.
// The front of the deque is the index of the current window's maximum.
std::vector<int> sliding_window_max(const std::vector<int>& values, std::size_t k)
{
    std::vector<int> maxima;
    if (k == 0)
        return maxima;
    std::deque<std::size_t> candidates;
    for (std::size_t i = 0; i < values.size(); ++i) {
        while (!candidates.empty() && candidates.front() + k <= i)
            candidates.pop_front();                   // left the window
        while (!candidates.empty() && values[candidates.back()] <= values[i])
            candidates.pop_back();                    // not a maximum any more
        candidates.push_back(i);
        if (i + 1 >= k)
            maxima.push_back(values[candidates.front()]);
    }
    return maxima;
}

int main()
{
    std::deque<int> d;
    std::cout << "deque\n";

    d.push_front(2);
    d.push_back(3);
    std::cout << "push_front 2, push_back 3 -> front " << d.front()
              << ", back " << d.back() << ", size " << d.size() << '\n';

    d.push_front(1);
    d.push_back(4);
    std::cout << "push_front 1, push_back 4 -> front " << d.front()
              << ", back " << d.back() << ", size " << d.size() << '\n';

    const int front = d.front();
    d.pop_front();
    const int back = d.back();
    d.pop_back();
    std::cout << "pop_front -> " << front << ", pop_back -> " << back
              << ", size " << d.size() << '\n';

    const std::vector<int> values = {1, 3, -1, -3, 5, 3, 6, 7};
    const std::vector<int> maxima = sliding_window_max(values, 3);
    std::cout << "sliding window max, k = 3:";
    for (int value : maxima)
        std::cout << ' ' << value;
    std::cout << '\n';
}
