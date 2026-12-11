@echo off
rem Builds EtsNowPlaying.dll (Release x64) and runs the unit tests without a Visual Studio installation, with a portable
rem MSVC + Windows SDK made by https://gist.github.com/mmozeiko/7f3162ec2988e81e56d5c4e22cde9977 and the portable zips of
rem CMake and Ninja. Expected layout (or set ETSNP_TOOLCHAIN to another folder):
rem   %ETSNP_TOOLCHAIN%\msvc\setup_x64.bat
rem   %ETSNP_TOOLCHAIN%\cmake\cmake-*\bin\cmake.exe
rem   %ETSNP_TOOLCHAIN%\ninja\ninja.exe
rem With the Visual Studio 2022 Build Tools installed, build.bat does the same.
setlocal
if not defined ETSNP_TOOLCHAIN set "ETSNP_TOOLCHAIN=%~dp0..\toolchain"
if not exist "%ETSNP_TOOLCHAIN%\msvc\setup_x64.bat" (
    echo Portable MSVC not found in "%ETSNP_TOOLCHAIN%\msvc". Set ETSNP_TOOLCHAIN.
    exit /b 1
)
call "%ETSNP_TOOLCHAIN%\msvc\setup_x64.bat"
for /d %%D in ("%ETSNP_TOOLCHAIN%\cmake\cmake-*") do set "PATH=%%D\bin;%PATH%"
set "PATH=%ETSNP_TOOLCHAIN%\ninja;%PATH%"
cd /d "%~dp0"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl || exit /b 1
cmake --build build || exit /b 1
ctest --test-dir build --output-on-failure || exit /b 1
echo.
echo Built: %~dp0build\EtsNowPlaying.dll
