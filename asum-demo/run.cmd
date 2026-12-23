@echo off
setlocal
cd /d "%~dp0"
python -B build.py
if errorlevel 1 (
  pause
  exit /b 1
)
start "" "%~dp0asum.html"
