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
    if (result.L.rows() != rows || result.L.columns() != rows
        || result.U.rows() != rows || result.U.columns() != cols) return false;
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
    // Permuted LU cases will be added when the result exposes a permutation.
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
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
