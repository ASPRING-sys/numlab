#pragma once

#include "numlab/core/matrix.h"
#include "numlab/linalg/tolerance.h"
#include <optional>
#include <limits>

namespace numlab::linalg {

    // Returns nullopt for a non-square matrix, and 1 for a 0x0 matrix.
    std::optional<double> determinant(const Matrix<double>& matrix);
  
}  // namespace numlab::linalg
