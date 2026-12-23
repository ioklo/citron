#requires -Version 7.0
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',
    [switch]$LLVM
)

$ErrorActionPreference = 'Stop'
if (!$IsMacOS) { throw 'This script requires macOS and Xcode.' }
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $tool = 'pp/XcodeProjGenerator'
    & xcodebuild -project "$tool/XcodeProjGenerator.xcodeproj" -target XcodeProjGenerator -configuration $Configuration
    if ($LASTEXITCODE) { throw 'XcodeProjGenerator build failed.' }
    $options = @()
    if ($LLVM) { $options += '--llvm' }
    & "$tool/bin/$Configuration/XcodeProjGenerator" @options
    if ($LASTEXITCODE) { throw 'Xcode project generation failed.' }
} finally {
    Pop-Location
}
