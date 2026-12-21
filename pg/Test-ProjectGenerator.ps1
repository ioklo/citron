param(
    [string]$Generator = "$PSScriptRoot\bin\x64-Debug\ProjectGenerator.exe",
    [string]$MSBuild
)
$ErrorActionPreference = 'Stop'
$Generator = (Resolve-Path $Generator).Path
$fixture = Join-Path $PSScriptRoot "obj\tests\$([guid]::NewGuid())"
New-Item -ItemType Directory -Path $fixture | Out-Null

function Invoke-Generation([string[]]$Options = @(), [string]$ExpectedError = '') {
    $result = & $Generator @Options 2>&1
    if ($ExpectedError) {
        if (!$LASTEXITCODE -or "$result" -notmatch $ExpectedError) { throw "Expected $ExpectedError, got $result" }
    } elseif ($LASTEXITCODE) { throw "$result" }
    return "$result"
}

function Assert-Content($File, $Pattern) {
    if ((Get-Content -Raw -LiteralPath $File) -notmatch $Pattern) { throw "$File did not match $Pattern" }
}

function Test-Link([int]$Expected) {
    & $MSBuild proj/vs/TestConsole.vcxproj /t:Build /p:Configuration=Debug /p:Platform=x64 /v:q /nologo
    if ($LASTEXITCODE) { throw 'Fixture build failed' }
    & ./build/x64-windows-debug/bin/TestConsole.exe
    if ($LASTEXITCODE -ne $Expected) { throw "Expected $Expected, got $LASTEXITCODE" }
}

Push-Location $fixture
try {
    foreach ($source in 'src', 'pp') {
        $solution = if ($source -eq 'src') { 'Citron' } else { 'CitronPP' }
        $xml = [xml](Get-Content -Raw "$PSScriptRoot\..\$source\$solution.slnx")
        foreach ($project in $xml.SelectNodes('//Project')) {
            $dir = Split-Path $project.Path
            New-Item -ItemType Directory -Path "$source\$dir" -Force | Out-Null
        }
    }
    New-Item -ItemType Directory -Path 'src/Infra/01_A&B', 'src/Infra/02_B' | Out-Null
    Set-Content 'src/Infra/01_A&B/A.h' "// @public$([Environment]::NewLine)#pragma once" -Encoding utf8BOM
    Set-Content 'src/Infra/02_B/A.cpp' @'
#include "Infra/InfraConfig.h"
INFRA_API int value() { return 1; }
'@
    Set-Content 'src/Syntax/S.cpp' @'
#include "Infra/A.h"
#include "Syntax/SyntaxConfig.h"
SYNTAX_API int result() { return value() + OFFSET; }
'@
    Set-Content 'src/TestConsole/Main.cpp' @'
#include "Syntax/SyntaxConfig.h"
SYNTAX_API int result();
int main() { return result(); }
'@
    Add-Content 'src/Infra/01_A&B/A.h' @'
#include "Infra/InfraConfig.h"
INFRA_API int value();
#define OFFSET 1
'@
    Set-Content 'src/Infra/02_B/Private.h' '#pragma once'
    Invoke-Generation
    $forward = 'proj/vs/include/_Infra/Infra/A.h'
    Assert-Content $forward '01_A&B/A.h'
    Assert-Content 'proj/vs/Infra.vcxproj.filters' '01_A&amp;B'
    if (Test-Path 'proj/vs/include/_Infra/Infra/Private.h') { throw 'Private header exposed' }
    $stamp = (Get-Item $forward).LastWriteTimeUtc
    if ((Invoke-Generation) -notmatch ', 0 written' -or (Get-Item $forward).LastWriteTimeUtc -ne $stamp) {
        throw 'Regeneration changed output'
    }
    if ($MSBuild) {
        Copy-Item "$PSScriptRoot\..\proj\vs\Common.props" proj/vs
        Test-Link 2
        Add-Content 'src/Infra/01_A&B/A.h' "#undef OFFSET$([Environment]::NewLine)#define OFFSET 2"
        Test-Link 3
    }
    Set-Content 'proj/vs/Infra.vcxproj.user' '<Project><!-- personal --></Project>'
    Set-Content 'proj/vs/LLVM.local.props' '<Project><!-- local --></Project>'
    Move-Item -LiteralPath 'src/Infra/01_A&B/A.h' -Destination 'src/Infra/02_B/A.h'
    Invoke-Generation -Options '--static','--llvm'
    Assert-Content $forward '02_B/A.h'
    Assert-Content 'proj/vs/Infra.vcxproj' 'StaticLibrary'
    Assert-Content 'proj/vs/generated/Infra/InfraConfig.h' '(?m)^#define INFRA_API$'
    Assert-Content 'proj/vs/TestConsole.vcxproj' 'ProjectReference Include="Infra.vcxproj"'
    if ($MSBuild) {
        foreach ($name in 'Infra', 'Syntax') {
            Rename-Item -LiteralPath "build/x64-windows-debug/bin/$name.dll" -NewName "$name.previous"
        }
        Test-Link 3
    }
    Set-Content 'src/Infra/02_B/A.h' '#pragma once'
    Invoke-Generation
    if (Test-Path $forward) { throw 'Stale forwarding header' }
    Assert-Content 'proj/vs/Infra.vcxproj.user' 'personal'
    Assert-Content 'proj/vs/LLVM.local.props' 'local'
    New-Item -ItemType Directory 'src/Tools/Unexpected' | Out-Null
    Invoke-Generation -ExpectedError 'Unregistered directory'
    Set-Content 'src/Infra/01_A&B/a.h' '#pragma once'
    Invoke-Generation -ExpectedError 'Duplicate filename'
    'ProjectGenerator tests passed'
} finally {
    Pop-Location
}
