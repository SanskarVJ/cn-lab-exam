@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\MinGW\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 goto nocompiler
echo Compiling, please wait...
g++ 10b_12_tcp_file_server.cpp -o 10b_12_tcp_file_server.exe -static -lws2_32
if errorlevel 1 goto failed
g++ 10b_12_tcp_file_client.cpp -o 10b_12_tcp_file_client.exe -static -lws2_32
if errorlevel 1 goto failed
echo Done.
start "SERVER" cmd /k .\10b_12_tcp_file_server.exe
ping -n 2 127.0.0.1 >nul
start "CLIENT" cmd /k .\10b_12_tcp_file_client.exe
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
