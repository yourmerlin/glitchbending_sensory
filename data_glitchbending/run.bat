@echo off
rem Build and run an OpenGL file from this folder.
rem   run.bat                         -> glitchbending_opengl.c++ (the data collection version)
rem   run.bat myOtherFile.c++         -> any other file in this folder
setlocal
set "MAIN=%~1"
if "%MAIN%"=="" set "MAIN=glitchbending_opengl.c++"
rem separate build folder from live_glitchbending so the two copies don't clash
set "BUILD=%LOCALAPPDATA%\glitchbending-data-build"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cmake -S . -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAIN="%MAIN%" ^
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static -DVCPKG_MANIFEST_MODE=OFF >nul || goto :fail
cmake --build "%BUILD%" || goto :fail
for %%F in ("%MAIN%") do set "APP=%%~nF"
"%BUILD%\%APP%.exe"
exit /b 0
:fail
echo BUILD FAILED - see errors above.
exit /b 1
