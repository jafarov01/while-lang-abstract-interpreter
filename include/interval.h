#ifndef INTERVAL_H
#define INTERVAL_H

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <string>

class Interval {
public:
  // Special infinity values
  static constexpr int INFTY = std::numeric_limits<int>::max();
  static constexpr int NEG_INFTY = std::numeric_limits<int>::min();

private:
  int lower_;      // Lower bound (-∞ represented as NEG_INFTY)
  int upper_;      // Upper bound (+∞ represented as INFTY)
  bool is_bottom_; // Empty interval (⊥)

  // Domain bounds for Int[m,n]
  static int domain_min_;
  static int domain_max_;

public:
  // ========================================================================
  // CONSTRUCTORS
  // ========================================================================

  /** Bottom element (⊥) - empty interval */
  Interval();

  /** Interval [a, b] */
  Interval(int a, int b);

  /** Singleton interval [c, c] */
  static Interval constant(int c);

  /** Top element (⊤) - [-∞, +∞] */
  static Interval top();

  /** Bottom element (⊥) */
  static Interval bottom();

  // ========================================================================
  // DOMAIN CONFIGURATION
  // ========================================================================

  /** Set parametric domain bounds for Int[m,n] */
  static void set_domain_bounds(int m, int n);

  static int get_domain_min();
  static int get_domain_max();

  // ========================================================================
  // ACCESSORS
  // ========================================================================

  int lower() const;
  int upper() const;
  bool is_bottom() const;
  bool is_top() const;
  bool is_constant() const;

  // ========================================================================
  // LATTICE OPERATIONS
  // ========================================================================

  /** Partial order: this ⊑ other */
  bool leq(const Interval &other) const;

  /** Join (⊔): least upper bound */
  Interval join(const Interval &other) const;

  /** Meet (⊓): greatest lower bound */
  Interval meet(const Interval &other) const;

  // ========================================================================
  // ARITHMETIC OPERATIONS
  // ========================================================================

  /** Addition: [a,b] +♯ [c,d] = [a+c, b+d] */
  Interval add(const Interval &other) const;

  /** Subtraction: [a,b] -♯ [c,d] = [a-d, b-c] */
  Interval sub(const Interval &other) const;

  /** Multiplication: [a,b] ×♯ [c,d] = [min{...}, max{...}] */
  Interval mul(const Interval &other) const;

  /** Division: [a,b] /♯ [c,d] with special handling for 0 ∈ [c,d] */
  Interval div(const Interval &other) const;

  /** Unary negation: -[a,b] = [-b,-a] */
  Interval neg() const;

  // ========================================================================
  // COMPARISON OPERATIONS (for condition filtering)
  // ========================================================================

  /** Filter this interval assuming: this < c */
  Interval filter_lt(int c) const;

  /** Filter this interval assuming: this <= c */
  Interval filter_le(int c) const;

  /** Filter this interval assuming: this > c */
  Interval filter_gt(int c) const;

  /** Filter this interval assuming: this >= c */
  Interval filter_ge(int c) const;

  /** Filter this interval assuming: this == c */
  Interval filter_eq(int c) const;

  /** Filter this interval assuming: this != c */
  Interval filter_ne(int c) const;

  // ========================================================================
  // WIDENING OPERATOR (∇)
  // ========================================================================

  /** Standard widening: [a,b] ∇ [c,d] */
  Interval widen(const Interval &other) const;

  /** Widening with thresholds */
  Interval widen_with_thresholds(const Interval &other,
                                 const std::set<int> &thresholds) const;

  // ========================================================================
  // NARROWING OPERATOR (△)
  // ========================================================================

  /** Narrowing: refine after widening */
  Interval narrow(const Interval &other) const;

  // ========================================================================
  // UTILITY METHODS
  // ========================================================================

  /** Check if value is in interval */
  bool contains(int value) const;

  /** String representation */
  std::string to_string() const;

private:
  // ========================================================================
  // INFINITY-AWARE ARITHMETIC HELPERS
  // ========================================================================

  static int add_with_infinity(int a, int b);
  static int sub_with_infinity(int a, int b);
  static int mul_with_infinity(int a, int b);
  static int div_with_infinity(int a, int b);
  static int negate_infinity(int a);
};

// Operator overloads for convenience
Interval operator+(const Interval &a, const Interval &b);
Interval operator-(const Interval &a, const Interval &b);
Interval operator*(const Interval &a, const Interval &b);
Interval operator/(const Interval &a, const Interval &b);
Interval operator-(const Interval &a);

std::ostream &operator<<(std::ostream &os, const Interval &i);

#endif // INTERVAL_H
