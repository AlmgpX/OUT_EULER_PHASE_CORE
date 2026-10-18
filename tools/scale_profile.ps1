param([string]$EvidenceDirectory='results\gate02_scale_20261018T021026316')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
. (Join-Path $PSScriptRoot 'scale_memory_identity.ps1')
$reference=(Resolve-Path -LiteralPath $EvidenceDirectory).Path
$referencePlan=@(Import-Csv -LiteralPath (Join-Path $reference 'plan.csv'))
if($referencePlan.Count -ne 99 -or @($referencePlan | Where-Object status -ne 'MEASURED').Count) { throw 'Finish all 99 planned audited cases before runtime profiling.' }
$output=Join-Path $reference 'runtime_control'
if(Test-Path -LiteralPath $output) { throw 'Refuse to overwrite runtime control evidence.' }
[void][IO.Directory]::CreateDirectory($output)
function Json-File($path,$value) { [IO.File]::WriteAllText($path,($value | ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false)) }
function Native($exe,$arguments) { & $exe @arguments; if($LASTEXITCODE -ne 0) { throw "Native stage failed: $exe (exit $LASTEXITCODE)" } }
$build='build-scale-runtime'
$config=@('-S','.','-B',$build,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release')
if($env:OUT_EULER_NINJA) {$config += "-DCMAKE_MAKE_PROGRAM=$env:OUT_EULER_NINJA"}
Native $env:OUT_EULER_CMAKE $config
Native $env:OUT_EULER_CMAKE @('--build',$build,'--parallel','4')
$ctest=Join-Path (Split-Path -Parent $env:OUT_EULER_CMAKE) 'ctest.exe'
& $ctest --test-dir $build --output-on-failure 2>&1 | Tee-Object -FilePath (Join-Path $output 'tests.log')
if($LASTEXITCODE -ne 0) {throw 'Runtime build native tests failed.'}
if(-not (Test-Path -LiteralPath (Join-Path $reference 'direct_memory_reference/comparison.json'))) {
    & (Join-Path $PSScriptRoot 'scale_direct_reference.ps1') -EvidenceDirectory $reference
}
$exe=Join-Path $root "$build/out_gate02_scale_runtime.exe"
Json-File (Join-Path $output 'manifest.json') ([ordered]@{section='SCALE VALIDATION runtime audit-removal control';source_revision=(git rev-parse HEAD);source_dirty=[bool](git status --porcelain -- . ':!results' ':!gate02.zip');build='Release x64';external_audit_enabled=$false;quality_metrics='NOT MEASURED';reference_manifest='../manifest.json';binary_sha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLower();cmake_cache=[IO.File]::ReadAllText((Join-Path $root "$build/CMakeCache.txt"));started_utc=[DateTime]::UtcNow.ToString('o')})
$plan=@($referencePlan | Where-Object { $_.category -eq 'day' } | ForEach-Object { [pscustomobject][ordered]@{id=$_.id;category=$_.category;population=$_.population;workers=$_.workers;ticks=$_.ticks;seed=$_.seed;backend=$_.backend;status='NOT RUN';blocker='Not yet executed';path="runs/$($_.id)";origin='new native run'} })
if($plan.Count -ne 18) {throw 'Expected all eighteen full-day profiling controls.'}
Json-File (Join-Path $output 'control_design_revision.json') ([ordered]@{basis='Full-day matched scenarios: 43200 ticks, seed 42002, four workers';earlier_short_control='NOT RUN: superseded before the first control execution by full-day controls to measure the daily latency tail';primary_matrix='All frozen primary cases unchanged';recorded_utc=[DateTime]::UtcNow.ToString('o')})
$planPath=Join-Path $output 'plan.csv'
$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
foreach($case in $plan) {
    $case.status='RUNNING';$case.blocker='';$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    $destination=Join-Path $output $case.path
    try {
        $reuse=Join-Path $reference 'padding_investigation/runtime'
        if($case.id -eq 'day_4096_4_direct_indexed_0' -and (Test-Path -LiteralPath (Join-Path $reuse 'direct_state.csv'))) {
            [void][IO.Directory]::CreateDirectory((Split-Path -Parent $destination))
            Copy-Item -LiteralPath $reuse -Destination $destination -Recurse
            $case.origin='padding_investigation/runtime (same binary, actual measured control)'
        } else {
            Native $exe @('--run',$case.population,$case.workers,$case.ticks,$case.backend,$destination,$case.seed)
            Native 'python' @('tools/scale_summarize.py','--pack',$destination)
        }
        $before=Import-Csv -LiteralPath (Join-Path (Join-Path $reference $case.path) 'summary.csv') | Select-Object -First 1
        $after=Import-Csv -LiteralPath (Join-Path $destination 'summary.csv') | Select-Object -First 1
        foreach($field in @('world_digest','input_hash','decision_hash','decisions','queries','perceived','updates','scheduled_skips','hits','heals','model_bytes','world_bytes','native_social_meetings','relays','expired_events','stale_claims','contradictions')) {
            if($before.$field -ne $after.$field) { throw "Audit removal changed $field for $($case.id)" }
        }
        Assert-MemoryIdentity $reference $case $after $destination
        if($after.valid -ne '1' -or $after.external_audit_enabled -ne '0') {throw 'Runtime validity/flag mismatch.'}
        $case.status='MEASURED'
    } catch {
        $case.status='FAILED';$case.blocker=$_.Exception.Message
        $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
        throw
    }
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
}
Json-File (Join-Path $output 'comparison.json') ([ordered]@{cases=$plan.Count;world_memory_input_decision_identity='PASS';quality_metrics='NOT MEASURED';boundary='Stage timers, ownership checks, shadow policy and per-tick CSV export remain; not shipping frame timing';completed_utc=[DateTime]::UtcNow.ToString('o')})
Native 'python' @('tools/scale_audit.py',$output)
& (Join-Path $PSScriptRoot 'scale_exact_risk.ps1') -EvidenceDirectory $reference
Native 'python' @('tools/scale_audit.py',$reference)
Native 'python' @('tools/scale_write_report.py',$reference)
