@echo off
cd /d D:\projects\PCB-Assistant\build
cmake --build . --config Release > build.log 2>&1
type build.log
