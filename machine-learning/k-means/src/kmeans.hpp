// kmeans.hpp - k-means clustering: Lloyd's algorithm and k-means++ seeding.
// Header-only, C++17, no dependencies. Mirrors kmeans.py in
// python-examples/machine-learning/k-means: same assignment rule (lowest
// index wins a tie), same empty-cluster rule and the same stopping rule.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace km {

// Row-major matrix of doubles.
struct Matrix {
    std::size_t rows = 0, cols = 0;
    std::vector<double> data;
    Matrix() = default;
    Matrix(std::size_t r, std::size_t c) : rows(r), cols(c), data(r * c, 0.0) {}
    double* row(std::size_t i) { return data.data() + i * cols; }
    const double* row(std::size_t i) const { return data.data() + i * cols; }
};

inline double squared_distance(const double* a, const double* b, std::size_t d)
{
    double s = 0.0;
    for (std::size_t j = 0; j < d; ++j) {
        const double t = a[j] - b[j];
        s += t * t;
    }
    return s;
}

struct Result {
    Matrix centers;
    std::vector<int> labels;
    double inertia = 0.0;
    int n_iter = 0;
    std::vector<double> history;  // inertia after each assignment step
};

// Nearest centre for every row; returns the squared distance to it.
inline void assign(const Matrix& X, const Matrix& C, std::vector<int>& labels,
                   std::vector<double>& d2min)
{
    for (std::size_t i = 0; i < X.rows; ++i) {
        double best = std::numeric_limits<double>::infinity();
        int arg = 0;
        for (std::size_t j = 0; j < C.rows; ++j) {
            const double d = squared_distance(X.row(i), C.row(j), X.cols);
            if (d < best) {  // strict: the lowest index wins a tie
                best = d;
                arg = static_cast<int>(j);
            }
        }
        labels[i] = arg;
        d2min[i] = best;
    }
}

// Cluster means. An empty cluster takes the row farthest from its centre, and
// that row leaves the cluster it was assigned to. A row is only taken from a
// cluster that keeps at least one other member, so a donation never empties a
// cluster and every cluster ends with at least one row.
inline Matrix update(const Matrix& X, const std::vector<int>& labels,
                     const std::vector<double>& d2min, std::size_t k)
{
    Matrix sums(k, X.cols);
    std::vector<std::size_t> counts(k, 0);
    for (std::size_t i = 0; i < X.rows; ++i) {
        const auto c = static_cast<std::size_t>(labels[i]);
        ++counts[c];
        double* s = sums.row(c);
        for (std::size_t j = 0; j < X.cols; ++j) s[j] += X.row(i)[j];
    }
    std::vector<std::size_t> far(X.rows);
    std::iota(far.begin(), far.end(), std::size_t{0});
    std::stable_sort(far.begin(), far.end(),
                     [&](std::size_t a, std::size_t b) { return d2min[a] > d2min[b]; });
    std::vector<std::size_t> owner(labels.begin(), labels.end());
    std::size_t position = 0;
    for (std::size_t c = 0; c < k; ++c) {
        if (counts[c] != 0) continue;
        while (counts[owner[far[position]]] <= 1) ++position;  // would empty its cluster
        const std::size_t row = far[position++];
        const std::size_t from = owner[row];
        for (std::size_t j = 0; j < X.cols; ++j) sums.row(from)[j] -= X.row(row)[j];
        --counts[from];
        std::copy(X.row(row), X.row(row) + X.cols, sums.row(c));
        counts[c] = 1;
        owner[row] = c;
    }
    for (std::size_t c = 0; c < k; ++c) {
        if (counts[c] == 0) continue;
        for (std::size_t j = 0; j < X.cols; ++j) sums.row(c)[j] /= static_cast<double>(counts[c]);
    }
    return sums;
}

inline double mean_variance(const Matrix& X)
{
    double total = 0.0;
    for (std::size_t j = 0; j < X.cols; ++j) {
        double mean = 0.0;
        for (std::size_t i = 0; i < X.rows; ++i) mean += X.row(i)[j];
        mean /= static_cast<double>(X.rows);
        double var = 0.0;
        for (std::size_t i = 0; i < X.rows; ++i) {
            const double t = X.row(i)[j] - mean;
            var += t * t;
        }
        total += var / static_cast<double>(X.rows);
    }
    return total / static_cast<double>(X.cols);
}

// Alternate the assignment and update steps until the total squared centre
// shift falls to tol times the mean feature variance (scikit-learn's rule).
// Unchanged labels give a shift of exactly zero.
inline Result lloyd(const Matrix& X, Matrix C, int max_iter = 300, double tol = 1e-4)
{
    if (X.rows == 0 || C.rows == 0 || C.rows > X.rows || C.cols != X.cols || max_iter < 1)
        throw std::invalid_argument("lloyd: shapes do not match");
    const double tol_abs = tol * mean_variance(X);
    Result r;
    r.labels.assign(X.rows, -1);
    std::vector<double> d2min(X.rows);
    int it = 1;
    for (;; ++it) {
        assign(X, C, r.labels, d2min);
        r.history.push_back(std::accumulate(d2min.begin(), d2min.end(), 0.0));
        Matrix next = update(X, r.labels, d2min, C.rows);
        double shift = 0.0;
        for (std::size_t i = 0; i < C.data.size(); ++i) {
            const double t = next.data[i] - C.data[i];
            shift += t * t;
        }
        C = std::move(next);
        if (shift <= tol_abs || it == max_iter) break;
    }
    assign(X, C, r.labels, d2min);  // the centres moved: assign once more
    r.inertia = std::accumulate(d2min.begin(), d2min.end(), 0.0);
    r.centers = std::move(C);
    r.n_iter = it;
    return r;
}

// splitmix64: a small generator whose output is the same on every compiler,
// unlike the std:: distributions.
struct SplitMix64 {
    std::uint64_t state;
    explicit SplitMix64(std::uint64_t seed) : state(seed) {}
    std::uint64_t next()
    {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    double uniform() { return static_cast<double>(next() >> 11) * 0x1.0p-53; }  // [0, 1)
};

// k-means++: the first centre is a uniform row, each later one a row drawn
// with probability proportional to its squared distance to the nearest centre.
inline Matrix kmeans_plusplus(const Matrix& X, std::size_t k, SplitMix64& rng)
{
    if (k == 0 || k > X.rows) throw std::invalid_argument("kmeans_plusplus: bad k");
    Matrix C(k, X.cols);
    const auto pick = [&](std::size_t c, std::size_t i) {
        std::copy(X.row(i), X.row(i) + X.cols, C.row(c));
    };
    pick(0, static_cast<std::size_t>(rng.uniform() * static_cast<double>(X.rows)));
    std::vector<double> d2(X.rows);
    for (std::size_t i = 0; i < X.rows; ++i) d2[i] = squared_distance(X.row(i), C.row(0), X.cols);
    for (std::size_t c = 1; c < k; ++c) {
        const double total = std::accumulate(d2.begin(), d2.end(), 0.0);
        std::size_t idx = X.rows - 1;
        if (total == 0.0) {
            idx = static_cast<std::size_t>(rng.uniform() * static_cast<double>(X.rows));
        } else {
            double target = rng.uniform() * total, run = 0.0;
            for (std::size_t i = 0; i < X.rows; ++i) {
                run += d2[i];
                if (target < run) {
                    idx = i;
                    break;
                }
            }
        }
        pick(c, idx);
        for (std::size_t i = 0; i < X.rows; ++i)
            d2[i] = std::min(d2[i], squared_distance(X.row(i), C.row(c), X.cols));
    }
    return C;
}

// Comma-separated numbers, one row per line, every row the same length.
inline Matrix read_csv(const std::string& path)
{
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    Matrix m;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string cell;
        std::size_t n = 0;
        while (std::getline(ss, cell, ',')) {
            std::size_t used = 0;
            double v = 0.0;
            try {
                v = std::stod(cell, &used);
            } catch (const std::exception&) {
                used = 0;
            }
            if (used == 0 || used != cell.size() || !std::isfinite(v))
                throw std::runtime_error(path + ": bad number '" + cell + "' on row " +
                                         std::to_string(m.rows + 1));
            m.data.push_back(v);
            ++n;
        }
        if (m.rows == 0) m.cols = n;
        if (n != m.cols)
            throw std::runtime_error(path + ": row " + std::to_string(m.rows + 1) +
                                     " has " + std::to_string(n) + " values, expected " +
                                     std::to_string(m.cols));
        ++m.rows;
    }
    if (m.rows == 0) throw std::runtime_error(path + ": no rows");
    return m;
}

}  // namespace km
