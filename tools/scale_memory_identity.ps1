# Direct Fact padding is not behavioral state. All comparisons are read-only.
function Assert-MemoryIdentity($evidence,$case,$after,$destination) {
    $original=Import-Csv -LiteralPath (Join-Path (Join-Path $evidence $case.path) 'summary.csv') | Select-Object -First 1
    if($case.backend -ne 'direct_indexed') {
        if($after.memory_digest -ne $original.memory_digest) {throw "Memory state changed: $($case.id)"}
        return
    }
    $reference=Join-Path (Join-Path $evidence 'direct_memory_reference') $case.path
    $expected=Import-Csv -LiteralPath (Join-Path $reference 'summary.csv') | Select-Object -First 1
    if(-not $after.semantic_memory_digest -or $after.semantic_memory_digest -ne $expected.semantic_memory_digest) {throw "Semantic direct-memory state changed: $($case.id)"}
    if((Get-FileHash -LiteralPath (Join-Path $reference 'direct_state.csv')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $destination 'direct_state.csv')).Hash) {throw "Per-NPC direct-memory records/cursors/counters changed: $($case.id)"}
}
