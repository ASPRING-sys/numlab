#pragma once

#include "numlab/core/matrix.h"
#include "numlab/linalg/tolerance.h"
#include <vector>

namespace numlab::linalg {
    //记录factor在L矩阵中的位置
    struct EliminationRecord {
        double factor{};
        int targetRow{};
        int pivotRow{};
    };
    struct ReductionResult {
        std::vector<double> data;
        int exchangeCount = 0;
        std::vector<int> pivotColums{};
        std::vector<EliminationRecord> records{};
    };

    // Returns row-echelon data in row-major order, with the input dimensions.
    // Partial pivoting is performed on a copy; the input matrix is unchanged.
    ReductionResult gaussian_elimination(const Matrix<double>& matrix, int allowedCol, numlab::linalg::Tolerance tolerance);

}  // namespace numlab::linalg
