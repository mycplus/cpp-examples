// erase_then_deref.cpp - DO NOT COPY. std::list::erase() destroys the node and
// frees its storage, so the iterator that named that node dangles; dereferencing
// it is undefined behaviour and AddressSanitizer reports heap-use-after-free.
// Erase by iterator and do not touch the iterator again; an erase-by-value call
// has no iterator to leak, and a loop that erases as it walks calls
// erase() and takes its return value as the next iterator.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address pitfalls/erase_then_deref.cpp -o erase_then_deref
#include <iostream>
#include <list>

int main()
{
    std::list<int> values = {10, 20, 30};
    std::list<int>::iterator position = values.begin();
    ++position;   // the node holding 20

    std::cout << "erase_then_deref: iterator into an erased std::list node\n";
    std::cout << "value before erase: " << *position << '\n';

    // The node is destroyed and its storage is freed. position still holds the
    // old address; nothing about it says the node is gone.
    values.erase(position);
    std::cout << "size after erase: " << values.size() << '\n';
    std::cout.flush();

    // AddressSanitizer stops at this read of the freed node.
    std::cout << "value after erase: " << *position << '\n';
    return 0;
}
