@echo off
setlocal enabledelayedexpansion

set SRC=D:\projects\PCB-Assistant\src\core
set INC=-ID:/projects/PCB-Assistant/build/src/core -ID:/projects/PCB-Assistant/src/core -ID:/projects/PCB-Assistant/build/src/core/pcb_core_autogen/include -ID:/projects/PCB-Assistant/build -ID:/projects/PCB-Assistant/include
set FLAGS=-O3 -DNDEBUG -std=c++17 -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-copy

echo Compiling gerber_parser.cpp...
"E:\QT\Tools\mingw1310_64\bin\c++.exe" %INC% %FLAGS% -c "%SRC%\gerber_parser.cpp" -o "D:\projects\PCB-Assistant\build\gerber_parser.o" 2> "D:\projects\PCB-Assistant\build\gerber_err.txt"
type "D:\projects\PCB-Assistant\build\gerber_err.txt"

echo.
echo Compiling bom_parser.cpp...
"E:\QT\Tools\mingw1310_64\bin\c++.exe" %INC% %FLAGS% -c "%SRC%\bom_parser.cpp" -o "D:\projects\PCB-Assistant\build\bom_parser.o" 2>> "D:\projects\PCB-Assistant\build\gerber_err.txt"
type "D:\projects\PCB-Assistant\build\gerber_err.txt"

echo.
echo Compiling dfm_engine.cpp...
"E:\QT\Tools\mingw1310_64\bin\c++.exe" %INC% %FLAGS% -c "%SRC%\dfm_engine.cpp" -o "D:\projects\PCB-Assistant\build\dfm_engine.o" 2>> "D:\projects\PCB-Assistant\build\gerber_err.txt"
type "D:\projects\PCB-Assistant\build\gerber_err.txt"
