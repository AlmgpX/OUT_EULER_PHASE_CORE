$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$results = Join-Path $root 'results'
function Read-Result([string] $name) {
    $path = Join-Path $results $name
    if (Test-Path -LiteralPath $path -PathType Leaf) {
        try { return Get-Content -LiteralPath $path -Raw | ConvertFrom-Json } catch { return $null }
    }
    return $null
}
$existing = Read-Result 'euler_phase_report.json'
if ($existing.schema -eq 1) { exit 0 }
$math = Read-Result 'math.json'
$machine = Read-Result 'machine.json'
$bench = Read-Result 'bench.json'
$status = [ordered]@{
    algebra = $(if ($math) { $math.algebra } else { 'NOT RUN' })
    baseline_parity = 'NOT RUN'
    empirical = 'NOT RUN'
    verification_completed = $false
    math = $math
    hardware = $machine
    microbenchmark = $bench
}
New-Item -ItemType Directory -Path $results -Force | Out-Null
[IO.File]::WriteAllText((Join-Path $results 'euler_phase_report.json'), ($status | ConvertTo-Json -Depth 20), [Text.UTF8Encoding]::new($false))
$text = "ALGEBRA $($status.algebra)`r`nBASELINE PARITY NOT RUN`r`nEMPIRICAL NOT RUN`r`nVerification failed before all stages completed. See component JSON and console diagnostics.`r`n"
[IO.File]::WriteAllText((Join-Path $results 'euler_phase_report.txt'), $text, [Text.UTF8Encoding]::new($false))
