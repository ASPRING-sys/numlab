#pragma once

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace numlab::test {

inline constexpr double kTolerance = 1e-9;

inline bool nearlyEqual(double lhs, double rhs)
{
    return std::abs(lhs - rhs) <= kTolerance;
}

inline void printMatrix(const std::vector<double>& values, int rows, int cols)
{
    for (int r = 0; r < rows; ++r) {
        std::cout << "    [";
        for (int c = 0; c < cols; ++c) {
            if (c != 0) {
                std::cout << ", ";
            }
            std::cout << std::setw(8) << values[r * cols + c];
        }
        std::cout << "]\n";
    }
}

inline bool sameMatrix(const std::vector<double>& actual,
                const std::vector<double>& expected)
{
    if (actual.size() != expected.size()) {
        return false;
    }

    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (!nearlyEqual(actual[i], expected[i])) {
            return false;
        }
    }
    return true;
}

}  // namespace numlab::test
