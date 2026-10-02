# 模块边界与迁移说明

## 依赖方向

```text
numlab_gui → numlab_linalg → numlab_core
```

- `numlab_core` 管理矩阵数据、尺寸、元素访问和转置，不包含消元、行列式或 Qt 依赖。
- `numlab_linalg` 通过 Matrix 的公开访问接口读取尺寸和数据，提供独立数学函数。
- Qt 应用负责输入、显示和交互，仅调用底层公开接口。
- 核心测试只链接 `numlab_core`，消元与行列式测试链接 `numlab_linalg`。

后续扩展数值算法、解析器和展示层时，沿用此方向；底层不读取终端输入，不弹出窗口，不引用上层模块。

## 文件分工

| 文件 | 职责 |
| --- | --- |
| `include/numlab/core/matrix.h` | Matrix 类型、现有构造与访问接口 |
| `src/core/matrix.cpp` | 转置、可读写及只读元素访问 |
| `include/numlab/linalg/gaussian_elimination.h` | 消元接口与 `ReductionResult` |
| `src/linalg/gaussian_elimination.cpp` | 部分主元选取、行交换、消元 |
| `include/numlab/linalg/determinant.h` | 行列式接口 |
| `src/linalg/determinant.cpp` | 复用消元结果计算行列式 |
| `apps/numlab_gui/main.cpp` | 原有 Qt 矩阵计算器 |
| `tests/core/matrix_test.cpp` | 构造、访问、转置验证 |
| `tests/linalg/gaussian_test.cpp` | 消元结果、换行次数、数据独立性 |
| `tests/linalg/determinant_test.cpp` | 行列式、数值回归、写入后的算法验证 |

数组换行和单步消元函数放在消元实现文件的匿名命名空间中；它们不再是 Matrix 成员，也不属于公开 API。

## 2026-09-06 拆分范围

本次将原 `Matrix.h`、`solutions.cpp`、`tests.cpp` 和 `app/main.cpp` 的实现迁入以上目录，并同步调用方和 CMake。原项目路径 `linear_algebra_tools` 保留，以免同时改变用户的工程位置。

保留原有计算行为：

- 连续、按行存储的 `double` 数据；维度及下标仍使用 `int`。
- 构造参数校验、元素访问越界异常、矩形转置。
- 消元在数据副本上执行，按列选择剩余行中绝对值最大的主元，记录实际换行次数。
- 非方阵行列式返回 `std::nullopt`，奇异矩阵案例返回零，0×0 行列式沿用值 1。
- `ReductionResult.data` 的布局和尺寸对应输入矩阵，`exchangeCount` 属于本次结果。
- GUI 的输入表格、键盘导航与显示逻辑保持原实现，只迁移头文件和算法调用。

本次修改的是模块归属和调用接口，没有实现 `Matrix<T>`、新构造函数、新数学算法或性能优化。已有对象的拷贝/移动语义、浮点误差策略也未在本次改写。

## 测试组织

原有 52 项运行检查按模块分为三个测试程序。共享比较和打印函数位于 `tests/test_support.h`；编译期检查保留在核心测试中，确认元素访问的引用类型和 const 限制。

依赖方向同样由构建验证：`numlab_core_tests` 不链接 `numlab_linalg` 或 Qt。关闭 GUI 时，配置过程不查找 Qt。开启 GUI 时，复用相同的核心库、算法库和测试。

## 后续模板化

`Matrix<T>` 尚未实现。未来模板化时，模板定义需对实例化它的源文件可见，通常放在头文件或由头文件包含的实现文件中。无需为了保持 `.cpp` 文件数量而强行分离模板定义。

矩阵存储类型和算法支持类型应分别设计：整数矩阵可以执行基本存储和加减乘，浮点消元的除法不能直接改成整数除法。
