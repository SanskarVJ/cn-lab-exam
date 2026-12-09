@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\MinGW\bin;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 goto nocompiler
echo Compiling, please wait...
g++ 03_hamming_receiver.cpp -o 03_hamming_receiver.exe -static -lws2_32
if errorlevel 1 goto failed
g++ 03_hamming_sender.cpp -o 03_hamming_sender.exe -static -lws2_32
if errorlevel 1 goto failed
echo Done.
start "RECEIVER" cmd /k .\03_hamming_receiver.exe
ping -n 2 127.0.0.1 >nul
start "SENDER" cmd /k .\03_hamming_sender.exe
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
