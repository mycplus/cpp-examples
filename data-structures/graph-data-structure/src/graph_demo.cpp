// graph_demo.cpp - the article's ordered demo for Graph. The printed lines are
// checked byte for byte against tests/expected/ordered.txt.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/graph_demo.cpp -o graph_demo
#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace {

// Prints a space separated sequence after its label, with no trailing space.
void print_sequence(const char* label, const std::vector<int>& values)
{
    std::cout << label;
    for (const int value : values)
        std::cout << ' ' << value;
    std::cout << '\n';
}

// The matrix lookup and the list search side by side, which is the comparison
// the article makes.
void print_lookup(const Graph& graph, int u, int v)
{
    std::cout << "edge " << u << '-' << v << ": matrix "
              << (graph.has_edge(u, v) ? "true" : "false") << ", list "
              << (graph.has_edge_in_list(u, v) ? "true" : "false") << '\n';
}

}  // namespace

int main()
{
    Graph graph(7);
    const std::vector<std::pair<int, int>> edges = {
        {0, 1}, {0, 2}, {1, 3}, {1, 4}, {2, 5}, {3, 6}, {4, 6}, {5, 6}, {2, 4},
    };
    for (const std::pair<int, int>& edge : edges)
        graph.add_edge(edge.first, edge.second);

    std::cout << "undirected graph: " << graph.vertex_count() << " vertices, "
              << graph.edge_count() << " edges\n";
    std::cout << "adjacency matrix: " << graph.vertex_count() << " x "
              << graph.vertex_count() << ", " << graph.matrix_ones()
              << " ones\n";
    std::cout << "adjacency list: " << graph.vertex_count() << " lists, "
              << graph.list_entries() << " entries\n";

    print_lookup(graph, 1, 3);
    print_lookup(graph, 0, 3);

    const Graph::BfsResult bfs = graph.bfs(0);
    print_sequence("BFS from 0:", bfs.order);
    print_sequence("BFS distances from 0:", bfs.distance);
    print_sequence("DFS from 0:", graph.dfs(0));

    std::cout << "components: " << graph.components() << '\n';
    return EXIT_SUCCESS;
}
