$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$source = 'E:\OUT_Technology\OUT-LowPrecision-Technology'
$destination = Join-Path $root 'gate02\fiber'
$metadataPath = Join-Path $destination 'PROVENANCE.json'
$metadata = Get-Content -LiteralPath $metadataPath -Raw | ConvertFrom-Json
if ((git -C $source rev-parse HEAD) -ne $metadata.revision) { throw 'Upstream revision changed; use the pinned source before regenerating patch' }
$patchLines = [Collections.Generic.List[string]]::new()
foreach ($entry in $metadata.files) {
    $original = Join-Path (Join-Path $source 'OUT_FIBER') $entry.path
    $adapted = Join-Path $destination $entry.path
    if ((Get-FileHash -LiteralPath $original -Algorithm SHA256).Hash.ToLower() -ne $entry.upstream_sha256) { throw "Upstream file changed: $($entry.path)" }
    $entry | Add-Member -NotePropertyName adapted_sha256 -NotePropertyValue ((Get-FileHash -LiteralPath $adapted -Algorithm SHA256).Hash.ToLower()) -Force
    $entry | Add-Member -NotePropertyName upstream_git_blob -NotePropertyValue (git -C $source rev-parse "$($metadata.revision):OUT_FIBER/$($entry.path)") -Force
    $diff = git -c core.quotepath=false diff --no-index --no-ext-diff -- $original $adapted
    if ($LASTEXITCODE -gt 1) { throw "Cannot diff $($entry.path)" }
    foreach ($line in $diff) {
        if ($line.StartsWith('diff --git ')) { $line = "diff --git a/OUT_FIBER/$($entry.path) b/OUT_FIBER/$($entry.path)" }
        elseif ($line.StartsWith('--- ')) { $line = "--- a/OUT_FIBER/$($entry.path)" }
        elseif ($line.StartsWith('+++ ')) { $line = "+++ b/OUT_FIBER/$($entry.path)" }
        $patchLines.Add($line)
    }
}
[IO.File]::WriteAllText($metadataPath, ($metadata | ConvertTo-Json -Depth 8), [Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText((Join-Path $destination 'ADAPTER.patch'), (($patchLines -join "`n") + "`n"), [Text.UTF8Encoding]::new($false))
# Read-only applicability check against the untouched upstream checkout.
git -C $source apply --check (Join-Path $destination 'ADAPTER.patch')
if ($LASTEXITCODE -ne 0) { throw 'Adapter patch does not reproduce against pinned upstream' }
