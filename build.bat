@echo off
REM Requires MinGW-w64 g++ and SQLite3 development files in your PATH/include/library paths.
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src\*.cpp -o http_server.exe -lws2_32 -lbcrypt -lsqlite3
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)
echo Build successful. Run http_server.exe
