#include "numlab/linalg/lu.h"
#include "test_support.h"

#include <exception>
#include <iostream>
#include <vector>

bool checkNoSwapLU(int rows, int cols, std::vector<double> values,
                   const std::vector<double>& expectedL,
                   const std::vector<double>& expectedU)
{
    const numlab::Matrix<double> matrix(rows, cols, values);
    const auto result = numlab::linalg::lu_decompose(matrix);
    if (result.P.rows() != rows || result.P.columns() != rows
        || result.L.rows() != rows || result.L.columns() != rows
        || result.U.rows() != rows || result.U.columns() != cols) return false;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < rows; ++j) {
            if (result.P(i, j) != (i == j ? 1.0 : 0.0)) return false;
        }
    }
    const auto reconstructed = result.L * result.U;
    const bool correctL = numlab::test::sameMatrix(result.L.data(), expectedL);
    const bool correctU = numlab::test::sameMatrix(result.U.data(), expectedU);
    const bool reconstruction = numlab::test::sameMatrix(reconstructed.data(), values);
    if (!correctL || !correctU || !reconstruction) {
        std::cout << "  L correct: " << correctL << ", U correct: " << correctU
                  << ", L*U reconstructs A: " << reconstruction << '\n';
    }
    return correctL && correctU && reconstruction && matrix.data() == values;
}

bool checkPivotedLU(int rows, int cols, std::vector<double> values,
                    const std::vector<int>& expectedOrder)
{
    const numlab::Matrix<double> matrix(rows, cols, values);
    const auto result = numlab::linalg::lu_decompose(matrix);
    if (result.L.rows() != rows || result.L.columns() != rows
        || result.U.rows() != rows || result.U.columns() != cols
        || result.P.rows() != rows || result.P.columns() != rows) return false;
    bool validL = true, validU = true, validP = true;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < rows; ++j) {
            if (i == j && result.L(i, j) != 1.0) validL = false;
            if (j > i && result.L(i, j) != 0.0) validL = false;
            if (result.P(i, j) != (j == expectedOrder[i] ? 1.0 : 0.0)) validP = false;
        }
        for (int j = 0; j < cols && j < i; ++j) {
            if (!numlab::test::nearlyEqual(result.U(i, j), 0.0)) validU = false;
        }
    }
    const auto pa = result.P * matrix;
    const auto lu = result.L * result.U;
    const bool reconstructs = numlab::test::sameMatrix(pa.data(), lu.data());
    if (!validL || !validU || !validP || !reconstructs) {
        std::cout << "  unit lower L: " << validL << ", upper U: " << validU
                  << ", P order correct: " << validP << ", P*A = L*U: " << reconstructs << '\n';
    }
    return validL && validU && validP && reconstructs && matrix.data() == values;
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
    // These fixtures require no pivot swaps, even under partial pivoting.
    check("square LU retains fractional multiplier and reduced U", [] {
        return checkNoSwapLU(2, 2, {4, 2, 2, 3}, {1, 0, 0.5, 1}, {4, 2, 0, 2});
    });
    check("wide LU uses square L and rectangular U", [] {
        return checkNoSwapLU(2, 3, {4, 2, 1, 2, 3, 2},
                             {1, 0, 0.5, 1}, {4, 2, 1, 0, 2, 1.5});
    });
    check("tall LU retains all signed multipliers", [] {
        return checkNoSwapLU(3, 2, {4, 2, 2, 3, -1, 0},
                             {1, 0, 0, 0.5, 1, 0, -0.25, 0.25, 1},
                             {4, 2, 0, 2, 0, 0});
    });
    check("initial row swap produces P*A = L*U", [] {
        return checkPivotedLU(2, 2, {0, 1, 2, 3}, {1, 0});
    });
    check("later row swap relocates previously recorded multipliers", [] {
        return checkPivotedLU(3, 3, {4, 2, 1, 2, 1, 3, 1, 3, 2}, {0, 2, 1});
    });
    check("two ordered swaps preserve the final permutation and L", [] {
        return checkPivotedLU(3, 3, {0, 2, 1, 1, 0, 3, 4, 5, 6}, {2, 0, 1});
    });
    check("leading zero column does not swap the L diagonal", [] {
        return checkPivotedLU(2, 3, {0, 1, 2, 0, 3, 4}, {1, 0});
    });
    check("skipped middle column uses pivot row as the L swap boundary", [] {
        return checkPivotedLU(3, 4, {4, 0, 1, 0, 2, 0, 0, 1, 1, 0, 3, 2}, {0, 2, 1});
    });
    check("late first pivot in a wide matrix stays within L dimensions", [] {
        return checkPivotedLU(2, 4, {0, 0, 0, 1, 0, 0, 0, 2}, {1, 0});
    });
    check("rank deficient LU reconstructs the permuted input", [] {
        return checkPivotedLU(2, 2, {1, 2, 2, 4}, {1, 0});
    });
    check("zero-row LU preserves rectangular dimensions", [] {
        return checkPivotedLU(0, 3, {}, {});
    });
    check("zero-column LU keeps square identity L and P", [] {
        return checkPivotedLU(3, 0, {}, {0, 1, 2});
    });
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
