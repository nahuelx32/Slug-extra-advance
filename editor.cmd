@echo off
rem The editor of enemies, in the browser: see tools\editor.py. Closing this window ends it.
cd /d "%~dp0"
rem A double click may not have python on its PATH.
set "PY=py -3.14"
%PY% --version >nul 2>&1 || set "PY=python"
%PY% --version >nul 2>&1 && goto python_found
echo Python was not found.
pause
exit /b 1
:python_found
%PY% -I tools\editor.py %*
if errorlevel 1 pause
