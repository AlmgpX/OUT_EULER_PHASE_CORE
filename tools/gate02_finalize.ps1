$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$results = Join-Path $root 'results\gate02'
$checks = @(Import-Csv -LiteralPath (Join-Path $results 'traces\full_trace_checks.csv'))
$passed = $checks.Count -eq 9 -and @($checks | Where-Object matches_frozen_measurement -ne '1').Count -eq 0
if (-not $passed) { throw 'Complete traces differ from the frozen measurement episodes' }
foreach ($name in @('retrieval_metrics.csv','collision_diagnostics.csv','collision_summary.csv')) {
    if (-not (Test-Path -LiteralPath (Join-Path $results $name) -PathType Leaf)) { throw "Missing supplemental artifact: $name" }
}
$reportPath = Join-Path $results 'gate02_report.json'
$report = Get-Content -LiteralPath $reportPath -Raw -Encoding UTF8 | ConvertFrom-Json
$report | Add-Member -NotePropertyName full_trace_replay -NotePropertyValue 'PASS' -Force
$report | Add-Member -NotePropertyName full_trace_episodes -NotePropertyValue $checks.Count -Force
$report | Add-Member -NotePropertyName supplemental_source_revision -NotePropertyValue (git -C $root rev-parse HEAD) -Force
$report | Add-Member -NotePropertyName supplemental_metrics -NotePropertyValue @('retrieval_metrics.csv','collision_summary.csv') -Force
$report | Add-Member -NotePropertyName native_step_timing_scope -NotePropertyValue 'Includes evaluator, tracing and shadow-policy instrumentation; uninstrumented production frame cost NOT RUN. Update/query timers exclude evaluation and file I/O.' -Force
[IO.File]::WriteAllText($reportPath, ($report | ConvertTo-Json -Depth 40 -Compress), [Text.UTF8Encoding]::new($false))
$textPath = Join-Path $results 'gate02_report.txt'
$text = Get-Content -LiteralPath $textPath -Raw -Encoding UTF8
$marker = 'FULL TRACE REPLAY PASS'
if (-not $text.Contains($marker)) {
    $text += "`r`n${marker}: $($checks.Count) complete episodes match frozen world, memory, input and decision digests.`r`nSupplemental precision/accuracy/FPR and collision diagnostics: retrieval_metrics.csv, collision_summary.csv.`r`nNative step_ms includes evaluator/tracing/shadow-policy overhead. Uninstrumented production frame cost NOT RUN.`r`n"
    [IO.File]::WriteAllText($textPath, $text, [Text.UTF8Encoding]::new($false))
}
