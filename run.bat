@echo off
rem run.bat data\scene.cfg [key=value ...]   (low priority, 8 threads, so the PC stays usable)
setlocal
cd /d "%~dp0"
set PATH=C:\Program Files\Autodesk\Arnold\Maya2027\bin;%PATH%
start "" /low /b /wait bin\ladies.exe %* threads=8
exit /b %ERRORLEVEL%
