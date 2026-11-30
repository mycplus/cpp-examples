// kmeans_digits.cpp - runs Lloyd's algorithm on the digits training rows from
// the ten starting centres the Python version wrote, and prints a report that
// must match the Python program's output line for line.
//
// Usage: kmeans_digits <digits_train.csv> <digits_start.csv>
#include "kmeans.hpp"

#include <cstdio>
#include <exception>

int main(int argc, char** argv)
{
    if (argc != 3) {
        std::fprintf(stderr, "usage: %s digits_train.csv digits_start.csv\n", argv[0]);
        return 2;
    }
    try {
        const km::Matrix X = km::read_csv(argv[1]);
        const km::Matrix start = km::read_csv(argv[2]);
        const km::Result r = km::lloyd(X, start);
        std::printf("rows %zu, features %zu, k %zu\n", X.rows, X.cols, start.rows);
        std::printf("iterations %d\n", r.n_iter);
        std::printf("inertia %.4f\n", r.inertia);
        std::vector<int> sizes(start.rows, 0);
        for (int label : r.labels) ++sizes[static_cast<std::size_t>(label)];
        std::printf("cluster sizes");
        for (int s : sizes) std::printf(" %d", s);
        std::printf("\nfirst 40 labels ");
        for (std::size_t i = 0; i < 40; ++i) std::printf("%d", r.labels[i]);
        std::printf("\ncentre 0, first 8 pixels");
        for (std::size_t j = 0; j < 8; ++j) std::printf(" %.4f", r.centers.row(0)[j]);
        std::printf("\n");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return 0;
}
