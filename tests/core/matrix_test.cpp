#include "numlab/core/matrix.h"
#include "test_support.h"

#include <cstdint>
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

static_assert(std::is_same_v<decltype(std::declval<Matrix&>()(0, 0)), double&>);
static_assert(std::is_same_v<decltype(std::declval<const Matrix&>()(0, 0)),
                             const double&>);
static_assert(!std::is_assignable_v<decltype(std::declval<const Matrix&>()(0, 0)),
                                    double>);

bool testConstruction(const std::string& name,
                      int rows,
                      int cols,
                      std::vector<double> input)
{
    try {
        const Matrix matrix(rows, cols, input);
        if (matrix.rows() == rows && matrix.columns() == cols
            && matrix.data() == input) {
            std::cout << "[PASS] " << name << '\n';
            return true;
        }
        std::cout << "[FAIL] " << name << " (dimensions or values changed)\n";
    } catch (const std::exception& error) {
        std::cout << "[FAIL] " << name << " (unexpected exception: "
                  << error.what() << ")\n";
    }
    return false;
}

bool testInvalidConstruction(const std::string& name,
                             int rows,
                             int cols,
                             std::vector<double> input)
{
    const auto original = input;
    try {
        const Matrix matrix(rows, cols, input);
        std::cout << "[FAIL] " << name << " (expected std::invalid_argument)\n";
    } catch (const std::invalid_argument&) {
        if (input == original) {
            std::cout << "[PASS] " << name << '\n';
            return true;
        }
        std::cout << "[FAIL] " << name << " (input was modified)\n";
    } catch (const std::exception& error) {
        std::cout << "[FAIL] " << name << " (wrong exception type: "
                  << error.what() << ")\n";
    }
    return false;
}

bool testConstructionOwnsData()
{
    std::vector<double> input{1, 2, 3, 4};
    const Matrix matrix(2, 2, input);
    input[0] = 99;
    input.clear();

    if (matrix.data() == std::vector<double>{1, 2, 3, 4}) {
        std::cout << "[PASS] matrix owns a copy of constructor input\n";
        return true;
    }
    std::cout << "[FAIL] matrix owns a copy of constructor input\n";
    return false;
}

bool testZeroConstruction(const std::string& name, int rows, int cols)
{
    try {
        const Matrix matrix(rows, cols);
        const auto expectedSize = static_cast<std::size_t>(rows)
            * static_cast<std::size_t>(cols);
        bool correct = matrix.rows() == rows && matrix.columns() == cols
            && matrix.data().size() == expectedSize;
        for (double value : matrix.data()) {
            correct = correct && value == 0.0;
        }
        // Read elements only after verifying the storage was actually created.
        if (correct) {
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    correct = correct && matrix(r, c) == 0.0;
                }
            }
        }
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
        return correct;
    } catch (const std::exception& error) {
        std::cout << "[FAIL] " << name << " (unexpected exception: "
                  << error.what() << ")\n";
        return false;
    }
}

bool testInvalidZeroConstruction(const std::string& name, int rows, int cols)
{
    try {
        const Matrix matrix(rows, cols);
        std::cout << "[FAIL] " << name << " (expected std::invalid_argument)\n";
    } catch (const std::invalid_argument&) {
        std::cout << "[PASS] " << name << '\n';
        return true;
    } catch (const std::exception& error) {
        std::cout << "[FAIL] " << name << " (wrong exception type: "
                  << error.what() << ")\n";
    }
    return false;
}

bool testZeroMatrixWrite()
{
    Matrix matrix(2, 3);
    if (matrix.data().size() != 6) {
        std::cout << "[FAIL] zero matrix has no storage for writing\n";
        return false;
    }
    matrix(0, 0) = 2.0;
    matrix(1, 2) = -5.0;
    const Matrix& readOnly = matrix;
    const bool correct = matrix.rows() == 2 && matrix.columns() == 3
        && matrix.data() == std::vector<double>{2, 0, 0, 0, 0, -5}
        && readOnly(0, 0) == 2.0 && readOnly(1, 2) == -5.0;
    std::cout << (correct ? "[PASS] " : "[FAIL] ")
              << "zero matrix supports writing first and last elements\n";
    return correct;
}

bool reportSemantics(const char* name, bool correct)
{
    std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    return correct;
}

bool isMovedFromEmpty(const Matrix& matrix)
{
    if (matrix.rows() != 0 || matrix.columns() != 0 || !matrix.data().empty()) {
        return false;
    }
    try {
        (void)matrix(0, 0);
    } catch (const std::out_of_range&) {
        return true;
    }
    return false;
}

bool testCopyConstruction()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    const Matrix source(2, 3, values);
    Matrix copy(source);
    const bool copied = copy.rows() == 2 && copy.columns() == 3
        && copy.data() == values;
    copy(1, 2) = 99;
    return reportSemantics("copy construction owns independent elements",
        copied && source.data() == values && copy(1, 2) == 99);
}

bool testCopyAssignment()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    const Matrix source(2, 3, values);
    Matrix target(1, 1);
    Matrix& returned = (target = source);
    const bool copied = &returned == &target && target.rows() == 2
        && target.columns() == 3 && target.data() == values;
    target(0, 0) = 99;
    return reportSemantics("copy assignment replaces dimensions and returns target",
        copied && source.data() == values && target(0, 0) == 99);
}

bool testSelfCopyAssignment()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    Matrix matrix(2, 3, values);
    const Matrix& alias = matrix;
    Matrix& returned = (matrix = alias);
    return reportSemantics("self-copy assignment preserves the matrix",
        &returned == &matrix && matrix.rows() == 2 && matrix.columns() == 3
        && matrix.data() == values);
}

bool testMoveConstruction()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    Matrix source(2, 3, values);
    // Save an integer address so a broken copy-then-clear implementation does
    // not leave the test evaluating a pointer to freed storage.
    const auto originalStorage = reinterpret_cast<std::uintptr_t>(source.data().data());
    Matrix target(std::move(source));
    const bool transferred = target.rows() == 2 && target.columns() == 3
        && target.data() == values
        && reinterpret_cast<std::uintptr_t>(target.data().data()) == originalStorage;
    return reportSemantics("move construction transfers storage and empties source",
        transferred && isMovedFromEmpty(source));
}

bool testMoveAssignment()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    Matrix source(2, 3, values);
    Matrix target(1, 1);
    target(0, 0) = 99;
    const auto originalStorage = reinterpret_cast<std::uintptr_t>(source.data().data());
    Matrix& returned = (target = std::move(source));
    const bool transferred = &returned == &target && target.rows() == 2
        && target.columns() == 3 && target.data() == values
        && reinterpret_cast<std::uintptr_t>(target.data().data()) == originalStorage;
    const bool sourceEmpty = isMovedFromEmpty(source);
    source = target;
    source(0, 0) = -1;
    return reportSemantics("move assignment transfers storage and source can be reused",
        transferred && sourceEmpty && target.data() == values && source(0, 0) == -1);
}

bool testEmptyMoves()
{
    bool correct = true;
    for (const auto& shape : {std::pair<int, int>{0, 0}, {0, 3}, {3, 0}}) {
        Matrix source(shape.first, shape.second);
        Matrix constructed(std::move(source));
        correct = correct && isMovedFromEmpty(source)
            && constructed.rows() == shape.first && constructed.columns() == shape.second
            && constructed.data().empty();
        Matrix assigned(1, 1);
        Matrix& returned = (assigned = std::move(constructed));
        correct = correct && &returned == &assigned && isMovedFromEmpty(constructed)
            && assigned.rows() == shape.first && assigned.columns() == shape.second
            && assigned.data().empty();
    }
    return reportSemantics("moves preserve zero-dimension shapes in destination", correct);
}

bool testSelfMoveValidity()
{
    std::vector<double> values{1, 2, 3, 4, 5, 6};
    Matrix matrix(2, 3, values);
    Matrix& alias = matrix;
    Matrix& returned = (matrix = std::move(alias));
    // Self-move may preserve the value or empty the matrix; it must stay usable.
    const bool consistent = &returned == &matrix && matrix.rows() >= 0
        && matrix.columns() >= 0
        && matrix.data().size() == static_cast<std::size_t>(matrix.rows())
            * static_cast<std::size_t>(matrix.columns());
    matrix = Matrix(1, 1);
    matrix(0, 0) = 7;
    return reportSemantics("self-move leaves a consistent reusable matrix",
        consistent && matrix.rows() == 1 && matrix.columns() == 1 && matrix(0, 0) == 7);
}

bool testElementRead()
{
    std::vector<double> input{11, 12, 13, 21, 22, 23};
    Matrix matrix(2, 3, input);
    const Matrix& readOnly = matrix;
    bool correct = true;

    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double expected = 10 * (r + 1) + (c + 1);
            correct = correct && matrix(r, c) == expected
                && readOnly(r, c) == expected
                && &matrix(r, c) == &readOnly(r, c);
        }
    }

    correct = correct && matrix.rows() == 2 && matrix.columns() == 3
        && matrix.data() == input;
    std::cout << (correct ? "[PASS] " : "[FAIL] ")
              << "mutable and const access read rectangular matrix without changing it\n";
    return correct;
}

bool testInvalidAccess(const std::string& name,
                       int rows, int cols, std::vector<double> input,
                       int r, int c)
{
    Matrix matrix(rows, cols, input);
    const Matrix& readOnly = matrix;
    bool mutableRejected = false;
    bool constRejected = false;

    try {
        matrix(r, c) = 999;
    } catch (const std::out_of_range&) {
        mutableRejected = true;
    } catch (const std::exception& error) {
        std::cout << "  wrong exception for mutable access: " << error.what() << '\n';
    }
    try {
        (void)readOnly(r, c);
    } catch (const std::out_of_range&) {
        constRejected = true;
    } catch (const std::exception& error) {
        std::cout << "  wrong exception for const access: " << error.what() << '\n';
    }

    const bool correct = mutableRejected && constRejected
        && matrix.rows() == rows && matrix.columns() == cols && matrix.data() == input;
    std::cout << (correct ? "[PASS] " : "[FAIL] ") << name
              << " (mutable rejected: " << mutableRejected
              << ", const rejected: " << constRejected << ")\n";
    return correct;
}

bool testTranspose(const std::string& name,
                   int rows,
                   int cols,
                   std::vector<double> input,
                   int expectedRows,
                   int expectedCols,
                   const std::vector<double>& expectedValues)
{
    const Matrix matrix(rows, cols, input);
    const Matrix transposed = matrix.Transposition();

    if (transposed.rows() == expectedRows
        && transposed.columns() == expectedCols
        && sameMatrix(transposed.data(), expectedValues)) {
        std::cout << "[PASS] " << name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << name << "\n  expected:\n";
    printMatrix(expectedValues, expectedRows, expectedCols);
    std::cout << "  actual:\n";
    printMatrix(transposed.data(), transposed.rows(), transposed.columns());
    return false;
}

}  // namespace

int main()
{
    std::cout << std::unitbuf;
    int passed = 0;
    int total = 0;

    const std::vector<double> accessValues{1, 2, 3, 4, 5, 6};

    ++total;
    passed += testConstruction("construct rectangular matrix", 2, 3,
                              {1, 2, 3, 4, 5, 6});

    ++total;
    passed += testConstruction("construct 0x0 matrix", 0, 0, {});

    ++total;
    passed += testConstruction("construct zero-row matrix", 0, 3, {});

    ++total;
    passed += testConstruction("construct zero-column matrix", 3, 0, {});

    ++total;
    passed += testInvalidConstruction("reject negative rows", -1, 2, {});

    ++total;
    passed += testInvalidConstruction("reject negative columns", 2, -1, {});

    ++total;
    passed += testInvalidConstruction("reject missing elements", 2, 2, {1});

    ++total;
    passed += testInvalidConstruction("reject extra elements", 1, 1, {1, 2});

    ++total;
    passed += testInvalidConstruction("reject data for empty matrix", 0, 3, {1});

    ++total;
    passed += testInvalidConstruction("reject element count above INT_MAX",
                                      std::numeric_limits<int>::max(), 2, {});

    ++total;
    passed += testInvalidConstruction("reject dimensions whose product is 2^32",
                                      65536, 65536, {});

    ++total;
    passed += testConstructionOwnsData();

    ++total;
    passed += testZeroConstruction("construct 2x3 zero matrix", 2, 3);
    ++total;
    passed += testZeroConstruction("construct 3x2 zero matrix", 3, 2);
    ++total;
    passed += testZeroConstruction("construct 1x1 zero matrix", 1, 1);
    ++total;
    passed += testZeroConstruction("construct 0x0 without input data", 0, 0);
    ++total;
    passed += testZeroConstruction("construct 0x3 without input data", 0, 3);
    ++total;
    passed += testZeroConstruction("construct 3x0 without input data", 3, 0);
    ++total;
    passed += testInvalidZeroConstruction("zero constructor rejects negative rows", -1, 2);
    ++total;
    passed += testInvalidZeroConstruction("zero constructor rejects negative columns", 2, -1);
    ++total;
    passed += testInvalidZeroConstruction("zero constructor rejects two negative dimensions", -1, -1);
    ++total;
    passed += testInvalidZeroConstruction("zero constructor rejects count above INT_MAX",
                                          std::numeric_limits<int>::max(), 2);
    ++total;
    passed += testInvalidZeroConstruction("zero constructor rejects product 2^32", 65536, 65536);
    ++total;
    passed += testZeroMatrixWrite();

    ++total;
    passed += testCopyConstruction();
    ++total;
    passed += testCopyAssignment();
    ++total;
    passed += testSelfCopyAssignment();
    ++total;
    passed += testMoveConstruction();
    ++total;
    passed += testMoveAssignment();
    ++total;
    passed += testEmptyMoves();
    ++total;
    passed += testSelfMoveValidity();

    ++total;
    passed += testElementRead();

    ++total;
    passed += testInvalidAccess("reject negative row index", 2, 3, accessValues, -1, 0);

    ++total;
    passed += testInvalidAccess("reject negative column index", 2, 3, accessValues, 0, -1);

    ++total;
    passed += testInvalidAccess("reject row index equal to row count", 2, 3, accessValues, 2, 0);

    ++total;
    passed += testInvalidAccess("reject column index that aliases the next row", 2, 3, accessValues, 0, 3);

    ++total;
    passed += testInvalidAccess("reject negative column that aliases the previous row", 2, 3, accessValues, 1, -1);

    ++total;
    passed += testInvalidAccess("reject extreme row before index arithmetic", 2, 3, accessValues,
                                std::numeric_limits<int>::max(), 0);

    ++total;
    passed += testInvalidAccess("reject extreme column before index arithmetic", 2, 3, accessValues,
                                0, std::numeric_limits<int>::max());

    ++total;
    passed += testInvalidAccess("reject access to 0x0 matrix", 0, 0, {}, 0, 0);

    ++total;
    passed += testInvalidAccess("reject access to zero-row matrix", 0, 3, {}, 0, 0);

    ++total;
    passed += testInvalidAccess("reject access to zero-column matrix", 3, 0, {}, 0, 0);

    ++total;
    passed += testTranspose(
        "transpose square matrix",
        2,
        2,
        {1, 2,
         3, 4},
        2,
        2,
        {1, 3,
         2, 4});

    ++total;
    passed += testTranspose(
        "transpose wide matrix",
        2,
        3,
        {1, 2, 3,
         4, 5, 6},
        3,
        2,
        {1, 4,
         2, 5,
         3, 6});

    ++total;
    passed += testTranspose(
        "transpose tall matrix",
        3,
        2,
        {1, 2,
         3, 4,
         5, 6},
        2,
        3,
        {1, 3, 5,
         2, 4, 6});

    ++total;
    passed += testTranspose(
        "transpose single row",
        1,
        4,
        {1, 2, 3, 4},
        4,
        1,
        {1, 2, 3, 4});

    std::cout << "\n" << passed << "/" << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
