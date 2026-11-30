// operator_index.cpp - DO NOT COPY. std::unordered_map::operator[] on a missing
// key value-initializes the mapped value and inserts the key, so a read that
// looks like a lookup changes the size of the map. Use find() or at() instead.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic pitfalls/operator_index.cpp -o operator_index
#include <cstddef>
#include <iostream>
#include <string>
#include <unordered_map>

int main()
{
    std::unordered_map<std::string, int> word_counts;
    word_counts["alice"] = 1;

    std::cout << "operator_index: operator[] on a missing key\n";
    std::cout << "size before the lookup: " << word_counts.size() << '\n';
    std::cout << "count for frank through operator[]: " << word_counts["frank"]
              << '\n';
    std::cout << "size after the lookup: " << word_counts.size() << '\n';
}
