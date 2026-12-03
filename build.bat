@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -static -o mini_lexer.exe src\main.cpp src\lexer.cpp
if errorlevel 1 exit /b 1
echo Built mini_lexer.exe
