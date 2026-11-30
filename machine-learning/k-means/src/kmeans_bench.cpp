// kmeans_bench.cpp - times Lloyd's algorithm on the digits training rows from
// the shared starting centres: the same work as benchmark.py in the Python
// folder. One thread, best and median of the repeats.
//
// Usage: kmeans_bench <digits_train.csv> <digits_start.csv> [repeats]
#include "kmeans.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s digits_train.csv digits_start.csv [repeats]\n", argv[0]);
        return 2;
    }
    try {
        const km::Matrix X = km::read_csv(argv[1]);
        const km::Matrix start = km::read_csv(argv[2]);
        const int repeats = argc > 3 ? std::max(1, std::atoi(argv[3])) : 50;
        std::vector<double> ms;
        km::Result r;
        for (int i = 0; i < repeats; ++i) {
            const auto t0 = std::chrono::steady_clock::now();
            r = km::lloyd(X, start);
            const auto t1 = std::chrono::steady_clock::now();
            ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        std::sort(ms.begin(), ms.end());
        std::printf("C++ (%d runs): %d iterations, inertia %.4f\n", repeats, r.n_iter, r.inertia);
        std::printf("best %.2f ms, median %.2f ms, %.3f ms per iteration\n", ms.front(),
                    ms[ms.size() / 2], ms[ms.size() / 2] / r.n_iter);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return 0;
}
