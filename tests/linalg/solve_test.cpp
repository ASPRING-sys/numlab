#include "numlab/linalg/solve.h"
#include "test_support.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

bool checkSolution(int rows, int cols, std::vector<double> av,
                   std::vector<double> bv, const std::vector<double>& expected)
{
    const numlab::Matrix<double> a(rows, cols, av), b(rows, 1, bv);
    const auto x = numlab::linalg::solve(a, b);
    if (x.rows() != cols || x.columns() != 1
        || !numlab::test::sameMatrix(x.data(), expected)
        || a.data() != av || b.data() != bv) {
        std::cout << "  expected solution:";
        for (double value : expected) std::cout << ' ' << value;
        std::cout << "\n  actual solution:";
        for (double value : x.data()) std::cout << ' ' << value;
        std::cout << '\n';
        return false;
    }
    // Check the returned solution against the original equations as well.
    for (int i = 0; i < rows; ++i) {
        double reconstructed = 0;
        for (int j = 0; j < cols; ++j) reconstructed += a(i, j) * x(j, 0);
        if (!numlab::test::nearlyEqual(reconstructed, b(i, 0))) return false;
    }
    return true;
}

bool checkClassification(int rows, int cols, std::vector<double> av,
                         std::vector<double> bv, const char* message)
{
    const numlab::Matrix<double> a(rows, cols, av), b(rows, 1, bv);
    try {
        (void)numlab::linalg::solve(a, b);
    } catch (const std::invalid_argument& error) {
        // Current API distinguishes these outcomes through its error messages.
        return std::string(error.what()) == message;
    }
    return false;
}

bool checkBadShape(int rhsRows, int rhsCols)
{
    const numlab::Matrix<double> a(2, 2), b(rhsRows, rhsCols);
    try {
        (void)numlab::linalg::solve(a, b);
    } catch (const std::logic_error&) {
        return true;
    }
    return false;
}

int main()
{
    int passed = 0, total = 0;
    const auto check = [&](const char* name, auto test) {
        ++total;
        bool correct = false;
        try { correct = test(); }
        catch (const std::exception& error) {
            std::cout << "  unexpected exception: " << error.what() << '\n';
        }
        passed += correct;
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    };
    check("2x2 solution uses reduced coefficients", [] {
        return checkSolution(2, 2, {2, 1, 1, 3}, {5, 7}, {1.6, 1.8});
    });
    check("back substitution uses multiple known unknowns", [] {
        return checkSolution(3, 3, {2, 1, 1, 0, 3, 1, 0, 0, 1}, {9, 7, 1}, {3, 2, 1});
    });
    check("pivot exchange also reorders right-hand values", [] {
        return checkSolution(2, 2, {0, 1, 2, 1}, {2, 4}, {1, 2});
    });
    check("tall consistent system skips redundant rows", [] {
        return checkSolution(3, 2, {1, 1, 1, -1, 2, 0}, {3, 1, 4}, {2, 1});
    });
    check("zero coefficient sum still permits unique solution", [] {
        return checkSolution(2, 2, {1, -1, 0, 1}, {1, 2}, {3, 2});
    });
    check("negative coefficient is not treated as zero", [] {
        return checkSolution(1, 1, {-2}, {4}, {-2});
    });
    check("contradiction takes priority over missing pivots", [] {
        return checkClassification(2, 2, {1, 1, 2, 2}, {1, 3}, "no answer");
    });
    check("full column rank does not hide an inconsistent extra equation", [] {
        // x = 1 and x = 2 cannot both hold, although the coefficient rank is one.
        return checkClassification(2, 1, {1, 1}, {1, 2}, "no answer");
    });
    check("dependent equations have infinitely many solutions", [] {
        return checkClassification(2, 2, {1, 1, 2, 2}, {1, 2}, "infinite solutions");
    });
    check("underdetermined consistent system has free variables", [] {
        return checkClassification(1, 2, {1, 1}, {3}, "infinite solutions");
    });
    check("zero coefficients and zero right-hand side have free variables", [] {
        return checkClassification(2, 2, {0, 0, 0, 0}, {0, 0}, "infinite solutions");
    });
    check("zero coefficients with nonzero right-hand side are inconsistent", [] {
        return checkClassification(2, 2, {0, 0, 0, 0}, {0, 1}, "no answer");
    });
    check("skipped tiny coefficient column does not create extra pivots", [] {
        // Identical equations have infinitely many solutions even before rounding.
        // A column skipped by elimination must not be rediscovered as two pivots.
        return checkClassification(2, 2, {1e-16, 1, 1e-16, 1}, {1, 1},
                                   "infinite solutions");
    });
    check("contradiction survives a skipped tiny coefficient column", [] {
        // Identical left-hand sides with different right-hand sides are inconsistent.
        return checkClassification(2, 2, {1e-16, 1, 1e-16, 1}, {1, 2}, "no answer");
    });
    check("tiny scaled identity retains its unique solution", [] {
        return checkSolution(2, 2, {1e-12, 0, 0, 1e-12}, {2e-12, -3e-12}, {2, -3});
    });
    check("uniformly scaling equations down preserves the solution", [] {
        return checkSolution(2, 2, {2e-12, 1e-12, 1e-12, 3e-12},
                             {5e-12, 7e-12}, {1.6, 1.8});
    });
    check("uniformly scaling equations up preserves the solution", [] {
        return checkSolution(2, 2, {2e12, 1e12, 1e12, 3e12},
                             {5e12, 7e12}, {1.6, 1.8});
    });
    check("right-hand roundoff does not reject a consistent tall system", [] {
        // x = 2 and 49*x = 98 are exactly consistent integer equations.
        // Elimination leaves about 2.22e-16 in the redundant right-hand side.
        return checkSolution(2, 1, {1, 49}, {2, 98}, {2});
    });
    check("right-hand roundoff does not reject dependent equations", [] {
        return checkClassification(2, 2, {1, 1, 49, 49}, {2, 98},
                                   "infinite solutions");
    });
    check("large coefficients do not mask a right-hand contradiction", [] {
        // The RHS threshold must not inherit the coefficient magnitude 1e12.
        return checkClassification(2, 1, {1e12, 1e12}, {1, 1.000001}, "no answer");
    });
    check("tiny nonzero right-hand side remains inconsistent with zero coefficients", [] {
        return checkClassification(2, 1, {0, 0}, {0, 1e-20}, "no answer");
    });
    check("zero right-hand scale permits a homogeneous unique solution", [] {
        return checkSolution(2, 1, {1, 49}, {0, 0}, {0});
    });
    check("reject mismatched right-hand row count", [] { return checkBadShape(3, 1); });
    check("reject multiple right-hand columns", [] { return checkBadShape(2, 2); });
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
