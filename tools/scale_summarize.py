"""Report only measurements that exist; immutable historical-result hashes are checked."""
import csv
import gzip
import hashlib
import json
import pathlib
import sys


def rows(path):
    with open(path, encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def write_csv(path, values, fields=None):
    if not fields:
        fields = list(values[0]) if values else []
    with open(path, "w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fields)
        writer.writeheader()
        writer.writerows(values)


def pack(folder):
    records = []
    for name in ("ticks.csv", "physical_events.csv", "witnessed_events.csv"):
        path = folder / name
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        compressed = path.with_suffix(".csv.gz")
        if compressed.exists():
            raise RuntimeError(f"Refusing to replace {compressed}")
        with open(path, "rb") as source, gzip.open(compressed, "wb", compresslevel=6) as dest:
            while block := source.read(1024 * 1024):
                dest.write(block)
        with gzip.open(compressed, "rb") as source:
            check = hashlib.file_digest(source, "sha256").hexdigest()
        if check != digest:
            raise RuntimeError(f"Compressed evidence differs: {path}")
        records.append(dict(file=name, raw_sha256=digest, raw_bytes=path.stat().st_size,
                            compressed_bytes=compressed.stat().st_size))
        path.unlink()  # Only this newly created file; verified lossless gzip remains.
    (folder / "compressed_evidence.json").write_text(json.dumps(records, indent=2), encoding="utf-8")


def report(folder):
    plan = rows(folder / "plan.csv")
    manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8-sig"))
    root = pathlib.Path(__file__).resolve().parent.parent
    history = []
    for original in manifest["historical_results"]:
        path = root / original["path"]
        history.append(dict(path=original["path"], matches=path.exists() and
                            hashlib.sha256(path.read_bytes()).hexdigest() == original["sha256"]))
    measured, timings, by_id = [], [], {}
    for case in plan:
        path = folder / case["path"]
        if case["status"] != "MEASURED" or not (path / "summary.csv").exists():
            continue
        data = rows(path / "summary.csv")
        if len(data) != 1:
            raise RuntimeError(f"Unexpected native summary length: {path}")
        record = dict(id=case["id"], category=case["category"], **data[0])
        record["combined_world_and_model_bytes"] = int(record["world_bytes"]) + int(record["model_bytes"])
        by_id[case["id"]] = record
        measured.append(record)
        for item in rows(path / "timings.csv"):
            timings.append(dict(id=case["id"], **item))
    write_csv(folder / "measurements.csv", measured)
    write_csv(folder / "timings.csv", timings)
    determinism = []
    methods = sorted({case["backend"] for case in plan})
    for n in (256, 4096, 16384):
        for method in methods:
            cases = [c for c in plan if c["category"] == "threads" and
                     c["population"] == str(n) and c["backend"] == method]
            data = [by_id[c["id"]] for c in cases if c["id"] in by_id]
            status = "NOT RUN"
            if len(data) == 4:
                fields = ("world_digest", "memory_digest", "input_hash", "decision_hash",
                          "decisions", "queries", "perceived", "risk_opportunities",
                          "false_reputation_commits", "wrong_attacks")
                status = "PASS" if all(all(r[f] == data[0][f] for f in fields)
                                       and r["valid"] == "1" for r in data) else "FAIL"
            determinism.append(dict(population=n, backend=method, measured_cases=len(data), status=status))
    write_csv(folder / "determinism.csv", determinism)
    native_valid = all(r["valid"] == "1" and r["ownership_conflicts"] == "0" for r in measured) if measured else None
    required = [c for c in plan if c["category"] != "extended"]
    required_done = all(c["status"] == "MEASURED" for c in required)
    replay_ok = all(r["status"] == "PASS" for r in determinism)
    history_ok = all(h["matches"] for h in history)
    summary = dict(section="SCALE VALIDATION", historical_gate02_empirical="NO-GO",
                   historical_results_unchanged=history_ok, historical_hash_checks=history,
                   source_revision=manifest["source_revision"], measured_cases=len(measured),
                   required_cases=len(required), required_cases_completed=required_done,
                   valid_measured_worlds=native_valid, thread_determinism=replay_ok,
                   scale_execution="MEASURED" if required_done and native_valid and replay_ok and history_ok else "INCOMPLETE",
                   quality_advantage="NOT ESTABLISHED", emergence="NOT TESTED",
                   thread_sanitizer="NOT RUN: Windows MSVC toolchain has no TSan runtime",
                   optional_not_run=[dict(id=c["id"], reason=c["blocker"]) for c in plan
                                     if c["category"] == "extended" and c["status"] != "MEASURED"])
    (folder / "scale_report.json").write_text(json.dumps(summary, indent=2, ensure_ascii=False), encoding="utf-8")
    lines = ["SCALE VALIDATION", f"Execution: {summary['scale_execution']}",
             "Historical Gate 02 EMPIRICAL NO-GO preserved; quality advantage NOT ESTABLISHED.",
             f"Measured cases: {len(measured)}; required cases completed: {required_done}",
             f"Native world/budget/ownership checks: {native_valid}; cross-worker/repeat determinism: {replay_ok}",
             f"Historical result hashes unchanged: {history_ok}",
             "Timings are instrumented native ticks; parallel actor durations and wall phases are distinct.",
             ""]
    for r in measured:
        if r["category"] != "day":
            continue
        lines.append(f"NPC={r['population']} {r['backend']} D={r['dimensions']} workers={r['workers']} ticks={r['ticks']} "
                     f"tick p50/p95/p99={float(r['p50_tick_ms']):.4f}/{float(r['p95_tick_ms']):.4f}/{float(r['p99_tick_ms']):.4f} ms; "
                     f"decisions={r['decisions']} model/world bytes={r['model_bytes']}/{r['world_bytes']}; "
                     f"risk opportunities/misses/useful={r['risk_opportunities']}/{r['missed_risk_responses']}/{r['useful_risk_responses']}; "
                     f"false reputation commits={r['false_reputation_commits']}; cue/identity losses={r['cue_omissions']}/{r['identity_drops']}")
    lines += ["", summary["thread_sanitizer"],
              "NOT RUN: uninstrumented production frame timing, independent replication, active ragdoll."]
    for case in plan:
        if case["status"] != "MEASURED":
            lines.append(f"{case['status']}: {case['id']}: {case['blocker']}")
    (folder / "scale_report.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    if not history_ok or (measured and not native_valid) or any(d["status"] == "FAIL" for d in determinism):
        raise RuntimeError("Historical integrity, world validation or deterministic replay failed")


if __name__ == "__main__":
    command, folder = sys.argv[1], pathlib.Path(sys.argv[2]).resolve()
    if command == "--pack":
        pack(folder)
    elif command == "--report":
        report(folder)
    else:
        raise RuntimeError("Use --pack or --report")
