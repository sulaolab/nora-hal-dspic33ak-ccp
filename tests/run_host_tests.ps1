# SPDX-FileCopyrightText: 2026 SulaoLab
# SPDX-License-Identifier: MIT-0

param()

$ErrorActionPreference = 'Stop'

$testDir = $PSScriptRoot
$repoRoot = (Resolve-Path (Join-Path $testDir '..')).Path
$includeDir = Join-Path $repoRoot 'include'
$sourceFile = Join-Path $repoRoot 'src\nora_ccp_input_capture_dspic33ak.c'
$fakeXcDir = Join-Path $testDir 'fake_xc'
$fakeXcNoCcp9Dir = Join-Path $testDir 'fake_xc_no_ccp9'
$outDir = Join-Path $testDir 'out'
$vsDevCmd = @(Get-ChildItem 'C:\Program Files\Microsoft Visual Studio' -Recurse -Filter VsDevCmd.bat -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1)

if ($vsDevCmd.Count -eq 0) {
    throw 'Visual Studio VsDevCmd.bat was not found.'
}

New-Item -ItemType Directory -Path $outDir -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $outDir 'validation') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $outDir 'unsupported') -Force | Out-Null
$q = [char]34
$setup = 'call {0}{1}{0} -arch=x64 -host_arch=x64 >nul' -f $q, $vsDevCmd[0].FullName
$commands = @(
    $setup,

    # Common CCP contract, directly and without any device dependency.
    ('cl /nologo /W4 /WX /std:c11 /I{0}{1}{0} /Fo:{0}{2}\test_common_header_api.obj{0} /Fe:{0}{2}\test_common_header_api.exe{0} {0}{3}\test_common_header_api.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_common_header_api.exe{0}' -f $q, $outDir),

    # Public contract, with the part macro defined.
    ('cl /nologo /W4 /WX /std:c11 /D__dsPIC33AK512MPS512__ /I{0}{1}{0} /Fo:{0}{2}\test_header_api.obj{0} /Fe:{0}{2}\test_header_api.exe{0} {0}{3}\test_header_api.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_api.exe{0}' -f $q, $outDir),

    # Public contract, with no part macro at all: it must not need a device header.
    ('cl /nologo /W4 /WX /std:c11 /I{0}{1}{0} /Fo:{0}{2}\test_header_device_neutral.obj{0} /Fe:{0}{2}\test_header_device_neutral.exe{0} {0}{3}\test_header_device_neutral.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_device_neutral.exe{0}' -f $q, $outDir),

    # Register layer.
    ('cl /nologo /W4 /WX /std:c11 /I{0}{1}{0} /Fo:{0}{2}\test_header_reg.obj{0} /Fe:{0}{2}\test_header_reg.exe{0} {0}{3}\test_header_reg.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_reg.exe{0}' -f $q, $outDir),

    # Backend validation against a device with the complete CCP inventory.
    ('cl /nologo /W4 /WX /std:c11 /D__dsPIC33AK512MPS512__ /I{0}{1}{0} /I{0}{2}{0} /Fo:{0}{3}\validation\\{0} /Fe:{0}{3}\test_validation.exe{0} {0}{4}\test_validation.c{0} {0}{5}{0}' -f $q, $includeDir, $fakeXcDir, $outDir, $testDir, $sourceFile),
    ('{0}{1}\test_validation.exe{0}' -f $q, $outDir),

    # Same backend against a device without it: every instance reports absent.
    ('cl /nologo /W4 /WX /std:c11 /I{0}{1}{0} /I{0}{2}{0} /I{0}{3}{0} /Fo:{0}{4}\unsupported\\{0} /Fe:{0}{4}\test_unsupported_device.exe{0} {0}{5}\test_unsupported_device.c{0} {0}{6}{0}' -f $q, $includeDir, $fakeXcNoCcp9Dir, $fakeXcDir, $outDir, $testDir, $sourceFile),
    ('{0}{1}\test_unsupported_device.exe{0}' -f $q, $outDir)
)

& cmd.exe /d /c ($commands -join ' && ')
if ($LASTEXITCODE -ne 0) {
    throw "Host tests failed with exit code $LASTEXITCODE."
}

Write-Host 'NORA CCP host tests: PASS'
