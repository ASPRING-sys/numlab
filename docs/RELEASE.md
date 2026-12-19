# 给队友下载体验

体验版下载入口：https://github.com/ASPRING-sys/numlab/releases

队友选择带有 `Windows-x64` 的 ZIP 文件，全部解压后双击 `NumLab.exe` 即可。
不需要安装 Qt 或 C++ 环境。GitHub 自动生成的 Source code 压缩包是源码，不能直接运行。
当前包面向 64 位 Windows 10/11，其他系统尚未提供运行包。

## 本机重新打包

双击项目根目录的 `Package-Qt.cmd`。脚本会在单独的 Release 构建目录编译，
运行全部测试，收集 Qt 和 MinGW 运行文件，然后在 `build-packages` 中生成 ZIP
和 SHA-256 校验文件。它不会自动上传，也不会关闭正在运行的开发版。

也可以运行 `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/Package-Qt.ps1`。
工具安装路径与 `Build-Qt.cmd` 使用同一组 `NUMLAB_*` 环境变量。
打包还需要本机 Qt 文档和 SPDX 文件，用于随包提供依赖声明。

每份运行包包含使用说明和 `build-info.json`。发布前应验证解压后的程序能在
移除 Qt/MinGW 环境路径后启动。程序与 DLL 必须一起分发。
