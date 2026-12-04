# Copyright Nova City Project. All Rights Reserved.
# Compiles a Nova City target with UnrealBuildTool.
#   .\Tools\Build.ps1                                 -> NovaCityEditor Win64 Development
#   .\Tools\Build.ps1 -Target NovaCity -Configuration Shipping
param(
    [ValidateSet('NovaCityEditor', 'NovaCity')][string]$Target = 'NovaCityEditor',
    [ValidateSet('Debug', 'DebugGame', 'Development', 'Shipping')][string]$Configuration = 'Development',
    [string]$Platform = 'Win64',
    [string]$EngineRoot
)

. (Join-Path $PSScriptRoot 'NovaCommon.ps1')

$engine = Resolve-NovaEngineRoot -EngineRoot $EngineRoot
$build = Join-Path $engine 'Engine\Build\BatchFiles\Build.bat'
Invoke-NovaProcess -FilePath $build -Arguments @($Target, $Platform, $Configuration, "-Project=$script:ProjectFile", '-WaitMutex', '-NoHotReloadFromIDE')
Write-Host "Build succeeded: $Target $Platform $Configuration"
