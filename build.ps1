param(
    [string]$QtRoot = 'C:\yuan\myproject\tools\Qt\6.8.3\msvc2022_64',
    [switch]$SkipTests,
    [switch]$SkipDeploy
)
$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'Visual Studio Installer / vswhere.exe was not found.' }
$vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsRoot) { throw 'Install the Visual Studio Desktop development with C++ workload.' }
$vcvars = Join-Path $vsRoot 'VC\Auxiliary\Build\vcvars64.bat'
$environment = & $env:ComSpec /d /c "call `"$vcvars`" >nul && set"
if ($LASTEXITCODE -ne 0) { throw 'Could not initialize the MSVC environment.' }
foreach ($line in $environment) {
    if ($line -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process') }
}
$cmake = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
$ninjaDir = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'
if (-not (Test-Path (Join-Path $QtRoot 'lib\cmake\Qt6\Qt6Config.cmake'))) { throw "Qt development files not found at $QtRoot. Pass -QtRoot with your Qt MSVC x64 directory." }
$env:PATH = "$QtRoot\bin;$ninjaDir;$env:PATH"
$buildDir = Join-Path $projectRoot 'build\release'
& $cmake -S $projectRoot -B $buildDir -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtRoot" -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
& $cmake --build $buildDir --parallel
if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
if (-not $SkipTests) {
    & $ctest --test-dir $buildDir --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
}
if (-not $SkipDeploy) {
    $distDir = Join-Path $projectRoot 'dist'
    New-Item -ItemType Directory -Force $distDir | Out-Null
    Copy-Item (Join-Path $buildDir 'StudyAgenda.exe') $distDir -Force
    & (Join-Path $QtRoot 'bin\windeployqt.exe') --release --no-translations --no-opengl-sw --no-system-d3d-compiler (Join-Path $distDir 'StudyAgenda.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Qt deployment failed.' }
    Copy-Item (Join-Path $projectRoot 'README*.md') $distDir -Force
    $qtLicenses = Join-Path $QtRoot 'licenses'
    if (Test-Path $qtLicenses) { Copy-Item $qtLicenses (Join-Path $distDir 'qt-licenses') -Recurse -Force }
    Write-Host "Ready: $distDir\StudyAgenda.exe"
}
