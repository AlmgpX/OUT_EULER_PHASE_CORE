param([Parameter(Mandatory=$true)][string]$EvidenceDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$evidence=(Resolve-Path -LiteralPath $EvidenceDirectory).Path
$output=Join-Path $evidence 'direct_memory_reference'
if(Test-Path -LiteralPath $output) {throw 'Refuse to replace direct-memory reference evidence.'}
[void][IO.Directory]::CreateDirectory($output)
function Json-File($path,$value) {[IO.File]::WriteAllText($path,($value | ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))}
$exe=Join-Path $root 'build-scale-runtime/out_gate02_scale.exe'
Json-File (Join-Path $output 'manifest.json') ([ordered]@{source_revision=(git rev-parse HEAD);binary_sha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLower();build='Release x64';purpose='Audited Direct replays with read-only meaningful-field state digest; raw legacy digests retained';arithmetic_store_retrieve='Unchanged';header_change='One friend declaration for a read-only diagnostic; no object fields or packing change'})
$original=@(Import-Csv -LiteralPath (Join-Path $evidence 'plan.csv'))
$plan=@($original | Where-Object { $_.backend -eq 'direct_indexed' -and ($_.category -ne 'threads' -or ($_.workers -eq '4' -and $_.repeat -eq '0')) } | ForEach-Object {[pscustomobject][ordered]@{id=$_.id;category=$_.category;population=$_.population;workers=$_.workers;ticks=$_.ticks;seed=$_.seed;backend=$_.backend;status='NOT RUN';blocker='Not yet executed';path=$_.path;origin='new native replay'}})
if($plan.Count -ne 9) {throw 'Expected nine unique Direct scenarios.'}
$planPath=Join-Path $output 'plan.csv'
$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
$bridges=[Collections.Generic.List[object]]::new()
foreach($case in $plan) {
    $case.status='RUNNING';$case.blocker='';$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    $destination=Join-Path $output $case.path
    try {
        if($case.id -eq 'day_4096_4_direct_indexed_0') {
            $investigation=Join-Path $evidence 'padding_investigation/audited'
            if(Test-Path -LiteralPath (Join-Path $investigation 'direct_state.csv')) {
                [void][IO.Directory]::CreateDirectory((Split-Path -Parent $destination))
                Copy-Item -LiteralPath $investigation -Destination $destination -Recurse
                $case.origin='padding_investigation/audited (same binary, actual measured replay)'
            }
        }
        if(-not (Test-Path -LiteralPath (Join-Path $destination 'summary.csv'))) {
            & $exe --run $case.population $case.workers $case.ticks $case.backend $destination $case.seed
            if($LASTEXITCODE -ne 0) {throw 'Native Direct reference failed.'}
            & python tools/scale_summarize.py --pack $destination
            if($LASTEXITCODE -ne 0) {throw 'Reference compression failed.'}
        }
        $before=Import-Csv -LiteralPath (Join-Path (Join-Path $evidence $case.path) 'summary.csv') | Select-Object -First 1
        $after=Import-Csv -LiteralPath (Join-Path $destination 'summary.csv') | Select-Object -First 1
        foreach($field in @('world_digest','input_hash','decision_hash','decisions','queries','perceived','updates','scheduled_skips','hits','heals','model_bytes','world_bytes','native_social_meetings','relays','expired_events','stale_claims','contradictions','accepted','correct','false_matches','source_errors','false_accusations','reputation_commits','false_reputation_commits','missed_event_observations','root_filter_drops','identity_drops','reencounters','action_changes','ownership_conflicts','risk_opportunities','missed_risk_responses','useful_risk_responses','evaluator_evictions','cue_omissions','candidate_omissions','retrieval_misses')) {
            if($before.$field -ne $after.$field) {throw "Direct diagnostic replay changed $field in $($case.id)"}
        }
        if($after.valid -ne '1' -or -not $after.semantic_memory_digest) {throw 'Missing valid semantic memory snapshot.'}
        $bridges.Add([pscustomobject]@{id=$case.id;game_inputs_decisions_and_counters='PASS';legacy_raw_digest_matches_primary=($before.memory_digest -eq $after.memory_digest);original_raw_digest=$before.memory_digest;replay_raw_digest=$after.memory_digest;semantic_memory_digest=$after.semantic_memory_digest;origin=$case.origin})
        $bridges | Export-Csv -LiteralPath (Join-Path $output 'primary_bridges.csv') -NoTypeInformation -Encoding UTF8
        $case.status='MEASURED'
    } catch {
        $case.status='FAILED';$case.blocker=$_.Exception.Message
        $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
        throw
    }
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
}
Json-File (Join-Path $output 'comparison.json') ([ordered]@{cases=$plan.Count;primary_game_inputs_decisions_and_counters='PASS';diagnostic='Meaningful payload bytes, roots, cursor/count and every summary field; Fact padding excluded only from semantic digest';raw_digests='Retained; not a semantic equivalence criterion';completed_utc=[DateTime]::UtcNow.ToString('o')})
& python tools/scale_audit.py $output
if($LASTEXITCODE -ne 0) {throw 'Direct reference evidence integrity failed.'}
