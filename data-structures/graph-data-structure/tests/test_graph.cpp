// test_graph.cpp - tests for graph.hpp: the article's seven-vertex graph and its
// exact traversal contract, a differential run of 100,000 random add, lookup and
// count operations against a plain matrix and list model, BFS orders and
// distances against a level-by-level reference over the model, DFS orders
// against a recursive reference on 1,000 random small graphs, connected
// components against a union-find model, empty, one-vertex, disconnected and
// isolated graphs, invalid ids, ignored self-loops and duplicates, a
// 2,000-vertex path through the class and the iterative DFS on a
// 1,000,000-vertex path.
// Build: g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/test_graph.cpp -o test_graph
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

#include "graph.hpp"

namespace {

int failures = 0;

void check(bool ok, const char* expr, int line)
{
    if (!ok) {
        std::cerr << __FILE__ << ':' << line << ": CHECK failed: " << expr << '\n';
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

std::uint64_t rng_state = 88172645463325252ULL;

std::uint64_t next_rand()
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

// An inclusive range, used for vertex ids, sources and edge counts.
int random_int(int low, int high)
{
    const std::uint64_t span = static_cast<std::uint64_t>(high - low) + 1;
    return low + static_cast<int>(next_rand() % span);
}

// A plain model of the graph: a byte matrix and ascending adjacency rows, built
// without any code from graph.hpp, so a bug in the class cannot hide in the
// model. Its ids are assumed valid, which is what the random tests generate.
struct Model {
    std::vector<std::vector<unsigned char>> matrix;
    std::vector<std::vector<int>> lists;
    std::size_t edges = 0;

    explicit Model(int vertices)
        : matrix(static_cast<std::size_t>(vertices),
                 std::vector<unsigned char>(static_cast<std::size_t>(vertices), 0)),
          lists(static_cast<std::size_t>(vertices))
    {
    }

    bool add_edge(int u, int v)
    {
        if (u == v)
            return false;
        const std::size_t row = static_cast<std::size_t>(u);
        const std::size_t column = static_cast<std::size_t>(v);
        if (matrix[row][column] != 0)
            return false;
        matrix[row][column] = 1;
        matrix[column][row] = 1;
        lists[row].push_back(v);
        lists[column].push_back(u);
        std::sort(lists[row].begin(), lists[row].end());
        std::sort(lists[column].begin(), lists[column].end());
        ++edges;
        return true;
    }

    bool has(int u, int v) const
    {
        return matrix[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] != 0;
    }
};

// The reference breadth-first order, level by level, finding the neighbours by
// scanning the model's matrix in ascending id order. It shares no queue loop
// with Graph::bfs, which walks the adjacency lists.
std::vector<int> reference_bfs_order(const Model& model, int source)
{
    const std::size_t count = model.lists.size();
    std::vector<unsigned char> seen(count, 0);
    std::vector<int> order;
    order.push_back(source);
    seen[static_cast<std::size_t>(source)] = 1;
    std::size_t processed = 0;
    while (processed < order.size()) {
        const std::size_t level_end = order.size();
        while (processed < level_end) {
            const std::size_t vertex = static_cast<std::size_t>(order[processed]);
            ++processed;
            for (std::size_t candidate = 0; candidate < count; ++candidate) {
                if (model.matrix[vertex][candidate] != 0 && seen[candidate] == 0) {
                    seen[candidate] = 1;
                    order.push_back(static_cast<int>(candidate));
                }
            }
        }
    }
    return order;
}

// The reference distances: a frontier walk over the model's matrix.
std::vector<int> reference_bfs_distances(const Model& model, int source)
{
    const std::size_t count = model.lists.size();
    std::vector<int> distance(count, -1);
    distance[static_cast<std::size_t>(source)] = 0;
    std::vector<int> frontier;
    frontier.push_back(source);
    int level = 0;
    while (!frontier.empty()) {
        std::vector<int> next;
        for (const int vertex : frontier) {
            for (std::size_t candidate = 0; candidate < count; ++candidate) {
                if (model.matrix[static_cast<std::size_t>(vertex)][candidate] != 0 &&
                    distance[candidate] == -1) {
                    distance[candidate] = level + 1;
                    next.push_back(static_cast<int>(candidate));
                }
            }
        }
        ++level;
        frontier = next;
    }
    return distance;
}

void reference_dfs_visit(const Model& model,
                         int vertex,
                         std::vector<unsigned char>& visited,
                         std::vector<int>& order)
{
    visited[static_cast<std::size_t>(vertex)] = 1;
    order.push_back(vertex);
    for (const int neighbour : model.lists[static_cast<std::size_t>(vertex)])
        if (visited[static_cast<std::size_t>(neighbour)] == 0)
            reference_dfs_visit(model, neighbour, visited, order);
}

// The recursive preorder with ascending neighbours, the order the iterative DFS
// has to match.
std::vector<int> reference_dfs(const Model& model, int source)
{
    std::vector<unsigned char> visited(model.lists.size(), 0);
    std::vector<int> order;
    reference_dfs_visit(model, source, visited, order);
    return order;
}

// Union-find, the independent model for the component count.
class UnionFind {
public:
    explicit UnionFind(int count)
        : parent_(static_cast<std::size_t>(count)),
          sizes_(static_cast<std::size_t>(count), 1),
          components_(static_cast<std::size_t>(count))
    {
        for (std::size_t i = 0; i < parent_.size(); ++i)
            parent_[i] = static_cast<int>(i);
    }

    int find(int vertex)
    {
        int root = vertex;
        while (parent_[static_cast<std::size_t>(root)] != root)
            root = parent_[static_cast<std::size_t>(root)];
        // Path compression: point every vertex on the walk at the root.
        while (parent_[static_cast<std::size_t>(vertex)] != root) {
            const int next = parent_[static_cast<std::size_t>(vertex)];
            parent_[static_cast<std::size_t>(vertex)] = root;
            vertex = next;
        }
        return root;
    }

    void unite(int a, int b)
    {
        int root_a = find(a);
        int root_b = find(b);
        if (root_a == root_b)
            return;
        if (sizes_[static_cast<std::size_t>(root_a)] <
            sizes_[static_cast<std::size_t>(root_b)]) {
            std::swap(root_a, root_b);
        }
        parent_[static_cast<std::size_t>(root_b)] = root_a;
        sizes_[static_cast<std::size_t>(root_a)] +=
            sizes_[static_cast<std::size_t>(root_b)];
        --components_;
    }

    std::size_t components() const { return components_; }

private:
    std::vector<int> parent_;
    std::vector<int> sizes_;
    std::size_t components_;
};

// Adds random edges to a graph and its model and checks that the two agree on
// which of the attempts were new edges.
void build_random_pair(int vertices, int attempts, Graph* graph, Model* model)
{
    for (int i = 0; i < attempts; ++i) {
        const int u = random_int(0, vertices - 1);
        const int v = random_int(0, vertices - 1);
        CHECK(graph->add_edge(u, v) == model->add_edge(u, v));
    }
}

// Every pair of ids, matrix lookup against list search against the model.
void check_all_pairs(const Graph& graph, const Model& model, int vertices)
{
    for (int u = 0; u < vertices; ++u) {
        for (int v = 0; v < vertices; ++v) {
            const bool expected = model.has(u, v);
            CHECK(graph.has_edge(u, v) == expected);
            CHECK(graph.has_edge_in_list(u, v) == expected);
        }
    }
}

void test_demo_graph()
{
    // The graph of the article: 7 vertices, the nine edges of the demo.
    Graph graph(7);
    CHECK(graph.add_edge(0, 1));
    CHECK(graph.add_edge(0, 2));
    CHECK(graph.add_edge(1, 3));
    CHECK(graph.add_edge(1, 4));
    CHECK(graph.add_edge(2, 5));
    CHECK(graph.add_edge(3, 6));
    CHECK(graph.add_edge(4, 6));
    CHECK(graph.add_edge(5, 6));
    CHECK(graph.add_edge(2, 4));

    CHECK(graph.vertex_count() == 7);
    CHECK(graph.edge_count() == 9);
    CHECK(graph.matrix_ones() == 18);
    CHECK(graph.list_entries() == 18);
    CHECK(graph.has_edge(1, 3));
    CHECK(graph.has_edge_in_list(1, 3));
    CHECK(!graph.has_edge(0, 3));
    CHECK(!graph.has_edge_in_list(0, 3));
    for (int u = 0; u < 7; ++u)
        for (int v = 0; v < 7; ++v)
            CHECK(graph.has_edge(u, v) == graph.has_edge_in_list(u, v));

    // The contract: BFS visits by increasing distance with ascending neighbours,
    // DFS matches the recursive preorder with ascending neighbours.
    const Graph::BfsResult bfs = graph.bfs(0);
    CHECK(bfs.order == std::vector<int>({0, 1, 2, 3, 4, 5, 6}));
    CHECK(bfs.distance == std::vector<int>({0, 1, 1, 2, 2, 2, 3}));
    CHECK(graph.dfs(0) == std::vector<int>({0, 1, 3, 6, 4, 2, 5}));
    CHECK(graph.components() == 1);
}

void test_empty_graph()
{
    Graph empty(0);
    CHECK(empty.vertex_count() == 0);
    CHECK(empty.edge_count() == 0);
    CHECK(empty.matrix_ones() == 0);
    CHECK(empty.list_entries() == 0);
    CHECK(empty.components() == 0);
    CHECK(empty.dfs(0).empty());
    const Graph::BfsResult bfs = empty.bfs(0);
    CHECK(bfs.order.empty());
    CHECK(bfs.distance.empty());
    CHECK(!empty.has_edge(0, 0));
    CHECK(!empty.has_edge_in_list(0, 0));
    CHECK(!empty.add_edge(0, 1));

    // A negative count is treated as an empty graph instead of failing.
    Graph negative(-5);
    CHECK(negative.vertex_count() == 0);
    CHECK(negative.components() == 0);
    CHECK(negative.dfs(0).empty());
}

void test_one_vertex()
{
    Graph graph(1);
    CHECK(graph.vertex_count() == 1);
    CHECK(graph.edge_count() == 0);
    CHECK(graph.matrix_ones() == 0);
    CHECK(graph.list_entries() == 0);
    CHECK(graph.components() == 1);
    // A self-loop is an input error and is ignored.
    CHECK(!graph.add_edge(0, 0));
    CHECK(!graph.has_edge(0, 0));
    CHECK(!graph.has_edge_in_list(0, 0));
    CHECK(graph.edge_count() == 0);
    CHECK(graph.dfs(0) == std::vector<int>({0}));
    const Graph::BfsResult bfs = graph.bfs(0);
    CHECK(bfs.order == std::vector<int>({0}));
    CHECK(bfs.distance == std::vector<int>({0}));
}

void test_disconnected_and_isolated()
{
    Graph graph(6);
    CHECK(graph.add_edge(0, 1));
    CHECK(graph.add_edge(1, 2));
    CHECK(graph.add_edge(3, 4));
    CHECK(graph.vertex_count() == 6);
    CHECK(graph.edge_count() == 3);
    CHECK(graph.matrix_ones() == 6);
    CHECK(graph.list_entries() == 6);
    // Three components: {0, 1, 2}, {3, 4} and the isolated {5}.
    CHECK(graph.components() == 3);

    // The unreachable vertices report distance -1 and are left out of the order.
    const Graph::BfsResult from_0 = graph.bfs(0);
    CHECK(from_0.order == std::vector<int>({0, 1, 2}));
    CHECK(from_0.distance == std::vector<int>({0, 1, 2, -1, -1, -1}));
    CHECK(graph.dfs(0) == std::vector<int>({0, 1, 2}));

    // Vertex 5 is isolated: a component of its own.
    const Graph::BfsResult from_5 = graph.bfs(5);
    CHECK(from_5.order == std::vector<int>({5}));
    CHECK(from_5.distance == std::vector<int>({-1, -1, -1, -1, -1, 0}));
    CHECK(graph.dfs(5) == std::vector<int>({5}));
    CHECK(graph.dfs(3) == std::vector<int>({3, 4}));

    // Four isolated vertices are four components of one vertex each.
    Graph isolated(4);
    CHECK(isolated.components() == 4);
    for (int vertex = 0; vertex < 4; ++vertex) {
        const Graph::BfsResult result = isolated.bfs(vertex);
        CHECK(result.order == std::vector<int>({vertex}));
        CHECK(result.distance[static_cast<std::size_t>(vertex)] == 0);
        CHECK(isolated.dfs(vertex) == std::vector<int>({vertex}));
    }
}

void test_invalid_ids()
{
    Graph graph(3);
    CHECK(graph.add_edge(0, 1));
    // Out of range ids are ignored by every method instead of throwing.
    CHECK(!graph.add_edge(-1, 0));
    CHECK(!graph.add_edge(0, 3));
    CHECK(!graph.add_edge(-1, 3));
    CHECK(!graph.has_edge(-1, 0));
    CHECK(!graph.has_edge(0, 3));
    CHECK(!graph.has_edge_in_list(-1, 0));
    CHECK(!graph.has_edge_in_list(0, 3));
    CHECK(graph.edge_count() == 1);
    CHECK(graph.matrix_ones() == 2);
    CHECK(graph.list_entries() == 2);
    CHECK(graph.dfs(-1).empty());
    CHECK(graph.dfs(3).empty());
    CHECK(Graph::dfs_preorder(std::vector<std::vector<int>>(), 0).empty());

    const Graph::BfsResult bad = graph.bfs(5);
    CHECK(bad.order.empty());
    CHECK(bad.distance == std::vector<int>({-1, -1, -1}));
    // A valid source starts at distance 0 and reaches 0 through the edge.
    const Graph::BfsResult valid = graph.bfs(1);
    CHECK(valid.order == std::vector<int>({1, 0}));
    CHECK(valid.distance == std::vector<int>({1, 0, -1}));
}

void test_duplicate_and_self_loop()
{
    Graph graph(4);
    CHECK(graph.add_edge(0, 1));
    // A duplicate is ignored, in either direction, and so is a self-loop.
    CHECK(!graph.add_edge(0, 1));
    CHECK(!graph.add_edge(1, 0));
    CHECK(!graph.add_edge(2, 2));
    CHECK(!graph.add_edge(3, 3));
    CHECK(graph.edge_count() == 1);
    CHECK(graph.matrix_ones() == 2);
    CHECK(graph.list_entries() == 2);
    CHECK(!graph.has_edge(2, 2));
    CHECK(!graph.has_edge_in_list(2, 2));
    // The edge is present in both directions in both representations.
    CHECK(graph.has_edge(0, 1));
    CHECK(graph.has_edge(1, 0));
    CHECK(graph.has_edge_in_list(0, 1));
    CHECK(graph.has_edge_in_list(1, 0));
    // Three components: {0, 1}, {2} and {3}.
    CHECK(graph.components() == 3);
}

void test_insertion_order_independent()
{
    // The demo graph again, with the same nine edges added in another order. The
    // rows stay ascending, so the traversal order does not depend on the order
    // in which the edges arrived.
    Graph graph(7);
    const std::vector<std::pair<int, int>> edges = {
        {2, 4}, {5, 6}, {4, 6}, {3, 6}, {2, 5},
        {1, 4}, {1, 3}, {0, 2}, {0, 1},
    };
    for (const std::pair<int, int>& edge : edges)
        CHECK(graph.add_edge(edge.first, edge.second));

    CHECK(graph.edge_count() == 9);
    CHECK(graph.matrix_ones() == 18);
    CHECK(graph.list_entries() == 18);
    const Graph::BfsResult bfs = graph.bfs(0);
    CHECK(bfs.order == std::vector<int>({0, 1, 2, 3, 4, 5, 6}));
    CHECK(bfs.distance == std::vector<int>({0, 1, 1, 2, 2, 2, 3}));
    CHECK(graph.dfs(0) == std::vector<int>({0, 1, 3, 6, 4, 2, 5}));

    // A second source, for the same reason: level 1 is ascending 3, 4, 5.
    const Graph::BfsResult from_6 = graph.bfs(6);
    CHECK(from_6.order == std::vector<int>({6, 3, 4, 5, 1, 2, 0}));
    CHECK(from_6.distance == std::vector<int>({3, 2, 2, 1, 1, 1, 0}));
    CHECK(graph.dfs(6) == std::vector<int>({6, 3, 1, 0, 2, 4, 5}));
}

void test_random_membership()
{
    constexpr int kVertices = 40;
    constexpr int kOperations = 100000;
    Graph graph(kVertices);
    Model model(kVertices);

    for (int operation = 0; operation < kOperations; ++operation) {
        switch (next_rand() % 10) {
        case 0:
        case 1:
        case 2:
        case 3: {
            // Add: a self-loop of a duplicate is refused by both.
            const int u = random_int(0, kVertices - 1);
            const int v = random_int(0, kVertices - 1);
            CHECK(graph.add_edge(u, v) == model.add_edge(u, v));
            break;
        }
        case 4:
        case 5:
        case 6: {
            // Lookup, including ids outside the graph, which must answer false.
            const int u = random_int(-1, kVertices);
            const int v = random_int(-1, kVertices);
            const bool expected = u >= 0 && u < kVertices && v >= 0 && v < kVertices &&
                                  model.has(u, v);
            CHECK(graph.has_edge(u, v) == expected);
            CHECK(graph.has_edge_in_list(u, v) == expected);
            break;
        }
        default: {
            // Counts: every edge sets two matrix cells and two list entries.
            CHECK(graph.edge_count() == model.edges);
            CHECK(graph.matrix_ones() == 2 * model.edges);
            CHECK(graph.list_entries() == 2 * model.edges);
            break;
        }
        }
        if (operation % 1000 == 0) {
            CHECK(graph.vertex_count() == static_cast<std::size_t>(kVertices));
            CHECK(graph.edge_count() == model.edges);
            check_all_pairs(graph, model, kVertices);
        }
    }
    CHECK(graph.edge_count() == model.edges);
    CHECK(graph.matrix_ones() == 2 * model.edges);
    CHECK(graph.list_entries() == 2 * model.edges);
    check_all_pairs(graph, model, kVertices);
}

void test_bfs_reference()
{
    // 300 random graphs on 1 to 25 vertices, every source checked against the
    // level-by-level reference over the model.
    for (int trial = 0; trial < 300; ++trial) {
        const int vertices = random_int(1, 25);
        Graph graph(vertices);
        Model model(vertices);
        const int pairs = vertices * (vertices - 1) / 2;
        build_random_pair(vertices, random_int(0, pairs), &graph, &model);
        CHECK(graph.edge_count() == model.edges);
        for (int source = 0; source < vertices; ++source) {
            const Graph::BfsResult actual = graph.bfs(source);
            CHECK(actual.order == reference_bfs_order(model, source));
            CHECK(actual.distance == reference_bfs_distances(model, source));
        }
    }
}

void test_dfs_reference()
{
    // 1,000 random small graphs, every source: the iterative preorder must equal
    // the recursive preorder with the same ascending neighbours.
    for (int trial = 0; trial < 1000; ++trial) {
        const int vertices = random_int(1, 12);
        Graph graph(vertices);
        Model model(vertices);
        const int pairs = vertices * (vertices - 1) / 2;
        build_random_pair(vertices, random_int(0, pairs), &graph, &model);
        for (int source = 0; source < vertices; ++source)
            CHECK(graph.dfs(source) == reference_dfs(model, source));
    }
}

void test_components_union_find()
{
    // 300 random graphs on 1 to 40 vertices against a union-find model.
    for (int trial = 0; trial < 300; ++trial) {
        const int vertices = random_int(1, 40);
        Graph graph(vertices);
        Model model(vertices);
        UnionFind sets(vertices);
        const int attempts = random_int(0, vertices * 2);
        for (int i = 0; i < attempts; ++i) {
            const int u = random_int(0, vertices - 1);
            const int v = random_int(0, vertices - 1);
            const bool added = graph.add_edge(u, v);
            CHECK(added == model.add_edge(u, v));
            if (added)
                sets.unite(u, v);
        }
        CHECK(graph.components() == sets.components());
    }

    // Hand-made shapes: one component, two components, isolated vertices.
    Graph two_components(5);
    CHECK(two_components.add_edge(0, 1));
    CHECK(two_components.add_edge(1, 2));
    CHECK(two_components.add_edge(3, 4));
    CHECK(two_components.components() == 2);
    Graph no_edges(8);
    CHECK(no_edges.components() == 8);
    Graph complete(6);
    for (int u = 0; u < 6; ++u)
        for (int v = u + 1; v < 6; ++v)
            CHECK(complete.add_edge(u, v));
    CHECK(complete.components() == 1);
    CHECK(complete.edge_count() == 15);
    CHECK(complete.matrix_ones() == 30);
    CHECK(complete.list_entries() == 30);
}

void test_path_graphs()
{
    // A 2,000-vertex path through the class: the matrix takes 4 MB, small enough
    // to allocate, and both traversal orders match the references.
    constexpr int kVertices = 2000;
    Graph graph(kVertices);
    Model model(kVertices);
    for (int vertex = 0; vertex + 1 < kVertices; ++vertex) {
        CHECK(graph.add_edge(vertex, vertex + 1));
        CHECK(model.add_edge(vertex, vertex + 1));
    }
    CHECK(graph.edge_count() == static_cast<std::size_t>(kVertices - 1));
    CHECK(graph.matrix_ones() == static_cast<std::size_t>(2 * (kVertices - 1)));
    CHECK(graph.list_entries() == static_cast<std::size_t>(2 * (kVertices - 1)));

    const std::vector<int> order = graph.dfs(0);
    CHECK(order.size() == static_cast<std::size_t>(kVertices));
    bool ascending = order.size() == static_cast<std::size_t>(kVertices);
    for (std::size_t i = 0; ascending && i < order.size(); ++i)
        if (order[i] != static_cast<int>(i))
            ascending = false;
    CHECK(ascending);
    CHECK(order == reference_dfs(model, 0));

    const Graph::BfsResult bfs = graph.bfs(0);
    CHECK(bfs.order == reference_bfs_order(model, 0));
    CHECK(bfs.distance == reference_bfs_distances(model, 0));
    CHECK(bfs.distance.front() == 0);
    CHECK(bfs.distance.back() == kVertices - 1);
    CHECK(graph.components() == 1);
}

void test_million_vertex_path()
{
    // A dense matrix for a million vertices would need 10^12 bytes, so this test
    // builds the adjacency list directly and calls the function that Graph::dfs
    // delegates to. The recursion the article warns about would need a million
    // frames; the explicit stack handles the same path in a few entries because
    // a path has one unvisited neighbour per vertex.
    constexpr int kVertices = 1000000;
    std::vector<std::vector<int>> adjacency(static_cast<std::size_t>(kVertices));
    for (int vertex = 0; vertex < kVertices; ++vertex) {
        std::vector<int>& row = adjacency[static_cast<std::size_t>(vertex)];
        row.reserve(2);
        if (vertex > 0)
            row.push_back(vertex - 1);
        if (vertex + 1 < kVertices)
            row.push_back(vertex + 1);
    }

    const std::vector<int> order = Graph::dfs_preorder(adjacency, 0);
    CHECK(order.size() == static_cast<std::size_t>(kVertices));
    bool ascending = order.size() == static_cast<std::size_t>(kVertices);
    for (std::size_t i = 0; ascending && i < order.size(); ++i)
        if (order[i] != static_cast<int>(i))
            ascending = false;
    CHECK(ascending);
    CHECK(!order.empty());
    CHECK(order.back() == kVertices - 1);
}

}  // namespace

int main()
{
    test_demo_graph();
    test_empty_graph();
    test_one_vertex();
    test_disconnected_and_isolated();
    test_invalid_ids();
    test_duplicate_and_self_loop();
    test_insertion_order_independent();
    test_random_membership();
    test_bfs_reference();
    test_dfs_reference();
    test_components_union_find();
    test_path_graphs();
    test_million_vertex_path();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "graph: all tests passed\n";
    return EXIT_SUCCESS;
}
