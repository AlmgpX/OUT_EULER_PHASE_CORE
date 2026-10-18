"""Independent streaming checks of recorded SCALE evidence, after timed runs."""
import csv
import gzip
import hashlib
import io
import json
from pathlib import Path
import sys

from scale_summarize import rows, write_csv

STAGES = dict(complete_tick='complete_tick_wall_ms', spatial_grid='grid_wall_ms',
              think='think_wall_ms', perception='perception_cpu_ms',
              memory_adapter_query='memory_adapter_cpu_ms', decision='decision_cpu_ms',
              movement='movement_wall_ms', commit='commit_wall_ms', memory_begin='begin_wall_ms',
              memory_store='memory_store_ms', scenario_dispatch='scenario_dispatch_wall_ms',
              native_step='native_step_wall_ms')


def audit(folder):
    plan = rows(folder / 'plan.csv')
    results, proofs, case_hashes, ten_timings, ten_workloads = [], [], {}, [], []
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
        prefix_times = {stage: [] for stage in STAGES} if case['category'] == 'day' else {}
        prefix = None
        with gzip.open(path / 'ticks.csv.gz', 'rt', encoding='utf-8', newline='') as stream:
            for row in csv.DictReader(stream):
                if None in row or any(value is None for value in row.values()):
                    errors.append('malformed tick CSV')
                    break
                if int(row['tick']) != count:
                    errors.append('noncontiguous tick')
                alive = int(row['decisions']) + int(row['scheduled_skips'])
                if count == 0 and alive != int(case['population']):
                    errors.append('initial real scheduler population differs from requested NPC count')
                if alive > previous_alive or alive < 0:
                    errors.append('scheduler alive count increased without revival')
                minimum_alive = min(minimum_alive, alive)
                previous_alive = alive
                alive_sum += alive
                stores += float(row['memory_store_ms'])
                for key in totals:
                    totals[key] += int(row[key])
                if prefix_times and count < 36000:
                    for stage, key in STAGES.items():
                        prefix_times[stage].append(float(row[key]))
                if float(row['native_step_wall_ms']) > float(row['complete_tick_wall_ms']) + 1e-8:
                    errors.append('native step exceeds complete tick')
                count += 1
                if prefix_times and count == 36000:
                    prefix = dict(id=case['id'], population=case['population'], backend=case['backend'],
                                  ticks=36000, simulated_seconds=600, final_active_at_think=alive, **totals)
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
        if prefix_times:
            if prefix is None:
                errors.append('ten-minute prefix incomplete')
            else:
                checkpoints = [r for r in rows(path / 'checkpoints.csv') if r['ticks'] == '36000']
                if len(checkpoints) != 1 or int(checkpoints[0]['decisions']) != prefix['decisions']:
                    errors.append('ten-minute checkpoint/trace mismatch')
                ten_workloads.append(prefix)
                for stage, values in prefix_times.items():
                    values.sort()
                    ten_timings.append(dict(id=case['id'], stage=stage, samples=len(values),
                                            p50_ms=values[int(.5 * (len(values) - 1))],
                                            p95_ms=values[int(.95 * (len(values) - 1))],
                                            p99_ms=values[int(.99 * (len(values) - 1))], total_ms=sum(values)))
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
    write_csv(folder / 'ten_minute_timings.csv', ten_timings)
    write_csv(folder / 'ten_minute_workloads.csv', ten_workloads)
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
