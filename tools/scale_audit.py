"""Independent streaming checks of recorded SCALE evidence, after timed runs."""
import csv
import gzip
import hashlib
import io
import json
from pathlib import Path
import sys

from scale_summarize import rows, write_csv


def audit(folder):
    plan = rows(folder / 'plan.csv')
    results, proofs, case_hashes = [], [], {}
    for case in plan:
        if case['status'] != 'MEASURED':
            continue
        path = folder / case['path']
        summary = rows(path / 'summary.csv')[0]
        errors = []
        records = json.loads((path / 'compressed_evidence.json').read_text(encoding='utf-8'))
        case_hashes[case['id']] = {}
        for record in records:
            with gzip.open(path / (record['file'] + '.gz'), 'rb') as stream:
                digest = hashlib.file_digest(stream, 'sha256').hexdigest()
            case_hashes[case['id']][record['file']] = digest
            if digest != record['raw_sha256']:
                errors.append('gzip/raw digest differs: ' + record['file'])
        case_hashes[case['id']]['relationships.csv'] = hashlib.sha256((path / 'relationships.csv').read_bytes()).hexdigest()
        previous_alive = int(case['population'])
        minimum_alive = previous_alive
        alive_sum = count = 0
        totals = {k: 0 for k in ('decisions', 'scheduled_skips', 'probes', 'capped_scans', 'hits', 'heals')}
        stores = 0.0
        with gzip.open(path / 'ticks.csv.gz', 'rt', encoding='utf-8', newline='') as stream:
            for row in csv.DictReader(stream):
                if None in row or any(value is None for value in row.values()):
                    errors.append('malformed tick CSV')
                    break
                if int(row['tick']) != count:
                    errors.append('noncontiguous tick')
                alive = int(row['decisions']) + int(row['scheduled_skips'])
                if alive > previous_alive or alive < 0:
                    errors.append('scheduler alive count increased without revival')
                minimum_alive = min(minimum_alive, alive)
                previous_alive = alive
                alive_sum += alive
                stores += float(row['memory_store_ms'])
                for key in totals:
                    totals[key] += int(row[key])
                if float(row['native_step_wall_ms']) > float(row['complete_tick_wall_ms']) + 1e-8:
                    errors.append('native step exceeds complete tick')
                count += 1
        if count != int(case['ticks']):
            errors.append('tick coverage incomplete')
        for key, value in totals.items():
            if value != int(summary[key]):
                errors.append('tick/summary mismatch: ' + key)
        if abs(stores - float(summary['update_total_ms'])) > max(1e-6, stores * 1e-8):
            errors.append('memory store timing differs from callback total')
        histogram = rows(path / 'query_histogram.csv')
        if sum(int(r['count']) for r in histogram) != int(summary['queries']):
            errors.append('query latency histogram count differs')
        workers = rows(path / 'workers.csv')
        if len(workers) != int(case['workers']) or {int(r['worker']) for r in workers} != set(range(int(case['workers']))):
            errors.append('worker load coverage differs')
        results.append(dict(id=case['id'], recorded_ticks=count, initial_population=case['population'],
                            min_active_at_think=minimum_alive, final_active_at_think=previous_alive,
                            mean_active_at_think=alive_sum / count if count else 0,
                            evidence_integrity='PASS' if not errors else 'FAIL',
                            errors='; '.join(dict.fromkeys(errors))))
    for population in (256, 4096, 16384):
        methods = sorted({c['backend'] for c in plan if c['category'] == 'threads'})
        for backend in methods:
            cases = [c for c in plan if c['category'] == 'threads' and c['population'] == str(population) and c['backend'] == backend]
            hashes = [case_hashes[c['id']] for c in cases if c['id'] in case_hashes]
            fields = ('physical_events.csv', 'witnessed_events.csv', 'relationships.csv')
            status = 'NOT RUN' if len(hashes) != 4 else ('PASS' if all(all(h[f] == hashes[0][f] for f in fields) for h in hashes) else 'FAIL')
            proofs.append(dict(population=population, backend=backend, cases=len(hashes), causal_and_relationship_trace_identity=status))
    write_csv(folder / 'evidence_audit.csv', results)
    write_csv(folder / 'causal_trace_determinism.csv', proofs)
    failures = [r for r in results if r['evidence_integrity'] == 'FAIL'] + [r for r in proofs if r['causal_and_relationship_trace_identity'] == 'FAIL']
    outcome = dict(measured_cases=len(results), complete_plan=all(c['status'] == 'MEASURED' for c in plan),
                   evidence_integrity=('PASS' if results and not failures else 'FAIL' if failures else 'NOT RUN'),
                   active_definition='Alive at cognition start, measured as actual decisions plus LOD schedule skips; no revival in this scenario',
                   failures=failures)
    (folder / 'evidence_audit.json').write_text(json.dumps(outcome, indent=2), encoding='utf-8')
    print(json.dumps(outcome, indent=2))
    if failures:
        raise RuntimeError('Recorded evidence failed independent audit')


if __name__ == '__main__':
    audit(Path(sys.argv[1]).resolve())
