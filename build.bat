@echo off
rem Builds bin\ladies.exe against the Arnold that came with Maya 2027.
setlocal
cd /d "%~dp0"
set ARNOLD=C:\Program Files\Autodesk\Arnold\Maya2027
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist bin mkdir bin
if not exist obj mkdir obj
cl /nologo /std:c++17 /O2 /EHsc /bigobj /MD /W3 /wd4305 /wd4244 /wd4267 /DNDEBUG /I"%ARNOLD%\include\arnold" /Isrc src\ladies.cpp /Foobj\ /Febin\ladies.exe /link /LIBPATH:"%ARNOLD%\lib" ai.lib psapi.lib
