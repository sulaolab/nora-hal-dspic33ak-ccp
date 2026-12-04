# SPDX-FileCopyrightText: 2026 SulaoLab
# SPDX-License-Identifier: MIT-0

param()

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$includeDir = Join-Path $repoRoot 'include'
$sourceFile = Join-Path $repoRoot 'src\nora_ccp_input_capture_dspic33ak.c'
$fakeXcDir = Join-Path $repoRoot 'tests\fake_xc'
$outDir = Join-Path $PSScriptRoot 'out'
$vsDevCmd = @(Get-ChildItem 'C:\Program Files\Microsoft Visual Studio' -Recurse -Filter VsDevCmd.bat -ErrorAction SilentlyContinue |
    Sort-Object FullName -Descending | Select-Object -First 1)

if ($vsDevCmd.Count -eq 0) {
    throw 'Visual Studio VsDevCmd.bat was not found.'
}

New-Item -ItemType Directory -Path $outDir -Force | Out-Null
$q = [char]34
$setup = 'call {0}{1}{0} -arch=x64 -host_arch=x64 >nul' -f $q, $vsDevCmd[0].FullName
$common = '/nologo /W4 /WX /std:c11 /D__dsPIC33AK512MPS512__ /I{0}{1}{0} /I{0}{2}{0}' -f $q, $includeDir, $fakeXcDir
$commands = @(
    $setup,
    ('cl {0} /c {1}{2}{1} /Fo:{1}{3}\hal.obj{1}' -f $common, $q, $sourceFile, $outDir),
    ('cl {0} /c {1}{2}\polling\main.c{1} /Fo:{1}{3}\polling.obj{1}' -f $common, $q, $PSScriptRoot, $outDir),
    ('cl {0} /c {1}{2}\callback\main.c{1} /Fo:{1}{3}\callback.obj{1}' -f $common, $q, $PSScriptRoot, $outDir)
)

& cmd.exe /d /c ($commands -join ' && ')
if ($LASTEXITCODE -ne 0) {
    throw "Example build failed with exit code $LASTEXITCODE."
}

Write-Host 'NORA CCP Input Capture examples: PASS'
