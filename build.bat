@echo off
setlocal
where py >nul 2>nul
if errorlevel 1 goto python
py -3 "%~dp0tools\build\build.py" %*
exit /b %errorlevel%
:python
where python >nul 2>nul
if errorlevel 1 goto ucrt
python "%~dp0tools\build\build.py" %*
exit /b %errorlevel%
:ucrt
if defined TF_MSYS2_ROOT if exist "%TF_MSYS2_ROOT%\ucrt64\bin\python.exe" goto custom
if not exist "C:\msys64\ucrt64\bin\python.exe" goto missing
"C:\msys64\ucrt64\bin\python.exe" "%~dp0tools\build\build.py" %*
exit /b %errorlevel%
:custom
"%TF_MSYS2_ROOT%\ucrt64\bin\python.exe" "%~dp0tools\build\build.py" %*
exit /b %errorlevel%
:missing
echo Python 3 is required. 1>&2
exit /b 1
