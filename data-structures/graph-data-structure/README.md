# Graph Data Structure in C++

[![graph-data-structure](https://github.com/mycplus/cpp-examples/actions/workflows/graph-data-structure.yml/badge.svg)](https://github.com/mycplus/cpp-examples/actions/workflows/graph-data-structure.yml)

Companion code for [Graph Data Structure: Adjacency Matrix and Adjacency List, BFS and DFS in C, C++, Java, Python and C#](https://www.mycplus.com/computer-science/data-structures/graph-data-structure/) on MYCPLUS.

This article owns the graph representations and the two traversals: the adjacency matrix, the adjacency list, breadth-first search with distances in an unweighted graph, iterative depth-first search whose preorder matches the recursive preorder, and connected components. The Algorithms category's Shortest Path article owns Dijkstra and the weighted-path material, and Kruskal's algorithm owns the spanning-tree and union-find material, so this directory mentions both and does not teach them.

| File | What it is |
| --- | --- |
| `include/graph.hpp` | `Graph`: a simple undirected, unweighted graph over vertex ids 0 to V - 1, with a `std::vector<std::vector<unsigned char>>` adjacency matrix of V rows of V cells and a `std::vector<std::vector<int>>` adjacency list of V ascending rows; `add_edge`, `has_edge`, `has_edge_in_list`, `bfs`, `dfs`, `components`, `vertex_count`, `edge_count`, `matrix_ones`, `list_entries`, and the static `dfs_preorder` that `dfs` uses and the million-vertex test calls |
| `src/graph_demo.cpp` | The article's `ordered` demo |
| `pitfalls/dangling_list_pointer.cpp` | A reference into a `std::vector<std::vector<int>>` row is kept while the outer vector grows, so the read is a heap-use-after-free. **Do not copy it.** |
| `tests/` | The demo and its exact traversal contract, a 100,000-operation differential run against a model, BFS and DFS against reference implementations, components against union-find, the edge cases, a 2,000-vertex path through the class, the 1,000,000-vertex path through the iterative DFS, and the expected output of the demo |

`add_edge` writes both directions of the matrix and inserts the neighbour into each row at its sorted position, so the rows are ascending by construction and `bfs` and `dfs` never sort anything to get the contract's order. A self-loop, a duplicate edge in either direction and an id outside 0 to V - 1 are input errors: `add_edge` reports false and changes nothing, both lookups answer false, the constructor treats a negative vertex count as an empty graph, and no method throws. `has_edge` is the constant-time matrix cell and `has_edge_in_list` is the linear search of the row; the demo prints both for the same pair.

BFS marks a vertex when it is enqueued, records the parent distance plus one, and visits each level in ascending id order because every row is ascending. The result carries the visit order and a distance for every vertex, with -1 for a vertex in another component. `dfs` uses an explicit stack, pushes the neighbours of a vertex in reverse ascending order and marks a vertex when it is popped, which is what makes the iterative preorder equal to the recursive preorder; the tests compare the two on 1,000 random graphs. `components` runs the same loop once per unvisited vertex and shares one visited array, so it is O(V + E).

The matrix costs V * V bytes and the list costs O(V + E) entries, and the class keeps both. That ratio puts a practical cap on the matrix at a few thousand vertices: 5,000 vertices already take 25 MB of matrix, and a 1,000,000-vertex graph would need 10^12 bytes, which cannot be allocated. The matrix is intended for modest V, the adjacency list is the representation for large graphs, and the traversal code needs nothing else: `Graph::dfs_preorder` takes the list alone, so the 1,000,000-vertex test builds the list directly and calls it, and the DFS it runs is the same iterative DFS that `Graph::dfs` runs. This is the representation trade-off the article measures.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## What the build checks

- Compiles with g++ and clang++ under C++17 and C++20 with `-Wall -Wextra -pedantic -Werror`, and with MSVC under `/W4 /WX /permissive-`.
- `graph_demo` prints exactly the output shown in the article: 7 vertices and 9 edges, a 7 x 7 matrix with 18 ones, 7 lists with 18 entries, edge 1-3 present in both representations and edge 0-3 absent in both, the BFS order 0 1 2 3 4 5 6, the distances 0 1 1 2 2 2 3, the DFS order 0 1 3 6 4 2 5 and one component.
- `Graph` agrees with a plain matrix and list model over 100,000 random add, lookup and count operations. Every 1,000 operations every pair of ids is compared across the matrix, the list and the model, and `matrix_ones` and `list_entries` are checked against 2E.
- BFS order and distances match a level-by-level reference that scans the model's matrix, for every source of 300 random graphs. DFS order matches a recursive reference for every source of 1,000 random small graphs, disconnected sources included.
- Components matches a union-find model over 300 random graphs, and the empty graph, one vertex, four isolated vertices and a graph with two components are checked by hand.
- Invalid ids, self-loops and duplicate edges are ignored by `add_edge` and answer false in both lookups.
- The 2,000-vertex path through the class matches both references; the 1,000,000-vertex path through `dfs_preorder` visits every vertex in ascending order without recursion.
- The tests and the demo run clean under AddressSanitizer and UndefinedBehaviorSanitizer.
- `dangling_list_pointer` reports `AddressSanitizer: heap-use-after-free` when the reference is read after the growth; the workflow greps the error type.

There are no third-party dependencies. Vertex ids are `int` and every count is `std::size_t`.
