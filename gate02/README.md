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

`results/gate02/gate02_report.txt` and `.json` contain statuses and confidence intervals.
Raw data: `game_runs.csv`, `frozen_perception.csv`, `capacity.csv`, `capacity_summary.csv`.
Representative complete decision/perception traces are in `traces/`. Decision traces
include all six native action scores, goal, native margin and the action without the
memory signal. These are deterministic full trajectories for selected preregistered
seed/scenario/backend combinations, not handpicked favorable moments.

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
