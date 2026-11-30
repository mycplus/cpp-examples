// test_kmeans.cpp - checks kmeans.hpp: the article's worked example, the
// tie rule, the empty-cluster rule, the stopping rule, inertia that never
// rises, k-means++ odds, and rejection of malformed input.
//
// Usage: test_kmeans <path to data/digits_train.csv>
#include "../src/kmeans.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& what, int line)
{
    if (!ok) {
        std::printf("FAILED line %d: %s\n", line, what.c_str());
        ++failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

bool near(double a, double b, double tol = 1e-12) { return std::fabs(a - b) <= tol; }

km::Matrix make(std::size_t rows, std::size_t cols, std::initializer_list<double> v)
{
    km::Matrix m(rows, cols);
    m.data.assign(v.begin(), v.end());
    return m;
}

const km::Matrix kPoints = make(6, 2, {1, 1, 2, 1, 1, 2, 4, 3, 5, 4, 4, 4});

void test_worked_example()
{
    const km::Matrix start = make(2, 2, {1, 1, 2, 1});
    const km::Result r = km::lloyd(kPoints, start);
    CHECK(r.n_iter == 3);
    CHECK(r.history.size() == 3 && near(r.history[0], 40.0) && near(r.history[1], 5.4375) &&
          near(r.history[2], 8.0 / 3.0));
    CHECK(near(r.centers.row(0)[0], 4.0 / 3.0) && near(r.centers.row(1)[1], 11.0 / 3.0));
    CHECK((r.labels == std::vector<int>{0, 0, 0, 1, 1, 1}));
}

void test_tie_goes_to_the_lower_index()
{
    const km::Matrix X = make(1, 1, {1});
    const km::Matrix C = make(2, 1, {0, 2});
    std::vector<int> labels(1);
    std::vector<double> d2(1);
    km::assign(X, C, labels, d2);
    CHECK(labels[0] == 0 && near(d2[0], 1.0));
}

void test_empty_cluster_takes_the_farthest_row()
{
    const km::Matrix X = make(4, 1, {0, 1, 2, 10});
    const km::Result r = km::lloyd(X, make(2, 1, {1, 100}), 1);
    CHECK(near(r.centers.row(0)[0], 1.0) && near(r.centers.row(1)[0], 10.0));
    CHECK((r.labels == std::vector<int>{0, 0, 0, 1}));
}

void test_relocation_never_empties_the_donor()
{
    // Rows 0 and 1 go to centre 0, row 2 to centre 2, centre 1 is empty. The
    // farthest row is the only member of cluster 2, so the next one is taken.
    const km::Matrix X = make(3, 1, {0, 1, 100});
    const km::Result r = km::lloyd(X, make(3, 1, {0, 0, 50}), 1);
    CHECK(near(r.centers.row(0)[0], 0.0) && near(r.centers.row(1)[0], 1.0) &&
          near(r.centers.row(2)[0], 100.0));
}

void test_stopped_early_labels_match_centres(const km::Matrix& X)
{
    km::SplitMix64 rng(3);
    const km::Result r = km::lloyd(X, km::kmeans_plusplus(X, 10, rng), 1);
    CHECK(r.n_iter == 1);
    const km::Result two = km::lloyd(X, r.centers, 2);
    CHECK(two.n_iter == 2 && two.history.size() == 2);
    std::vector<int> labels(X.rows);
    std::vector<double> d2(X.rows);
    km::assign(X, r.centers, labels, d2);
    CHECK(labels == r.labels);
}

void test_inertia_never_increases(const km::Matrix& X)
{
    for (std::uint64_t seed = 0; seed < 5; ++seed) {
        km::SplitMix64 rng(seed);
        const km::Result r = km::lloyd(X, km::kmeans_plusplus(X, 10, rng));
        for (std::size_t i = 1; i < r.history.size(); ++i)
            CHECK(r.history[i] <= r.history[i - 1] * (1 + 1e-12));
        CHECK(r.inertia <= r.history.back() * (1 + 1e-12));
        CHECK(r.n_iter >= 2 && r.n_iter < 300);
    }
}

void test_stopping_rule_ignores_the_units(const km::Matrix& X)
{
    for (std::uint64_t seed = 0; seed < 5; ++seed) {
        km::SplitMix64 rng(seed);
        const km::Matrix start = km::kmeans_plusplus(X, 10, rng);
        const km::Result base = km::lloyd(X, start);
        for (double scale : {1e-3, 1e3}) {
            km::Matrix Xs = X, Cs = start;
            for (double& v : Xs.data) v *= scale;
            for (double& v : Cs.data) v *= scale;
            const km::Result r = km::lloyd(Xs, Cs);
            CHECK(r.n_iter == base.n_iter && r.labels == base.labels);
        }
    }
}

void test_plusplus_odds()
{
    // With A chosen first, the second centre is B, C, D, E or F with
    // probability 1, 1, 13, 25, 18 out of 58.
    km::SplitMix64 rng(1);
    double counts[6] = {0, 0, 0, 0, 0, 0};
    double total = 0;
    for (int t = 0; t < 30000; ++t) {
        const km::Matrix c = km::kmeans_plusplus(kPoints, 2, rng);
        if (c.row(0)[0] != 1.0 || c.row(0)[1] != 1.0) continue;
        for (std::size_t i = 0; i < 6; ++i)
            if (c.row(1)[0] == kPoints.row(i)[0] && c.row(1)[1] == kPoints.row(i)[1]) ++counts[i];
        ++total;
    }
    const double expected[6] = {0, 1, 1, 13, 25, 18};
    for (int i = 0; i < 6; ++i) CHECK(std::fabs(counts[i] / total - expected[i] / 58.0) < 0.025);
}

void test_plusplus_skips_covered_rows()
{
    const km::Matrix X = make(6, 2, {0, 0, 0, 0, 5, 5, 5, 5, 9, 0, 9, 0});
    for (std::uint64_t seed = 0; seed < 50; ++seed) {
        km::SplitMix64 rng(seed);
        const km::Matrix c = km::kmeans_plusplus(X, 3, rng);
        std::set<std::pair<double, double>> distinct;
        for (std::size_t i = 0; i < 3; ++i) distinct.insert({c.row(i)[0], c.row(i)[1]});
        CHECK(distinct.size() == 3);
    }
}

template <class F>
std::string error_of(F f)
{
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

void test_rejects_bad_input()
{
    const auto write = [](const char* name, const char* text) {
        std::ofstream(name, std::ios::binary) << text;
    };
    write("km_ragged.csv", "1,2\n3\n");
    write("km_word.csv", "1,x\n");
    write("km_suffix.csv", "1,2x\n");
    write("km_empty.csv", "\n");
    write("km_nan.csv", "1,nan\n");
    CHECK(error_of([] { km::read_csv("km_ragged.csv"); }).find("expected 2") != std::string::npos);
    CHECK(error_of([] { km::read_csv("km_word.csv"); }).find("bad number") != std::string::npos);
    CHECK(error_of([] { km::read_csv("km_suffix.csv"); }).find("bad number") != std::string::npos);
    CHECK(error_of([] { km::read_csv("km_empty.csv"); }).find("no rows") != std::string::npos);
    CHECK(error_of([] { km::read_csv("km_nan.csv"); }).find("bad number") != std::string::npos);
    CHECK(error_of([] { km::read_csv("km_missing.csv"); }).find("cannot open") != std::string::npos);
    CHECK(!error_of([] { km::lloyd(kPoints, make(1, 3, {0, 0, 0})); }).empty());
    CHECK(!error_of([] { km::SplitMix64 r(0); km::kmeans_plusplus(kPoints, 7, r); }).empty());
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::printf("usage: %s data/digits_train.csv\n", argv[0]);
        return 2;
    }
    const km::Matrix X = km::read_csv(argv[1]);
    CHECK(X.rows == 1347 && X.cols == 64);
    test_worked_example();
    test_tie_goes_to_the_lower_index();
    test_empty_cluster_takes_the_farthest_row();
    test_relocation_never_empties_the_donor();
    test_stopped_early_labels_match_centres(X);
    test_inertia_never_increases(X);
    test_stopping_rule_ignores_the_units(X);
    test_plusplus_odds();
    test_plusplus_skips_covered_rows();
    test_rejects_bad_input();
    if (failures == 0) std::printf("all k-means tests passed\n");
    return failures == 0 ? 0 : 1;
}
