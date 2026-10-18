$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
$OutputEncoding = [Console]::OutputEncoding
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
Set-Location -LiteralPath $root
$results = [IO.Path]::GetFullPath((Join-Path $root 'results\gate02'))
if (-not $results.StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Result path outside project' }
New-Item -ItemType Directory -Path $results -Force | Out-Null
$archive = [IO.Path]::GetFullPath((Join-Path $results ('history\' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffffffZ'))))
if (-not $archive.StartsWith($results + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Archive path outside results' }
foreach ($item in Get-ChildItem -LiteralPath $results -Force) {
    if ($item.Name -eq 'history') { continue }
    $from = [IO.Path]::GetFullPath($item.FullName)
    $to = [IO.Path]::GetFullPath((Join-Path $archive $item.Name))
    if (-not $from.StartsWith($results + '\', [StringComparison]::OrdinalIgnoreCase) -or -not $to.StartsWith($archive + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Archive containment check failed' }
    New-Item -ItemType Directory -Path $archive -Force | Out-Null
    Move-Item -LiteralPath $from -Destination $to
}
function Write-Json([string]$name, $value) {
    [IO.File]::WriteAllText((Join-Path $results $name), ($value | ConvertTo-Json -Depth 30 -Compress), [Text.UTF8Encoding]::new($false))
}
$status = [ordered]@{schema=2;algebra='NOT RUN';superposition_implementation='NOT RUN';perception_isolation='NOT RUN';baseline_parity='NOT RUN';memory_retrieval='NOT RUN';behavioral_advantage='NOT RUN';emergent_effect='NOT OBSERVED';empirical='NOT RUN';verification_completed=$false}
Write-Json 'gate02_report.json' $status
[IO.File]::WriteAllText((Join-Path $results 'gate02_report.txt'), "GATE 02 started. All stages NOT RUN until completed.`r`n", [Text.UTF8Encoding]::new($false))
function Run-Native([string]$program, [string[]]$arguments) {
    & $program @arguments
    if ($LASTEXITCODE -ne 0) { throw "$program failed with exit code $LASTEXITCODE" }
}
try {
    if (-not $env:OUT_EULER_CMAKE) { throw 'Set OUT_EULER_CMAKE or install CMake' }
    $protected = @('src/euler_phase.cpp','include/out/euler_phase.hpp','tests/euler_phase_tests.cpp','results/math.json','results/bench.json','results/euler_phase_report.txt','results/euler_phase_report.json','results/euler_phase_bench.csv','results/euler_phase_compare.csv','results/machine.json')
    & git diff --exit-code 15f6dae -- @protected
    if ($LASTEXITCODE -ne 0) { throw 'Gate 01 protected files changed' }
    $config = @('-S','.','-B','build-gate02','-G','Ninja','-DCMAKE_BUILD_TYPE=Release')
    if ($env:OUT_EULER_NINJA) { $config += "-DCMAKE_MAKE_PROGRAM=$($env:OUT_EULER_NINJA)" }
    Run-Native $env:OUT_EULER_CMAKE $config
    # Clean rebuilding also protects against missing localized MSVC include dependencies.
    Run-Native $env:OUT_EULER_CMAKE @('--build','build-gate02','--config','Release','--clean-first','--parallel','4')
    $cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
    $os = Get-CimInstance Win32_OperatingSystem
    $system = Get-CimInstance Win32_ComputerSystem
    Write-Json 'machine.json' ([ordered]@{run_utc=[DateTime]::UtcNow.ToString('o');cpu=$cpu.Name.Trim();cores=$cpu.NumberOfCores;logical_processors=$cpu.NumberOfLogicalProcessors;memory_bytes=$system.TotalPhysicalMemory;os=$os.Caption;os_version=$os.Version;process_architecture=$(if([Environment]::Is64BitProcess){'x64'}else{'x86'});source_revision=(git rev-parse HEAD);source_dirty=[bool](git status --porcelain -- . ':!results');gate01_boundary_verified=$true;calibration_sha256=(Get-FileHash -LiteralPath 'gate02\calibration\calibration.csv' -Algorithm SHA256).Hash.ToLower()})
    Run-Native '.\build-gate02\out_euler_phase_tests.exe' @('--out',$results)
    $status.algebra='PASS'
    Run-Native '.\build-gate02\out_gate02_memory_tests.exe' @('--out',$results)
    $status.superposition_implementation='PASS'
    $ctest = Join-Path (Split-Path -Parent $env:OUT_EULER_CMAKE) 'ctest.exe'
    Run-Native $env:OUT_EULER_CMAKE @('-E','chdir','build-gate02',$ctest,'--output-on-failure','-C','Release')
    Copy-Item -LiteralPath 'build-gate02\Testing\Temporary\LastTest.log' -Destination (Join-Path $results 'native_tests.log')
    $status.perception_isolation='PASS'
    Write-Json 'verification.json' ([ordered]@{gate01_boundary=$true;algebra=$true;superposition=$true;perception_isolation=$true;native_fiber_invariants=$true;negative_controls=$true})
    Run-Native '.\build-gate02\out_gate02_game.exe' @('--run',$results)
    Run-Native '.\build-gate02\out_gate02_diagnostics.exe' @('--analyze',$results)
    Run-Native '.\build-gate02\out_gate02_diagnostics.exe' @('--traces',$results)
    & (Join-Path $PSScriptRoot 'gate02_finalize.ps1')
    $reportPath=Join-Path $results 'gate02_report.json'
    $report=Get-Content -LiteralPath $reportPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $report | Add-Member -NotePropertyName verification_completed -NotePropertyValue $true -Force
    $report | Add-Member -NotePropertyName perception_isolation -NotePropertyValue 'PASS' -Force
    Write-Json 'gate02_report.json' $report
    & git diff --exit-code 15f6dae -- @protected
    if ($LASTEXITCODE -ne 0) { throw 'Gate 01 boundary changed during run' }
    Write-Output 'Gate 02 complete. See results/gate02/gate02_report.txt'
} catch {
    $status.failure=$_.Exception.Message
    $current=Get-Content -LiteralPath (Join-Path $results 'gate02_report.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($current.game_rows) {
        $current | Add-Member -NotePropertyName verification_completed -NotePropertyValue $false -Force
        $current | Add-Member -NotePropertyName failure -NotePropertyValue $status.failure -Force
        Write-Json 'gate02_report.json' $current
    } else {
        Write-Json 'gate02_report.json' $status
        [IO.File]::WriteAllText((Join-Path $results 'gate02_report.txt'), "GATE 02 FAILED: $($status.failure)`r`nALGEBRA $($status.algebra)`r`nSUPERPOSITION $($status.superposition_implementation)`r`nPERCEPTION ISOLATION $($status.perception_isolation)`r`nRemaining stages NOT RUN.`r`n", [Text.UTF8Encoding]::new($false))
    }
    Write-Error $status.failure
    exit 1
}
