#include "numlab/core/matrix.h"

#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<typename T>
bool testZeroConstruction()
{
    numlab::Matrix<T> matrix(2, 3);
    static_assert(std::is_same_v<decltype(matrix(0, 0)), T&>);
    static_assert(std::is_same_v<decltype(std::as_const(matrix)(0, 0)), const T&>);
    const bool zero = matrix.rows() == 2 && matrix.columns() == 3
        && matrix.data() == std::vector<T>(6, T{});
    matrix(1, 2) = T{7};
    return zero && matrix(1, 2) == T{7} && matrix(0, 0) == T{};
}

template<typename T>
bool testTranspose()
{
    std::vector<T> values{T{1}, T{2}, T{3}, T{4}, T{5}, T{6}};
    const numlab::Matrix<T> matrix(2, 3, values);
    auto transposed = matrix.Transposition();
    static_assert(std::is_same_v<decltype(transposed), numlab::Matrix<T>>);
    const bool correct = transposed.rows() == 3 && transposed.columns() == 2
        && transposed.data() == std::vector<T>{T{1}, T{4}, T{2}, T{5}, T{3}, T{6}};
    transposed(0, 0) = T{9};
    return correct && matrix.data() == values;
}

template<typename T>
bool testAddition()
{
    using Matrix = numlab::Matrix<T>;
    static_assert(std::is_same_v<decltype(std::declval<const Matrix&>()
        + std::declval<const Matrix&>()), Matrix>,
        "Addition must return a new matrix by value");
    std::vector<T> leftValues{T{1}, T{-2}, T{3}, T{4}, T{0}, T{6}};
    std::vector<T> rightValues{T{6}, T{5}, T{-3}, T{2}, T{1}, T{0}};
    const Matrix left(2, 3, leftValues);
    const Matrix right(2, 3, rightValues);
    auto sum = left + right;
    const auto doubled = left + left;
    const auto chained = left + right + left;
    const bool correct = sum.rows() == 2 && sum.columns() == 3
        && sum.data() == std::vector<T>{T{7}, T{3}, T{0}, T{6}, T{1}, T{6}}
        && doubled.data() == std::vector<T>{T{2}, T{-4}, T{6}, T{8}, T{0}, T{12}}
        && chained.data() == std::vector<T>{T{8}, T{1}, T{3}, T{10}, T{1}, T{12}};
    sum(0, 0) = T{99};
    return correct && left.data() == leftValues && right.data() == rightValues;
}

bool testAdditionDimensionMismatch()
{
    const auto rejected = [](int ar, int ac, int br, int bc) {
        const numlab::Matrix<double> left(ar, ac);
        const numlab::Matrix<double> right(br, bc);
        try {
            (void)(left + right);
        } catch (const std::invalid_argument&) {
            return true;
        } catch (...) {
            return false;
        }
        return false;
    };
    return rejected(2, 3, 1, 3) && rejected(2, 3, 2, 4)
        && rejected(2, 3, 3, 2) && rejected(0, 3, 0, 4)
        && rejected(3, 0, 4, 0);
}

bool testEmptyAddition()
{
    for (const auto& shape : {std::pair<int, int>{0, 0}, {0, 3}, {3, 0}}) {
        const numlab::Matrix<int> left(shape.first, shape.second);
        const numlab::Matrix<int> right(shape.first, shape.second);
        const auto sum = left + right;
        if (sum.rows() != shape.first || sum.columns() != shape.second
            || !sum.data().empty()) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool testSubtraction()
{
    using Matrix = numlab::Matrix<T>;
    static_assert(std::is_same_v<decltype(std::declval<const Matrix&>()
        - std::declval<const Matrix&>()), Matrix>,
        "Subtraction must return a new matrix by value");
    std::vector<T> leftValues{T{1}, T{-2}, T{3}, T{4}, T{0}, T{6}};
    std::vector<T> rightValues{T{6}, T{5}, T{-3}, T{2}, T{1}, T{0}};
    std::vector<T> expected{T{-5}, T{-7}, T{6}, T{2}, T{-1}, T{6}};
    // Exact binary fractions detect accidental integer conversion in floating matrices.
    if constexpr (std::is_floating_point_v<T>) {
        leftValues[0] = T{1.5};
        rightValues[0] = T{0.25};
        expected[0] = T{1.25};
    }
    const Matrix left(2, 3, leftValues);
    const Matrix right(2, 3, rightValues);
    auto difference = left - right;
    const auto reversed = right - left;
    const auto self = left - left;
    const auto restored = (left - right) + right;
    bool correct = difference.rows() == 2 && difference.columns() == 3
        && difference.data() == expected && self.data() == std::vector<T>(6, T{})
        && restored.data() == leftValues;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        correct = correct && reversed.data()[i] == -expected[i];
    }
    difference(0, 0) = T{99};
    return correct && left.data() == leftValues && right.data() == rightValues;
}

bool testSubtractionDimensionMismatch()
{
    const auto rejected = [](int ar, int ac, int br, int bc) {
        const numlab::Matrix<double> left(ar, ac);
        const numlab::Matrix<double> right(br, bc);
        try {
            (void)(left - right);
        } catch (const std::invalid_argument&) {
            return true;
        } catch (...) {
            return false;
        }
        return false;
    };
    return rejected(2, 3, 1, 3) && rejected(2, 3, 2, 4)
        && rejected(2, 3, 3, 2) && rejected(0, 3, 0, 4)
        && rejected(3, 0, 4, 0);
}

bool testEmptySubtraction()
{
    for (const auto& shape : {std::pair<int, int>{0, 0}, {0, 3}, {3, 0}}) {
        const numlab::Matrix<int> left(shape.first, shape.second);
        const numlab::Matrix<int> right(shape.first, shape.second);
        const auto difference = left - right;
        if (difference.rows() != shape.first || difference.columns() != shape.second
            || !difference.data().empty()) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool testScalarMultiplication()
{
    using Matrix = numlab::Matrix<T>;
    static_assert(std::is_same_v<decltype(std::declval<const Matrix&>() * T{2}), Matrix>);
    std::vector<T> values{T{1}, T{-2}, T{3}, T{4}, T{0}, T{6}};
    const Matrix input(2, 3, values);
    auto scaled = input * T{-2};
    const auto zero = input * T{0};
    const auto identity = input * T{1};
    bool correct = scaled.rows() == 2 && scaled.columns() == 3
        && scaled.data() == std::vector<T>{T{-2}, T{4}, T{-6}, T{-8}, T{0}, T{-12}}
        && zero.data() == std::vector<T>(6, T{}) && identity.data() == values;
    if constexpr (std::is_floating_point_v<T>) {
        const auto fractional = input * T{0.5};
        correct = correct && fractional.data()
            == std::vector<T>{T{0.5}, T{-1}, T{1.5}, T{2}, T{0}, T{3}};
    }
    scaled(0, 0) = T{99};
    return correct && input.data() == values;
}

bool testEmptyScalarMultiplication()
{
    for (const auto& shape : {std::pair<int, int>{0, 0}, {0, 3}, {3, 0}}) {
        const numlab::Matrix<double> input(shape.first, shape.second);
        const auto scaled = input * 2.0;
        if (scaled.rows() != shape.first || scaled.columns() != shape.second
            || !scaled.data().empty()) {
            return false;
        }
    }
    return true;
}

bool testLargeIntegerScalarIdentity()
{
    // Exactly representable in long long, but not in a 53-bit double significand.
    std::vector<long long> values{9007199254740993LL, -9007199254740993LL};
    const numlab::Matrix<long long> input(1, 2, values);
    const auto scaled = input * 1LL;
    const bool correct = scaled.data() == values;
    if (!correct) {
        std::cout << "  expected first element " << values[0]
                  << ", actual " << scaled(0, 0) << '\n';
    }
    return correct && input.data() == values;
}

template<typename T>
bool testLeftScalarMultiplication()
{
    using Matrix = numlab::Matrix<T>;
    static_assert(std::is_same_v<decltype(T{2} * std::declval<const Matrix&>()), Matrix>);
    std::vector<T> values{T{1}, T{-2}, T{3}, T{4}, T{0}, T{6}};
    const Matrix input(2, 3, values);
    auto scaled = T{-2} * input;
    bool correct = scaled.rows() == 2 && scaled.columns() == 3
        && scaled.data() == std::vector<T>{T{-2}, T{4}, T{-6}, T{-8}, T{0}, T{-12}}
        && (T{0} * input).data() == std::vector<T>(6, T{})
        && (T{1} * input).data() == values;
    if constexpr (std::is_floating_point_v<T>) {
        correct = correct && (T{0.5} * input).data()
            == std::vector<T>{T{0.5}, T{-1}, T{1.5}, T{2}, T{0}, T{3}};
    }
    scaled(0, 0) = T{99};
    return correct && input.data() == values;
}

bool testEmptyLeftScalarMultiplication()
{
    for (const auto& shape : {std::pair<int, int>{0, 0}, {0, 3}, {3, 0}}) {
        const numlab::Matrix<double> input(shape.first, shape.second);
        const auto scaled = 2.0 * input;
        if (scaled.rows() != shape.first || scaled.columns() != shape.second
            || !scaled.data().empty()) {
            return false;
        }
    }
    return true;
}

template<typename Scalar, typename Matrix, typename = void>
struct CanMultiplyOnLeft : std::false_type {};

template<typename Scalar, typename Matrix>
struct CanMultiplyOnLeft<Scalar, Matrix,
    std::void_t<decltype(std::declval<Scalar>() * std::declval<const Matrix&>())>>
    : std::true_type {};

template<typename Matrix>
bool testIntegerLiteralOnLeft()
{
    if constexpr (CanMultiplyOnLeft<int, Matrix>::value) {
        Matrix input(1, 2);
        input(0, 0) = 1.5;
        input(0, 1) = -0.25;
        const auto scaled = 2 * std::as_const(input);
        return scaled.rows() == 1 && scaled.columns() == 2
            && scaled(0, 0) == 3.0 && scaled(0, 1) == -0.5
            && input(0, 0) == 1.5 && input(0, 1) == -0.25;
    } else {
        std::cout << "  int * Matrix<double> is not a valid expression\n";
        return false;
    }
}

int main()
{
    int passed = 0;
    int total = 0;
    const auto check = [&](const char* name, bool correct) {
        ++total;
        passed += correct;
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    };
    check("int zero construction and access", testZeroConstruction<int>());
    check("float zero construction and access", testZeroConstruction<float>());
    check("double zero construction and access", testZeroConstruction<double>());
    check("int transpose preserves type and values", testTranspose<int>());
    check("float transpose preserves type and values", testTranspose<float>());
    check("double transpose preserves type and values", testTranspose<double>());
    check("int addition owns result and supports self and chained sums", testAddition<int>());
    check("float addition owns result and supports self and chained sums", testAddition<float>());
    check("double addition owns result and supports self and chained sums", testAddition<double>());
    check("addition rejects incompatible shapes", testAdditionDimensionMismatch());
    check("empty addition preserves shape", testEmptyAddition());
    check("int subtraction preserves order and owns result", testSubtraction<int>());
    check("float subtraction preserves fractions and owns result", testSubtraction<float>());
    check("double subtraction preserves fractions and owns result", testSubtraction<double>());
    check("subtraction rejects incompatible shapes", testSubtractionDimensionMismatch());
    check("empty subtraction preserves shape", testEmptySubtraction());
    check("int scalar multiplication preserves shape and input", testScalarMultiplication<int>());
    check("float scalar multiplication preserves fractions and input", testScalarMultiplication<float>());
    check("double scalar multiplication preserves fractions and input", testScalarMultiplication<double>());
    check("empty scalar multiplication preserves shape", testEmptyScalarMultiplication());
    check("large integer multiplication by one preserves value", testLargeIntegerScalarIdentity());
    check("int left scalar multiplication owns result", testLeftScalarMultiplication<int>());
    check("float left scalar multiplication owns result", testLeftScalarMultiplication<float>());
    check("double left scalar multiplication owns result", testLeftScalarMultiplication<double>());
    check("empty left scalar multiplication preserves shape", testEmptyLeftScalarMultiplication());
    check("integer literal on left accepts a double matrix", testIntegerLiteralOnLeft<numlab::Matrix<double>>());
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
