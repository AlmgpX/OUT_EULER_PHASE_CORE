param([Parameter(Mandatory=$true)][string]$EvidenceDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
. (Join-Path $PSScriptRoot 'scale_memory_identity.ps1')
$reference=(Resolve-Path -LiteralPath $EvidenceDirectory).Path
$original=@(Import-Csv -LiteralPath (Join-Path $reference 'plan.csv'))
if(@($original | Where-Object status -ne 'MEASURED').Count) {throw 'Finish the frozen primary matrix first.'}
$output=Join-Path $reference 'exact_risk_control'
if(Test-Path -LiteralPath $output) {throw 'Refuse to overwrite exact risk evidence.'}
[void][IO.Directory]::CreateDirectory($output)
function Json-File($path,$value) {[IO.File]::WriteAllText($path,($value | ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))}
$exe=Join-Path $root 'build-scale-runtime/out_gate02_scale_exact_audit.exe'
Json-File (Join-Path $output 'manifest.json') ([ordered]@{section='SCALE VALIDATION external risk-history coverage correction';source_revision=(git rev-parse HEAD);binary_sha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLower();build='Release x64';purpose='Retain all physically supported harmful evidence in the external evaluator current window, with no ring eviction';boundary='No NPC parameters, perception, memory, policy, scheduler, movement or world commits changed; primary timings remain authoritative';started_utc=[DateTime]::UtcNow.ToString('o')})
$plan=@(foreach($c in $original) {
    if($c.category -eq 'threads' -and ($c.workers -ne '4' -or $c.repeat -ne '0')) {continue}
    $r=Import-Csv -LiteralPath (Join-Path (Join-Path $reference $c.path) 'summary.csv') | Select-Object -First 1
    if([long]$r.evaluator_evictions -gt 0) {[pscustomobject][ordered]@{id=$c.id;category=$c.category;population=$c.population;workers=$c.workers;ticks=$c.ticks;backend=$c.backend;seed=$c.seed;status='NOT RUN';blocker='Not yet executed';path=$c.path}}
})
$planPath=Join-Path $output 'plan.csv'
$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
$changes=[Collections.Generic.List[object]]::new()
foreach($case in $plan) {
    $case.status='RUNNING';$case.blocker='';$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    $destination=Join-Path $output $case.path
    try {
        & $exe --run $case.population $case.workers $case.ticks $case.backend $destination $case.seed
        if($LASTEXITCODE -ne 0) {throw "Exact risk native case failed: $($case.id)"}
        & python tools/scale_summarize.py --pack $destination
        if($LASTEXITCODE -ne 0) {throw 'Exact risk evidence compression failed.'}
        $before=Import-Csv -LiteralPath (Join-Path (Join-Path $reference $case.path) 'summary.csv') | Select-Object -First 1
        $after=Import-Csv -LiteralPath (Join-Path $destination 'summary.csv') | Select-Object -First 1
        foreach($field in @('world_digest','input_hash','decision_hash','decisions','queries','perceived','updates','scheduled_skips','hits','heals','model_bytes','world_bytes','native_social_meetings','relays','expired_events','stale_claims','contradictions','accepted','correct','false_matches','source_errors','false_accusations','reputation_commits','false_reputation_commits','missed_event_observations','root_filter_drops','identity_drops','reencounters','action_changes','ownership_conflicts','query_new_calls','update_new_calls')) {
            if($before.$field -ne $after.$field) {throw "Exact external audit changed $field in $($case.id)"}
        }
        Assert-MemoryIdentity $reference $case $after $destination
        if($after.valid -ne '1' -or $after.exact_risk_audit -ne '1' -or $after.evaluator_evictions -ne '0') {throw 'Exact risk history coverage/validity failure.'}
        $originalPacked=Get-Content -LiteralPath (Join-Path (Join-Path $reference $case.path) 'compressed_evidence.json') -Raw | ConvertFrom-Json
        $newPacked=Get-Content -LiteralPath (Join-Path $destination 'compressed_evidence.json') -Raw | ConvertFrom-Json
        foreach($name in @('physical_events.csv','witnessed_events.csv')) {
            $left=$originalPacked | Where-Object file -eq $name
            $right=$newPacked | Where-Object file -eq $name
            if($left.raw_sha256 -ne $right.raw_sha256) {throw "Exact audit changed causal trace $name"}
        }
        if((Get-FileHash -LiteralPath (Join-Path (Join-Path $reference $case.path) 'relationships.csv')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $destination 'relationships.csv')).Hash) {throw 'Exact audit changed relationships.'}
        $row=[ordered]@{id=$case.id;original_evaluator_evictions=$before.evaluator_evictions;game_state_identity='PASS'}
        foreach($field in @('risk_opportunities','missed_risk_responses','useful_risk_responses','cue_omissions','candidate_omissions','retrieval_misses','evaluator_evictions')) {$row[$field]=$after.$field;$row["original_$field"]=$before.$field}
        $changes.Add([pscustomobject]$row)
        $changes | Export-Csv -LiteralPath (Join-Path $output 'corrected_causal_metrics.csv') -NoTypeInformation -Encoding UTF8
        $case.status='MEASURED'
    } catch {
        $case.status='FAILED';$case.blocker=$_.Exception.Message
        $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
        throw
    }
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
}
Json-File (Join-Path $output 'comparison.json') ([ordered]@{cases=$plan.Count;world_memory_input_decision_identity='PASS';risk_history_coverage='No ring eviction; dynamically retained physically supported harm in current window';thread_scope='One 4-worker repeat per affected short event stream; primary 1/4/8/replay event identity recorded separately';primary_results='Unchanged';completed_utc=[DateTime]::UtcNow.ToString('o')})
& python tools/scale_audit.py $output
if($LASTEXITCODE -ne 0) {throw 'Exact audit evidence verification failed.'}
