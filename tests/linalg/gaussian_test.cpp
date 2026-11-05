#include "numlab/core/matrix.h"
#include "numlab/linalg/determinant.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/tolerance.h"
#include "test_support.h"

#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

using Matrix = numlab::Matrix<double>;
using numlab::test::kTolerance;
using numlab::test::nearlyEqual;
using numlab::test::printMatrix;
using numlab::test::sameMatrix;

namespace {

bool testEliminationRecords()
{
    // No swaps: the first step needs factors 1/2 and -1/4;
    // the second step needs 1/4. Each target row must retain its own record.
    std::vector<double> values{4, 2, 0, 2, 3, 1, -1, 0, 2};
    const Matrix matrix(3, 3, values);
    const auto result = numlab::linalg::gaussian_elimination(matrix, 3, {0, 0});
    const auto repeated = numlab::linalg::gaussian_elimination(matrix, 3, {0, 0});
    const int targetRows[] = {1, 2, 2};
    const int pivotRows[] = {0, 0, 1};
    const double factors[] = {0.5, -0.25, 0.25};
    bool correct = result.eliminationRecords.size() == 3 && repeated.eliminationRecords.size() == 3
        && result.exchangeCount == 0 && matrix.data() == values;
    if (correct) {
        for (std::size_t i = 0; i < 3; ++i) {
            const auto& record = result.eliminationRecords[i];
            const auto& again = repeated.eliminationRecords[i];
            correct = correct && record.targetRow == targetRows[i]
                && record.pivotRow == pivotRows[i] && record.factor == factors[i]
                && again.targetRow == targetRows[i] && again.pivotRow == pivotRows[i]
                && again.factor == factors[i];
        }
    }
    std::cout << (correct ? "[PASS] " : "[FAIL] ")
              << "each eliminated row retains its signed fractional factor across pivot steps\n";
    if (!correct) {
        for (const auto& record : result.eliminationRecords) {
            std::cout << "  target=" << record.targetRow << ", pivot=" << record.pivotRow
                      << ", factor=" << record.factor << '\n';
        }
    }
    return correct;
}

bool testInvalidTolerance(const std::string& name, numlab::linalg::Tolerance tolerance)
{
    const auto rejectedWithoutMutation = [&](const Matrix& matrix) {
        const auto original = matrix.data();
        try {
            (void)numlab::linalg::gaussian_elimination(matrix, matrix.columns(), tolerance);
        } catch (const std::invalid_argument&) {
            return matrix.data() == original;
        } catch (const std::exception& error) {
            std::cout << "  unexpected exception: " << error.what() << '\n';
        }
        return false;
    };
    std::vector<double> values{1, 0, 0, 1};
    const Matrix identity(2, 2, values);
    const Matrix noRows(0, 2);
    const Matrix noColumns(2, 0);
    // Empty inputs must not bypass parameter validation through an early return.
    const bool regularRejected = rejectedWithoutMutation(identity);
    const bool emptyRowsRejected = rejectedWithoutMutation(noRows);
    const bool emptyColumnsRejected = rejectedWithoutMutation(noColumns);
    const bool correct = regularRejected && emptyRowsRejected && emptyColumnsRejected;
    std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    return correct;
}

bool testPivotColumns(const char* name, int rows, int cols,
                      std::vector<double> values, const std::vector<int>& expected,
                      numlab::linalg::Tolerance tolerance = {0.0, 1e-14})
{
    const Matrix matrix(rows, cols, values);
    const auto result = numlab::linalg::gaussian_elimination(matrix, cols, tolerance);
    const bool correct = result.pivotColums == expected && matrix.data() == values;
    std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!correct) {
        std::cout << "  expected pivot columns:";
        for (int col : expected) std::cout << ' ' << col;
        std::cout << "\n  actual pivot columns:";
        for (int col : result.pivotColums) std::cout << ' ' << col;
        std::cout << '\n';
    }
    return correct;
}

bool testReduction(const std::string& name,
                   int rows,
                   int cols,
                   std::vector<double> input,
                   const std::vector<double>& expected,
                   int expectedExchanges = -1)
{
    const Matrix matrix(rows, cols, input);
    const auto original = input;
    const auto actual = numlab::linalg::gaussian_elimination(matrix, matrix.columns(), {0.0, 1e-14});
    const auto repeated = numlab::linalg::gaussian_elimination(matrix, matrix.columns(), {0.0, 1e-14});

    if (sameMatrix(actual.data, expected)
        && sameMatrix(repeated.data, expected)
        && actual.exchangeCount == repeated.exchangeCount
        && (expectedExchanges < 0 || actual.exchangeCount == expectedExchanges)
        && input == original && matrix.data() == original) {
        std::cout << "[PASS] " << name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << name << "\n  expected:\n";
    printMatrix(expected, rows, cols);
    std::cout << "  actual:\n";
    printMatrix(actual.data, rows, cols);
    std::cout << "  exchanges: " << actual.exchangeCount
              << ", repeated: " << repeated.exchangeCount;
    if (expectedExchanges >= 0) {
        std::cout << ", expected: " << expectedExchanges;
    }
    std::cout << '\n';
    return false;
}

bool testReductionDataIsolation()
{
    std::vector<double> input{0, 1, 3, 4};
    const auto original = input;
    const std::vector<double> expected{3, 4, 0, 1};
    const Matrix matrix(2, 2, input);

    // The calculation must use the matrix's own data, not constructor input.
    input.assign(1, 99);
    auto reduced = numlab::linalg::gaussian_elimination(matrix, matrix.columns(), {0.0, 1e-14});
    const bool firstResultCorrect = sameMatrix(reduced.data, expected)
        && reduced.exchangeCount == 1;

    // The returned array is independent of the stored matrix and future results.
    reduced.data.assign(1, -99);
    reduced.exchangeCount = 99;
    const auto repeated = numlab::linalg::gaussian_elimination(matrix, matrix.columns(), {0.0, 1e-14});
    const auto determinant = numlab::linalg::determinant(matrix);

    if (firstResultCorrect && sameMatrix(repeated.data, expected)
        && repeated.exchangeCount == 1
        && matrix.data() == original && input == std::vector<double>{99}
        && determinant && nearlyEqual(*determinant, -3.0)) {
        std::cout << "[PASS] reduction isolates input, result and repeated calls\n";
        return true;
    }
    std::cout << "[FAIL] reduction isolates input, result and repeated calls\n";
    return false;
}

bool testReductionSwapsFirstAndLastRows()
{
    std::vector<double> values{
        0, 0, 3,
        0, 2, 0,
        1, 0, 0,
    };
    const std::vector<double> expected{
        1, 0, 0,
        0, 2, 0,
        0, 0, 3,
    };

    const Matrix matrix(3, 3, values);
    const auto reduced = numlab::linalg::gaussian_elimination(matrix, matrix.columns(), {0.0, 1e-14});
    const auto determinant = numlab::linalg::determinant(matrix);

    if (sameMatrix(reduced.data, expected) && reduced.exchangeCount == 1
        && matrix.data() == values
        && determinant && nearlyEqual(*determinant, -6.0)) {
        std::cout << "[PASS] reduction swaps first and last rows with correct determinant sign\n";
        return true;
    }

    std::cout << "[FAIL] reduction swaps first and last rows with correct determinant sign\n";
    return false;
}

}  // namespace

int main()
{
    std::cout << std::unitbuf;
    int passed = 0;
    int total = 0;

    ++total;
    passed += testEliminationRecords();

    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::pair<const char*, double> invalidValues[] = {
        {"negative finite", -1e-12},
        {"positive infinity", infinity},
        {"negative infinity", -infinity},
        {"NaN", nan},
    };
    for (const auto& entry : invalidValues) {
        ++total;
        passed += testInvalidTolerance(std::string("reject absolute tolerance: ") + entry.first,
                                       {entry.second, 0.0});
        ++total;
        passed += testInvalidTolerance(std::string("reject relative tolerance: ") + entry.first,
                                       {0.0, entry.second});
    }

    ++total;
    passed += testPivotColumns("caller relative tolerance skips a small pivot", 2, 2,
                              {1, 0, 0, 1e-8}, {0, -1}, {0.0, 1e-6});
    ++total;
    passed += testPivotColumns("stricter caller tolerance keeps the same small pivot", 2, 2,
                              {1, 0, 0, 1e-8}, {0, 1}, {0.0, 1e-12});
    ++total;
    passed += testPivotColumns("caller absolute tolerance is honored", 2, 2,
                              {0.25, 0, 0, 0.125}, {-1, -1}, {0.5, 0.0});
    ++total;
    passed += testPivotColumns("explicit zero tolerance keeps a tiny nonzero pivot", 2, 2,
                              {1, 0, 0, 1e-18}, {0, 1}, {0.0, 0.0});

    ++total;
    passed += testPivotColumns("zero matrix records no pivot for every row", 3, 2,
                              {0, 0, 0, 0, 0, 0}, {-1, -1, -1});
    ++total;
    passed += testPivotColumns("zero-row matrix has empty pivot metadata", 0, 3, {}, {});
    ++total;
    passed += testPivotColumns("zero-column matrix retains row-sized pivot metadata",
                              3, 0, {}, {-1, -1, -1});
    ++total;
    passed += testPivotColumns("skipped column records pivot and trailing empty rows", 3, 3,
                              {0, 2, 4, 0, 1, 2, 0, 0, 0}, {1, -1, -1});

    ++total;
    passed += testReductionSwapsFirstAndLastRows();

    ++total;
    passed += testReductionDataIsolation();

    ++total;
    passed += testReduction(
        "identity requires zero row exchanges", 3, 3,
        {1, 0, 0, 0, 1, 0, 0, 0, 1},
        {1, 0, 0, 0, 1, 0, 0, 0, 1}, 0);

    ++total;
    passed += testReduction(
        "cyclic permutation requires two row exchanges", 3, 3,
        {0, 1, 0, 0, 0, 1, 1, 0, 0},
        {1, 0, 0, 0, 1, 0, 0, 0, 1}, 2);

    ++total;
    passed += testReduction(
        "pivot selection uses absolute value", 2, 2,
        {1, 2, -4, 3}, {-4, 3, 0, 11.0 / 4.0});

    ++total;
    passed += testReduction(
        "square matrix selects largest pivots",
        3,
        3,
        {2, 1, 3,
         4, 3, 5,
         6, 5, 8},
        {6, 5, 8,
         0, -2.0 / 3.0, 1.0 / 3.0,
         0, 0, -1.0 / 2.0});

    ++total;
    passed += testReduction(
        "square matrix requiring row exchange",
        2,
        2,
        {0, 1,
         3, 4},
        {3, 4,
         0, 1});

    ++total;
    passed += testReduction(
        "rectangular matrix with a zero first column",
        2,
        3,
        {0, 1, 2,
         0, 3, 4},
        {0, 3, 4,
         0, 0, 2.0 / 3.0});

    ++total;
    passed += testReduction(
        "wide matrix with a skipped middle column",
        2,
        4,
        {1, 2, 3, 4,
         2, 4, 7, 10},
        {2, 4, 7, 10,
         0, 0, -1.0 / 2.0, -1});

    ++total;
    passed += testReduction(
        "tall matrix",
        4,
        2,
        {1, 2,
         2, 4,
         3, 7,
         0, 1},
        {3, 7,
         0, 1,
         0, 0,
         0, 0});

    ++total;
    passed += testReduction(
        "rank-deficient matrix",
        3,
        3,
        {1, 2, 3,
         2, 4, 6,
         3, 6, 9},
        {3, 6, 9,
         0, 0, 0,
         0, 0, 0});

    ++total;
    passed += testReduction(
        "all-zero matrix",
        2,
        3,
        {0, 0, 0,
         0, 0, 0},
        {0, 0, 0,
         0, 0, 0});

    ++total;
    passed += testReduction(
        "single row with leading zeros",
        1,
        4,
        {0, 0, 5, 10},
        {0, 0, 5, 10});

    ++total;
    passed += testReduction(
        "empty matrix",
        0,
        3,
        {},
        {}, 0);

    ++total;
    passed += testReduction(
        "wide identity stops after last pivot row", 2, 3,
        {1, 0, 0, 0, 1, 0}, {1, 0, 0, 0, 1, 0}, 0);

    ++total;
    passed += testReduction("zero-column reduction", 3, 0, {}, {}, 0);

    std::cout << "\n" << passed << "/" << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
