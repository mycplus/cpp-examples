// dangling_list_pointer.cpp - DO NOT COPY. A reference into a
// std::vector<std::vector<int>> names a row object that lives inside the outer
// vector's buffer. Adding a vertex grows that buffer, moves every row and frees
// the old storage, so the reference dangles; reading through it is undefined
// behaviour and AddressSanitizer reports heap-use-after-free. Re-read the row
// after the growth (adjacency[0]), reserve the outer vector up front, or hold
// the row by value.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address pitfalls/dangling_list_pointer.cpp -o dangling_list_pointer
#include <iostream>
#include <vector>

int main()
{
    // The adjacency lists of vertices 0 and 1, a vector of vectors.
    std::vector<std::vector<int>> adjacency(2);
    adjacency[0].push_back(1);
    adjacency[1].push_back(0);

    // The reference names the row object of vertex 0 inside the outer vector.
    const std::vector<int>& row_of_0 = adjacency[0];
    std::cout << "dangling_list_pointer: reference into an adjacency row across growth\n";
    std::cout << "row of 0 before growth: " << row_of_0.size() << " entries\n";

    // A vertex arrives: the outer vector reallocates, moves the row objects and
    // frees the buffer that held them. row_of_0 still names the old address.
    adjacency.emplace_back();
    adjacency[2].push_back(0);
    adjacency[0].push_back(2);
    std::cout << "vertices after growth: " << adjacency.size() << '\n';
    std::cout.flush();

    // AddressSanitizer stops at the first read of the freed row object.
    std::cout << "row of 0 after growth: " << row_of_0.size() << " entries\n";
    std::cout << "first neighbour of 0: " << row_of_0.front() << '\n';
    return 0;
}
