#ifndef CONGRUENCE_H
#define CONGRUENCE_H

#include <iostream>
#include <string>

// Congruence domain: aℤ+b = { a*k + b | k ∈ ℤ }
// Special cases:
//   0ℤ+b = {b}     (singleton / constant)
//   1ℤ+0 = ℤ       (top)
//   ⊥               (bottom / empty)
//
// Representation: a >= 0, 0 <= b < a (when a > 0), or b = value (when a = 0)
// Reference: Miné, "Tutorial on Static Inference of Numeric Invariants
// by Abstract Interpretation", §4.8, Figure 4.14

class Congruence {
private:
  int a_;       // modulus (>= 0)
  int b_;       // remainder / offset
  bool is_bot_; // is ⊥

  // Normalize: ensure 0 <= b < a (when a > 0)
  void normalize();

public:
  // constructors

  Congruence();                  // bottom
  Congruence(int a, int b);     // aℤ+b

  static Congruence bottom();
  static Congruence top();       // 1ℤ+0
  static Congruence constant(int c); // 0ℤ+c
  static Congruence range(int lo, int hi);

  // predicates

  bool is_bottom() const;
  bool is_top() const;
  bool is_constant() const;
  bool contains(int v) const;

  // lattice operations

  bool is_less_or_equal(const Congruence &other) const;
  Congruence join(const Congruence &other) const;
  Congruence meet(const Congruence &other) const;
  Congruence widen(const Congruence &other) const;
  Congruence narrow(const Congruence &other) const;

  // forward arithmetic (Miné Figure 4.14)

  Congruence add(const Congruence &other) const;
  Congruence sub(const Congruence &other) const;
  Congruence mul(const Congruence &other) const;
  Congruence div(const Congruence &other) const;
  Congruence negate() const;

  // comparison filters (sound fallback — congruences cannot filter on comparisons)

  Congruence filter_lt(const Congruence &rhs) const;
  Congruence filter_le(const Congruence &rhs) const;
  Congruence filter_gt(const Congruence &rhs) const;
  Congruence filter_ge(const Congruence &rhs) const;
  Congruence filter_eq(const Congruence &rhs) const;
  Congruence filter_ne(const Congruence &rhs) const;

  // utility

  std::string to_string() const;
};

std::ostream &operator<<(std::ostream &os, const Congruence &c);

#endif // CONGRUENCE_H
