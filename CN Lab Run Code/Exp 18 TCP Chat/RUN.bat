@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\MinGW\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 goto nocompiler
echo Compiling, please wait...
g++ 18_tcp_chat_server.cpp -o 18_tcp_chat_server.exe -static -lws2_32
if errorlevel 1 goto failed
g++ 18_tcp_chat_client.cpp -o 18_tcp_chat_client.exe -static -lws2_32
if errorlevel 1 goto failed
echo Done.
start "SERVER" cmd /k .\18_tcp_chat_server.exe
ping -n 2 127.0.0.1 >nul
start "CLIENT 1" cmd /k .\18_tcp_chat_client.exe
start "CLIENT 2" cmd /k .\18_tcp_chat_client.exe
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
