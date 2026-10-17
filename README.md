# OUT EULER PHASE CORE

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

## Commercial licensing

Noncommercial research and experiments are permitted within LICENSE. Commercial
use, integration in paid products, commercial distribution and sublicensing require
a separate paid written agreement with Алексей Савельев. Contact
[Alex Merqury](https://github.com/AlmgpX). No price or commercial grant is implied.
The adapted license's verified origin and the founder's permission change are
recorded in [LICENSING.md](LICENSING.md). The repository remains private pending
public-release review.
