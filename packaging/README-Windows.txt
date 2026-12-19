NumLab 数值计算实验室 · Windows 64 位体验版

开始使用
1. 将整个 ZIP 解压到一个文件夹，不要直接在压缩包里面运行。
2. 双击 NumLab.exe。无需安装 Qt、编译器或配置环境变量。
3. 选择一种运算，点击“填入示例”，再点击“计算”。

当前可体验
行列式、转置、矩阵加减、数乘、矩阵乘法、高斯消元、方程组唯一解、LU 分解。
LU 分解完成后可点击 L / U / P 切换结果。
支持逐格输入、方向键换格和复制当前结果。

开发中的功能
矩阵求逆、CSV 文件导出、无穷多解的特解与齐次解空间基尚未接入本版。
当前遇到无解或无穷多解的方程组，会给出分类提示。

运行要求
64 位 Windows 10 / Windows 11。
请保留 NumLab.exe 旁边的 DLL 文件和 platforms、styles 等文件夹。
不要只把 NumLab.exe 单独复制出去；分享时请发送完整 ZIP。

首次启动提示
本体验版尚未进行代码签名，Windows 可能显示 SmartScreen 应用信誉提示。
请先核对下载来源和 Release 附带的 SHA-256 校验值，仅在确认信任后自行决定是否运行。
不需要关闭 Defender、SmartScreen 或修改系统安全策略。

反馈时请附上：使用的运算、输入矩阵、预期结果以及实际显示的结果。
具体构建来源见 build-info.json。
项目地址：https://github.com/ASPRING-sys/numlab

依赖说明见 THIRD-PARTY-NOTICES.md 和 licenses 文件夹。
