@echo off
rem Run the GoogleTest suite in Release. Loads the MSVC environment if needed.
rem Usage: test.cmd [ctest args, e.g. -R ServiceTest]

where cl >nul 2>nul
if errorlevel 1 call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul

cd /d "%~dp0"
if not exist build\CMakeCache.txt (
    echo No build directory: run build.cmd first.
    exit /b 1
)
ctest --test-dir build -C Release --output-on-failure %*
