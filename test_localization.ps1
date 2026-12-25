#Requires -Version 5.1
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = Join-Path $vsInstall "VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) { throw "Visual Studio C++ build tools required." }
if (!(Test-Path "$root\build\locales.res") -or !(Test-Path "$root\build\gpu_tiles_cs.h")) {
    throw "Run .\build.ps1 first."
}
New-Item -ItemType Directory -Force -Path "$root\build\tests" | Out-Null
@"
@echo off
call "$vcvars" >nul 2>&1
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++23preview /EHsc /utf-8 /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fobuild\tests\localization_test.obj /Febuild\tests\localization_test.exe tests\localization.cpp build\locales.res
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++23preview /EHsc /utf-8 /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fobuild\tests\ /Febuild\tests\localization_layout_test.exe tests\localization_layout.cpp src\settings_ui.cpp src\config.cpp src\custom_skin.cpp src\sdf_rasterizer.cpp src\gpu_tiles.cpp build\locales.res user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib dwmapi.lib comctl32.lib comdlg32.lib gdiplus.lib shcore.lib d3d11.lib dxgi.lib windowscodecs.lib
if errorlevel 1 exit /b 1
build\tests\localization_test.exe --embedded-only
if errorlevel 1 exit /b 1
build\tests\localization_test.exe
if errorlevel 1 exit /b 1
build\tests\localization_layout_test.exe --embedded-only
if errorlevel 1 exit /b 1
build\tests\localization_layout_test.exe
exit /b %errorlevel%
"@ | Set-Content -Encoding ASCII "$root\build\run_localization_tests.bat"
Push-Location $root
try {
    & cmd.exe /c "build\run_localization_tests.bat"
    if ($LASTEXITCODE -ne 0) { throw "Localization tests failed with exit code $LASTEXITCODE" }
} finally { Pop-Location }
