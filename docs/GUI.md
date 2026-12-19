# NumLab Qt 界面

界面直接调用现有 `core` 和 `linalg`，计算时保留输入矩阵。

## 使用

界面按“选择运算、输入矩阵、计算结果”分区：左侧输入、右侧查看结果，复制按钮在结果区内。
程序使用固定浅色控件配色，避免系统深色主题导致白底白字；计算区在未运行时显示引导信息。

1. 在“运算”下拉框中选择功能，点击“填入示例”可以先试算。
2. 设置矩阵 A 的行列数并填写元素。加法、减法、矩阵乘法会显示矩阵 B；数乘会显示标量 k；求解会显示右端向量 b。
3. 点击“计算”显示结果，点击“复制结果”复制数值。矩阵按制表符分列、换行符分行，可以粘贴到表格。
4. 使用“LU 分解 PA ≈ LU”时，点击结果区域右上角并排的 L、U、P 选项；“复制结果”复制当前显示的矩阵。

输入支持负数、小数和科学计数法，行列数范围为 1～20。新增加的单元格初始为 0；已有元素保留。编辑单元格时，方向键保存当前输入并移动到相邻格。结果只读；改变输入、维度或运算会清除旧结果。

输入和结果都用方括号显示矩阵，不显示行列标题和网格线。数字居中，输入、编辑和结果的字号一致。小矩阵按内容排列，较大的矩阵可以在区域内滚动。

| 运算 | 条件与输出 |
| --- | --- |
| 行列式 | A 为方阵，输出 det(A) |
| 转置 | 支持矩形矩阵，输出 Aᵀ |
| 矩阵加减 | A、B 行列数分别相同，输出 A+B 或 A−B |
| 数乘 | k 为有限数值，输出 A×k |
| 矩阵乘法 | A 的列数等于 B 的行数，输出 A×B |
| 高斯消元 | 输出行阶梯形、数值秩及换行次数；不进行最简阶梯形化简 |
| 方程组 | 求 Ax=b，b 为列向量，行数自动随 A 同步；唯一解显示 x 和最大绝对残差，无解及无穷多解显示说明 |
| LU 分解 | 支持方阵和矩形矩阵，输出单位下三角矩阵 L、消元结果 U 和行置换矩阵 P，使 PA ≈ LU |

非法元素会提示矩阵及具体行列位置。界面拒绝 NaN、无穷大和非数值输入，非有限计算结果会提示调整输入尺度。高斯消元采用底层容差接口，界面的相对容差为 `10 * max(rows, cols) * epsilon(double)`、绝对容差为 0；方程组使用现有求解器的容差策略。秩和解的分类受浮点容差影响。

## 构建及运行

Windows 下双击项目根目录的 `Build-Qt.cmd` 即可构建。脚本使用本机已验证的 Qt 和 MinGW 安装位置，复用 `build-gui`，构建完成后打印程序路径。也可以从终端运行：

```powershell
.\Build-Qt.cmd --run --no-pause
```

`--run` 会在构建成功后启动界面，并为该进程设置 Qt 运行路径；`--no-pause` 适合在已打开的终端中运行。安装位置不同的机器可通过环境变量 `NUMLAB_CMAKE_EXE`、`NUMLAB_NINJA_EXE`、`NUMLAB_MINGW_BIN` 和 `NUMLAB_QT_PREFIX` 覆盖默认路径；`NUMLAB_BUILD_DIR` 可指定另一个构建目录。

需要 C++17、CMake、Qt 6 Widgets；启用测试时需要 Qt 6 Test。数学库自身不依赖 Qt。Windows 下须使用与 Qt 配套的编译器。

本机 PowerShell 示例，从项目根目录执行：

```powershell
$env:Path = 'C:\Qt\6.11.2\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;' + $env:Path
cmake -S . -B build-gui -G Ninja `
  -DCMAKE_MAKE_PROGRAM=C:/msys64/clang64/bin/ninja.exe `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe `
  -DCMAKE_BUILD_TYPE=Debug -DNUMLAB_BUILD_GUI=ON `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64
cmake --build build-gui --target numlab_gui numlab_gui_tests
ctest --test-dir build-gui -L gui --output-on-failure
.\build-gui\apps\numlab_gui\numlab_gui.exe
```

如需从资源管理器直接打开，可部署 Qt 与编译器运行库到程序目录：

```powershell
& 'C:\Qt\6.11.2\mingw_64\bin\windeployqt.exe' --no-translations --compiler-runtime `
  '.\build-gui\apps\numlab_gui\numlab_gui.exe'
```

以上绝对路径为本机安装位置，更换机器需要调整。构建产物及部署的 DLL 不提交到 Git。

## 代码与验证

`apps/numlab_gui/main.cpp` 负责启动；`matrix_window.h/.cpp` 负责界面和输入输出转换。GUI 不修改底层数学算法。

`tests/gui/matrix_window_test.cpp` 通过实际控件和 Qt 键鼠事件测试九项运算、LU 结果切换、矩形矩阵、形状错误、无解/无穷多解、非法输入、结果溢出、剪贴板、输入同步、结果失效、清零及编辑提交。CTest 使用 offscreen 平台，测试无需手工打开窗口。

完整项目测试还包括底层 LU，界面测试通过不能代替 LU 阶段的验收。
