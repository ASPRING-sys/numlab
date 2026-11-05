#include "numlab/linalg/lu.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/tolerance.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace numlab::linalg {

    // TODO：在此定义 lu_decompose。
    // 第一步：将输入复制到 U，并将 L 初始化为同阶单位矩阵。
    // 随后在 U 上消元，将消元倍数记录到 L 的对应位置。
    LUResult lu_decompose(const Matrix<double>& matrix)
    {
        const int m = matrix.rows();
        const int n = matrix.columns();
        numlab::Matrix<double> U = matrix;
        numlab::Matrix<double> L(m, m);
        numlab::Matrix<double> P(m, m);
        for (int i = 0;i < m;i++) {
            L(i, i) = 1.0;
        }
        for (int i = 0;i < m;i++) {
            P(i, i) = 1.0;
        }
        numlab::linalg::Tolerance tolerance{};
        tolerance.absolute = 0.0;
        tolerance.relative = 10.0 * std::max(m, n) * std::numeric_limits<double>::epsilon();
        numlab::linalg::ReductionResult result{};
        result = numlab::linalg::gaussian_elimination(U, U.columns(), tolerance);

        //通过records的数据完成L,U的构造
        for (auto i : result.eliminationRecords) {
            L(i.targetRow, i.pivotRow) = i.factor;
        }

        U = numlab::Matrix<double>(m, n, result.data);
        //构造行交换矩阵P
        for (auto i : result.rowExchangeRecords) {
            for (int j = 0;j < m;j++) {
                std::swap(P(i.row1, j), P(i.row2, j));
            }
            for (int j = 0;j < i.row2;j++) {
                std::swap(L(i.row1, j), L(i.row2, j));
            }
        }

        return { L,U,P };
    }
}  // namespace numlab::linalg
