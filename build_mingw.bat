@echo off
set PATH=D:\QT\Tools\mingw730_64\bin;D:\QT\Tools\CMake_64\bin;%PATH%
echo Using cmake: 
where cmake
echo.
cd /d c:\Users\hao\Desktop\uavDemo\uavDemo
if exist build rmdir /s /q build
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DQT_ROOT_DIR=D:/QT/5.12.12/mingw73_64
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%
mingw32-make -j4
