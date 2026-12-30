@echo off
setlocal
cd /d "%~dp0"
set "CMAKE=cmake"
where cmake >nul 2>nul
if not errorlevel 1 goto havecmake
rem Visual Studio ships its own copy of CMake
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -find **\cmake.exe`) do set "CMAKE=%%i"
if "%CMAKE%"=="cmake" goto missing
:havecmake
where git >nul 2>nul
if errorlevel 1 goto missing

"%CMAKE%" -S . -B build -A x64
if errorlevel 1 goto failed
"%CMAKE%" --build build --config Release --target Ditty_VST3 --parallel
if errorlevel 1 goto failed

echo.
echo Built: %CD%\build\Ditty_artefacts\Release\VST3\Ditty.vst3
xcopy /e /i /y "build\Ditty_artefacts\Release\VST3\Ditty.vst3" "%CommonProgramFiles%\VST3\Ditty.vst3" >nul 2>nul
if errorlevel 1 (
  echo Copy that Ditty.vst3 folder into %CommonProgramFiles%\VST3 to install it.
) else (
  echo Installed to %CommonProgramFiles%\VST3. Rescan plugins in your DAW.
)
pause
exit /b 0

:missing
echo Ditty needs Visual Studio with "Desktop development with C++", and Git. See README.md.
pause
exit /b 1
:failed
echo.
echo The build failed. The first line containing "error" above says why.
pause
exit /b 1
