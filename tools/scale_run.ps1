param([int]$ExtendedBudgetSeconds = 0,[string]$OutputDirectory = 'results\gate02_scale')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$output = Join-Path $root $OutputDirectory
if (Test-Path -LiteralPath (Join-Path $output 'manifest.json')) { $output += '_' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfff') }
Write-Output "SCALE evidence: $output"
[void][IO.Directory]::CreateDirectory($output)
function Json-File($path,$value) { [IO.File]::WriteAllText($path,($value | ConvertTo-Json -Depth 15),[Text.UTF8Encoding]::new($false)) }
function Native($exe,$arguments) { & $exe @arguments; if($LASTEXITCODE -ne 0) { throw "Native stage failed: $exe (exit $LASTEXITCODE)" } }
$methods = @('fiber_stock','direct_indexed','xor_majority','euler_residual8','euler_phase4','euler_muted')
$plan = [Collections.Generic.List[object]]::new()
function Add-Case($category,$n,$workers,$ticks,$method,$seed,$repeat) {
    $id = "${category}_${n}_${workers}_${method}_${repeat}"
    $plan.Add([pscustomobject][ordered]@{id=$id;category=$category;population=$n;workers=$workers;ticks=$ticks;backend=$method;seed=$seed;repeat=$repeat;status='NOT RUN';blocker='Not yet executed';path="runs/$id"})
}
foreach($n in @(256,4096,16384)) { foreach($method in $methods) { foreach($workers in @(1,4,8)) { Add-Case 'threads' $n $workers 1800 $method 42001 0 }; Add-Case 'threads' $n 4 1800 $method 42001 1 } }
foreach($n in @(256,4096,16384)) { foreach($method in $methods) { Add-Case 'day' $n 4 43200 $method 42002 0 } }
foreach($n in @(256,4096,16384)) { foreach($method in @('direct_indexed','euler_residual8','euler_muted')) { Add-Case 'extended' $n 4 129600 $method 42003 0 } }
$planPath = Join-Path $output 'plan.csv'
$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
$historical = @(Get-ChildItem -LiteralPath (Join-Path $root 'results\gate02') -Recurse -File | ForEach-Object { [ordered]@{path=$_.FullName.Substring($root.Length+1).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower()} })
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$os = Get-CimInstance Win32_OperatingSystem
$machine = Get-CimInstance Win32_ComputerSystem
Json-File (Join-Path $output 'manifest.json') ([ordered]@{schema=1;section='SCALE VALIDATION';started_utc=[DateTime]::UtcNow.ToString('o');source_revision=(git rev-parse HEAD);source_dirty=[bool](git status --porcelain -- . ':!results' ':!gate02.zip');cpu=$cpu.Name.Trim();cores=$cpu.NumberOfCores;logical_processors=$cpu.NumberOfLogicalProcessors;physical_memory_bytes=$machine.TotalPhysicalMemory;os=$os.Caption;os_version=$os.Version;build='Release x64';entity_id_bits=16;known_identity_slots=32;shortlist=8;max_relation_candidates=24;max_source_candidates=8;memory_cap_per_npc=4096;lod_enabled=$true;full_ai=$false;extended_budget_seconds=$ExtendedBudgetSeconds;calibration_sha256=(Get-FileHash gate02/calibration/calibration.csv -Algorithm SHA256).Hash.ToLower();historical_results=$historical})
try {
    $config = @('-S','.','-B','build-gate02','-G','Ninja','-DCMAKE_BUILD_TYPE=Release')
    if($env:OUT_EULER_NINJA) { $config += "-DCMAKE_MAKE_PROGRAM=$env:OUT_EULER_NINJA" }
    Native $env:OUT_EULER_CMAKE $config
    Native $env:OUT_EULER_CMAKE @('--build','build-gate02','--clean-first','--parallel','4')
    $ctest = Join-Path (Split-Path -Parent $env:OUT_EULER_CMAKE) 'ctest.exe'
    & $ctest --test-dir build-gate02 --output-on-failure 2>&1 | Tee-Object -FilePath (Join-Path $output 'tests.log')
    if($LASTEXITCODE -ne 0) { throw 'Native test suite failed' }
    Json-File (Join-Path $output 'binary.json') ([ordered]@{sha256=(Get-FileHash build-gate02/out_gate02_scale.exe -Algorithm SHA256).Hash.ToLower();cmake_cache=[IO.File]::ReadAllText((Join-Path $root 'build-gate02/CMakeCache.txt'))})
    $optional = $null
    foreach($case in $plan) {
        if($case.category -eq 'extended' -and $ExtendedBudgetSeconds -gt 0) {
            if($null -eq $optional) { $optional = [Diagnostics.Stopwatch]::StartNew() }
            $day = $plan | Where-Object { $_.category -eq 'day' -and $_.population -eq $case.population -and $_.backend -eq $case.backend } | Select-Object -First 1
            $measured = Import-Csv -LiteralPath (Join-Path (Join-Path $output $day.path) 'summary.csv') | Select-Object -First 1
            $projection = 3 * 1.25 * [double]$measured.wall_seconds
            $remaining = $ExtendedBudgetSeconds - $optional.Elapsed.TotalSeconds
            if($projection -gt $remaining) { $case.blocker = "Measured projected wall cost $([Math]::Round($projection,2)) s exceeds remaining optional budget $([Math]::Round($remaining,2)) s"; $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8; continue }
        }
        $case.status='RUNNING';$case.blocker='';$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
        $destination = Join-Path $output $case.path
        Native '.\build-gate02\out_gate02_scale.exe' @('--run',"$($case.population)","$($case.workers)","$($case.ticks)",$case.backend,$destination,"$($case.seed)")
        Native 'python' @('tools/scale_summarize.py','--pack',$destination)
        $case.status='MEASURED';$plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    }
    Native 'python' @('tools/scale_summarize.py','--report',$output)
} catch {
    $failure=$_.Exception.Message
    foreach($case in $plan) { if($case.status -eq 'RUNNING') {$case.status='FAILED';$case.blocker=$failure} elseif($case.status -eq 'NOT RUN' -and $case.blocker -eq 'Not yet executed') {$case.blocker="Earlier stage failed: $failure"} }
    $plan | Export-Csv -LiteralPath $planPath -NoTypeInformation -Encoding UTF8
    & python tools/scale_summarize.py --report $output
    Write-Error $failure
    exit 1
}
