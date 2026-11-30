// chain_demo.cpp - ChainMap<std::string, int> in use: the article's chaining
// demo. The printed lines are checked byte for byte against
// tests/expected/chaining.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/chain_demo.cpp -o chain_demo
#include <iostream>
#include <optional>
#include <string>

#include "chain_map.hpp"

namespace {

void print_lookup(const ChainMap<std::string, int>& map, const std::string& key)
{
    std::cout << "get " << key << " -> ";
    const std::optional<int> value = map.get(key);
    if (value)
        std::cout << *value << '\n';
    else
        std::cout << "missing\n";
}

}  // namespace

int main()
{
    std::cout << "chaining hash table\n";

    ChainMap<std::string, int> map;
    map.put("alice", 1);
    map.put("bob", 2);
    map.put("carol", 3);
    map.put("dave", 4);
    map.put("eve", 5);
    std::cout << "put alice 1, bob 2, carol 3, dave 4, eve 5 -> size "
              << map.size() << '\n';

    print_lookup(map, "bob");
    print_lookup(map, "frank");

    map.put("bob", 20);
    std::cout << "put bob 20 -> size " << map.size() << '\n';
    print_lookup(map, "bob");

    std::cout << "remove carol -> " << std::boolalpha << map.remove("carol")
              << ", size " << map.size() << '\n';
    print_lookup(map, "carol");

    for (int i = 0; i < 100; ++i)
        map.put("key" + std::to_string(i), i);
    std::cout << "put key0 to key99 -> size " << map.size() << ", capacity "
              << map.capacity() << '\n';

    print_lookup(map, "key42");
    print_lookup(map, "key142");
}
