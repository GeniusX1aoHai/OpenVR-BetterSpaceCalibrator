param([string]$BuildRoot=(Join-Path $PSScriptRoot 'build-ac'),[string]$OutDir=(Join-Path $PSScriptRoot 'dist-ac'))
$ErrorActionPreference='Stop'
$env:Path="${env:ProgramFiles}\CMake\bin;${env:ProgramFiles(x86)}\NSIS;"+$env:Path
$BuildRoot=[IO.Path]::GetFullPath($BuildRoot)
$OutDir=[IO.Path]::GetFullPath($OutDir)
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
cmake -S $PSScriptRoot -B $BuildRoot -G 'Visual Studio 17 2022' -A x64 '-DAC_TESTS=ON' -Wno-deprecated
if($LASTEXITCODE){throw 'Configuration failed'}
cmake --build $BuildRoot --config Release --parallel 5 -- /v:quiet
if($LASTEXITCODE){throw 'Build failed'}
ctest --test-dir $BuildRoot -C Release --output-on-failure
if($LASTEXITCODE){throw 'Tests failed'}
$setup=Join-Path $OutDir 'SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe'
makensis.exe /V3 /INPUTCHARSET UTF8 "/DBUILD_ROOT=$BuildRoot" "/DOUT_FILE=$setup" "$PSScriptRoot\install\AutoChaperone.nsi"
if($LASTEXITCODE){throw 'Installer compilation failed'}
Get-FileHash -Algorithm SHA256 -LiteralPath $setup | Format-List
