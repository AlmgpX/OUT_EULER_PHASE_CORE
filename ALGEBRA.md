# Algebra and its limits

Let G=(Z/16Z)^4 and identify each nibble with its residue class. PACK is a
bijection G -> {0,...,65535}; q0 is the least significant nibble. Componentwise
addition is closed, associative and commutative because integer addition has these
properties and reduction modulo 16 respects addition. The identity is (0,0,0,0);
the inverse of q has coordinates (16-qj) mod 16. Nibble carries are discarded
independently. Whole-word uint16 addition does not implement this group operation.

For EVERY b in G, T_b(a)=a+b has inverse T_-b. Indeed (a+b)-b=a and
(c-b)+b=c coordinatewise modulo 16. Thus T_b is injective and surjective. This
proves fixed-key collision freedom and recovery for arbitrary keys, rather than
generalizing an exhaustive test of only one key. All tested higher dimensions are
the corresponding direct product G^(d/4); the same coordinate proof applies.

phi(q)=exp(i*2*pi*q/16). Euler's formula gives cos+i*sin; periodicity gives
phi(a+b mod 16)=phi(a)phi(b). This is an exact mathematical identity. The native
float64 reference only verifies numerical agreement to 2e-14, not a formal proof of
real transcendental arithmetic. Similarity is mean Re(phi(a)conj(phi(b))) and lies
in [-1,1]. phi(q+8)=-phi(q), so OPPOSITE means a half turn, not the additive inverse.

A coordinate permutation P is invertible, hence E_c(q)=P_c(q+k_c) has inverse
P_c^-1(y)-k_c for every context. Roles give R(a,b)=E_s(a)+E_o(b). For a KNOWN b,
a=E_s^-1(R-E_o(b)); the object has the analogous recovery. Different role
permutations can distinguish A->B from B->A in examples; they cannot guarantee it
for every pair. E_s(a)-E_o(a)=E_s(b)-E_o(b) implies equality on reversal; a=b is
an unavoidable case. Tests include an unequal counterexample too. An R:GxG->G
cannot encode all pairs injectively: 2^32 inputs and 2^16 outputs. Explicit ordered
role identities in the comparison store remove that ambiguity at a measured cost.

Evidence sums four complex components and retains up to 64 complete input records
(phase, strength, source_id, cause_id). This record is a reference to a cause, not
proof of causality. Total strength minus mean resultant magnitude measures conflict;
the triangle inequality makes it nonnegative (clamped for floating roundoff).
No events => total=0, count=0. Equal opposite events => positive total, two records,
undefined resultant angles and maximal conflict. The quantized zero alone must
never be interpreted as absence. Angles below a relative 1e-12 magnitude threshold
are marked undefined. Full event history beyond capacity must be retained by the
caller; overflow is rejected atomically and never silently discards provenance.

No result here establishes theology, ownership of mathematical ideas, a new AI
architecture, security, universal collision avoidance or associative-memory capacity.
