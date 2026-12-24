@echo off
rem Lab 3 build: MSVC C compiler, all warnings, UTF-8 sources
setlocal
cd /d "%~dp0"
call "%~dp0..\vcenv.bat" || exit /b 1
if not exist build mkdir build
cl /nologo /utf-8 /W4 /WX /O2 /D_CRT_SECURE_NO_WARNINGS /Fobuild\ /Fdbuild\ /Fe:csvstat.exe src\main.c src\csv.c src\sale.c src\hashtable.c src\report.c || exit /b 1
echo OK: csvstat.exe