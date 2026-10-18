# Gate 02: representation and isolation

The upstream Fiber copy is pinned in fiber/PROVENANCE.json. Its original license
remains applicable; it is an owner-authorized private experiment. Gate 01 is unchanged.

There are two superposition channels, both charged: a five-role relation projection
(SUBJECT ACTION OBJECT PLACE TIME) and a complete six-role projection including SOURCE.
Each event contributes its phase product to BOTH channels. Query 0 enumerates subject
and action under a perceived object/place/time cue; query 1 fixes that recovered
relation and enumerates source. This explicitly handles unknown provenance without
pretending a six-role product can directly recover multiple missing fields for free.
All candidates are public Cartesian products, not a list of observed events.
At query time, identify roles common to all candidates, encode their context C,
unbind C from each candidate with the production kernel, and rotate the stored sum
by the conjugate phase of C. Score residual candidates against that unbound sum:
Re(<M*conj(phi(C)), phi(candidate-C)>). This equals full-code correlation, while
explicitly performing the required context inverse. SOURCE queries remove all five
known main roles. Multiple unknown roles are explicitly enumerated, never guessed.

Each role uses a permutation of the same random symbol vector plus a role key.
Coordinate addition calls the Gate 01 kernel. Role keys alone do not encode ordering;
different permutations provide statistical role separation, with unavoidable collisions.

qFHRR int16 stores signed real/imaginary LUT sums and rescales the channel before
overflow. Rescaling halves prior evidence (declared forgetting), not exact unlimited
accumulation. FHRR float32 stores Cartesian sums using independently rounded float LUTs.
XOR uses signed majority counters, not parity aggregation. Direct storage uses a bounded
event ring and a temporary query hash index, and may spend unused dictionary bytes on
more events. It has exact resident-root deduplication.

Phase4 stores packed phases AND a validity bit per coordinate. After each update it
reconstructs a unit resultant proxy and projects again: this is a deliberately lossy,
order-sensitive approximation, not the exact sum of all past events. Residual8 also
stores a uint8 magnitude per coordinate; its projection uses integer dot products and
integer sqrt, with explicit saturation/rescaling. These costs are counted separately.
No original event list is stored by any superposition method.

Scalar event counts and total absolute strength distinguish absence from cancellation.
A 256-bit Bloom filter tracks source-claim roots, not event contents; its false-positive
drops and saturation are measured. It is approximate provenance. Root transport keeps
original claim roots, so a recirculated rumor is not independent evidence. Exact full
causal histories belong only to the evaluator. All memories expire in disjoint 600-tick
windows; expiry clears the root filter too. TIME is tick/150 modulo 4 within the window.

Permanent budgets include sizeof(Memory), all vector capacities, role/symbol dictionary,
LUT, perception-cue metadata and bounded communication buffers. Temporary candidates,
query hash index, and encoding scratch are reported as peak stack/scratch separately.
Runtime world physics/navigation/common policy memory are reported separately and equal
in architecture for all algorithms. Logs and evaluator truth have no path into Agent.
