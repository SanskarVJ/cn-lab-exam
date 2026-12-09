@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\MinGW\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 goto nocompiler
echo Compiling, please wait...
g++ 19_udp_chat.cpp -o 19_udp_chat.exe -static -lws2_32
if errorlevel 1 goto failed
echo Done.
start "PC-A" cmd /k .\19_udp_chat.exe
start "PC-B" cmd /k .\19_udp_chat.exe
exit /b 0

:nocompiler
echo g++ was not found. Install MinGW and add its bin folder to PATH.
pause
exit /b 1

:failed
echo.
echo Compile failed. Close any old program windows and try again.
pause
exit /b 1
