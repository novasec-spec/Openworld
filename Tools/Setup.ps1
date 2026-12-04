# Copyright Nova City Project. All Rights Reserved.
# One-time setup on a developer machine: Git LFS, then Visual Studio project files.
param([string]$EngineRoot)

. (Join-Path $PSScriptRoot 'NovaCommon.ps1')

Push-Location $script:RepoRoot
try {
    Invoke-NovaProcess -FilePath 'git' -Arguments @('lfs', 'install')
    Invoke-NovaProcess -FilePath 'git' -Arguments @('lfs', 'pull')

    $engine = Resolve-NovaEngineRoot -EngineRoot $EngineRoot
    Write-Host "Using Unreal Engine at $engine"
    $generate = Join-Path $engine 'Engine\Build\BatchFiles\GenerateProjectFiles.bat'
    Invoke-NovaProcess -FilePath $generate -Arguments @("-project=$script:ProjectFile", '-game', '-engine')
}
finally {
    Pop-Location
}
