@echo off
rem Builds the game on Windows. Needs Visual Studio with "Desktop development with C++".
rem   build.bat            the game, into build\Release
rem   build.bat release    also the zip and the installer, into build\release
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  rem CMake comes with Visual Studio, but only its own command window knows where it is
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "PATH=%%i\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
)
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake is missing. Install Visual Studio with "Desktop development with C++".
  goto failed
)
if not exist build\CMakeCache.txt cmake -S . -B build -A x64 || goto failed
if "%1"=="release" (
  cmake --build build --config Release --parallel --target release || goto failed
) else (
  cmake --build build --config Release --parallel --target SchrodingersBulletHell || goto failed
  echo.
  echo Done. The game: build\Release\SchrodingersBulletHell.exe
)
pause
exit /b 0
:failed
echo.
echo That did not work. The first line with "error" above says why.
pause
exit /b 1
