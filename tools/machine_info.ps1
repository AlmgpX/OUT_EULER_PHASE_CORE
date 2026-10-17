$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$processor = Get-CimInstance Win32_Processor | Select-Object -First 1
$system = Get-CimInstance Win32_ComputerSystem
$os = Get-CimInstance Win32_OperatingSystem
$info = [ordered]@{
    run_utc = [DateTime]::UtcNow.ToString('o')
    cpu = $processor.Name
    physical_cores = $processor.NumberOfCores
    logical_processors = $processor.NumberOfLogicalProcessors
    physical_memory_bytes = $system.TotalPhysicalMemory
    os = $os.Caption
    os_version = $os.Version
    process_architecture = $env:PROCESSOR_ARCHITECTURE
    git_revision = (git -C $root rev-parse HEAD)
    source_tree_dirty = [bool](git -C $root status --porcelain -- . ':!results')
}
$resultPath = Join-Path $root 'results\machine.json'
$json = $info | ConvertTo-Json -Depth 4
[System.IO.File]::WriteAllText($resultPath, $json, [System.Text.UTF8Encoding]::new($false))
