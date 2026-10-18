# SCALE VALIDATION — frozen execution contract, 2026-10-18

I own the scheduler/memory experiment in this pass. We measure what our NPCs can
actually perceive, remember and do in the native world. The founder's earlier
Gate 02 is a functional smoke experiment; its files and NO-GO remain unchanged.
This addition is not a claim of improved game AI or emergence.

## Mechanism and responsibility

The production Euler Phase Core arithmetic and associative-memory store/retrieve
algorithms are unchanged. A later read-only diagnostic friend declaration in Memory
permits inspection without changing layout, packing, payload or algorithms.
`scale.cpp` uses the same `Agent::recall`, bounded compressed stores and frozen
calibration. Native OUT FIBER owns the only world, action gates, movement and commit.
Its real Workers pool runs disjoint actor ranges. Memory callbacks are actor-owned
during think; perception delivery, transport and inter-agent consequences run after
worker barriers on the calling thread. A shadow Mind has no write path to the world.
The original OUT FIBER checkout and Unity project remain untouched.

World populations: **256, 4096, 16384**. Entity IDs stay full uint16 IDs; no modulo
population aliases. Each NPC admits at most **32 observed identities per 600-tick
window**, charged to its model. No slot reuse until both the identity map and memory
expire. Recency chooses at most **8 identities**, yielding at most **24 subject/action
candidates plus 8 provenance candidates**. Source and object use the same bounded,
explicit identity map. Memory cannot inspect outgoing transport or evaluator data.
Admission failures, overwritten cues, missing candidates and retrieval failures are
separate outcomes. The historical 16-agent fixture is a runner default, not a model
array size or search bound.

All methods have the same **4096-byte/NPC episodic-model cap**, including node objects,
identity IDs/recency, query cues, transport, shared codebook and fixed tables. Dimension
selection retains the prior resource rule: largest power of two from 4 to 1024 that
fits complete allocation capacities; direct storage spends saved dictionary space on
records. The original history fields are inside Actor and charged in world bytes for
every method. Stock retains its native recent events/clue/history; other methods turn
that history off consistently. Stock is an original-policy reference with different
history semantics, not an interchangeable exact semantic-memory implementation.
Vector capacities are charged; allocator headers and OS thread stacks are visible only
in process memory, not a claimed exact per-agent heap bill.
The capacity ledger conservatively charges the 48-byte Codec object header twice
(inside ScaleHook and Codec::bytes), identically for every backend. This small
overcharge is retained in primary measurements; it is not an exact heap census.

Methods: original Fiber, exact direct indexed, XOR majority, Euler Residual8; additional
Phase4 and muted Euler. Muted receives the same perception and transport, retains the
same physics/LOD/movement code, and cannot retrieve memory. Different actions can
subsequently change trajectories. Same-state shadow decisions supplement the separate
muted runs; behavior change alone is not a quality score.

## Native workload and fixed scenarios

No HTML, browser, Actions or fake world. Release x64, native map/navigation, collisions,
needs, schedules, attacks, healing, sleep and social meetings. Full-AI is off and distance
LOD is on: native near/mid/far cognitive cadence 6/30/240 ticks, sleeping 120; movement
cadence is native 1/4/30 (sleep 60). The event sensor uses the same cognition schedule.
Spatial event delivery uses the native grid rebuilt after position commit, with exact
distance and visual line-of-sight tests. Audible testimony retains the native 12-unit
hearing radius. Local contacts for relay must pass line of sight; transport uses the
last contact no older than 6 ticks, three hops and 18-tick packet life. This is a recent
contact model, not a continuous acoustic/visibility simulation between contacts.

The populated world retains native initialization and life policy outside one 12-NPC
encounter cohort on a verified walkable patch near the town. That cohort has one
bandit and eleven villagers, with no prescribed actions. At cycle ticks 90/900, the
surviving bandit is relocated to the woods/back to the encounter patch: a scripted
departure/re-encounter circumstance, not a scripted decision or synthetic damage.
The encounter is a temporary placement: every actor retains a valid native residence
and its actual house-bed home/navigation target. No dead actor is revived. Damage still requires native decision and interaction.
Every 1800 ticks,
eight actual speakers can make audible claims; 60 ticks later distinct evidence roots
retract the same relation, and 720 ticks later old claims recirculate. Speakers speak
from their actual positions. The scenario specifies testimony, never an NPC action.
Actual damage/aid comes only from native interaction commits. World truth and observed
testimony remain distinct. Signed contradiction, duplicate circulation, expiry and
repeat identity observations are counted separately from native social meetings. Final
partner/grudge/bond trust and meeting counts are exported in relationships.csv. REPORT with recalled harm records an accusation
through the same serial native commit, updating the NPC's existing grudge/bond trust.
This common adapter consequence applies equally to direct/XOR/Euler; it does not grant
permission to attack an invisible subject. It is not a learned reputation model.

## Execution matrix (freeze before confirmation)

Development seed 41000 is excluded from measured results. Confirmation:

* Seed 42001: 1800 ticks for each population, six methods, 1/4/8 actual workers;
  independently repeat each 4-worker case. Compare full world, memory, sensory-input
  and decision digests across worker counts and repeats. This is a one-game-hour
  concurrency/performance comparison, not a full-day race proof.
* Seed 42002: 43200 ticks, each population and all six methods, four workers. Native
  clock: 43200 ticks = one game day = 720 simulated seconds. Record the 36000-tick
  prefix (600 seconds / 10 minutes) and full day. Prefixes are dependent checkpoints,
  not independent replications.
* Seed 42003: optional 129600 ticks (three game days), direct/Residual8/muted at each
  population, four workers. A separate 900-second wall budget applies only to these
  optional runs. Start an episode only when 1.25 times its projected cost (three times
  the measured full-day cost) fits the remaining optional budget. Otherwise record
  NOT RUN with measured projection and remaining budget. No shortening a run into PASS.

One process at a time, to avoid benchmarking competing simulations. No tuning after
this freeze; a code fix invalidates affected rows and requires a separately identified
revision. Existing summaries are never overwritten. The runner records planned NOT RUN
rows before execution and verifies hashes of every historical result afterwards.

## Outcomes and boundaries

Risk-response opportunity: an NPC received evidence of recent physical harm to its own
team (at most 300 ticks old in the current memory window), has no currently visible
enemy, and reaches its 30-tick recall schedule. The evaluator tests this independently
of the current query cue, so overwriting that cue is a measured failure. Investigate,
Report, Flee or Engage count as responding; Routine/Aid count as a missed risk response.
This includes direct or relayed evidence that the evaluator physically supports;
it is not exclusively an eyewitness count. This wording describes the existing
predicate, without changing its evaluation rule. This declared gameplay task is
not an oracle for the globally optimal action.

Useful recall requires physically supported harm, a risk-response opportunity and an
actual action change toward a response. False accusations are harm-based Report or
Investigate decisions driven by recalled danger without physical support; false
reputation commits count erroneous calls through the grudge/trust commit path;
an already-clamped trust value may not change on another call. These are not unique
changed relationships. Wrong
attacks count committed same-team damage, separately from false accusations. We retain
raw wrong/missed cases; no change of behavior is labelled an advantage.

Perceived semantic correctness and source correctness use an external exact signed
evidence index, with root deduplication and window expiry. It is unavailable to Node.
The bounded evaluator risk-history ring has 128 harmful/aid events per observer/window;
any eviction makes risk-opportunity coverage incomplete and is explicitly reported.
Actual harmful/aid commits, observations and example decisions are saved for audit.

Per-tick p50/p95/p99 cover total, spatial grid, think, perception, memory adapter/query,
decision, movement, commit, memory begin and exact memory store time. Parallel inner
stages are sums of actor elapsed durations, not additive wall-clock phases. Actual
OS thread CPU totals (GetThreadTimes, coarse Windows accounting) and active wall time
are separate. Exact memory-query latency has a power-of-two nanosecond histogram;
update/query allocations are separate from whole-tick allocations, which include
the evaluator. Total tick timings include evaluator, ownership checks, shadow-policy
and causal-event trace overhead; uninstrumented production frame cost is NOT RUN.
The complete-tick timer includes external testimony dispatch plus World::step. Native
step and scenario dispatch are also timed separately; only the outer tick-CSV write
is excluded. Exact store totals include testimony arriving before World::step.

Record actual decisions, LOD schedule skips, missed event observations due to sensor
cadence, scan caps, memory admission losses, bytes for world/model/shared dictionary,
process working set/private bytes and evaluator estimate. Scan caps do not reveal the
exact number of otherwise visible entities omitted by a capped search; that count is
NOT MEASURED. Thread ownership checks and deterministic results test concrete failures;
a ThreadSanitizer proof is NOT RUN (this Windows MSVC toolchain has no TSan runtime).
RSS includes instrumentation; independent replication, learned credibility, active
ragdoll and universal emergence claims are outside this experiment.

The first harness attempt stalled during metadata serialization after the tests; no
confirmation simulations ran. Its NOT RUN manifest is retained. The metadata fix and
additional relationship/digest exports do not change policy, parameters or thresholds.

A second partial concurrency series is preserved separately: its native-step timer
excluded external testimony dispatch. Before the full-day runs, measurement-only
instrumentation was corrected to include complete ticks. No policy, threshold, memory
window, seed or scenario parameter changed. Both source revisions remain auditable.

A pre-day fixture audit found that the initial temporary encounter anchors had also
been assigned as home targets without changing residence flow fields. That partial
series is retained but is not accepted as long-game validation. The fixture correction
restores canonical bed/home/residence consistency and asserts it at setup. Memory
parameters, thresholds and seeds remain unchanged; the corrected revision reruns all
required cases. This is an initialization bug fix, not outcome-based calibration.

## Recorded results

All 99 primary cases completed at the frozen source revision. A supplemental
audit-removal comparison exposed an invalid raw-checksum assumption for Direct:
Fact is 24 bytes but its named fields occupy 22 bytes. Raw memcpy storage retains
two padding bytes and the legacy digest hashes them. At 4096 NPC, audited and
runtime replays had identical world/input/decision hashes and byte-identical
per-NPC meaningful-state CSV, while raw digests and padding bytes differed. The
failed partial control remains archived. Direct supplemental comparisons therefore
use actual audited references plus a read-only meaningful-state digest covering
payload fields, roots, count/cursor and every summary field. Original raw digests
and primary data stay untouched. All other backends retain strict legacy digest
comparison. Arithmetic, encoding, store/retrieve, thresholds and policy are unchanged.

The 16,384-NPC primary runs exposed evictions from the external 128-entry risk ring.
Primary results and timings remain immutable. A separate exact-risk audit reruns
each affected unique short event stream at four workers, plus every affected day
and three-day scenario. It dynamically retains all physically supported harmful
evidence in the current window; irrelevant aid/unsupported claims remain in the
exact semantic support index but cannot evict risk witnesses. No NPC resource,
policy, perception or world parameter changes. The full game/memory/input/decision
digests, physical and witness traces, final relationships and unaffected counters
must match. The correction changes only causal evaluation coverage; its timings
do not replace the primary timings. Both original and corrected causal counts are
exported separately. The exact history has a native test beyond 128 entries.

Supplemental executables also snapshot whole-thread CPU at run boundaries and
process kernel+user CPU. These totals avoid losing short work batches between
coarse GetThreadTimes updates. Worker 0 includes the caller's serial commit and
driver work. Per-phase CPU batch sums remain recorded but their quantization must
not be mistaken for zero work. This adds measurement only and no object fields.

The founder subsequently instructed: «Продолжать полный план без лимита».
This removes our earlier self-assigned 900-second optional budget for all nine
planned three-day cases. The already-running frozen binary is retained. A serial
continuation waits for the original runner to exit, checks its binary hash and
completes any budget-skipped extended cases without overwriting evidence. The
original manifest remains intact; `extended_budget_override.json` records this
execution-budget change. New runs default to no extended time limit.

An additional profiling executable disables external evidence maps, risk-history
assessment and causal-event trace writes. It preserves perception delivery, model
updates, query, transport, policy, reputation commits, physics and LOD. Its quality
metrics are unavailable, not zero errors. Before interpreting its timing, compare
world/memory/input/decision digests against the frozen audited full-day cases.
For this control only, off-cadence sensors are rejected before geometry/LOS rather
than after it. These predicates commute for delivered observations; digest checks
must confirm identical game inputs and state. Exact missed-observation counts are
NOT MEASURED in this control. Full audited runs retain geometry-first counting.
The control still includes stage timers, ownership checks and shadow policy; it is not
an uninstrumented shipping frame benchmark. The minimum scenario population is
correctly rejected below 12 because its encounter cohort has 12 members; all frozen
measurement populations were already at least 256.

Completed locally in Release x64: 99/99 primary cases (72 worker/replay cases,
18 full-day cases, nine three-day cases), 18 full-day runtime controls, 15 exact-risk
coverage controls and nine audited Direct references. Native tests: 13/13 passed.
Evidence integrity and all 18 worker/replay groups passed their recorded checks.
See [actual results](../results/gate02_scale_20261018T021026316/SCALE_VALIDATION_RESULTS.md)
and its machine-readable journals. Partial earlier series and the failed raw-padding
checksum control remain preserved and excluded from primary measurements.

ThreadSanitizer and pure per-phase CPU quantiles are NOT RUN; the report states their
specific platform/accounting limits. Measured elapsed stage quantiles, whole-thread
and process CPU totals remain separate. No advantage or emergence is inferred.
`results/gate02` is unchanged. SCALE completion and the old empirical NO-GO are
separate statuses; completing this experiment does not declare Gate 02 accepted.
