@echo off
setlocal enabledelayedexpansion

set SRC_QT=E:\QT\6.11.0\mingw_64\bin
set DST=D:\projects\PCB-Assistant\build\bin

echo Copying Qt runtime libraries...

REM Qt6 Core DLLs
copy /y "%SRC_QT%\Qt6Core.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\Qt6Core1.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\Qt6Core1d.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\Qt6Cored.dll" "%DST%\" 2>nul

REM Qt6 GUI DLLs
copy /y "%SRC_QT%\Qt6Gui.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\Qt6Guid.dll" "%DST%\" 2>nul

REM Qt6 Widgets DLLs
copy /y "%SRC_QT%\Qt6Widgets.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\Qt6Widgetsd.dll" "%DST%\" 2>nul

REM Qt6 Platforms (for Windows)
if exist "%SRC_QT%\plugins\platforms\qwindows.dll" (
    if not exist "%DST%\platforms" mkdir "%DST%\platforms"
    copy /y "%SRC_QT%\plugins\platforms\qwindows.dll" "%DST%\platforms\"
)

REM MinGW Runtime
copy /y "%SRC_QT%\libgcc_s_seh-1.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\libstdc++-6.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\libwinpthread-1.dll" "%DST%\" 2>nul

REM ICU libraries (for Qt6)
copy /y "%SRC_QT%\icudt*.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\icuin*.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\icuuc*.dll" "%DST%\" 2>nul

REM Qt6 Image formats
if exist "%SRC_QT%\plugins\imageformats" (
    if not exist "%DST%\imageformats" mkdir "%DST%\imageformats"
    copy /y "%SRC_QT%\plugins\imageformats\*.dll" "%DST%\imageformats\ 2>nul
)

REM OpenSSL (if needed)
copy /y "%SRC_QT%\libssl-*.dll" "%DST%\" 2>nul
copy /y "%SRC_QT%\libcrypto-*.dll" "%DST%\" 2>nul

echo.
echo Files in destination:
dir /b "%DST%\" 2>nul
echo.
echo Platforms folder:
if exist "%DST%\platforms" dir /b "%DST%\platforms\" 2>nul

echo.
echo Done! Run PCB-Assistant.exe now.
pause
