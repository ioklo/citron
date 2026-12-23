#requires -Version 7.0
param([string]$Generator = "$PSScriptRoot/../../build/x64-windows-debug/bin/XcodeProjGenerator.exe")

$ErrorActionPreference = 'Stop'
$Generator = (Resolve-Path $Generator).Path
$fixture = Join-Path $PSScriptRoot "../../build/xpg-tests/$([guid]::NewGuid())"
function Invoke-TestGenerator([string]$ExpectedError = '') {
    $result = & $Generator 2>&1
    if ($ExpectedError) {
        if (!$LASTEXITCODE -or "$result" -notmatch $ExpectedError) { throw "Expected $ExpectedError, got $result" }
    } elseif ($LASTEXITCODE) { throw "$result" }
}
function Assert-Match($file, $pattern) {
    if ((Get-Content -LiteralPath $file -Raw) -notmatch $pattern) { throw "$file missing $pattern" }
}

New-Item -ItemType Directory -Path $fixture | Out-Null
Push-Location $fixture
try {
    New-Item -ItemType Directory -Path src/Props, src/A/Public/A, pp | Out-Null
    $arm = 'vcpkg_installed/arm64-osx'
    $intel = 'vcpkg_installed/x64-osx'
    New-Item -ItemType Directory -Path "$arm/lib/manual-link", "$arm/debug/lib", "$intel/lib", "$intel/debug/lib" | Out-Null
    foreach ($path in "$arm/lib/libz.a", "$arm/lib/liba.a", "$arm/lib/ignore.dylib",
        "$arm/lib/manual-link/libmain.a", "$arm/debug/lib/libdebug.a", "$intel/lib/libintel.a",
        "$intel/debug/lib/libinteldebug.a", "$intel/lib/libgtest_main.a") {
        Set-Content $path 'fixture'
    }
    Set-Content pp/CitronPP.slnx '<Solution><Project Path="XcodeProjGenerator/XcodeProjGenerator.vcxproj"/></Solution>'
    Set-Content src/Citron.slnx '<Solution><Folder Name="/Core/"><Project Path="A/A.vcxproj" Id="A1"/></Folder></Solution>'
    foreach ($name in 'Common','Sample') {
        Set-Content "src/Props/$name.props" '<Project/>'
        Set-Content "src/Props/$name.xcconfig" '// test'
    }
    Set-Content src/A/Source.cpp '// test'
    Set-Content src/A/Public/A/Header.h '#pragma once'
    $project = @'
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <PropertyGroup><ConfigurationType>DynamicLibrary</ConfigurationType></PropertyGroup>
  <ImportGroup Label="PropertySheets">
    <Import Project="..\Props\Common.props"/>
    <Import Project="..\Props\Sample.props"/>
  </ImportGroup>
  <ItemGroup>
    <ClCompile Include="Source.cpp"/>
    <ClInclude Include="Public\A\Header.h"/>
  </ItemGroup>
</Project>
'@
    $filters = @'
<Project><ItemGroup>
  <Filter Include="Empty"/>
  <ClInclude Include="Public\A\Header.h"><Filter>Class\Header Files</Filter></ClInclude>
</ItemGroup></Project>
'@
    Set-Content src/A/A.vcxproj $project
    Set-Content src/A/A.vcxproj.filters $filters
    Invoke-TestGenerator
    $pbx = 'src/Citron.xcodeproj/project.pbxproj'
    $archives = 'src/Citron.xcodeproj/Configs/VcpkgArchives.xcconfig'
    $expected = @(
        'VCPKG_ARCHIVES[arch=arm64][config=Debug] = "$(VCPKG_LIB)/libdebug.a"'
        'VCPKG_ARCHIVES[arch=arm64][config=Release] = "$(VCPKG_LIB)/liba.a" "$(VCPKG_LIB)/libz.a"'
        'VCPKG_ARCHIVES[arch=x86_64][config=Debug] = "$(VCPKG_LIB)/libinteldebug.a"'
        'VCPKG_ARCHIVES[arch=x86_64][config=Release] = "$(VCPKG_LIB)/libintel.a"'
    )
    foreach ($path in $archives, 'pp/CitronPP.xcodeproj/Configs/VcpkgArchives.xcconfig') {
        if ((Get-Content $path -Raw).Trim() -cne ($expected -join "`n")) { throw "Archive selection failed in $path" }
    }
    Assert-Match $pbx 'VCPKG_ARCHIVES'
    Assert-Match 'src/Citron.xcodeproj/Configs/A.xcconfig' 'VcpkgArchives\.xcconfig'
    Rename-Item "$arm/lib/libz.a" 'disabled.txt'
    Invoke-TestGenerator
    if (Select-String -Path $archives -Pattern 'libz\.a') { throw 'Stale library' }
    foreach ($text in 'Core','Empty','Class','Header Files','Public/A/Header.h','Source.cpp','CITRON_A_EXPORTS') {
        Assert-Match $pbx ([regex]::Escape($text))
    }
    Assert-Match 'src/Citron.xcodeproj/Configs/A.xcconfig' '(?s)Common\.xcconfig.*Sample\.xcconfig'
    if (Select-String -Path pp/CitronPP.xcodeproj/project.pbxproj -Pattern 'XcodeProjGenerator') { throw 'Self included' }
    New-Item -ItemType Directory -Path src/B | Out-Null
    Set-Content src/B/B.vcxproj '<Project><PropertyGroup><ConfigurationType>StaticLibrary</ConfigurationType></PropertyGroup><ItemGroup><ProjectReference Include="..\A\A.vcxproj"/></ItemGroup></Project>'
    Set-Content src/Citron.slnx '<Solution><Folder Name="/Core/"><Project Path="A/A.vcxproj" Id="A1"/></Folder><Folder Name="/Core/Tools/"><Project Path="B/B.vcxproj" Id="B1"/></Folder></Solution>'
    Set-Content src/A/A.vcxproj.filters ($filters.Replace('Class\Header Files','Class\공개 헤더'))
    Invoke-TestGenerator
    foreach ($text in 'PBXTargetDependency','Tools','$(SRCROOT)/A/Public','libB.a','공개 헤더') {
        Assert-Match $pbx ([regex]::Escape($text))
    }
    if (Select-String -Path $pbx -Pattern 'Header Files') { throw 'Filter rename ignored' }
    $stamp = (Get-Item $pbx).LastWriteTimeUtc
    Invoke-TestGenerator
    if ((Get-Item $pbx).LastWriteTimeUtc -ne $stamp) { throw 'Unchanged output rewritten' }
    Set-Content src/A/A.vcxproj ($project.Replace('<ClCompile ', '<ClCompile Condition="true" '))
    Invoke-TestGenerator 'conditional item'
    Set-Content src/A/A.vcxproj ($project.Replace('Include="Source.cpp"/>','Include="Source.cpp"><ExcludedFromBuild>true</ExcludedFromBuild></ClCompile>'))
    Invoke-TestGenerator 'conditional item'
    Set-Content src/A/A.vcxproj ($project.Replace('</PropertyGroup>','<ConfigurationType>Application</ConfigurationType></PropertyGroup>'))
    Invoke-TestGenerator 'ConfigurationType'
    Set-Content src/A/A.vcxproj ($project.Replace('Sample.props','Missing.props'))
    Invoke-TestGenerator 'Missing paired property sheet'
    Set-Content src/A/A.vcxproj $project
    Set-Content src/A/A.vcxproj.filters ($filters.Replace('</ItemGroup>', '<ClInclude Include="Public/A/Header.h"/></ItemGroup>'))
    Invoke-TestGenerator 'Multiple filters'
    Rename-Item src/A/A.vcxproj.filters 'disabled.filters'
    Set-Content src/Citron.xcodeproj/personal.txt 'keep'
    Invoke-TestGenerator
    if (Select-String -Path $pbx -Pattern '공개 헤더|Header Files') { throw 'Stale group' }
    Set-Content src/Citron.slnx '<Solution/>'
    Invoke-TestGenerator
    if (Test-Path src/Citron.xcodeproj/Configs/A.xcconfig) { throw 'Stale config' }
    if (Test-Path src/Citron.xcodeproj/xcshareddata/xcschemes/B.xcscheme) { throw 'Stale scheme' }
    Assert-Match src/Citron.xcodeproj/personal.txt 'keep'
    'XcodeProjGenerator tests passed'
} finally {
    Pop-Location
}
