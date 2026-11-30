Environment: Linux 6.18.44-fc-v880, Ubuntu 24.04.5 LTS
g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
Ubuntu clang version 18.1.3 (1ubuntu1)
Build and CTest, g++ C++17                       PASS
Build and CTest, g++ C++20                       PASS
Build and CTest, clang++ C++17                   PASS
Build and CTest, clang++ C++20                   PASS
AddressSanitizer + UBSan (g++), CTest            PASS
Valgrind, test suite                             PASS
Deliberate mistakes caught (tests/mutations.py)  PASS

kmeans_bench (g++, Release):
C++ (50 runs): 21 iterations, inertia 873910.3355
best 10.61 ms, median 10.77 ms, 0.513 ms per iteration
