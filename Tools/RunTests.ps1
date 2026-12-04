# Copyright Nova City Project. All Rights Reserved.
# Runs Unreal automation tests headless and fails if any test fails or none ran.
#   .\Tools\RunTests.ps1                 -> all tests under "Nova."
#   .\Tools\RunTests.ps1 -Filter Nova.Core
param(
    [string]$Filter = 'Nova.',
    [string]$EngineRoot,
    [switch]$WithRendering
)

. (Join-Path $PSScriptRoot 'NovaCommon.ps1')

$engine = Resolve-NovaEngineRoot -EngineRoot $EngineRoot
$editorCmd = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (-not (Test-Path $editorCmd)) { throw "UnrealEditor-Cmd.exe not found at $editorCmd" }

$reportDir = Join-Path $script:RepoRoot 'Saved\Automation\Reports'
$logFile = Join-Path $script:RepoRoot 'Saved\Logs\NovaAutomation.log'
if (Test-Path $reportDir) { Remove-Item -Recurse -Force $reportDir }
New-Item -ItemType Directory -Force -Path $reportDir | Out-Null

# Built as one string: Unreal only reads a multi-word value when the value itself is quoted (-Key="a b"),
# and Windows PowerShell 5.1 does not reliably preserve embedded quotes in argument arrays.
$argumentLine = @(
    "`"$script:ProjectFile`"",
    "-ExecCmds=`"Automation RunTests $Filter`"",
    '-TestExit="Automation Test Queue Empty"',
    "-ReportExportPath=`"$reportDir`"",
    "-abslog=`"$logFile`"",
    '-unattended -nopause -nosplash -nosound -stdout -FullStdOutLogOutput'
) -join ' '
if (-not $WithRendering) { $argumentLine += ' -nullrhi' }

Write-Host ">> $editorCmd $argumentLine"
$process = Start-Process -FilePath $editorCmd -ArgumentList $argumentLine -NoNewWindow -Wait -PassThru
$editorExit = $process.ExitCode

$indexFile = Join-Path $reportDir 'index.json'
if (-not (Test-Path $indexFile)) {
    throw "No automation report produced (editor exit code $editorExit). See $logFile"
}

$report = Get-Content -Raw -Path $indexFile | ConvertFrom-Json
$succeeded = [int](Get-NovaJsonValue $report 'succeeded' 0) + [int](Get-NovaJsonValue $report 'succeededWithWarnings' 0)
$failed = [int](Get-NovaJsonValue $report 'failed' 0)
$notRun = [int](Get-NovaJsonValue $report 'notRun' 0)
Write-Host "Automation results: $succeeded passed, $failed failed, $notRun not run (filter '$Filter')."

foreach ($test in @(Get-NovaJsonValue $report 'tests' @())) {
    if ((Get-NovaJsonValue $test 'state') -eq 'Fail') {
        Write-Host "FAILED: $(Get-NovaJsonValue $test 'fullTestPath')"
        foreach ($entry in @(Get-NovaJsonValue $test 'entries' @())) {
            $logEvent = Get-NovaJsonValue $entry 'event'
            if ((Get-NovaJsonValue $logEvent 'type') -eq 'Error') { Write-Host "    $(Get-NovaJsonValue $logEvent 'message')" }
        }
    }
}

if ($failed -gt 0) { throw "$failed automation test(s) failed." }
if ($succeeded -eq 0) { throw "No automation tests matched '$Filter'." }
# Unreal can exit non-zero after -TestExit even when every test passed (observed on UE 5.8), so the report is
# the source of truth. A non-zero exit still fails the run if the log shows a crash, assertion or fatal error.
if ($editorExit -ne 0) {
    $crash = Select-String -Path $logFile -Pattern '=== Critical error: ===|Fatal error|Assertion failed|Unhandled Exception' -Quiet
    if ($crash) { throw "Editor crashed (exit code $editorExit). See $logFile" }
    Write-Host "note: editor exit code $editorExit after TestExit with no crash in the log; results come from the report."
}
