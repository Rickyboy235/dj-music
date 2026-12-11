param([switch]$Pruebas)

$ErrorActionPreference = 'Stop'

# Detecta las herramientas que ya tienes instaladas.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'No se encontro el instalador de Visual Studio.'
}
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $installation) { throw 'No se encontro el compilador de C++.' }
$installationVersion = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion
$vsMajor = [int]($installationVersion.Split('.')[0])
$vsYear = switch ($vsMajor) {
    17 { '2022' }
    18 { '2026' }
    default { throw "Visual Studio $vsMajor no esta configurado. Usa Visual Studio 2022 o 2026." }
}
$generator = "Visual Studio $vsMajor $vsYear"
$cmake = Join-Path $installation 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (-not (Test-Path -LiteralPath $cmake)) { throw 'No se encontro CMake.' }

$sourceDirectory = $PSScriptRoot
$buildDirectory = Join-Path $sourceDirectory 'build'
$juceDirectory = Join-Path $sourceDirectory 'JUCE'
$configureArguments = @('-S', $sourceDirectory, '-B', $buildDirectory,
    '-G', $generator, '-A', 'x64')
if (Test-Path -LiteralPath (Join-Path $juceDirectory 'CMakeLists.txt')) {
    $configureArguments += "-DFETCHCONTENT_SOURCE_DIR_JUCE=$juceDirectory"
}
if ($Pruebas) { $configureArguments += '-DDJMUSIC_BUILD_TESTS=ON' }
& $cmake @configureArguments
if ($LASTEXITCODE -ne 0) { throw 'Fallo la configuracion.' }
& $cmake --build $buildDirectory --config Debug --target DJMusic --parallel 1 -- /nodeReuse:false
if ($LASTEXITCODE -ne 0) { throw 'Fallo la compilacion.' }
Write-Output (Join-Path $buildDirectory 'DJMusic_artefacts\Debug\DJ Music.exe')
if ($Pruebas) {
    & $cmake --build $buildDirectory --config Debug --target DJMusicTests --parallel 1 -- /nodeReuse:false
    if ($LASTEXITCODE -ne 0) { throw 'Fallo la compilacion de las pruebas.' }
    $ctest = Join-Path (Split-Path -Parent $cmake) 'ctest.exe'
    & $ctest --test-dir $buildDirectory -C Debug --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Fallaron las pruebas de audio.' }
}
