// dangling_set_reference.cpp - DO NOT COPY. A reference to a std::set element
// is valid only while that element stays in the set. erase() destroys the node,
// so the reference dangles and the read is undefined behaviour; AddressSanitizer
// reports heap-use-after-free.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address pitfalls/dangling_set_reference.cpp -o dangling_set_reference
#include <iostream>
#include <set>

int main()
{
    std::set<int> values{40, 50, 60};
    const int& reference = *values.find(50);

    std::cout << "dangling_set_reference: reference into std::set across erase\n";
    std::cout << "before erase: " << reference << '\n';
    values.erase(values.find(50));
    std::cout << "size after erase: " << values.size() << '\n';
    std::cout.flush();

    // The node that held 50 was freed by erase(). Reading reference here is
    // the heap-use-after-free that AddressSanitizer reports.
    std::cout << "stale value: " << reference << '\n';
    return 0;
}
