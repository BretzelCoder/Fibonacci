@echo off
rem Launch the CLI. No MSVC environment needed: it runs the compiled exe.
rem Usage: run.cmd [n]        (interactive prompt when n is omitted)
rem        run.cmd 5000       (non interactive)

cd /d "%~dp0"
if not exist build\Release\fibonacci_cli.exe (
    echo No executable: run build.cmd first.
    exit /b 1
)
build\Release\fibonacci_cli.exe %*
