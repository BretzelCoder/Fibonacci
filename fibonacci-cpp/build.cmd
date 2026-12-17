@echo off
rem Build the C++ stack in Release. Loads the MSVC environment if it is not
rem already configured, so it works from any terminal (PowerShell, cmd, VS Code).
rem Usage: build.cmd [extra cmake args, e.g. --clean-first]

where cl >nul 2>nul
if errorlevel 1 call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul

cd /d "%~dp0"
cmake -S . -B build || exit /b 1
cmake --build build --config Release %* || exit /b 1
