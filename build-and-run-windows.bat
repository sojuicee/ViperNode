@echo off
setlocal
pushd "%~dp0" || exit /b 1
where cmake >nul 2>&1
if errorlevel 1 (
    echo CMake is not installed or is not on PATH. See README.md.
    goto :failure
)
cmake -S . -B build-windows -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :failure
cmake --build build-windows --config Release
if errorlevel 1 goto :failure
ctest --test-dir build-windows -C Release --output-on-failure
if errorlevel 1 goto :failure
if exist "build-windows\Release\ViperNode.exe" (
    "build-windows\Release\ViperNode.exe"
) else if exist "build-windows\ViperNode.exe" (
    "build-windows\ViperNode.exe"
) else (
    echo ViperNode.exe was not found. See README.md.
    goto :failure
)
if errorlevel 1 goto :failure
popd
exit /b 0
:failure
echo Build, tests, or game launch failed. Check the messages above and README.md.
pause
popd
exit /b 1
