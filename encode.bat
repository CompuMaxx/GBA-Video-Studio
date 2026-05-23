@echo off
setlocal

:: Activate venv if it exists, otherwise use system Python
if exist "%~dp0venv\Scripts\activate.bat" (
    call "%~dp0venv\Scripts\activate.bat"
)

:: Run encoder (Python part) — pipe nul to suppress "Terminate batch job?" on Ctrl+C
python "%~dp0main.py" %* <nul

exit /b %ERRORLEVEL%
