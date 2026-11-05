#include "numlab/linalg/gaussian_elimination.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace numlab::linalg {

    //换行操作
    void rowExchange(std::vector<double>& data, int row, int col, int row1, int row2)
    {
        if (row < 2 || row1 == row2) {
            return;
        }
        double temp = 0;
        int base1 = row1 * col;
        int base2 = row2 * col;
        for (int i = 0; i < col; ++i) {
            temp = data[base1 + i];
            data[base1 + i] = data[base2 + i];
            data[base2 + i] = temp;
        }
    }

    void elimination(std::vector<double>& res, int row, int col, int pivotRow, int pivotCol, std::vector<EliminationRecord>& records)
    {
        double factor{};
        EliminationRecord record;
        for (int targetRow = pivotRow + 1; targetRow < row; ++targetRow) {
            factor =
                res[targetRow * col + pivotCol] /
                res[pivotRow * col + pivotCol];

            for (int j = pivotCol; j < col; ++j) {
                res[targetRow * col + j] -=
                    factor * res[pivotRow * col + j];
            }
            record = { factor,targetRow,pivotRow };
            records.push_back(record);
        }
    }



    ReductionResult gaussian_elimination(const Matrix<double>& matrix, int allowedCol, numlab::linalg::Tolerance tolerance)
    {
        if (!std::isfinite(tolerance.absolute) || tolerance.absolute < 0.0) {
            throw std::invalid_argument("absolute tolerance must be finite and non-negative");
        }
        if (!std::isfinite(tolerance.relative) || tolerance.relative < 0.0) {
            throw std::invalid_argument("relative tolerance must be finite and non-negative");
        }

        for (double i : matrix.data()) {
            if (!std::isfinite(i)) {
                throw std::invalid_argument("invalid factor");
            }
        }
        ReductionResult result{ matrix.data(), 0 };

        auto& res = result.data;
        const int row = matrix.rows();
        const int col = matrix.columns();

        result.pivotColums.assign(row, -1);

        if (matrix.columns() < allowedCol || allowedCol < 0) {
            throw std::invalid_argument("wrong parameter");
        }

        //增加浮点容差
        double scale = 0;
        for (int i = 0;i < matrix.rows();i++) {
            for (int j = 0;j < allowedCol;j++) {
                scale = std::max(scale, std::abs(matrix(i, j)));
            }
        }

        int pivotRow = 0;
        int pivotCol = 0;

        for (pivotCol = 0; pivotCol < allowedCol; ++pivotCol) {
            if (pivotRow == row) {
                return result;
            }
            int bestRow = pivotRow;
            double bestAbs = std::abs(res[pivotRow * col + pivotCol]);

            for (int r = pivotRow + 1; r < row; ++r) {
                const double candidateAbs = std::abs(res[r * col + pivotCol]);
                if (candidateAbs > bestAbs) {
                    bestAbs = candidateAbs;
                    bestRow = r;
                }
            }

            if (bestAbs <= tolerance.absolute + tolerance.relative * scale) {
                continue;
            }
            if (bestRow != pivotRow) {
                rowExchange(res, row, col, bestRow, pivotRow);
                result.rowExchangeRecords.push_back({ bestRow, pivotRow,pivotCol });
                ++result.exchangeCount;
            }

            elimination(res, row, col, pivotRow, pivotCol, result.eliminationRecords);
            result.pivotColums[pivotRow] = pivotCol;
            ++pivotRow;
        }
        return result;
    }

}  // namespace numlab::linalg
