@echo off
rem Lab 1 build: MASM x64 (ml64) + MSVC linker
setlocal
cd /d "%~dp0"
call "%~dp0..\vcenv.bat" || exit /b 1
ml64 /nologo /c /Zi /Fo lab1.obj lab1.asm || exit /b 1
link /nologo /DEBUG /SUBSYSTEM:CONSOLE /OUT:lab1.exe lab1.obj libcmt.lib libucrt.lib libvcruntime.lib legacy_stdio_definitions.lib kernel32.lib || exit /b 1
echo OK: lab1.exe