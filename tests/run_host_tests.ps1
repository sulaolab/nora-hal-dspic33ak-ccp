# SPDX-FileCopyrightText: 2026 SulaoLab
# SPDX-License-Identifier: MIT-0

param()

$ErrorActionPreference = 'Stop'

$testDir = $PSScriptRoot
$repoRoot = (Resolve-Path (Join-Path $testDir '..')).Path
$includeDir = Join-Path $repoRoot 'include'
$sourceFile = Join-Path $repoRoot 'src\dspic33ak_ccp_input_capture.c'
$outDir = Join-Path $testDir 'out'
$vsDevCmd = @(Get-ChildItem 'C:\Program Files\Microsoft Visual Studio' -Recurse -Filter VsDevCmd.bat -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1)

if ($vsDevCmd.Count -eq 0) {
    throw 'Visual Studio VsDevCmd.bat was not found.'
}

New-Item -ItemType Directory -Path $outDir -Force | Out-Null
$q = [char]34
$setup = 'call {0}{1}{0} -arch=x64 -host_arch=x64 >nul' -f $q, $vsDevCmd[0].FullName
$commands = @(
    $setup,
    ('cl /nologo /W4 /WX /std:c11 /D__dsPIC33AK512MPS512__ /I{0}{1}{0} /Fo:{0}{2}\test_header_api.obj{0} /Fe:{0}{2}\test_header_api.exe{0} {0}{3}\test_header_api.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_api.exe{0}' -f $q, $outDir),
    ('cl /nologo /W4 /WX /std:c11 /I{0}{1}{0} /Fo:{0}{2}\test_header_reg.obj{0} /Fe:{0}{2}\test_header_reg.exe{0} {0}{3}\test_header_reg.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_reg.exe{0}' -f $q, $outDir),
    ('cl /nologo /W4 /WX /std:c11 /D__dsPIC33AK512MPS512__ /I{0}{1}{0} /I{0}{2}\fake_xc{0} /Fe:{0}{3}\test_validation.exe{0} {0}{2}\test_validation.c{0} {0}{4}{0}' -f $q, $includeDir, $testDir, $outDir, $sourceFile),
    ('{0}{1}\test_validation.exe{0}' -f $q, $outDir),
    ('cl /nologo /W4 /WX /std:c11 /D__dsPIC33AK128MC106__ /DDSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS /I{0}{1}{0} /Fo:{0}{2}\test_header_ak128_stub.obj{0} /Fe:{0}{2}\test_header_ak128_stub.exe{0} {0}{3}\test_header_ak128.c{0}' -f $q, $includeDir, $outDir, $testDir),
    ('{0}{1}\test_header_ak128_stub.exe{0}' -f $q, $outDir)
)

& cmd.exe /d /c ($commands -join ' && ')
if ($LASTEXITCODE -ne 0) {
    throw "Host tests failed with exit code $LASTEXITCODE."
}

$rejectCommand = $setup + ' && ' + ('cl /nologo /std:c11 /D__dsPIC33AK128MC106__ /I{0}{1}{0} /c {0}{2}\test_header_ak128.c{0} /Fo:{0}{3}\test_header_ak128_reject.obj{0} >nul 2>&1' -f $q, $includeDir, $testDir, $outDir)
& cmd.exe /d /c $rejectCommand
if ($LASTEXITCODE -eq 0) {
    throw 'AK128 compiled without the explicit unsupported-stub opt-in.'
}

Write-Host 'CCP Input Capture host tests: PASS'
