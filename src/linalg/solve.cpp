#include "numlab/linalg/solve.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/tolerance.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace numlab::linalg
{
    Matrix<double> solve(const Matrix<double>& A, const Matrix<double>& b)
    {
        //格式检查
        if (A.rows() != b.rows() || b.columns() != 1) {
            throw std::out_of_range("size mismatch");
        }
        numlab::linalg::Tolerance tolerance{};
        tolerance.absolute = 0.0;
        tolerance.relative = 10.0 * std::max(A.rows(), A.columns()) * std::numeric_limits<double>::epsilon();
        //构造增广矩阵
        Matrix<double> augmented(A.rows(), A.columns() + b.columns());
        for (int i = 0;i < augmented.rows();i++) {
            for (int j = 0;j < augmented.columns();j++) {
                if (j == augmented.columns() - 1) {
                    augmented(i, j) = b(i, 0);
                    continue;
                }
                augmented(i, j) = A(i, j);
            }
        }
        //行化简增广矩阵
        ReductionResult tempMat = gaussian_elimination(augmented, A.columns(), tolerance);
        int augmentCol = A.columns() + 1;
        double rhsScale = 0;
        for (int i = 0;i < b.rows();i++) {
            rhsScale = std::max(rhsScale, std::abs(b(i, 0)));
        }
        for (int i = 0;i < A.rows();i++) {
            if (tempMat.pivotColums[i] == -1) {
                //矛盾式(系数全为0而末项非零)
                if (std::abs(tempMat.data[i * augmentCol + A.columns()]) > tolerance.absolute + tolerance.relative * rhsScale) {
                    throw std::invalid_argument("no answer");
                }
                continue;
            }
        }
        //比较主元列的个数与未知数个数
        int count = 0;
        Matrix<double> solutions(A.columns(), 1);
        for (auto i : tempMat.pivotColums) {
            if (i != -1) {
                count++;
            }
        }
        if (count < A.columns()) {
            throw std::invalid_argument("infinite solutions");
        }
        else if (count == A.columns()) {
            for (int i = A.rows() - 1;i >= 0;i--) {
                if (tempMat.pivotColums[i] == -1) {
                    continue;
                }
                int p = tempMat.pivotColums[i];
                //A(i,p)*x=A(i,augmentCol-1)
                double sum = 0;
                for (int j = p + 1;j < A.columns();j++) {
                    sum += tempMat.data[i * augmentCol + j] * solutions(j, 0);
                }
                solutions(p, 0) = (tempMat.data[i * augmentCol + augmentCol - 1] - sum) / tempMat.data[i * augmentCol + p];
            }
        }
        return solutions;
    }
} // namespace numlab::linalg
