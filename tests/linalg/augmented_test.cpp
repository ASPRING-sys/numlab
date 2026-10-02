#include "numlab/linalg/gaussian_elimination.h"
#include "test_support.h"

#include <iostream>
#include <stdexcept>
#include <vector>

bool checkReduction(int rows, int cols, std::vector<double> input,
                    int allowedCols, const std::vector<double>& expected, int swaps)
{
    const numlab::Matrix<double> matrix(rows, cols, input);
    const auto result = numlab::linalg::gaussian_elimination(matrix, allowedCols, {0.0, 1e-14});
    return numlab::test::sameMatrix(result.data, expected)
        && result.exchangeCount == swaps && matrix.data() == input;
}

bool testInvalidLimit()
{
    const numlab::Matrix<double> matrix(2, 3);
    for (int limit : {-1, 4}) {
        bool rejected = false;
        try {
            (void)numlab::linalg::gaussian_elimination(matrix, limit, {0.0, 1e-14});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        if (!rejected) return false;
    }
    return true;
}

int main()
{
    int passed = 0, total = 0;
    const auto check = [&](const char* name, auto test) {
        ++total;
        bool correct = false;
        try {
            correct = test();
        } catch (const std::exception& error) {
            std::cout << "  unexpected exception: " << error.what() << '\n';
        }
        passed += correct;
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    };
    check("elimination updates right-hand column with full row stride", [] {
        return checkReduction(2, 3, {2, 1, 5, 1, 3, 7}, 2, {2, 1, 5, 0, 2.5, 4.5}, 0);
    });
    check("row exchange carries right-hand column", [] {
        return checkReduction(2, 3, {0, 1, 2, 2, 1, 4}, 2, {2, 1, 4, 0, 1, 2}, 1);
    });
    check("right-hand column is not selected as a pivot", [] {
        return checkReduction(3, 3, {1, 0, 1, 0, 0, 2, 0, 0, 4}, 2,
                              {1, 0, 1, 0, 0, 2, 0, 0, 4}, 0);
    });
    check("zero allowed columns leaves input unchanged", [] {
        return checkReduction(2, 3, {0, 1, 2, 2, 1, 4}, 0, {0, 1, 2, 2, 1, 4}, 0);
    });
    check("reject invalid pivot column limits", testInvalidLimit);
    check("zero coefficient sum does not imply a zero row", [] {
        // x-y=1, y=2 has the unique solution x=3, y=2.
        return checkReduction(2, 3, {1, -1, 1, 0, 1, 2}, 2,
                              {1, -1, 1, 0, 1, 2}, 0);
    });
    check("inconsistent equations reveal a contradiction after elimination", [] {
        // Neither original coefficient row is zero, but the reduced second row is.
        return checkReduction(2, 3, {1, 1, 1, 2, 2, 3}, 2,
                              {2, 2, 3, 0, 0, -0.5}, 1);
    });
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
