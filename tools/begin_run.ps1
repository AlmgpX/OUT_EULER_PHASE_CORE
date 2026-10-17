$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$results = [IO.Path]::GetFullPath((Join-Path $root 'results'))
if (-not $results.StartsWith($root + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Result path outside project'
}
New-Item -ItemType Directory -Path $results -Force | Out-Null
$archive = Join-Path $results ('history\' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ'))
$names = @('euler_phase_report.json','euler_phase_report.txt','math.json','machine.json','bench.json',
    'euler_phase_bench.csv','euler_phase_compare.csv')
foreach ($name in $names) {
    $old = Join-Path $results $name
    if (Test-Path -LiteralPath $old -PathType Leaf) {
        New-Item -ItemType Directory -Path $archive -Force | Out-Null
        Move-Item -LiteralPath $old -Destination (Join-Path $archive $name)
    }
}
$status = [ordered]@{algebra='NOT RUN'; baseline_parity='NOT RUN'; empirical='NOT RUN'; run_started_utc=[DateTime]::UtcNow.ToString('o')}
[IO.File]::WriteAllText((Join-Path $results 'euler_phase_report.json'), ($status | ConvertTo-Json), [Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText((Join-Path $results 'euler_phase_report.txt'), "ALGEBRA NOT RUN`r`nBASELINE PARITY NOT RUN`r`nEMPIRICAL NOT RUN`r`nVerification started; final stages incomplete.`r`n", [Text.UTF8Encoding]::new($false))
