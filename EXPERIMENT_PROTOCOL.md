# Frozen confirmatory protocol v1.1 — 2026-10-18

Amendment before confirmatory runs: protocol v1's seed 1..30 outputs are retained in
Git history as exploratory results (ALGEBRA PASS / EMPIRICAL NO-GO). Inspection found
that the fourth observation codec used the context permutation but did not invoke
the public directed-role primitive. It now calls directed_bind(q,key,subject_role,
object_role) per block, followed by the context permutation; decoding calls
recover_subject. Roles are identity and cyclic-coordinate permutation respectively.
Thus its effective context key is object_role.encode(key), and it still has the
required E(q)=P(q+k_effective) form. The two role descriptors' actual sizeof bytes
are charged only to this method and included in the common maximum budget. This is
context-key-as-known-object recovery, not recovery of both unknown endpoints.
Confirmatory seeds are fresh 1001..1030; criteria, generators, loads and all thresholds
remain unchanged. No parameter tuning on the confirmatory outputs is permitted.

Commit this protocol before running final measurements. No thresholds may be tuned on
the reported seeds. This is a synthetic finite-state experiment, not evidence of AI,
universal semantic capacity, theological claims, or novelty of Euler's identity.

Four independent native implementations: direct packed observations with explicit
context/role tags; XOR plus context-keyed reversible coordinate permutation;
coordinate addition modulo 16; addition plus context-keyed reversible permutation.
The last two call the production kernel. Decode before semantic comparison, for all
methods. Direct storage is a strong information-preserving control. Context IDs,
ordered subject/object IDs, source IDs and cause/label records are retained by every
method. A transform is not an authentication mechanism; rejection of wrong context or
reversed roles uses explicit tags in every method, and the bytes are charged.

Dimensions 4, 16, 64, 256. Thirty independent train/test seed pairs: seeds 1001..1030,
SplitMix64 domain-separated training, test, key and noise streams. Same stream inputs
for each method. Loads 16, 64, 256. Eight contexts. Per dimension, the common resident
memory budget equals a complete store object, 64 events, eight packed keys and eight
uint16 coordinate permutations. Controls may spend unused key/permutation bytes on
additional event slots. Account for sizeof/padding, vector capacities, shared keys,
permutations, ordered roles, source/cause metadata and ring residual. Residual payload
is zero: every method represents all four bits exactly. Unused budget and actual
resident bytes are reported. Input/query buffers, executable instructions and shared
immutable score/evidence LUT (256 bytes, charged to every method) are outside the event
payload; the LUT is INCLUDED in the resident budget accounting. Allocator bookkeeping
and process RSS are platform-dependent, not claimed as measured resident data bytes.

Training events: independent equally probable binary classes; each coordinate is 2
or 10 according to class, with uniform integer jitter -2..2 modulo 16. Eight uniformly
sampled context IDs. Fixed ordered roles (1,2). Event source IDs are unique; cause ID
stores the class. Bounded FIFO ring, no fitting or tuning. Query retrieval uses 64
independently sampled episode indices at each noise rate 0, 0.1, 0.3 (coordinate +/-1
with the given probability). These are conditionally independent noisy observations
of stored episodes: this retrieval task is NOT an independent supervised holdout.
Novel-combination classification separately uses 64 independently generated examples
rejected if their complete feature vector appeared anywhere in training. Labels and
noise are generated from a separate test stream, never used to construct memory.

Similarity is mean cos(2*pi*cyclic_delta/16), evaluated in decoded observation space.
Retrieval threshold 0.85, nearest neighbor; ties choose oldest surviving source ID.
Accuracy: correct source / all retrieval queries. Recall: correct / all expected
episode queries, including evicted events (therefore same denominator as accuracy).
False match: accepted wrong source / all queries. Collision rate: pairs of equal
encoded payload AND context/role tags / all resident pairs. Novel accuracy: correct
class / all holdout queries (absent-context abstention counts as incorrect).
Novel recall: true positives / true class-1 holdout examples. Wrong-context rejection
and reversed-role rejection use contexts outside the valid set and swapped ordered
roles. Separately measure raw wrong-key recovery; direct observations intentionally
remain unchanged when given a different key. Keys do not provide secrecy.

Every row also checks 64 context round trips, two strong opposite evidence events
with complete source/cause provenance, and deterministic replay (rebuild and execute
the entire experiment twice, hash decisions and compare counts). Capacity pressure
is reported separately at every load. No reversibility claim implies memory capacity.

Report every seed/method/dimension/load row and summaries. 95% mean confidence
intervals use Student t(29)=2.04523 across independent seeds (bounded proportions
clipped to [0,1]); paired differences use the 30 seedwise differences without clipping.
These intervals quantify this synthetic generator, not real-world task uncertainty.
Latency p50/p95/p99 are measured per native query, include decode and search and timer
overhead, exclude data generation and logging. Throughput uses total timed query
duration. Count global C++ new/new[] including aligned forms around query loops;
report setup allocations separately. This does not instrument direct C malloc calls.

ALGEBRA PASS requires control vectors, all 65536 states for fixed key 0x89AB,
permutation bijection/recovery, exhaustive 16^3 coordinate group identities, all
65536 keys in recovery for a selected state, all 24 coordinate permutations,
overflow tests, directed-role recovery, evidence edge cases, zero integer hot-path
allocations and independent float64 phase checks (absolute tolerance 2e-14).
Negative controls: a whole-word carry bind and a corrupted cosine entry must fail
the SAME predicates. CTest additionally launches mutant executables expecting failure.

BASELINE PARITY PASS requires computed input fingerprints equal across methods,
actual resident bytes within the common budget, valid context recovery, zero hot
query allocations, provenance/conflict checks and successful deterministic replays.
It means a valid comparison, not equal accuracy.

EMPIRICAL GO is evaluated independently for each dimension at load 64, using the
context-directed method's novel accuracy against the strongest control (direct or
XOR, selected by higher mean accuracy, ties lower mean p95). Require mean improvement
>=0.02 and conservative Bonferroni simultaneous paired lower bound >0 using t=2.8
(df=29, four dimensions), no recall drop >0.01, no retrieval accuracy drop >0.01 at
any tested noise, p95 <=1.10*control, actual bytes <=1.05*control, deterministic replay
and zero query allocations. Global GO requires every dimension to pass; otherwise
NO-GO. Algebra or parity failure prevents a GO; missing programs => NOT RUN. No claim
of improvement may be made from a timing-only result or one favorable seed.

Microbenchmark: 30 seeds, 8192 states, 4 rounds each, dimensions 4/16/64/256,
all four methods, timed encode+decode on batches; checksum consumed. p50/p95/p99
are quantiles of per-state batch latencies, not individual operation tails. Report
nanoseconds/state, throughput, allocation count, resident key/table bytes.
