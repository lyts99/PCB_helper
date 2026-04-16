@echo off
set PATH=E:\QT\Tools\mingw1310_64\bin;E:\QT\6.11.0\mingw_64\bin;%PATH%
cd /d D:\projects\PCB-Assistant
if exist build rmdir /s /q build
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="E:/QT/6.11.0/mingw_64/lib/cmake"
mingw32-make -j4
