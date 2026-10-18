param([string]$OutputDirectory='')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
function Native($program,$arguments){& $program @arguments;if($LASTEXITCODE -ne 0){throw "Native stage failed: $program (exit $LASTEXITCODE)"}}
function JsonFile($path,$object){[IO.File]::WriteAllText($path,($object|ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))}
$frozen='d8ed0603b977066d698360c377cf3f609280a5ba'
& git diff --quiet $frozen -- include src gate02 results/gate02 'results/gate02_scale*'
if($LASTEXITCODE -ne 0){throw 'Frozen implementation or historical evidence changed'}
$sourceRevision=git rev-parse HEAD
$dirty=[bool](git status --porcelain -- . ':!results' ':!gate02.zip')
if($dirty){throw 'Commit source before measured Gate03 execution'}
if(-not $OutputDirectory){$OutputDirectory='results/gate03_'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfff')}
if(Test-Path -LiteralPath $OutputDirectory){throw 'Refuse to overwrite measured evidence'}
[void][IO.Directory]::CreateDirectory($OutputDirectory)
$output=(Resolve-Path -LiteralPath $OutputDirectory).Path
$plan=@('build','native_tests','AB_verification','independent_oracle','operator_policy_measurement','C_small_world','report')|ForEach-Object{[pscustomobject]@{stage=$_;status='NOT RUN';blocker='Not yet executed'}}
function SavePlan {$plan|Export-Csv -LiteralPath (Join-Path $output 'plan.csv') -NoTypeInformation -Encoding UTF8}
SavePlan
$inputs=@(Get-Content -LiteralPath 'gate03/inputs/manifest.json' -Raw|ConvertFrom-Json)
foreach($entry in $inputs){if((Get-FileHash -LiteralPath (Join-Path 'gate03/inputs' $entry.file) -Algorithm SHA256).Hash.ToLower() -ne $entry.sha256){throw 'Preserved author input hash mismatch'}}
JsonFile (Join-Path $output 'manifest.json') ([ordered]@{section='GATE 03';author='Alex Merqury';source_revision=$sourceRevision;source_dirty=$dirty;frozen_revision=$frozen;build='Release x64';cpu=(Get-CimInstance Win32_Processor|Select-Object -First 1 -ExpandProperty Name);os=[Environment]::OSVersion.VersionString;started_utc=[DateTime]::UtcNow.ToString('o');large_scale='NOT RUN: operator advantage not established; explicitly excluded by order';source_math='gate03/SPEC.md';input_hash_verification='PASS';python_oracle='test-only; no BigInt in runtime'})
try{
    foreach($step in $plan){$step.status='RUNNING';$step.blocker='';SavePlan
        switch($step.stage){
            'build' {
                Native $env:OUT_EULER_CMAKE @('-S','.','-B','build-gate03','-G','Ninja','-DCMAKE_BUILD_TYPE=Release',"-DCMAKE_MAKE_PROGRAM=$env:OUT_EULER_NINJA")
                & $env:OUT_EULER_CMAKE --build build-gate03 --parallel 4 2>&1 | Out-File -LiteralPath (Join-Path $output 'build.log') -Encoding utf8
                if($LASTEXITCODE -ne 0){throw 'Release build failed'}
                $binaries=@('out_gate03_ab.exe','out_gate03_memory.exe')|ForEach-Object{[pscustomobject]@{file=$_;sha256=(Get-FileHash -LiteralPath (Join-Path 'build-gate03' $_) -Algorithm SHA256).Hash.ToLower()}}
                JsonFile (Join-Path $output 'binaries.json') $binaries
                Copy-Item -LiteralPath 'build-gate03/CMakeCache.txt' -Destination (Join-Path $output 'CMakeCache.txt')
            }
            'native_tests' {
                $ctest=Join-Path (Split-Path -Parent $env:OUT_EULER_CMAKE) 'ctest.exe'
                & $ctest --test-dir build-gate03 --output-on-failure 2>&1 | Tee-Object -FilePath (Join-Path $output 'native_tests.log')
                if($LASTEXITCODE -ne 0){throw 'Native tests failed'}
            }
            'AB_verification' {Native 'build-gate03/out_gate03_ab.exe' @('--verify',$output)}
            'independent_oracle' {Native 'python' @('tools/gate03_oracle.py',$output)}
            'operator_policy_measurement' {Native 'build-gate03/out_gate03_ab.exe' @('--bench',$output)}
            'C_small_world' {Native 'build-gate03/out_gate03_memory.exe' @($output)}
            'report' {Native 'python' @('tools/gate03_report.py',$output)}
        }
        $step.status='MEASURED';SavePlan
    }
}catch{
    $step.status='FAILED';$step.blocker=$_.Exception.Message;SavePlan;throw
}
Write-Output "Gate03 evidence: $output"
