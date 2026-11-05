# NumLab

用于学习现代 C++、线性代数与数值计算的项目。当前支持矩阵存储、元素访问、转置、带部分主元选取的高斯消元和行列式计算。

当前 `numlab::Matrix` 使用 `double`，尚未模板化。目录拆分不代表 `Matrix<T>`、四则运算或求解器已经完成。

## 目录

```text
linear_algebra_tools/             项目目录暂时保留原名
├── CMakeLists.txt
├── include/numlab/
│   ├── core/matrix.h             Matrix 的公开接口
│   └── linalg/
│       ├── gaussian_elimination.h
│       └── determinant.h
├── src/
│   ├── core/matrix.cpp           元素访问、转置
│   └── linalg/
│       ├── gaussian_elimination.cpp
│       └── determinant.cpp
├── apps/numlab_gui/              原有 Qt 界面，可选构建
├── tests/
│   ├── core/matrix_test.cpp
│   ├── linalg/gaussian_test.cpp
│   ├── linalg/determinant_test.cpp
│   └── test_support.h
└── docs/
    ├── ARCHITECTURE.md
    └── ROADMAP.md
```

父目录 `D:/Labs/AGENTS.md` 是项目设计与协作约定的来源。

## 构建与测试

需要 CMake 3.16 或更新版本，以及支持 C++17 的编译器。默认启用测试、关闭 GUI，数学库与测试不要求安装 Qt。

在本目录运行，使用与编译器匹配的开发环境：

```sh
cmake -S . -B build-core -DNUMLAB_BUILD_GUI=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

只编译库可以设置 `-DBUILD_TESTING=OFF`。多配置生成器需要在构建时指定 `--config Debug`，运行 CTest 时指定 `-C Debug`。

本机已验证的 Windows / Qt MinGW 配置示例（PowerShell）：

```powershell
$env:Path = 'C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;' + $env:Path
cmake -S . -B build-core -G Ninja `
  -DCMAKE_MAKE_PROGRAM=C:/msys64/clang64/bin/ninja.exe `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
  -DCMAKE_BUILD_TYPE=Debug -DNUMLAB_BUILD_GUI=OFF `
  -DCMAKE_CXX_FLAGS=-D_GLIBCXX_ASSERTIONS
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

GCC/Clang 目标默认开启 `-Wall -Wextra -Wpedantic`，MSVC 开启 `/W4`。示例中的 `_GLIBCXX_ASSERTIONS` 用于 libstdc++ 容器边界检查。MinGW 的 CTest 环境会优先查找当前编译器所在目录的运行库，避免多个编译器安装混用 DLL。

测试当前保留轻量的 C++ 测试程序，尚未迁移至 GoogleTest。CTest 注册三个测试程序，内部共 52 项检查：核心 27 项、消元 16 项、行列式及元素写入后的算法验证 9 项。

```sh
ctest --test-dir build-core -L core --output-on-failure
ctest --test-dir build-core -L linalg --output-on-failure
```

## 可选 Qt 界面

界面支持行列式、转置、矩阵加减、数乘、矩阵乘法、高斯消元、方程组求解和带行交换的 LU 分解，提供双矩阵输入、示例填充及结果复制。使用说明见 [Qt 界面说明](docs/GUI.md)。

Windows 下可以双击项目根目录的 [Build-Qt.cmd](Build-Qt.cmd) 开启 Qt 并构建界面。在终端运行 `./Build-Qt.cmd --run --no-pause` 可在构建后启动程序。

设置 `NUMLAB_BUILD_GUI=ON` 才会查找 Qt 6 Widgets。启用测试时还需要 Qt 6 Test；界面测试可用 `ctest --test-dir build-gui -L gui --output-on-failure` 单独运行。在本机使用与 Qt 配套的 MinGW：

```powershell
cmake -S . -B build-gui -G Ninja `
  -DCMAKE_MAKE_PROGRAM=C:/msys64/clang64/bin/ninja.exe `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
  -DCMAKE_BUILD_TYPE=Debug -DNUMLAB_BUILD_GUI=ON `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64
cmake --build build-gui
$env:Path = 'C:\Qt\6.11.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + $env:Path
.\build-gui\apps\numlab_gui\numlab_gui.exe
```

原有 `build/` 和 IDE 配置未删除。旧构建目录可能保留旧可执行文件；请重新配置本目录的 `CMakeLists.txt`，使用新目标 `numlab_gui`，或使用上述独立构建目录。

## 接口迁移

| 旧接口 | 拆分后 |
| --- | --- |
| `#include "Matrix.h"` | `#include "numlab/core/matrix.h"` |
| `matrix.rowReduction()` | `numlab::linalg::gaussian_elimination(matrix)` |
| `matrix.Determination()` | `numlab::linalg::determinant(matrix)` |
| `numlab::ReductionResult` | `numlab::linalg::ReductionResult` |
| `matrix.Transposition()` | 保留此接口，归属 `core` |

调用消元或行列式需另外包含对应的 `numlab/linalg/` 头文件。算法通过 `const Matrix&` 读取矩阵，使用副本运算。

构建目标分别为 `numlab_core`、`numlab_linalg`，供其他 CMake 目标链接的别名是 `numlab::core`、`numlab::linalg`。`numlab_tests` 是编译三个测试程序的汇总目标，实际运行测试使用 CTest。

后续职责与迁移说明见 [架构文档](docs/ARCHITECTURE.md)，尚未实现的内容见 [路线图](docs/ROADMAP.md)。
