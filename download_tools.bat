@echo off
setlocal enabledelayedexpansion

set "DOWNLOAD_DIR=%USERPROFILE%\Downloads"
set "INSTALL_DIR=D:\tools"
set "P4_DIR=%INSTALL_DIR%\p4"
set "TCL_DIR=%INSTALL_DIR%\tcl"

echo ========================================
echo PCB-Assistant 依赖工具下载脚本
echo ========================================
echo.

REM 创建安装目录
if not exist "%INSTALL_DIR%" mkdir "%INSTALL_DIR%"
if not exist "%P4_DIR%" mkdir "%P4_DIR%"
if not exist "%TCL_DIR%" mkdir "%TCL_DIR%"

echo [1/2] 下载 Perforce Command-Line Client (p4)...
echo.

REM 下载 Perforce p4 命令行工具
set "P4_URL=https://cdist2.perforce.com/perforce/r24.1/bin.linux26x86_64/p4"
set "P4_WIN_URL=https://www.perforce.com/static/2024.1/bin.release/Windows64/p4.exe"

if not exist "%P4_DIR%\p4.exe" (
    echo 正在下载 p4.exe...
    powershell -Command "Invoke-WebRequest -Uri 'https://www.perforce.com/static/2024.1/bin.release/Windows64/p4.exe' -OutFile '%P4_DIR%\p4.exe' -UseBasicParsing"
    if errorlevel 1 (
        echo 下载失败，尝试备用源...
        powershell -Command "Invoke-WebRequest -Uri 'https://filehippo.com/download_p4/1/' -OutFile '%TEMP%\p4_page.html' -UseBasicParsing"
    )
) else (
    echo p4.exe 已存在，跳过下载
)

echo.
echo [2/2] 下载 Tcl/Tk...
echo.

REM Tcl for Windows
set "TCL_URL=https://core.tcl-lang.tk/tcl/15.0/tcl15100-windows-x86_64.zip"
set "TCL_ALT_URL=https://prdownloads.sourceforge.net/tcl/tcl85100-windows-x86_64.zip"

if not exist "%TCL_DIR%\bin\tclsh.exe" (
    echo 正在下载 Tcl...
    powershell -Command "Invoke-WebRequest -Uri 'https://prdownloads.sourceforge.net/tcl/tcl85100-windows-x86_64.zip' -OutFile '%TEMP%\tcl.zip' -UseBasicParsing"
    echo 解压 Tcl...
    powershell -Command "Expand-Archive -Path '%TEMP%\tcl.zip' -DestinationPath '%TCL_DIR%' -Force"
    echo 删除临时文件...
    del /f /q "%TEMP%\tcl.zip" 2>nul
) else (
    echo Tcl 已存在，跳过下载
)

echo.
echo ========================================
echo 下载完成！
echo ========================================
echo.
echo Perforce p4 安装位置: %P4_DIR%
if exist "%P4_DIR%\p4.exe" echo   - p4.exe
echo.
echo Tcl 安装位置: %TCL_DIR%
if exist "%TCL_DIR%\bin\tclsh.exe" echo   - tclsh.exe
echo.
echo 请将以下路径添加到系统 PATH 环境变量:
echo   %P4_DIR%
echo   %TCL_DIR%\bin
echo ========================================

pause
