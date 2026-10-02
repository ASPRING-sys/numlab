#include "numlab/core/matrix.h"
#include "numlab/linalg/determinant.h"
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

bool testElementWrite()
{
    std::vector<double> input{2, 1, 1, 3};
    Matrix matrix(2, 2, input);
    const Matrix& readOnly = matrix;

    matrix(0, 0) = 4;
    double& element = matrix(1, 1);
    element += 2;
    const auto determinant = numlab::linalg::determinant(matrix);

    const bool correct = readOnly(0, 0) == 4 && readOnly(1, 1) == 5
        && matrix.data() == std::vector<double>{4, 1, 1, 5}
        && matrix.rows() == 2 && matrix.columns() == 2
        && input == std::vector<double>{2, 1, 1, 3}
        && determinant && nearlyEqual(*determinant, 19.0);
    std::cout << (correct ? "[PASS] " : "[FAIL] ")
              << "assignment and retained element reference update matrix used by algorithms\n";
    return correct;
}

bool testDeterminant(const std::string& name,
                     int rows,
                     int cols,
                     std::vector<double> input,
                     const std::optional<double>& expected,
                     double tolerance = kTolerance)
{
    const Matrix matrix(rows, cols, input);
    const std::optional<double> actual = numlab::linalg::determinant(matrix);
    const std::optional<double> repeated = numlab::linalg::determinant(matrix);

    const bool bothEmpty = !actual && !expected && !repeated;
    const bool bothEqual = actual && expected && repeated
        && std::isfinite(*actual) && std::isfinite(*repeated)
        && std::abs(*actual - *expected) <= tolerance
        && std::abs(*repeated - *expected) <= tolerance;

    if ((bothEmpty || bothEqual) && matrix.data() == input) {
        std::cout << "[PASS] " << name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << name << " (expected ";
    if (expected.has_value()) {
        std::cout << *expected;
    } else {
        std::cout << "nullopt";
    }
    std::cout << ", actual ";
    if (actual.has_value()) {
        std::cout << *actual;
    } else {
        std::cout << "nullopt";
    }
    std::cout << "; repeated ";
    if (repeated) {
        std::cout << *repeated;
    } else {
        std::cout << "nullopt";
    }
    std::cout << "; input preserved: " << (matrix.data() == input) << ")\n";
    return false;
}

}  // namespace

int main()
{
    std::cout << std::unitbuf;
    int passed = 0;
    int total = 0;

    ++total;
    passed += testElementWrite();

    ++total;
    passed += testDeterminant(
        "tiny leading pivot avoids cancellation", 3, 3,
        {1e-20, 1, 1, 1, 1, 2, 1, 2, 2}, 1.0);

    ++total;
    passed += testDeterminant(
        "subnormal leading pivot avoids overflow", 2, 2,
        {1e-320, 1, 1, 1}, -1.0);

    ++total;
    passed += testDeterminant(
        "small scaled identity remains nonsingular", 2, 2,
        {1e-12, 0, 0, 1e-12}, 1e-24, 1e-33);

    ++total;
    passed += testDeterminant(
        "determinant with a nonzero leading entry",
        2,
        2,
        {2, 1,
         4, 3},
        2.0);

    ++total;
    passed += testDeterminant(
        "determinant requiring one row exchange",
        2,
        2,
        {0, 1,
         3, 4},
        -3.0);

    ++total;
    passed += testDeterminant(
        "determinant requiring two row exchanges",
        3,
        3,
        {0, 1, 0,
         0, 0, 1,
         1, 0, 0},
        1.0);

    ++total;
    passed += testDeterminant(
        "singular matrix determinant",
        2,
        2,
        {1, 2,
         2, 4},
        0.0);

    ++total;
    passed += testDeterminant(
        "non-square matrix has no determinant",
        2,
        3,
        {1, 2, 3,
         4, 5, 6},
        std::nullopt);

    std::cout << "\n" << passed << "/" << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
