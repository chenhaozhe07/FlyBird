@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
cd /d "%~dp0"

echo ============================================================
echo  FlyBird - Windows 一键构建（需要本机已安装 Qt 6）
echo ============================================================
echo.

rem ---------- 1. 查找 qmake ----------
set "QMAKE=%~1"
if not defined QMAKE if defined QTDIR if exist "%QTDIR%\bin\qmake.exe" set "QMAKE=%QTDIR%\bin\qmake.exe"
if not defined QMAKE if defined QT_DIR if exist "%QT_DIR%\bin\qmake.exe" set "QMAKE=%QT_DIR%\bin\qmake.exe"
if not defined QMAKE (
    for /f "delims=" %%Q in ('where qmake 2^>nul') do if not defined QMAKE set "QMAKE=%%Q"
)
if not defined QMAKE (
    for /f "delims=" %%Q in ('dir /b /s "C:\Qt\*\*\bin\qmake.exe" 2^>nul') do if not defined QMAKE set "QMAKE=%%Q"
)
if not defined QMAKE (
    for /f "delims=" %%Q in ('dir /b /s "D:\Qt\*\*\bin\qmake.exe" 2^>nul') do if not defined QMAKE set "QMAKE=%%Q"
)
if not defined QMAKE (
    echo [错误] 找不到 qmake。
    echo 请先安装 Qt 6，或者手动告诉脚本 qmake 在哪里：
    echo     build_windows.bat "C:\Qt\6.10.0\mingw_64\bin\qmake.exe"
    pause
    exit /b 1
)
for %%P in ("%QMAKE%") do set "QTBIN=%%~dpP"
echo [1/4] qmake: %QMAKE%

rem ---------- 2. 查找 make ----------
set "MAKE_EXE="
where mingw32-make >nul 2>nul && set "MAKE_EXE=mingw32-make"
if not defined MAKE_EXE if exist "%QTBIN%mingw32-make.exe" set "MAKE_EXE=%QTBIN%mingw32-make.exe"
if not defined MAKE_EXE (
    for /f "delims=" %%M in ('dir /b /s "C:\Qt\Tools\mingw*\bin\mingw32-make.exe" 2^>nul') do if not defined MAKE_EXE set "MAKE_EXE=%%M"
)
if not defined MAKE_EXE (
    where nmake >nul 2>nul && set "MAKE_EXE=nmake"
)
if not defined MAKE_EXE (
    echo [错误] 找不到 mingw32-make 或 nmake。
    echo 用 MinGW 版 Qt：请确认 Qt 安装目录下有 Tools\mingw*\bin。
    echo 用 MSVC 版 Qt：请在 "x64 Native Tools Command Prompt" 里运行本脚本。
    pause
    exit /b 1
)
set "MAKE_ARGS=-j8"
if /i "%MAKE_EXE%"=="nmake" set "MAKE_ARGS="
echo [2/4] make : %MAKE_EXE% %MAKE_ARGS%

rem ---------- 3. qmake + 编译 ----------
if not exist "build-windows" mkdir "build-windows"
cd /d "%~dp0build-windows"
"%QMAKE%" "%~dp0flyBrid.pro" "CONFIG+=release"
if errorlevel 1 (
    echo [错误] qmake 失败。
    pause
    exit /b 1
)
call "%MAKE_EXE%" %MAKE_ARGS%
if errorlevel 1 (
    echo [错误] 编译失败。
    pause
    exit /b 1
)

rem ---------- 4. 找到 exe 并用 windeployqt 打包 ----------
set "EXE="
for %%F in ("release\flyBrid.exe" "debug\flyBrid.exe" "flyBrid.exe") do (
    if exist "%%~F" if not defined EXE set "EXE=%%~fF"
)
if not defined EXE (
    echo [错误] 编译成功但找不到 flyBrid.exe。
    pause
    exit /b 1
)
echo [3/4] 生成: %EXE%

if exist "%QTBIN%windeployqt.exe" (
    "%QTBIN%windeployqt.exe" --release --compiler-runtime "%EXE%"
    if errorlevel 1 echo [警告] windeployqt 返回错误，但 exe 已生成，本机有 Qt 仍可运行。
    echo [4/4] windeployqt 已执行：Qt 运行库已复制到 exe 同目录。
) else (
    echo [4/4] 未找到 windeployqt.exe，跳过打包；本机有 Qt 时仍可运行。
)

echo.
echo ============================================================
echo  构建完成
echo  程序位置: %EXE%
echo  把 exe 所在文件夹整个拷贝走，即可在没有 Qt 的 Windows 电脑上运行。
echo ============================================================
pause
