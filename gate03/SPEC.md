# Gate 03 — exact bases, finite implementations

Concept author: **Alex Merqury**. I own this implementation and the limits of its
claims. The supplied Gate 03 order is normative; the accompanying conversation is
design context, not an independently verified physical theory. Gate 01/02, OUT
Motor, original MDLP and OUT FIBER sources/results stay unchanged.

## A: ALGEBRAIC MDPV

An element is `sum c[4*k+j] zeta^j phi^k / 2^s`, j=0..3, k=0..1.
Eight signed int32 coefficients; unsigned denominator exponent s=0..30. Zero has
s=0; otherwise divide every numerator and denominator by 2 while possible.
Canonical equality compares these fields, never padding. `phi^2=phi+1` and
`zeta^4=zeta^2-1`. Positive and negative powers of zeta reduce modulo 12.
The ring is Z[1/2,phi,zeta12], not all real numbers or a general symbolic CAS.
Division by arbitrary ring elements and transcendental exp are outside its API.

The basis is independent: Q(zeta12)=Q(i,sqrt(3)) has the three quadratic subfields
Q(i), Q(sqrt(3)), Q(sqrt(-3)), none Q(sqrt(5))=Q(phi). Thus the compositum has
degree 8. The monic relations give a unique polynomial remainder in this basis.
Reduction, integer distributivity and exact common-denominator alignment prove
addition/multiplication exact whenever the implementation accepts them.

All intermediates use checked int64; normalization precedes checked narrowing.
Failures are explicit and leave caller state unchanged. The supported domain is
the bounded input/output/intermediate domain, not every operation whose final
answer happens to fit after unbounded cancellation. A Python Fraction oracle is
test-only. No BigInt or decimal phi/pi/trigonometry enters the exact hot path.
Public Element arithmetic validates the denominator range and canonicality before
any shift; malformed/noncanonical inputs are explicitly rejected.

An optional counter counts source-level coefficient arithmetic and scalar array
loads/stores; it is not an instruction/CPU-cache counter. Timings use uncounted
Release operations with consumed results and repeated batches. Compare eight
ordinary int32 rational coefficients, float32 complex operations, Phase12 indices
and the actual historical four-coordinate Phase16 operator. Their different
expressive domains must remain visible. Equal byte caps limit stored objects,
not falsely equate their mathematical capability.

## B: DIMENSIONAL_BASIS and ACTION-NORMALIZED MDLP

`Rational` is a reduced signed int32 numerator and positive int32 denominator,
with checked int64 intermediates. A dimension is five rationals (L,M,T,Q,Theta).
Constants are formal hbar,c,G,kB,epsilon0,hbar_eff,pi with rational exponents.
Their dimensions are exact; pi is a distinct dimensionless formal symbol.
We support positive unit monomials and rational coefficients, not arbitrary
symbolic sums or roots of negative quantities. Addition rejects dimension
mismatch; equal-dimension unlike monomials return UNREPRESENTABLE rather than
silently evaluating constants numerically. Type safety is checked at runtime.

Natural units: lP=(hbar G/c^3)^(1/2), mP=(hbar c/G)^(1/2),
tP=(hbar G/c^5)^(1/2), TP=(hbar c^5/G)^(1/2)/kB.
The charge convention is explicitly unrationalized SI:
qP=2*(pi epsilon0 hbar c)^(1/2). No other charge convention is implied.
Normalizing a quantity divides it by a chosen same-dimension unit; restoring
multiplies back. Metadata about SI/CODATA uncertainty is independent of symbols.

For action A0 with [A0]=M L^2/T, exact phase input is S=pi*A0*r, r rational.
The exact wrapped turn count is r/2. k=round_nearest(6*r) mod 12 (ties toward
positive infinity). Return integer winding and signed quantization residual in
pi units. Inversion without winding/residual is lossy. Arbitrary S/A0 retains an
unevaluated symbolic phase; floating conversion is a separate approximate API.
Physical hbar and effective game A0 are distinct constants. Setting units to one
never equates pi, phi, e and hbar as ordinary numbers.

Physical momentum/energy/time/action get exact normalization tests. Hunger,
trust/fear are explicitly dimensionless gameplay features. The original copied
OUT FIBER Bank (int4 context + int8 gates/residuals) is called unchanged for a
fixed generated operator dataset. Compare a lossless normalized-input roundtrip
and a separately labelled lossy 12-step linear input quantization. Dimensionless
need/danger/health are bounded scalar axes, not physical action or cyclic phases.
The independent action/phase API is tested with correctly typed physical inputs.
Teacher agreement is
only agreement with that procedural teacher, not player quality. ActionBasis
off must change dimensional validity checks, not magically improve decisions.

## C: COMPOSITIONAL GAME MEMORY (after A/B verification)

Bounded associative accumulator uses A, role binding by exact zeta shifts, and
optional phi salience. Same public identity shortlist for all controls. Real/imag
projection is evaluation-only; exact tests compare coefficients and cancellation.
Keep contribution counts/positive and negative masses and an explicit loss flag:
absence, cancellation, contradiction and failed write are distinct states.
Overflow rejects a write transactionally; forgetting is an explicit dyadic step,
not undocumented saturation. Fixed total memory caps include state, keys, source
trust and metadata; no retained oracle ledger accessible to recall.

Small native perception/decision experiments use the copied FIBER Bank and an
independent authoritative World. Only delivered observations enter memory;
external scenarios specify events. Journal truth stays outside memory. Compare
equal-cap exact records, rational/no-phi, Phase12, Phase16, phi-off, zeta-off and
recall-off. Test contradiction, decay, source trust updates, previously unseen
combinations and action changes. These are bounded tasks, not psychology or
proof of useful hallucination. Do not run population stress tests until a
measured operator advantage has justified them.

Frozen small C suite: 24 NPC, 720 ticks, one worker, LOD on, seeds 34001/34002;
scripted physical harm versus rumor-only circumstances, all seven methods,
independent replay of seed 34001 harm case. Source reliability responds to a
delivered retraction, not to external truth. This is a specified social rule,
not learned credibility. Memory keys include subject/object/action/place, not
event time or source; those remain metadata. Temporal/provenance specificity
is therefore limited. Root deduplication retains only 32 identifiers.

Interference suite: seeds 36001..36016, loads 8/32/64/128, 16 common query contexts
and 16 unseen-object contexts per load/method. Same eight known subjects and two
actions; no full-population recall scan. External oracle ranks delivered positive
evidence (direct weight 2, reported weight 1); all initial sources equally trusted.
An algebraic phi multiplier then uniformly rescales this suite, which cannot
establish better salience learning. Fixed score/margin thresholds .35/.10, no
parameter search. All methods have the same 4096-byte cap including metadata,
but some leave capacity unused due to the declared 96-coordinate maximum.
The phi-off exact subring retains the same eight-coefficient layout; it is an
ablation, not an optimized four-coefficient rational implementation.

Recall scoring projects the exact coefficient result to real float64 at the
decision boundary. Exactness applies to storage/binding, not that comparison.
The float32 phase baselines use precomputed tables. Exact records preserve facts
but compare salience with float64 weights. Transient transaction scratch is at
most 96*36 bytes per serial call and not per retained NPC. Allocator metadata and
OS stack pages are outside the conservative model ledger. These prototypes are
not a complete fair comparison with every possible rational/VSA optimization.

## Frozen interpretation

Report MATHEMATICAL EXACTNESS, REPRESENTATION COMPACTNESS, COMPUTATIONAL COST,
MDLP POLICY QUALITY and GAME MEMORY QUALITY separately. Determinism, rejected
dimension errors and exact identities are implementation results, not a discovery
of fundamental physics. Name every NOT RUN or unsupported operation.

Background: [Milne, Fields and Galois Theory](https://www.jmilne.org/math/Books/FT0.pdf),
[NIST constants](https://www.nist.gov/programs-projects/fundamental-constants-nature),
[NIST SI definitions](https://www.nist.gov/si-redefinition/definitions-si-base-units),
[Plate 1995 HRR](https://pages.ucsd.edu/~msereno/170/readings/06-Holographic.pdf),
[HDC/VSA survey, Part I](https://arxiv.org/abs/2111.06077).
Natural units and algebraic fields are existing mathematics; VSA already uses
binding/superposition. Novelty of this particular bounded combination is NOT
ESTABLISHED; this is not a patent/prior-art search.
