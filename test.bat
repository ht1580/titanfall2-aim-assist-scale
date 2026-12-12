@echo off
setlocal
if not defined VCVARS64 if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VCVARS64=%%i\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS64 (echo Set VCVARS64 to your vcvars64.bat & exit /b 1)
call "%~dp0build.bat"
if errorlevel 1 exit /b 1
call "%VCVARS64%" >nul
if errorlevel 1 exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /std:c++20 /c /MT /W4 /WX /EHsc /utf-8 /I src test\tests.cpp /Fobuild\tests.obj
if errorlevel 1 exit /b 1
ml64 /nologo /c /Fobuild\stubs.obj src\stubs.asm
if errorlevel 1 exit /b 1
ml64 /nologo /c /Fobuild\harness.obj test\harness.asm
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /MT /W4 /WX /EHsc /utf-8 /Fobuild\hook_data.obj /Febuild\AimAssistScaleTests.exe src\hook_data.cpp build\tests.obj build\stubs.obj build\harness.obj
if errorlevel 1 exit /b 1
build\AimAssistScaleTests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /W4 /WX /MT /LD /Fobuild\mock_vstdlib.obj /Febuild\MockVstdlib.dll test\mock_vstdlib.cpp
if errorlevel 1 exit /b 1
py -3 test\ui_contract.py
if errorlevel 1 exit /b 1
py -3 test\simulate_loader.py build\AimAssistScale.dll
exit /b %errorlevel%
