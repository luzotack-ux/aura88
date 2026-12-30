@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || (echo Install CMake and Visual Studio 2022 Desktop development with C++. & pause & exit /b 1)
where git >nul 2>nul || (echo Install Git or place JUCE 8.0.6 in the JUCE folder. & pause & exit /b 1)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto fail
cmake --build build --config Release --parallel
if errorlevel 1 goto fail
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail
echo Build complete: build\AuraEQNext_artefacts\Release\VST3 and Standalone
pause
exit /b 0
:fail
echo Build or test failed. Review the error above.
pause
exit /b 1
