#pragma once
#include <limits>
namespace numlab::linalg {
    struct Tolerance {
        double absolute{};
        double relative{};
    };
}
