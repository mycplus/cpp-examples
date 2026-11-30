// open_demo.cpp - OpenMap<int, int> in use: the article's open addressing demo
// with linear probing and tombstones. The printed lines are checked byte for
// byte against tests/expected/open_addressing.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/open_demo.cpp -o open_demo
#include <iostream>
#include <optional>
#include <string>

#include "open_map.hpp"

namespace {

std::string lookup_text(const OpenMap<int, int>& map, int key)
{
    const std::optional<int> value = map.get(key);
    return value ? std::to_string(*value) : std::string("missing");
}

}  // namespace

int main()
{
    OpenMap<int, int> map;
    std::cout << "open addressing, linear probing, capacity " << map.capacity()
              << '\n';

    map.put(3, 3);
    map.put(11, 11);
    map.put(19, 19);
    map.put(4, 4);
    map.put(12, 12);
    std::cout << "put 3, 11, 19, 4, 12 -> size " << map.size() << '\n';

    std::cout << "get 11 -> " << lookup_text(map, 11) << ", get 19 -> "
              << lookup_text(map, 19) << '\n';

    std::cout << "remove 11 -> " << std::boolalpha << map.remove(11)
              << ", size " << map.size() << '\n';
    std::cout << "get 19 -> " << lookup_text(map, 19) << '\n';
    std::cout << "get 11 -> " << lookup_text(map, 11) << '\n';

    map.put(27, 27);
    std::cout << "put 27 -> size " << map.size() << '\n';

    for (int i = 0; i < 100; ++i)
        map.put(i, i);
    std::cout << "put 0 to 99 -> size " << map.size() << ", capacity "
              << map.capacity() << '\n';

    std::cout << "get 42 -> " << lookup_text(map, 42) << '\n';
    std::cout << "get 142 -> " << lookup_text(map, 142) << '\n';
}
