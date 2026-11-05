#pragma once

#include "numlab/core/matrix.h"

namespace numlab::linalg {

    // 当前阶段：不换行的 LU 分解，目标是 A = L * U。
    // 后续加入部分主元选取时，需要扩展结果以记录行交换。
    struct LUResult {
        Matrix<double> L;
        Matrix<double> U;
        Matrix<double> P;
    };

    // 仅声明，算法尚未实现。
    LUResult lu_decompose(const Matrix<double>& matrix);

}  // namespace numlab::linalg
