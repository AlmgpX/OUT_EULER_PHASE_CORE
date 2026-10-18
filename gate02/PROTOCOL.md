# Gate 02 frozen confirmatory protocol v1.0 — 2026-10-18

Gate 01 source and result files remain unchanged. All modifications to OUT FIBER
are confined to the pinned private experimental copy, with its original license.

Calibration SHA256: `45009788e9bdc2425269923df3582faf2da060da3d8d23ab1670d9ec5a011498`.

Development smoke seed 29001 passed before this protocol was committed. No final
seed 30001..30030 has been executed before this freeze.

## Task and representation

See DESIGN.md for the two charged superposition channels, explicit unknown-field
enumeration, integer projection, overflow rules and source-root approximation.
The production Euler operator encodes the phase events. The shared decision policy
is the actual OUT FIBER quantized Bank, with unchanged action safety, movement and
physical interaction code. The adapter adds perceived semantic events and knowledge
between perception and Bank::decide. It has no scripted correct action per scenario.

FHRR float32 is a Cartesian accumulator over the SAME 16-bin symbol alphabet, not
a claim to reproduce every continuous-FHRR model. qFHRR int16 is the closest integer
accumulator control. XOR has bit-packed public symbols and signed majority counters;
it may use additional dimensions from the saved symbol storage. Direct storage uses
the saved dictionary space for indexed event records. Symbol vocabularies are public
IDs 0..63, not observed-event lists. Every method receives the same ID vocabulary.

## Development and data separation

Calibration seeds 20001..20006 only. For each dimension 4,8,...,1024 and backend,
loads 1,4,16,64; 16 absent-context queries per load/seed with 48 public candidates.
Threshold is the 99th percentile of absent maximum relation score plus 1e-6.
Direct exact-match threshold .5; margin .015 for approximate methods. Calibration
uses full positive/negative context labels only in the external harness. Freeze the
resulting calibration.csv before confirmation. No confirmation-seed tuning allowed.
Smoke seed 29001 only, all eight scenarios, two complete replays per backend.

## Capacity test

Confirmatory seeds 30001..30030. Dimensions 4,16,64,256; loads 1,4,16,64,256;
six memory backends. Eight positive and eight absent-context queries per row, plus
source retrieval for accepted positive relations. Positive correctness means any
actually present relation under the partial cue; no unique-answer fiction when
multiple events legitimately match. Direct ring evictions count as misses.
Every memory is rebuilt twice; compare persistent digests and hot allocation counts.
Common maximum node budget is sizeof(Memory)+float accumulator bytes+64*sizeof(Fact).
This fixed-dimension capacity frontier is distinct from the game's equal-pool test.

## Native game test

16 agents, 720 real 60-Hz simulation ticks, serial hook. Eight scenarios:
delayed threat, reversed roles, partial context, rumor conflict, threat relocation,
competing needs, event interference, new entity/persona combinations.
The underlying map, collision/movement code, health, native attacks/healing, native
action competition, and consequences are executed, not replaced by event-answer scripts.
The test district is cleared in the existing map; no physics code is changed.

All nine backends at total episodic model budget 4096 bytes/NPC (65536 total),
including global symbol table amortization, complete agent memory, perceived query
cues and two bounded transport buffers. Extra pressure condition: scenario interference,
1024 bytes/NPC, six actual memory backends. Backend chooses largest power-of-two
dimension <=1024 that fits complete model allocation, independently of outcomes.
Stock is the unmodified legacy-knowledge policy reference; its different history path
is not used to select the strongest equal-contract memory control.

For the memory variants, old recentEvents/rumor/lastSeen channels are disabled
consistently. Immediate visible perception and the common policy's hysteresis remain.
Hidden enemy IDs and allies behind walls cannot be supplied as current observed targets.
Memory may change danger/cue/aid, but cannot create a visible enemy or permission to
attack. A query cue stores only perceived object/place/time/position, no subject/action.
The transport outbox is inaccessible to Agent::recall; deleting memory must remove
recall even while transport packets exist. Serial communication is limited to recent
native local contacts and three hops, with an 18-tick packet lifetime. Rumors retain
claim roots. Conflicting claims include an explicit signed assertion/retraction of
the same relation. Phase opposition is not assigned to unrelated action names.

Primary relation query enumerates 16 subjects x 3 actions under perceived object,
place and time; partial-context scenario also enumerates four time buckets. Source
query then enumerates 16 sources under the selected relation. Both costs are timed.
Queries occur at staggered 30-tick intervals. A shifted-place absent-context diagnostic
runs every 120 ticks and NEVER influences decisions or collective-behavior metrics.

Original-map construction is reused for paired runs, but all mutable simulation state
is restored from a complete initial fixture. Every closed-loop run has a complete
independent replay. Record world/memory/input/decision digests and consequences.
Closed-loop observations may diverge after different decisions; do not require equal
input hashes across different closed-loop policies. A separate frozen-perception
replay comparison is required to compare extraction on identical sensory streams.

## Outcomes and verdict

Primary outcome: mean terminal NPC health, averaged equally over eight scenarios,
then paired across 30 seeds. Strongest control is direct/XOR/float/qFHRR int16 with
highest primary mean (ties lower query p95). Primary candidate is Euler Residual8;
Phase4 is a separately reported compression variant, not selected after testing.

GO requires: mean health advantage >=3 HP, conservative paired lower bound >0 using
t=2.8, survival drop <=.01, damage <=1.05*control, goal arrivals >=.90*control,
query p95 <=1.10*control, false-match increase <=.02, identical memory cap, zero
hot new calls, valid world states and all replays matching. Algebra, memory tests,
perception isolation and parity must pass. Otherwise NO-GO; missing stages NOT RUN.
30 seeds alone is not a power guarantee; report interval width and inconclusiveness.

Report per-scenario means, absolute values and 95% Student-t(29) intervals; paired
primary difference and all raw rows. Report source-memory accuracy separately from
physical-world truth and actual behavioral utility. Timing excludes evaluator truth
lookups and file I/O; global new instrumentation covers C++ forms, not process RSS.
Common world state is measured separately and is not called episodic-memory compression.
Conservative peak query scratch <=16384 bytes, separate from persistent model budget.

Emergence exploration: measure fraction of agents whose actual memory-influenced
perception adopts a physically unsupported threat, and those reached through relay
rather than direct hearing. A collective false-belief episode requires >=50% affected
agents AND >=25% relay-only affected agents. This is an EXPLORATORY system-level
pattern, not unique to Euler or proof of learning. Compare direct, shuffled and muted
ablations. Independent fresh confirmation is NOT RUN unless separately executed.
Safety failures, decision oscillations, damage and costs are reported regardless of gain.

## Mandatory checks

Gate 01 algebra regression; integer LUT versus independent float64; projection;
single-event reconstruction; multiple events/interference; absence versus cancellation;
invalid input atomic rejection; deduplication; expiry; overflow/rescaling; budget;
deterministic replay; zero update/query allocations; source association; role direction;
corrupted LUT/memory mutants; native Fiber invariants; hidden-event isolation and an
oracle-leak mutant. Reports must never retain a stale PASS after failed verification.

Not claimed: active-ragdoll validation, learned source credibility, general intelligence,
universal collision freedom, exact causal history in int4, novelty over qFHRR, or
independent replication. Unimplemented items are explicitly NOT RUN.

Counterfactual action diagnostic: run the native Bank on a shadow Mind with the
original current observation and compare its action to the real Bank result with
recalled evidence. The shadow cannot affect the world. Record input influence and
actual action changes separately. It is a one-step causal diagnostic, not an optimal
policy oracle. Its common diagnostic cost is included in native step timing.
