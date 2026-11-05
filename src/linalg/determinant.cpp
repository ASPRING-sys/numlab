#include "numlab/linalg/determinant.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/tolerance.h"

#include <limits>

namespace numlab::linalg {

    std::optional<double> determinant(const Matrix<double>& matrix)
    {
        const int row = matrix.rows();
        const int col = matrix.columns();
        if (row != col) {
            return std::nullopt;
        }
        numlab::linalg::Tolerance tolerance{};
        tolerance.absolute = 0.0;
        tolerance.relative = 10.0 * row * std::numeric_limits<double>::epsilon();
        ReductionResult tempMat = gaussian_elimination(matrix, matrix.columns(), tolerance);
        double value = 1;
        int pivotRow = 0;
        int pivotCol = 0;
        while (pivotRow < row) {
            value *= tempMat.data[pivotRow * col + pivotCol];
            ++pivotRow;
            ++pivotCol;
        }
        if (tempMat.exchangeCount % 2 != 0) {
            value = -value;
        }
        return value;
    }


}  // namespace numlab::linalg
