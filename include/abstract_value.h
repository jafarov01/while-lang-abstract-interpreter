#ifndef ABSTRACT_VALUE_H
#define ABSTRACT_VALUE_H

// Abstract Value Domain Interface
//
// Every abstract value domain B used with AbstractState<B> and
// FixpointSolver<B> must provide the following methods.
// This is a documented interface — not enforced at compile time via
// concepts or virtual dispatch. Templates use duck typing.
//
// References: Miné, "Tutorial on Static Inference of Numeric Invariants
// by Abstract Interpretation", §4.1
//
// === Construction ===
//   static B bottom()                         — ⊥ (empty set)
//   static B top()                            — ⊤ (all values)
//   static B constant(int c)                  — singleton {c}
//   static B range(int lo, int hi)            — best abstraction of [lo,hi]
//
// === Predicates ===
//   bool is_bottom() const
//   bool is_top() const
//   bool is_constant() const
//   bool contains(int v) const                — is v ∈ γ(this)?
//
// === Lattice Operations ===
//   bool is_less_or_equal(const B& other) const — this ⊑ other
//   B join(const B& other) const              — ⊔ (least upper bound)
//   B meet(const B& other) const              — ⊓ (greatest lower bound)
//   B widen(const B& other) const             — ∇ (widening)
//   B narrow(const B& other) const            — △ (narrowing)
//
// === Forward Arithmetic ===
//   B add(const B& other) const               — +♯
//   B sub(const B& other) const               — -♯
//   B mul(const B& other) const               — ×♯
//   B div(const B& other) const               — /♯
//   B negate() const                          — unary -♯
//
// === Backward Comparison Filters (Miné §4.6) ===
//   B filter_lt(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x < y}
//   B filter_le(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x ≤ y}
//   B filter_gt(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x > y}
//   B filter_ge(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x ≥ y}
//   B filter_eq(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x = y}
//   B filter_ne(const B& rhs) const           — best {x ∈ γ(this) | ∃y ∈ γ(rhs): x ≠ y}
//
// === Utility ===
//   std::string to_string() const

#endif // ABSTRACT_VALUE_H
