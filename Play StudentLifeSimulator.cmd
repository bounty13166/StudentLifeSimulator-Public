@echo off
rem Make Qt and MinGW available for this launcher session.
setlocal
set "PATH=C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;%PATH%"
rem Start the desktop executable relative to the launcher's directory.
start "" "%~dp0build\desktop\StudentLifeSimulator.exe"
