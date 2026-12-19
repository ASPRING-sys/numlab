[CmdletBinding()]
param(
    [string]$CMakeExe = $(if ($env:NUMLAB_CMAKE_EXE) { $env:NUMLAB_CMAKE_EXE } else { 'C:\Qt\Tools\CMake_64\bin\cmake.exe' }),
    [string]$NinjaExe = $(if ($env:NUMLAB_NINJA_EXE) { $env:NUMLAB_NINJA_EXE } else { 'C:\msys64\clang64\bin\ninja.exe' }),
    [string]$MinGWBin = $(if ($env:NUMLAB_MINGW_BIN) { $env:NUMLAB_MINGW_BIN } else { 'C:\Qt\Tools\mingw1310_64\bin' }),
    [string]$QtPrefix = $(if ($env:NUMLAB_QT_PREFIX) { $env:NUMLAB_QT_PREFIX } else { 'C:\Qt\6.11.2\mingw_64' })
)

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $projectDir 'build-distribution-release'
$outputDir = Join-Path $projectDir 'build-packages'
$oldPath = $env:PATH

function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Command failed ($LASTEXITCODE): $Program" }
}

try {
    $compilerExe = Join-Path $MinGWBin 'g++.exe'
    $deployExe = Join-Path $QtPrefix 'bin\windeployqt.exe'
    $ctestExe = Join-Path (Split-Path -Parent $CMakeExe) 'ctest.exe'
    foreach ($file in @($CMakeExe, $ctestExe, $NinjaExe, $compilerExe, $deployExe)) {
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Required tool missing: $file" }
    }
    $licenseFiles = @(Get-ChildItem -LiteralPath (Join-Path $projectDir 'packaging\licenses') -File)
    if ($licenseFiles.Count -lt 4) { throw 'Bundled dependency license texts are missing.' }
    $env:PATH = "$MinGWBin;$(Join-Path $QtPrefix 'bin');$oldPath"

    Write-Host 'Building and testing the Release configuration...'
    Invoke-Checked $CMakeExe @('-S', $projectDir, '-B', $buildDir, '-G', 'Ninja',
        "-DCMAKE_MAKE_PROGRAM:FILEPATH=$NinjaExe", "-DCMAKE_CXX_COMPILER:FILEPATH=$compilerExe",
        "-DCMAKE_PREFIX_PATH:PATH=$QtPrefix", '-DCMAKE_BUILD_TYPE=Release',
        '-DNUMLAB_BUILD_GUI=ON', '-DBUILD_TESTING=ON')
    Invoke-Checked $CMakeExe @('--build', $buildDir, '--parallel', '4')
    Invoke-Checked $ctestExe @('--test-dir', $buildDir, '--output-on-failure')

    $sourceCommit = (& git -c "safe.directory=$($projectDir.Replace('\', '/'))" -C $projectDir rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read the source revision.' }
    $sourceChanges = @(& git -c "safe.directory=$($projectDir.Replace('\', '/'))" -C $projectDir status --porcelain)
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read source status.' }
    $stageDir = Join-Path $outputDir ('stage-' + [guid]::NewGuid().ToString('N'))
    $packageDir = Join-Path $stageDir 'NumLab-Windows-x64'
    $null = New-Item -ItemType Directory -Path $packageDir -Force
    $application = Join-Path $packageDir 'NumLab.exe'
    Copy-Item -LiteralPath (Join-Path $buildDir 'apps\numlab_gui\numlab_gui.exe') -Destination $application

    Write-Host 'Collecting Qt and compiler runtime files...'
    Invoke-Checked $deployExe @('--release', '--no-translations', '--compiler-runtime',
        '--no-system-d3d-compiler', '--no-opengl-sw',
        '--skip-plugin-types', 'generic,iconengines,imageformats,networkinformation,tls', $application)
    foreach ($relativeFile in @('Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll',
            'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'platforms\qwindows.dll')) {
        if (-not (Test-Path -LiteralPath (Join-Path $packageDir $relativeFile))) {
            throw "Missing runtime dependency: $relativeFile"
        }
    }
    [IO.File]::WriteAllText((Join-Path $packageDir 'qt.conf'), "[Paths]`r`nPrefix=.`r`nPlugins=.`r`n", [Text.Encoding]::ASCII)
    $readmeText = [IO.File]::ReadAllText((Join-Path $projectDir 'packaging\README-Windows.txt'))
    [IO.File]::WriteAllText((Join-Path $packageDir 'README.txt'), $readmeText, [Text.UTF8Encoding]::new($true))
    Copy-Item -LiteralPath (Join-Path $projectDir 'packaging\THIRD-PARTY-NOTICES.md') -Destination $packageDir
    $licenseDir = Join-Path $packageDir 'licenses'
    $null = New-Item -ItemType Directory -Path $licenseDir
    $licenseFiles | Copy-Item -Destination $licenseDir
    $qtVersion = (& (Join-Path $QtPrefix 'bin\qmake.exe') -query QT_VERSION).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read Qt version.' }
    $sbomPath = Join-Path $QtPrefix "sbom\qtbase-$qtVersion.spdx.json"
    if (-not (Test-Path -LiteralPath $sbomPath)) { throw "Qt dependency inventory missing: $sbomPath" }
    Copy-Item -LiteralPath $sbomPath -Destination $licenseDir
    $qtSbom = Get-Content -Raw -LiteralPath $sbomPath | ConvertFrom-Json
    $extraLicenses = @($qtSbom.hasExtractedLicensingInfos | ForEach-Object {
        "--- $($_.licenseId) ---`r`n$($_.extractedText)`r`n"
    }) -join "`r`n"
    [IO.File]::WriteAllText((Join-Path $licenseDir 'Qt-extracted-licenses.txt'), $extraLicenses, [Text.UTF8Encoding]::new($false))

    # Copy the installed Qt copyright/attribution pages, including embedded license texts.
    $qtInstallRoot = Split-Path -Parent (Split-Path -Parent $QtPrefix)
    $qtDocs = Join-Path $qtInstallRoot "Docs\Qt-$qtVersion"
    $attributionDir = Join-Path $licenseDir 'Qt-attributions'
    $null = New-Item -ItemType Directory -Path $attributionDir
    foreach ($module in @('qtcore', 'qtgui', 'qtwidgets', 'qtnetwork')) {
        $moduleDocs = Join-Path $qtDocs $module
        if (-not (Test-Path -LiteralPath $moduleDocs)) { throw "Qt attribution documents missing: $moduleDocs" }
        Get-ChildItem -LiteralPath $moduleDocs -Filter '*attribution*.html' -File | Copy-Item -Destination $attributionDir
    }
    $manifest = [ordered]@{
        application = 'NumLab'; edition = 'Windows x64 preview'; build_type = 'Release'
        source_commit = $sourceCommit; source_has_uncommitted_changes = ($sourceChanges.Count -gt 0)
        qt_version = $qtVersion; source_url = 'https://github.com/ASPRING-sys/numlab'
    }
    $manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $packageDir 'build-info.json') -Encoding UTF8
    $zipPath = Join-Path $outputDir "NumLab-Windows-x64-$($sourceCommit.Substring(0, 7)).zip"
    Compress-Archive -LiteralPath $packageDir -DestinationPath $zipPath -CompressionLevel Optimal -Force
    $sha256 = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
    "$sha256  $([IO.Path]::GetFileName($zipPath))" | Set-Content -LiteralPath "$zipPath.sha256" -Encoding ASCII
    Write-Host "Portable package: $zipPath"
    [pscustomobject]@{ ZipPath = $zipPath; PackageDirectory = $packageDir; Sha256 = $sha256; SourceCommit = $sourceCommit }
} finally {
    $env:PATH = $oldPath
}
