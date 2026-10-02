#pragma once

#include "numlab/core/matrix.h"
#include "numlab/linalg/tolerance.h"

namespace numlab::linalg {
    Matrix<double> solve(const Matrix<double>& A, const Matrix<double>& b);
}