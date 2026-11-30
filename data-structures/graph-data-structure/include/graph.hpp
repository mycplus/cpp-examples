// graph.hpp - Graph: a simple undirected, unweighted graph over int vertex ids
// 0 to V - 1, stored in both representations at once. The adjacency matrix is a
// std::vector<std::vector<unsigned char>> of V rows of V cells, one byte per
// cell; the adjacency list is a std::vector<std::vector<int>> of V rows that
// hold the neighbours of each vertex in ascending id order. add_edge() ignores
// an out of range id, a self-loop and a duplicate edge, and reports whether the
// edge was added, so no contract method throws. bfs() returns the visit order
// and the distances from the source; dfs() returns the iterative preorder that
// matches the recursive preorder with neighbours in ascending id order. Both
// traversals walk the adjacency lists, which cost O(V + E) entries instead of
// the matrix's O(V^2) cells. The vectors own their storage, so the destructor
// only has to free them.
#ifndef MYCPLUS_GRAPH_HPP
#define MYCPLUS_GRAPH_HPP

#include <algorithm>
#include <cstddef>
#include <queue>
#include <vector>

class Graph {
public:
    // The visit order of bfs() and the distance of every vertex from the source.
    // A distance of -1 means the vertex is not reachable from the source.
    struct BfsResult {
        std::vector<int> order;
        std::vector<int> distance;
    };

    // An empty graph with vertex ids 0 to vertices - 1 and both representations
    // ready. A negative count is treated as 0, so no input throws.
    explicit Graph(int vertices);

    // Adds the undirected edge u-v once and returns true, or returns false and
    // changes nothing for an out of range id, a self-loop (u == v) or an edge
    // that is already present.
    bool add_edge(int u, int v);

    // The matrix lookup, matrix[u][v]. False for an out of range id.
    [[nodiscard]] bool has_edge(int u, int v) const;

    // The list lookup, a linear search of the row of u. False for an out of
    // range id. The two lookups must agree; the demo reads both.
    [[nodiscard]] bool has_edge_in_list(int u, int v) const;

    // Breadth-first visit from source: every reachable vertex once, in order of
    // increasing distance, with the neighbours of a vertex taken in ascending id
    // order. A vertex is marked when it is enqueued, so its distance is the
    // parent distance plus one. An out of range source returns an empty order
    // and a distance of -1 for every vertex.
    [[nodiscard]] BfsResult bfs(int source) const;

    // Iterative depth-first preorder from source, equal to the recursive
    // preorder with neighbours in ascending id order: the neighbours of a
    // vertex are pushed on the explicit stack in reverse ascending order and a
    // vertex is marked when it is popped. An out of range source returns an
    // empty order.
    [[nodiscard]] std::vector<int> dfs(int source) const;

    // The iterative preorder over adjacency lists alone, for a graph too large
    // for the matrix. dfs() calls it with the graph's own list, and the
    // million-vertex test calls it with a list it builds itself, because a
    // dense matrix for a million vertices would need 10^12 bytes. Every id must
    // be in range for adjacency, and every row must be in ascending id order.
    [[nodiscard]] static std::vector<int> dfs_preorder(
        const std::vector<std::vector<int>>& adjacency, int source);

    // Number of connected components; an empty graph has none.
    [[nodiscard]] std::size_t components() const;

    // V and E.
    [[nodiscard]] std::size_t vertex_count() const noexcept { return vertex_count_; }
    [[nodiscard]] std::size_t edge_count() const noexcept { return edge_count_; }

    // Number of set cells in the adjacency matrix, 2 * E for a simple
    // undirected graph.
    [[nodiscard]] std::size_t matrix_ones() const;

    // Total entries across all adjacency lists, also 2 * E.
    [[nodiscard]] std::size_t list_entries() const;

private:
    // A vertex id is valid when it is 0 to vertex_count_ - 1.
    [[nodiscard]] bool valid_vertex(int vertex) const noexcept;

    // Inserts neighbour into the row of vertex and keeps the row ascending.
    void add_list_entry(int vertex, int neighbour);

    // The loop both dfs() and components() share: an explicit stack with the
    // neighbours pushed in reverse ascending id order, marked when popped. The
    // caller owns visited, so components() reuses one array across components.
    static void visit_preorder(const std::vector<std::vector<int>>& adjacency,
                               int source,
                               std::vector<unsigned char>& visited,
                               std::vector<int>& order);

    std::vector<std::vector<unsigned char>> matrix_;  // V rows of V cells
    std::vector<std::vector<int>> lists_;             // V rows of neighbours
    std::size_t vertex_count_ = 0;
    std::size_t edge_count_ = 0;
};

inline Graph::Graph(int vertices)
    : vertex_count_(vertices > 0 ? static_cast<std::size_t>(vertices) : 0)
{
    matrix_.resize(vertex_count_);
    for (std::vector<unsigned char>& row : matrix_)
        row.assign(vertex_count_, 0);
    lists_.resize(vertex_count_);
}

inline bool Graph::add_edge(int u, int v)
{
    if (!valid_vertex(u) || !valid_vertex(v) || u == v)
        return false;
    const std::size_t row = static_cast<std::size_t>(u);
    const std::size_t column = static_cast<std::size_t>(v);
    if (matrix_[row][column] != 0)
        return false;
    matrix_[row][column] = 1;
    matrix_[column][row] = 1;
    add_list_entry(u, v);
    add_list_entry(v, u);
    ++edge_count_;
    return true;
}

inline bool Graph::has_edge(int u, int v) const
{
    if (!valid_vertex(u) || !valid_vertex(v))
        return false;
    return matrix_[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] != 0;
}

inline bool Graph::has_edge_in_list(int u, int v) const
{
    if (!valid_vertex(u) || !valid_vertex(v))
        return false;
    const std::vector<int>& row = lists_[static_cast<std::size_t>(u)];
    return std::find(row.begin(), row.end(), v) != row.end();
}

inline Graph::BfsResult Graph::bfs(int source) const
{
    BfsResult result;
    result.distance.assign(vertex_count_, -1);
    if (!valid_vertex(source))
        return result;
    std::queue<int> pending;
    result.distance[static_cast<std::size_t>(source)] = 0;
    result.order.push_back(source);
    pending.push(source);
    while (!pending.empty()) {
        const int vertex = pending.front();
        pending.pop();
        const int distance =
            result.distance[static_cast<std::size_t>(vertex)] + 1;
        // The row is ascending, so the neighbours are enqueued in ascending id
        // order and the visit order of each distance level is ascending too.
        for (const int neighbour : lists_[static_cast<std::size_t>(vertex)]) {
            if (result.distance[static_cast<std::size_t>(neighbour)] != -1)
                continue;
            result.distance[static_cast<std::size_t>(neighbour)] = distance;
            result.order.push_back(neighbour);
            pending.push(neighbour);
        }
    }
    return result;
}

inline std::vector<int> Graph::dfs(int source) const
{
    if (!valid_vertex(source))
        return std::vector<int>();
    return dfs_preorder(lists_, source);
}

inline std::vector<int> Graph::dfs_preorder(
    const std::vector<std::vector<int>>& adjacency, int source)
{
    std::vector<int> order;
    if (source < 0 || static_cast<std::size_t>(source) >= adjacency.size())
        return order;
    std::vector<unsigned char> visited(adjacency.size(), 0);
    visit_preorder(adjacency, source, visited, order);
    return order;
}

inline std::size_t Graph::components() const
{
    std::vector<unsigned char> visited(vertex_count_, 0);
    std::vector<int> order;
    std::size_t count = 0;
    for (std::size_t start = 0; start < vertex_count_; ++start) {
        if (visited[start] != 0)
            continue;
        ++count;
        order.clear();
        visit_preorder(lists_, static_cast<int>(start), visited, order);
    }
    return count;
}

inline std::size_t Graph::matrix_ones() const
{
    std::size_t ones = 0;
    for (const std::vector<unsigned char>& row : matrix_)
        for (const unsigned char cell : row)
            if (cell != 0)
                ++ones;
    return ones;
}

inline std::size_t Graph::list_entries() const
{
    std::size_t entries = 0;
    for (const std::vector<int>& row : lists_)
        entries += row.size();
    return entries;
}

inline bool Graph::valid_vertex(int vertex) const noexcept
{
    return vertex >= 0 && static_cast<std::size_t>(vertex) < vertex_count_;
}

inline void Graph::add_list_entry(int vertex, int neighbour)
{
    std::vector<int>& row = lists_[static_cast<std::size_t>(vertex)];
    row.insert(std::lower_bound(row.begin(), row.end(), neighbour), neighbour);
}

inline void Graph::visit_preorder(
    const std::vector<std::vector<int>>& adjacency,
    int source,
    std::vector<unsigned char>& visited,
    std::vector<int>& order)
{
    std::vector<int> stack;
    stack.push_back(source);
    while (!stack.empty()) {
        const int vertex = stack.back();
        stack.pop_back();
        if (visited[static_cast<std::size_t>(vertex)] != 0)
            continue;
        visited[static_cast<std::size_t>(vertex)] = 1;
        order.push_back(vertex);
        // Reverse iteration puts the smallest neighbour on top of the stack, so
        // it is popped first and the preorder matches the recursive preorder.
        const std::vector<int>& row = adjacency[static_cast<std::size_t>(vertex)];
        for (auto it = row.rbegin(); it != row.rend(); ++it) {
            if (visited[static_cast<std::size_t>(*it)] == 0)
                stack.push_back(*it);
        }
    }
}

#endif
