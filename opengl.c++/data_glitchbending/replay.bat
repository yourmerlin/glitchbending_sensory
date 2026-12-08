@echo off
rem Replay a Pulsoid heart rate export (.csv) through the data glitchbending pipeline.
rem   drag a .csv file onto this replay.bat   -> replays that file
rem   double-click replay.bat                 -> replays the NEWEST .csv in the pulsoid_exports folder
rem Results go in captures\replay_<file name>_<date>_<time>\ (hourly .obj + screenshots + spreadsheets)
setlocal
cd /d "%~dp0"

set "CSV=%~f1"
if not defined CSV (
  for /f "delims=" %%F in ('dir /b /o-d "pulsoid_exports\*.csv" 2^>nul') do if not defined CSV set "CSV=%~dp0pulsoid_exports\%%F"
)
if not defined CSV (
  echo No .csv to replay.
  echo Drag a Pulsoid .csv onto replay.bat, or put one in the pulsoid_exports folder.
  pause
  exit /b 1
)
echo Replaying: %CSV%

rem build (same as run.bat), then start the program with the .csv
set "BUILD=%LOCALAPPDATA%\glitchbending-data-build"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cmake -S . -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAIN="glitchbending_opengl.c++" ^
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static -DVCPKG_MANIFEST_MODE=OFF >nul || goto :fail
cmake --build "%BUILD%" || goto :fail
"%BUILD%\glitchbending_opengl.exe" "%CSV%"
pause
exit /b 0
:fail
echo BUILD FAILED - see errors above.
pause
exit /b 1
