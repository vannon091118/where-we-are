param(
    [switch]$Strict
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$pyScript = Join-Path $scriptDir "preflight.py"
$names = @("python3", "python", "py")
foreach ($name in $names) {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    if ($null -ne $cmd) {
        $argList = @($pyScript)
        if ($Strict) { $argList += "--strict" }
        & $cmd.Source @argList
        exit $LASTEXITCODE
    }
}

Write-Output "BLOCK: kein Python-Interpreter. Die Pruefung wurde nicht ausgefuehrt und gilt nicht als bestanden."
exit 1
