# Gate 02 — native superposition memory in OUT FIBER

Run `VERIFY_EULER_PHASE_GATE02.cmd` from the repository root. The existing Gate 01
command and historical results remain intact. The new script uses its own Release
x64 build directory and results/gate02, verifies the Gate 01 boundary, runs all native
tests (including expected-failure mutants), then capacity and actual game experiments.
Old Gate 02 outputs are archived before each verification, with NOT RUN placeholders.

The private copy of OUT FIBER is pinned in fiber/PROVENANCE.json and reconstructable
using fiber/ADAPTER.patch. Its source-review license is unchanged. No original engine,
product, Unity project, private dataset or animation bank is modified. The copy builds
the actual Bank/World/life/sandbox code headlessly; no fake renderer or browser is used.

See PROTOCOL.md for frozen seeds, thresholds, metrics and acceptance criteria;
DESIGN.md for exact representation costs and the source of information available to NPCs.

## What runs

- Gate 01 native math regression plus its two expected-failure mutants.
- New multi-event memory tests, independent complex reference, overflow/dedup/expiry,
  zero allocation checks, corruption mutants and context role unbinding.
- Native Fiber invariants and hidden-event isolation, including an oracle-leak mutant.
- Fixed-dimension capacity curves at 4/16/64/256 coordinates and five loads.
- Identical frozen sensory streams from stock-game trajectories, replayed through
  all nine backends. These measure retrieval without policy-dependent input changes.
- Closed-loop game trials: native perceptions, attacks, aid, motion, collisions and
  consequences; eight scenario families and complete independent deterministic replays.
- Smaller memory-budget pressure condition and two memory ablations.

The shared native Bank performs action competition. A diagnostic shadow copy of its
Mind computes the action without the recalled memory signal at the SAME world state.
This shadow cannot affect the real decision. Counterfactual action changes provide
direct evidence that memory changes choice, beyond merely changing an input field.

## Results

Completed confirmation on 2026-10-18, measured revision `906db6c`:
**ALGEBRA PASS / SUPERPOSITION IMPLEMENTATION PASS / PERCEPTION ISOLATION PASS /
BASELINE PARITY PASS / BEHAVIORAL ADVANTAGE NO-GO / EMERGENT EFFECT NOT OBSERVED.**
All 2,340 closed-loop rows and 2,160 fixed-perception rows were valid and matched
their deterministic replays; the capacity matrix contains 3,600 rows. All nine native
tests passed, including 66,040 memory checks and five expected-failure mutants.
Measured memory update/query paths made zero C++ new calls.

The strongest comparable primary control was direct indexed memory. Residual8 minus
direct terminal health was -0.01146 HP, conservative paired interval
[-0.05592, +0.03300], below the preregistered +3 HP criterion. The mean seedwise query
p95 was 115.71 microseconds for Residual8 versus 2.03 microseconds for direct on this
machine. Residual8 used 35,016 resident model bytes across 16 NPCs versus 65,416 for
direct, under the common 65,536-byte cap. The direct control spent its saved dictionary
space on more records. These are complete episodic-model costs, not packed-phase costs.

Across the 240 primary episodes per backend, Residual8 changed 2,765 actual action
choices relative to the same-state shadow policy; Phase4 changed 4,657 and direct
changed 4,880. Muted memory changed zero choices. This establishes use by the game
policy, not superiority. For example, seed 30001/delayed_threat/NPC 11/tick 199 chose
REPORT with recall versus ROUTINE in the shadow; both the raw and recalled observation,
candidate confidence, goal and subsequent physical consequences are traceable.

At fixed 256 coordinates, mean positive-query recall illustrates interference:

| Stored load | Direct | Phase4 | Residual8 | Float32 | qFHRR int16 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 100% | 100% | 100% | 100% | 100% |
| 4 | 100% | 52.92% | 99.58% | 100% | 100% |
| 16 | 100% | 15.42% | 65.42% | 78.33% | 78.33% |
| 64 | 100% | 6.25% | 25.42% | 34.58% | 34.58% |
| 256 | 95.83% | 0.42% | 2.50% | 3.75% | 3.75% |

Confidence intervals, false matches, provenance and costs remain in the raw summaries.
The capacity comparison fixes dimensions, whereas the game fixes the total memory cap.
No episode met the exploratory collective false-belief criterion. The result applies
to these short episodes and this implementation; longer social dynamics, active
ragdoll performance, novelty and independent replication remain NOT RUN. No parameter
or confirmation threshold was changed after observing these results.

`results/gate02/gate02_report.txt` and `.json` contain statuses and confidence intervals.
Raw data: `game_runs.csv`, `frozen_perception.csv`, `capacity.csv`, `capacity_summary.csv`.
Supplemental `retrieval_metrics.csv` reports seed-level precision, recall, accuracy,
absent-query false-positive rate, provenance recall and same-state action-change rate.
Zero denominators are NOT RUN; seed-mean t intervals can extend outside [0,1].
`collision_summary.csv` separates event-code and role-reversal aliases from retrieval
interference, with Wilson intervals for the probability of any observed alias per seed.
Representative complete decision/perception traces are `traces/full_*.csv`. Decision traces
include all six native action scores, goal, native margin and the action without the
memory signal. These are deterministic full trajectories for selected preregistered
seed/scenario/backend combinations, not handpicked favorable moments. All nine supplemental
episodes must match the frozen world/memory/input/decision digests. `decisions.csv` from
the original timed matrix is sampled; the separate full traces add every decision,
candidate/confidence/refusal, perception, physical event and per-tick consequence.
Source is emitted only for accepted recall. These traces are evaluator instrumentation.

Native `step_ms` includes the external evaluator, tracing and shadow-policy computation.
It is not an uninstrumented production frame-cost measurement. Memory update/query
timers exclude evaluation and file I/O. Production frame cost and process RSS are NOT RUN.

Calibration uses only development seeds 20001..20006; smoke uses 29001. Confirmation
uses 30001..30030. Calibration CSV is frozen in Git before confirmatory execution;
its SHA256 and the source revision are saved in machine.json. Use `--calibrate` only
for a NEW exploratory protocol, never to tune the frozen confirmation outputs.

## Interpretation and boundaries

Phase4 after every update is a lossy projected approximation. Residual8 retains a
charged magnitude; int16 and float controls retain more complete sums. No compressed
method has a hidden array of source events. A two-channel representation handles
unknown source separately from the main partial relation query, at an explicit cost.
The 256-bit source-root filter can reject previously unseen claims; these losses are
reported. Source retrieval is approximate provenance, not learned reliability or
proof of causality. Candidate selection alone is not a correct answer.

The full external evaluator history and fixture snapshots are inaccessible to Agent.
Scalar query cues contain only observed object/place/time/location, not the answer's
subject or action. Bounded transport packets carry messages but cannot answer recall.
They are charged separately, and the muted-memory check verifies their separation.

Each episode lasts 720 ticks (12 simulated seconds), with disjoint 600-tick memory
windows. This measures short episodic behavior, not hours of autonomous social life.
Collective effects are exploratory unless confirmed on separate new data. Shared
false beliefs can be a failure mode and are not unique evidence for phase AI.
Active ragdoll, learned source credibility, threaded experimental hook, process RSS
and independent external replication are explicitly outside this measured gate.
