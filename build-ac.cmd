@echo off
setlocal
pushd "%~dp0"
set "PATH=%ProgramFiles%\CMake\bin;%ProgramFiles(x86)%\NSIS;%PATH%"
set "B=%~dp0build-ac"
set "D=%~dp0dist-ac"
if not "%~1"=="" set "B=%~f1"
if not "%~2"=="" set "D=%~f2"
if not exist "%D%" mkdir "%D%" || exit /b 1
cmake -S . -B "%B%" -G "Visual Studio 17 2022" -A x64 -DAC_TESTS=ON -Wno-deprecated || exit /b 1
cmake --build "%B%" --config Release --parallel 5 -- /v:quiet || exit /b 1
ctest --test-dir "%B%" -C Release --output-on-failure || exit /b 1
makensis.exe /V3 /INPUTCHARSET UTF8 "/DBUILD_ROOT=%B%" "/DOUT_FILE=%D%\SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe" "install\AutoChaperone.nsi" || exit /b 1
popd
exit /b 0
