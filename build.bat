@echo off
setlocal
if not defined VCVARS64 if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VCVARS64=%%i\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS64 (echo Set VCVARS64 to your vcvars64.bat & exit /b 1)
call "%VCVARS64%" >nul
if errorlevel 1 exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
set "PERSONAL_DEFINE="
if "%AIMASSIST_PERSONAL%"=="1" set "PERSONAL_DEFINE=/DAIMASSIST_PERSONAL"
ml64 /nologo /c /Fobuild\stubs.obj src\stubs.asm
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /MT /W4 /WX /EHsc /utf-8 %PERSONAL_DEFINE% /LD src\AimAssistScale.cpp src\hook_data.cpp build\stubs.obj /Fobuild\ /Febuild\AimAssistScale.dll /link /NOLOGO /DYNAMICBASE /NXCOMPAT
exit /b %errorlevel%
