@echo off
setlocal
cd /d "%~dp0"
set "VST=%CD%\build\AuraEQNext_artefacts\Release\VST3\AURA EQ Next.vst3"
if not exist "%VST%" (echo Build the VST3 first using BUILD-WINDOWS.bat. & pause & exit /b 1)
set "PV=%~1"
if not defined PV set "PV=%CD%\pluginval.exe"
if not exist "%PV%" (echo Download pluginval from https://github.com/Tracktion/pluginval/releases and put pluginval.exe beside this script, or pass its path as the first argument. & pause & exit /b 1)
mkdir validation 2>nul
"%PV%" --strictness-level 10 --validate "%VST%" --output-dir "%CD%\validation"
set "RC=%ERRORLEVEL%"
echo Validator returned %RC%. Review the validation log for the actual result.
pause
exit /b %RC%
