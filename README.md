# NumLab

用于学习现代 C++、线性代数与数值计算的项目。支持矩阵基础运算、带部分主元选取的高斯消元、行列式、线性方程组求解和带行置换的 LU 分解，并提供 Qt 图形界面。

`Matrix<T>` 使用连续内存存储，支持多种元素类型；消元、求解和 LU 等数值算法当前使用 `Matrix<double>`。

## 直接下载体验

打开 [Releases 下载页](https://github.com/ASPRING-sys/numlab/releases)，下载 **Windows-x64 ZIP**，
全部解压后双击 **NumLab.exe**。不需要安装 Qt、CMake 或编译器。
不要选择 GitHub 自动生成的 Source code 源码包来运行程序。

选择运算后点击“填入示例 → 计算”即可试用；LU 的结果区可切换 L、U、P。
本版支持唯一解计算，并提示无解或无穷多解；通解、矩阵求逆和 CSV 导出仍在开发计划中。
支持的运行环境为 64 位 Windows 10/11。更多说明见 [分发与打包](docs/RELEASE.md)。

## 目录

```text
linear_algebra_tools/             项目目录暂时保留原名
├── CMakeLists.txt
├── Build-Qt.cmd                 本机一键构建 Qt 界面
├── Package-Qt.cmd               本机一键构建并打包 Windows 体验版
├── include/numlab/
│   ├── core/matrix.h             Matrix<T> 的接口与模板实现
│   └── linalg/
│       ├── gaussian_elimination.h
│       ├── determinant.h
│       ├── solve.h
│       ├── lu.h
│       └── tolerance.h
├── src/
│   └── linalg/
│       ├── gaussian_elimination.cpp
│       ├── determinant.cpp
│       ├── solve.cpp
│       └── lu.cpp
├── apps/numlab_gui/              Qt 界面，可选构建
├── tests/                       core、linalg、GUI 测试
├── packaging/                   体验版说明与依赖声明
├── scripts/                     打包脚本
└── docs/                        架构、GUI、路线图与分发说明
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

数学库测试使用轻量的 C++ 测试程序，尚未迁移至 GoogleTest。CTest 注册 9 个数学库测试；开启 Qt 界面后增加浅色和深色系统配色下的 2 组 GUI 测试，覆盖实际控件和键鼠交互。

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
| `matrix.rowReduction()` | `numlab::linalg::gaussian_elimination(matrix, allowedCol, tolerance)` |
| `matrix.Determination()` | `numlab::linalg::determinant(matrix)` |
| `numlab::ReductionResult` | `numlab::linalg::ReductionResult` |
| `matrix.Transposition()` | 保留此接口，归属 `core` |

调用消元或行列式需另外包含对应的 `numlab/linalg/` 头文件。算法通过 `const Matrix&` 读取矩阵，使用副本运算。

构建目标分别为 `numlab_core`、`numlab_linalg`，供其他 CMake 目标链接的别名是 `numlab::core`、`numlab::linalg`。`numlab_tests` 是编译测试程序的汇总目标，实际运行测试使用 CTest。

后续职责与迁移说明见 [架构文档](docs/ARCHITECTURE.md)，尚未实现的内容见 [路线图](docs/ROADMAP.md)。
