@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Set these environment variables before running to use a different installation.
if not defined NUMLAB_CMAKE_EXE set "NUMLAB_CMAKE_EXE=C:\Qt\Tools\CMake_64\bin\cmake.exe"
if not defined NUMLAB_NINJA_EXE set "NUMLAB_NINJA_EXE=C:\msys64\clang64\bin\ninja.exe"
if not defined NUMLAB_MINGW_BIN set "NUMLAB_MINGW_BIN=C:\Qt\Tools\mingw1310_64\bin"
if not defined NUMLAB_QT_PREFIX set "NUMLAB_QT_PREFIX=C:\Qt\6.11.2\mingw_64"

for %%I in ("%~dp0.") do set "projectDir=%%~fI"
if not defined NUMLAB_BUILD_DIR set "NUMLAB_BUILD_DIR=%projectDir%\build-gui"
set "guiExe=%NUMLAB_BUILD_DIR%\apps\numlab_gui\numlab_gui.exe"
set "pauseAtEnd=1"
set "runApp=0"

:parse_args
if "%~1"=="" goto :configure
if /i "%~1"=="--run" (
    set "runApp=1"
) else if /i "%~1"=="--no-pause" (
    set "pauseAtEnd=0"
) else (
    echo Usage: Build-Qt.cmd [--run] [--no-pause]
    exit /b 2
)
shift
goto :parse_args

:configure
for %%F in ("%NUMLAB_CMAKE_EXE%" "%NUMLAB_NINJA_EXE%" "%NUMLAB_MINGW_BIN%\g++.exe" "%NUMLAB_QT_PREFIX%\lib\cmake\Qt6\Qt6Config.cmake") do (
    if not exist "%%~F" (
        echo ERROR: Required file not found: "%%~F"
        goto :failed
    )
)

set "PATH=%NUMLAB_MINGW_BIN%;%NUMLAB_QT_PREFIX%\bin;%PATH%"
echo Configuring NumLab with Qt...
"%NUMLAB_CMAKE_EXE%" -S "%projectDir%" -B "%NUMLAB_BUILD_DIR%" -G Ninja ^
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=%NUMLAB_NINJA_EXE%" ^
    "-DCMAKE_CXX_COMPILER:FILEPATH=%NUMLAB_MINGW_BIN%\g++.exe" ^
    "-DCMAKE_PREFIX_PATH:PATH=%NUMLAB_QT_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Debug -DNUMLAB_BUILD_GUI=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
if errorlevel 1 goto :failed

echo Building numlab_gui...
"%NUMLAB_CMAKE_EXE%" --build "%NUMLAB_BUILD_DIR%" --target numlab_gui
if errorlevel 1 goto :failed
if not exist "%guiExe%" (
    echo ERROR: The built application was not found at "%guiExe%".
    goto :failed
)

echo.
echo Build complete: "%guiExe%"
if "%runApp%"=="1" (
    set "QT_PLUGIN_PATH=%NUMLAB_QT_PREFIX%\plugins"
    start "" "%guiExe%"
    if errorlevel 1 goto :failed
)
if "%pauseAtEnd%"=="1" pause
exit /b 0

:failed
echo.
echo NumLab Qt build or launch failed. See the error above.
if "%pauseAtEnd%"=="1" pause
exit /b 1
