"""Deliberate mistakes: put each one into a copy of the sources, build the
tests and the report program against it, and check that something fails.

Run from the example directory:  python3 tests/mutations.py [C++ compiler]
Every mistake must make test_kmeans fail or change kmeans_digits' output; if
one does not, the script exits with status 1. A mutant that hangs or crashes
counts as caught. Mutants are built with AddressSanitizer and
UndefinedBehaviorSanitizer, so out-of-range access fails loudly.
"""

from __future__ import annotations

import pathlib
import shutil
import subprocess
import sys
import tempfile

EXAMPLE = pathlib.Path(__file__).resolve().parent.parent
HEADER = "src/kmeans.hpp"

# (description, file, text, replacement)
MUTATIONS = [
    ("a tie goes to the higher index", HEADER, "if (d < best) {", "if (d <= best) {"),
    ("absolute instead of squared difference", HEADER, "s += t * t;\n    }\n    return s;",
     "s += std::fabs(t);\n    }\n    return s;"),
    ("means not divided by the count", HEADER,
     "for (std::size_t j = 0; j < X.cols; ++j) sums.row(c)[j] /= static_cast<double>(counts[c]);",
     "for (std::size_t j = 0; j < X.cols; ++j) sums.row(c)[j] /= 1.0;"),
    ("empty cluster takes the nearest row", HEADER,
     "return d2min[a] > d2min[b];", "return d2min[a] < d2min[b];"),
    ("relocated row stays in its old cluster", HEADER,
     "        --counts[from];\n", ""),
    ("relocation empties a one-member cluster", HEADER,
     "while (counts[owner[far[position]]] <= 1) ++position;",
     "while (counts[owner[far[position]]] < 1) ++position;"),
    ("tolerance not scaled by the variance", HEADER,
     "const double tol_abs = tol * mean_variance(X);", "const double tol_abs = tol;"),
    ("no final assignment", HEADER,
     "    assign(X, C, r.labels, d2min);  // the centres moved", "    // the centres moved"),
    ("stops one iteration early", HEADER,
     "if (shift <= tol_abs || it == max_iter) break;",
     "if (shift <= tol_abs || it + 1 >= max_iter) break;"),
    ("k-means++ weights by D, not D squared", HEADER,
     "run += d2[i];", "run += std::sqrt(d2[i]);"),
    ("k-means++ forgets earlier centres", HEADER,
     "d2[i] = std::min(d2[i], squared_distance(X.row(i), C.row(c), X.cols));",
     "d2[i] = squared_distance(X.row(i), C.row(c), X.cols);"),
    ("CSV reader accepts a trailing word", HEADER,
     "if (used == 0 || used != cell.size() || !std::isfinite(v))",
     "if (used == 0 || !std::isfinite(v))"),
]


def build(work: pathlib.Path, cxx: str, source: str, out: str) -> bool:
    flags = ["-std=c++17", "-O1", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
    result = subprocess.run([cxx, *flags, "-Isrc", source, "-o", out], cwd=work, capture_output=True)
    return result.returncode == 0


def fails(work: pathlib.Path, cxx: str) -> str:
    """Why the mutant was caught, or "" if everything still passed."""
    if not build(work, cxx, "tests/test_kmeans.cpp", "test_kmeans"):
        return "does not compile"
    if not build(work, cxx, "src/kmeans_digits.cpp", "kmeans_digits"):
        return "does not compile"
    train, start = str(work / "data" / "digits_train.csv"), str(work / "data" / "digits_start.csv")
    try:
        tests = subprocess.run(["./test_kmeans", train], cwd=work, capture_output=True, text=True, timeout=120)
        if tests.returncode != 0:
            failed = [line for line in tests.stdout.splitlines() if line.startswith("FAILED")]
            return f"test_kmeans: {len(failed)} check(s) failed" if failed else "test_kmeans crashed"
        out = subprocess.run(["./kmeans_digits", train, start], cwd=work, capture_output=True, text=True, timeout=60)
    except subprocess.TimeoutExpired:
        return "timed out"
    want = (work / "tests" / "expected" / "lloyd_report.txt").read_text()
    if out.returncode != 0:
        return "kmeans_digits crashed"
    return "" if out.stdout == want else "kmeans_digits output changed"


def main() -> int:
    cxx = sys.argv[1] if len(sys.argv) > 1 else "g++"
    missed = 0
    print(f"{'mistake':<46} result")
    for name, file, old, new in MUTATIONS:
        with tempfile.TemporaryDirectory() as tmp:
            work = pathlib.Path(tmp)
            for sub in ("src", "tests", "data"):
                shutil.copytree(EXAMPLE / sub, work / sub)
            target = work / file
            text = target.read_text()
            if text.count(old) != 1:
                print(f"{name}: pattern not found exactly once")
                return 2
            target.write_text(text.replace(old, new))
            why = fails(work, cxx)
            missed += not why
            print(f"{name:<46} {why or 'MISSED'}")
    print(f"\n{len(MUTATIONS) - missed} of {len(MUTATIONS)} mistakes caught")
    return 1 if missed else 0


if __name__ == "__main__":
    sys.exit(main())
