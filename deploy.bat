@echo off
set PATH=E:\QT\Tools\mingw1310_64\bin;E:\QT\6.11.0\mingw_64\bin;%PATH%
cd /d D:\projects\PCB-Assistant\build\bin
echo Running windeployqt...
windeployqt --no-translations --no-compiler-runtime --no-opengl-sw PCB-Assistant.exe
echo.
echo Deployment complete!
dir /b
pause
