@echo off
chcp 65001 >nul
cd /d "%~dp0"
call build.bat
if errorlevel 1 exit /b 1

echo.
echo === demo 1: if_else (valid program) ===
mini_lexer.exe test\cases\if_else\input.mini -o out\if_else
echo exit code: %ERRORLEVEL%
echo --- tokens.txt ---
type out\if_else\tokens.txt
echo --- identifiers.txt ---
type out\if_else\identifiers.txt
echo --- constants.txt ---
type out\if_else\constants.txt
echo --- errors.txt ---
type out\if_else\errors.txt

echo.
echo === demo 2: bad_number (lexical error, scanning continues) ===
mini_lexer.exe test\cases\bad_number\input.mini -o out\bad_number
echo exit code: %ERRORLEVEL%
echo --- tokens.txt ---
type out\bad_number\tokens.txt
echo --- errors.txt ---
type out\bad_number\errors.txt
echo.
pause
