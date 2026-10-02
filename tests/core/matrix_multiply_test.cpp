#include "numlab/core/matrix.h"

#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<typename T>
bool testRectangularProduct()
{
    using Matrix = numlab::Matrix<T>;
    static_assert(std::is_same_v<decltype(std::declval<const Matrix&>()
        * std::declval<const Matrix&>()), Matrix>);
    std::vector<T> av{1, 2, 3, 4, 5, 6};
    std::vector<T> bv{7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
    std::vector<T> expected{74, 80, 86, 92, 173, 188, 203, 218};
    if constexpr (std::is_floating_point_v<T>) {
        for (auto& value : av) value *= T{0.5};
        for (auto& value : expected) value *= T{0.5};
    }
    const Matrix a(2, 3, av);
    const Matrix b(3, 4, bv);
    auto product = a * b;
    const bool correct = product.rows() == 2 && product.columns() == 4
        && product.data() == expected;
    product(0, 0) = T{-99};
    return correct && a.data() == av && b.data() == bv;
}

bool testSquareProducts()
{
    std::vector<int> av{1, 2, 3, 4}, bv{0, 1, 1, 0}, iv{1, 0, 0, 1};
    const numlab::Matrix<int> a(2, 2, av), b(2, 2, bv), identity(2, 2, iv);
    const numlab::Matrix<int> zero(2, 2);
    return (a * b).data() == std::vector<int>{2, 1, 4, 3}
        && (b * a).data() == std::vector<int>{3, 4, 1, 2}
        && (a * a).data() == std::vector<int>{7, 10, 15, 22}
        && (a * identity).data() == av && (identity * a).data() == av
        && (a * zero).data() == std::vector<int>(4, 0);
}

bool testDotAndOuterProducts()
{
    std::vector<int> rv{2, -1, 3}, cv{4, 5, -2};
    const numlab::Matrix<int> row(1, 3, rv), column(3, 1, cv);
    const auto dot = row * column;
    const auto outer = column * row;
    return dot.rows() == 1 && dot.columns() == 1 && dot(0, 0) == -3
        && outer.rows() == 3 && outer.columns() == 3
        && outer.data() == std::vector<int>{8, -4, 12, 10, -5, 15, -4, 2, -6};
}

bool testMismatch()
{
    const auto rejected = [](int ar, int ac, int br, int bc) {
        const numlab::Matrix<int> a(ar, ac), b(br, bc);
        try {
            (void)(a * b);
        } catch (const std::invalid_argument&) {
            return true;
        }
        return false;
    };
    return rejected(2, 3, 2, 3) && rejected(0, 3, 2, 0);
}

bool testEmptyProducts()
{
    const auto check = [](int m, int k, int n) {
        const numlab::Matrix<int> a(m, k), b(k, n);
        const auto product = a * b;
        return product.rows() == m && product.columns() == n
            && product.data() == std::vector<int>(static_cast<std::size_t>(m) * n, 0);
    };
    return check(0, 3, 4) && check(2, 3, 0) && check(2, 0, 4) && check(0, 0, 0);
}

bool testOversizedResult()
{
    // Inputs allocate no elements; the result must be rejected before allocation.
    const numlab::Matrix<int> a(50000, 0), b(0, 50000);
    try {
        (void)(a * b);
    } catch (const std::invalid_argument&) {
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
        try {
            correct = test();
        } catch (const std::exception& error) {
            std::cout << "  unexpected exception: " << error.what() << '\n';
        }
        passed += correct;
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    };
    check("int rectangular product and independent result", testRectangularProduct<int>);
    check("float rectangular product with fractions", testRectangularProduct<float>);
    check("double rectangular product with fractions", testRectangularProduct<double>);
    check("square products, order, identity and zero", testSquareProducts);
    check("dot and outer products", testDotAndOuterProducts);
    check("reject incompatible inner dimensions", testMismatch);
    check("zero dimensions preserve result shape", testEmptyProducts);
    check("reject oversized result", testOversizedResult);
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
