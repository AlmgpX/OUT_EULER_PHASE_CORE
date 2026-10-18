# OUT EULER PHASE CORE

Gate 02 adds native superposition associative memory and an experimental OUT FIBER
game consumer. See [Gate 02](gate02/README.md). Run `VERIFY_EULER_PHASE_GATE02.cmd`;
its results are separate from the Gate 01 measurements below. The frozen protocol
and calibration are committed before confirmatory seeds are executed.

Standalone C++20 finite-phase algebra and a native, reproducible comparison against
direct low-precision storage and XOR with reversible permutations.

**Founder: Alex Merqury / Алексей Савельев. Studio: Delirium Interactive.**
Copyright holder: Алексей Савельев. Source-available under [LICENSE](LICENSE).

## Verify on Windows

From an x64 MSVC Developer Prompt, or this machine with its existing build tools:

```bat
E:\DELIRIUM_INTERACTIVE\OUT_EULER_PHASE_CORE\VERIFY_EULER_PHASE.cmd
```

Requires MSVC with C++20, CMake >=3.20, Ninja, PowerShell and Git. No downloaded
dependencies, engine, GPU, browser, server or GitHub Actions. Optional tool-location
overrides: `OUT_EULER_CMAKE`, `OUT_EULER_VCVARS`, `OUT_EULER_NINJA`.

The script makes a Release x64 build and runs `out_euler_phase_tests.exe`, CTest
negative controls, `out_euler_phase_bench.exe`, then `out_euler_phase_compare.exe`.
It returns nonzero for failed algebra/comparison validation. **EMPIRICAL NO-GO is
a valid experimental outcome**, not a failed test executable.

Results are computed, not embedded success markers:

- `results/euler_phase_report.txt` and `.json`: statuses, hardware/compiler, math
  checks, 30-seed confidence intervals, paired comparisons and dimension-specific gates.
- `results/euler_phase_bench.csv`: batch throughput/latencies, checksums and allocations.
- `results/euler_phase_compare.csv`: all 1,440 seed/dimension/load/method rows.
- `results/math.json`, `bench.json`, `machine.json`: component evidence.

See [the frozen protocol](EXPERIMENT_PROTOCOL.md) for exact definitions and thresholds.
Statistical intervals describe this synthetic generator on one machine. They do not
establish performance on a game, an AI task or other hardware.

## API and mathematical scope

Public API: `include/out/euler_phase.hpp`; implementation: `src/euler_phase.cpp`.
`State` is exactly `uint16_t`. Four 4-bit coordinates live in `(Z/16Z)^4`; q0 is
the low nibble. `bind`, `unbind`, `opposite`, `pack`, `unpack` and validated
`Context::encode/decode` allocate no heap memory and call no transcendental functions.
`phase_similarity` uses a fixed table. `EvidenceAccumulator::accumulate` uses
table lookups; `result()` uses floating point hypot/atan2 to report continuous angles.
An undefined angle is marked explicitly in `defined_mask`.

```cpp
using namespace out::euler;
static_assert(bind(0x1234, 0x89AB) == 0x9BDF);
static_assert(unbind(0x9BDF, 0x89AB) == 0x1234);
Context c(0x89AB, {2, 0, 3, 1});
auto recovered = c.decode(c.encode(0x1234));
EvidenceAccumulator e;
e.accumulate({0x1234, 100., 1, 1001});
e.accumulate({opposite(0x1234), 100., 2, 1002});
auto conflict = e.result(); // total=200; conflict=200; 2 source/cause records
```

Evidence is bounded to 64 complete records. Invalid weights, numeric overflow and
capacity overflow are rejected without mutation. A cause ID preserves provenance;
it does not independently establish a causal relationship.

[ALGEBRA.md](ALGEBRA.md) proves arbitrary-key reversibility. Independent float64
tests check phase multiplication and similarity with declared tolerance. Tests also
demonstrate that opposite cancellation differs from no evidence, and that role
permutations have unavoidable collisions even for unequal inputs.

The comparison's fourth method calls directed role binding with the context key as
the known object, followed by the context permutation. It retains explicit ordered-role
tags. Those tags ensure query-level direction
distinction for every control; the bare phase code alone cannot guarantee this.
General `directed_bind/recover_subject/recover_object` operations are independently
tested in the mathematical suite. Larger dimensions are direct products of the
4-coordinate kernel, not a larger 16-bit universe.

## What a result can support

Reversible compact transforms can be useful when phase arithmetic is part of the
application. Correct algebra does not create extra information or guarantee
associative-memory capacity. Direct/XOR controls can recover the same observations.
The empirical gate requires a measured advantage over the strongest comparable
control and charges all retained metadata. No theological claim, universal new AI
technology, novelty finding or security guarantee follows from Euler's identity.

## Gate 02 — native game memory

The additive [Gate 02 implementation and measured results](gate02/README.md) connect
superposition memory to the real native OUT FIBER decision/perception/physics loop.
Run `VERIFY_EULER_PHASE_GATE02.cmd` for native tests, capacity curves, 2,340 closed-loop
rows, 2,160 fixed-perception rows, replays and complete representative traces.
The frozen confirmation passed implementation and isolation checks. Memory changed
actual NPC choices; behavioral advantage was **NO-GO**, and the exploratory collective
effect was **NOT OBSERVED**. Gate 01 source and historical measurements remain intact.

## Gate 02 — SCALE VALIDATION

The [scale report](results/gate02_scale_20261018T021026316/SCALE_VALIDATION_RESULTS.md)
records 99/99 local Release x64 native OUT FIBER cases at 256, 4096 and 16384 NPC,
with distance LOD enabled: real 1/4/8 workers, independent replays, 10-minute
prefixes, full days and three-day scenarios. It also records 18 runtime controls,
15 causal-coverage controls, nine Direct state references and 13 passing native tests.
Historical Gate 02 results and empirical NO-GO remain unchanged.

At 16384 NPC, the full-day runtime control measured tick p99 of 36.510 ms for
Euler Residual8 versus 1.945 ms for compact exact memory, saving 7.688 MiB of model
storage. False beliefs also occur with exact memory. Their intended dramatic value
does not establish a phase-memory advantage. See the report for causal traces,
memory ledgers, stage timings, limitations and preserved failed measurements.

Reproduce with `VERIFY_EULER_PHASE_SCALE.cmd`, then
`VERIFY_EULER_PHASE_RUNTIME.cmd -EvidenceDirectory <new-primary-results-folder>`.
The [execution contract](gate02/SCALE_VALIDATION.md) defines measurement boundaries.

## Gate 03 — exact mathematical bases

Concept author: **Alex Merqury**. The isolated [Gate 03 prototypes](gate03/README.md)
implement exact bounded `Z[1/2,phi,zeta12]` arithmetic, rational physical dimensions
and action normalization, followed by compositional-memory tests. Original texts
and all five reference images are byte-preserved with SHA256.

[Measured results](results/gate03_20261018T090342422/GATE03_RESULTS.md): 16 native
tests, 8192 independent exact-oracle comparisons, 448 memory-load rows and 28 small
native game cases plus seven replays. Mathematical exactness, representation size,
operation cost, policy quality and game-memory quality are reported separately.
The implemented candidate has no established overall game-AI advantage. Historical
Gate 01/02 code/results and NO-GO remain unchanged. Run `VERIFY_EULER_PHASE_GATE03.cmd`;
large population stress, HTML and CI are excluded.

## Commercial licensing

Noncommercial research and experiments are permitted within LICENSE. Commercial
use, integration in paid products, commercial distribution and sublicensing require
a separate paid written agreement with Алексей Савельев. Contact
[Alex Merqury](https://github.com/AlmgpX). No price or commercial grant is implied.
The adapted license's verified origin and the founder's permission change are
recorded in [LICENSING.md](LICENSING.md). The repository remains private pending
public-release review.

## Measured result — 2026-10-18

**ALGEBRA PASS / BASELINE PARITY PASS / EMPIRICAL NO-GO.**
Measured code revision: `2504f5faaddfb0c00541164cead6f52e664cfc2e`.
MSVC 19.44.35228.0, Release x64; Ryzen 7 3700X, Windows 11 Pro, approximately 32 GiB RAM.
Confirmatory seeds 1001..1030, four dimensions, three loads, four methods: 1,440 rows.
Every replay matched; every measured query and integer hot loop made zero C++ new calls.
2,523,736 algebra assertions passed; both intentionally faulty implementations failed
the intended predicates. Maximum independent float64 error was 1.19187e-15 (limit 2e-14).

Primary condition, load 64; accuracy is the mean across seeds. Direct and directed
accuracy are identical seed by seed; paired improvement and its observed CI are zero.
Latency columns show the mean of seedwise query p95 values, including timer overhead.

| Coordinates | Novel accuracy, both | 95% accuracy CI | Direct p95, ns | Directed p95, ns | Resident bytes, direct / directed |
| --- | ---: | --- | ---: | ---: | ---: |
| 4 | 98.54% | 97.37–99.72% | 313 | 810 | 3464 / 3508 |
| 16 | 98.96% | 98.01–99.91% | 943 | 3050 | 3704 / 3748 |
| 64 | 97.19% | 95.56–98.82% | 3137 | 10960 | 6176 / 6244 |
| 256 | 98.13% | 96.46–99.79% | 11273 | 42470 | 16136 / 16228 |

In the 4-coordinate encode/decode microbenchmark, direct storage measured 4.93 ns/state,
XOR/permutation 14.54, basic Euler 11.19 and directed Euler 90.20. This is a batch
measurement on one machine, not individual-operation latency or an application speedup.
Basic phase arithmetic is useful for exact modular composition and is cheaper than
this XOR/permutation implementation in that microbenchmark. Direct storage is the
fastest control; directed transforms did not improve accuracy and increased query
cost. Extra permutations also consume bytes that a direct store can use for events.

The evidence accumulator preserves a distinction that phase sums alone would lose:
absence versus strong opposing sources. Its record and provenance cost is explicit.
This is a useful bounded data structure, not proof of a new AI or extra information
capacity. The current empirical result does not justify an AI integration claim.
Preliminary protocol-v1 results are retained in commit `ceceea3`; the amendment and
fresh confirmatory seeds are documented in EXPERIMENT_PROTOCOL.md. Full machine-readable
values and paired confidence intervals are in `results/euler_phase_report.json`.
`memory_per_state_bytes` means packed coordinates only; per-stored-event bytes amortize
the complete resident model, including keys, padding, role/source/cause records and LUT.
