#include "numlab/linalg/determinant.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/solve.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using Matrix = numlab::Matrix<double>;

template<typename Operation>
bool rejectsInput(Operation operation)
{
    try {
        operation();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

int main()
{
    int passed = 0, total = 0;
    const auto check = [&](const std::string& name, auto test) {
        ++total;
        bool correct = false;
        try { correct = test(); }
        catch (const std::exception& error) {
            std::cout << "  unexpected exception: " << error.what() << '\n';
        }
        passed += correct;
        std::cout << (correct ? "[PASS] " : "[FAIL] ") << name << '\n';
    };
    const double infinity = std::numeric_limits<double>::infinity();
    const double invalidValues[] = {std::numeric_limits<double>::quiet_NaN(), infinity, -infinity};
    const char* labels[] = {"NaN", "+infinity", "-infinity"};
    for (int k = 0; k < 3; ++k) {
        const double bad = invalidValues[k];
        const std::string suffix = std::string(" / ") + labels[k];
        // A late element catches validation that inspects only the first pivot.
        std::vector<double> av{1, 0, 0, bad}, goodAv{1, 0, 0, 1};
        std::vector<double> bv{1, bad}, goodBv{1, 2};
        std::vector<double> augmentedValues{1, 0, 1, 0, 1, bad};
        const Matrix a(2, 2, av), goodA(2, 2, goodAv);
        const Matrix b(2, 1, bv), goodB(2, 1, goodBv);
        const Matrix augmented(2, 3, augmentedValues);
        check("gaussian rejects nonfinite coefficient" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::gaussian_elimination(a, 2, {0, 1e-14}); });
        });
        check("gaussian validates RHS outside allowed pivot columns" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::gaussian_elimination(augmented, 2, {0, 1e-14}); });
        });
        check("zero allowed columns do not bypass validation" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::gaussian_elimination(a, 0, {0, 1e-14}); });
        });
        check("determinant rejects nonfinite square input" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::determinant(a); });
        });
        check("solve rejects nonfinite A" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::solve(a, goodB); });
        });
        check("solve rejects nonfinite b" + suffix, [&] {
            return rejectsInput([&] { (void)numlab::linalg::solve(goodA, b); });
        });
    }
    check("finite extremes and zero remain valid elimination inputs", [] {
        const double largest = std::numeric_limits<double>::max();
        const double smallest = std::numeric_limits<double>::denorm_min();
        for (double value : {0.0, largest, -largest, smallest, -smallest}) {
            std::vector<double> values{value};
            const Matrix matrix(1, 1, values);
            const auto result = numlab::linalg::gaussian_elimination(matrix, 1, {0, 0});
            if (result.data != values || matrix.data() != values
                || result.pivotColums != std::vector<int>{value == 0.0 ? -1 : 0}) return false;
        }
        return true;
    });
    std::cout << passed << '/' << total << " tests passed.\n";
    return passed == total ? 0 : 1;
}
