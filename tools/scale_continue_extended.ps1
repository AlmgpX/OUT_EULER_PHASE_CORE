param([Parameter(Mandatory=$true)][string]$EvidenceDirectory,[int]$WaitForProcess=0)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
if($WaitForProcess -gt 0 -and (Get-Process -Id $WaitForProcess -ErrorAction SilentlyContinue)) { Wait-Process -Id $WaitForProcess -ErrorAction SilentlyContinue }
$output=(Resolve-Path -LiteralPath $EvidenceDirectory).Path
$planPath=Join-Path $output 'plan.csv'
$plan=@(Import-Csv -LiteralPath $planPath)
$required=@($plan | Where-Object category -ne 'extended')
if($required.Count -ne 90 -or @($required | Where-Object status -ne 'MEASURED').Count) { throw 'All 90 required cases must finish before the extended continuation.' }
$binary=Get-Content -LiteralPath (Join-Path $output 'binary.json') -Raw | ConvertFrom-Json
$exe=Join-Path $root 'build-gate02/out_gate02_scale.exe'
if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLower() -ne $binary.sha256) { throw 'Measurement binary changed; continuation refused.' }
$override=[ordered]@{instruction='Continue the full plan without a time limit (founder instruction)';scope='Complete every planned three-game-day case; remove the earlier self-assigned 900-second optional budget';recorded_utc=[DateTime]::UtcNow.ToString('o');measurement_binary_sha256=$binary.sha256}
[IO.File]::WriteAllText((Join-Path $output 'extended_budget_override.json'),($override | ConvertTo-Json),[Text.UTF8Encoding]::new($false))
foreach($case in @($plan | Where-Object { $_.category -eq 'extended' -and $_.status -eq 'NOT RUN' })) {
    $destination=Join-Path $output $case.path
    if(Test-Path -LiteralPath $destination) { throw "Existing evidence must not be overwritten: $destination" }
    $case.status='RUNNING';$case.blocker=''
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    try {
        & $exe --run $case.population $case.workers $case.ticks $case.backend $destination $case.seed
        if($LASTEXITCODE -ne 0) { throw "Native continuation failed: $($case.id), exit $LASTEXITCODE" }
        & python tools/scale_summarize.py --pack $destination
        if($LASTEXITCODE -ne 0) { throw "Evidence packing failed: $($case.id)" }
        $case.status='MEASURED'
    } catch {
        $case.status='FAILED';$case.blocker=$_.Exception.Message
        $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
        throw
    }
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
}
& python tools/scale_summarize.py --report $output
if($LASTEXITCODE -ne 0) { throw 'Final scale report failed.' }
