#include "congruence.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

// Helper: compute gcd (handles 0 correctly: gcd(a,0) = a)
static int gcd(int a, int b) {
  a = std::abs(a);
  b = std::abs(b);
  while (b != 0) {
    int t = b;
    b = a % b;
    a = t;
  }
  return a;
}

// Helper: compute lcm (returns 0 if either is 0)
static int lcm(int a, int b) {
  if (a == 0 || b == 0)
    return 0;
  a = std::abs(a);
  b = std::abs(b);
  return a / gcd(a, b) * b; // avoid overflow by dividing first
}

// Helper: mathematical modulo (always non-negative)
static int mod(int a, int m) {
  if (m == 0)
    return a;
  int r = a % m;
  if (r < 0)
    r += std::abs(m);
  return r;
}

// Normalize: ensure 0 <= b < a (when a > 0)
void Congruence::normalize() {
  if (is_bot_)
    return;
  if (a_ < 0)
    a_ = -a_;
  if (a_ > 0)
    b_ = mod(b_, a_);
}

// Constructors

Congruence::Congruence() : a_(0), b_(0), is_bot_(true) {}

Congruence::Congruence(int a, int b) : a_(a), b_(b), is_bot_(false) {
  normalize();
}

Congruence Congruence::bottom() {
  Congruence c;
  c.is_bot_ = true;
  return c;
}

Congruence Congruence::top() { return Congruence(1, 0); }

Congruence Congruence::constant(int c) { return Congruence(0, c); }

Congruence Congruence::range(int lo, int hi) {
  if (lo == hi)
    return constant(lo);
  return top();
}

// Predicates

bool Congruence::is_bottom() const { return is_bot_; }

bool Congruence::is_top() const { return !is_bot_ && a_ == 1; }

bool Congruence::is_constant() const { return !is_bot_ && a_ == 0; }

bool Congruence::contains(int v) const {
  if (is_bot_)
    return false;
  if (a_ == 0)
    return v == b_;
  return mod(v, a_) == b_;
}

// Lattice operations

// aℤ+b ⊑ cℤ+d  iff  c | a  and  b ≡ d (mod c)
bool Congruence::is_less_or_equal(const Congruence &other) const {
  if (is_bot_)
    return true;
  if (other.is_bot_)
    return false;
  // other.a_ divides a_
  if (other.a_ == 0)
    return a_ == 0 && b_ == other.b_;
  if (a_ % other.a_ != 0)
    return false;
  return mod(b_, other.a_) == other.b_;
}

// join: aℤ+b ⊔ cℤ+d = gcd(a, c, |b-d|)ℤ + (b mod gcd)
Congruence Congruence::join(const Congruence &other) const {
  if (is_bot_)
    return other;
  if (other.is_bot_)
    return *this;
  int g = gcd(gcd(a_, other.a_), std::abs(b_ - other.b_));
  return Congruence(g, b_);
}

// meet: aℤ+b ⊓ cℤ+d
// Result has modulus lcm(a,c) and remainder solving b ≡ r (mod a), d ≡ r (mod c)
// This exists iff b ≡ d (mod gcd(a,c)), else ⊥
Congruence Congruence::meet(const Congruence &other) const {
  if (is_bot_ || other.is_bot_)
    return bottom();

  // Both singletons
  if (a_ == 0 && other.a_ == 0)
    return (b_ == other.b_) ? *this : bottom();

  // One singleton: check membership
  if (a_ == 0)
    return other.contains(b_) ? *this : bottom();
  if (other.a_ == 0)
    return contains(other.b_) ? other : bottom();

  // General case: CRT compatibility check
  int g = gcd(a_, other.a_);
  if (mod(b_ - other.b_, g) != 0)
    return bottom();

  int l = lcm(a_, other.a_);
  // Find r such that r ≡ b_ (mod a_) and r ≡ other.b_ (mod other.a_)
  // via brute-force search over k where r = b_ + k*a_
  int diff = mod(other.b_ - b_, other.a_);
  int step = a_ / g; // a_/gcd(a_, other.a_)
  // We need k such that k * step ≡ diff/g (mod other.a_/g)
  // Brute force for small values:
  int mod_val = other.a_ / g;
  int target = diff / g;
  for (int k = 0; k < mod_val; ++k) {
    if (mod(k * step, mod_val) == mod(target, mod_val)) {
      return Congruence(l, b_ + k * a_);
    }
  }
  return bottom();
}

// Congruences have finite ascending chains → widening = join
Congruence Congruence::widen(const Congruence &other) const {
  return join(other);
}

Congruence Congruence::narrow(const Congruence &other) const {
  return meet(other);
}

// Forward arithmetic (Miné Figure 4.14)

// aℤ+b + cℤ+d = gcd(a,c)ℤ + (b+d)
Congruence Congruence::add(const Congruence &other) const {
  if (is_bot_ || other.is_bot_)
    return bottom();
  return Congruence(gcd(a_, other.a_), b_ + other.b_);
}

// aℤ+b - cℤ+d = gcd(a,c)ℤ + (b-d)
Congruence Congruence::sub(const Congruence &other) const {
  if (is_bot_ || other.is_bot_)
    return bottom();
  return Congruence(gcd(a_, other.a_), b_ - other.b_);
}

// aℤ+b * cℤ+d = gcd(a*d, b*c, a*c)ℤ + (b*d)
Congruence Congruence::mul(const Congruence &other) const {
  if (is_bot_ || other.is_bot_)
    return bottom();
  int g = gcd(gcd(a_ * other.b_, b_ * other.a_), a_ * other.a_);
  return Congruence(g, b_ * other.b_);
}

// Division: sound fallback → top
Congruence Congruence::div(const Congruence &other) const {
  if (is_bot_ || other.is_bot_)
    return bottom();
  return top();
}

// -(aℤ+b) = aℤ+(-b)
Congruence Congruence::negate() const {
  if (is_bot_)
    return bottom();
  return Congruence(a_, -b_);
}

// Comparison filters — congruences cannot express bound constraints
// Sound fallback: return *this (Miné Definition 4.3)

Congruence Congruence::filter_lt(const Congruence &) const { return *this; }
Congruence Congruence::filter_le(const Congruence &) const { return *this; }
Congruence Congruence::filter_gt(const Congruence &) const { return *this; }
Congruence Congruence::filter_ge(const Congruence &) const { return *this; }

Congruence Congruence::filter_eq(const Congruence &rhs) const {
  return meet(rhs);
}

Congruence Congruence::filter_ne(const Congruence &) const { return *this; }

// Utility

std::string Congruence::to_string() const {
  if (is_bot_)
    return "⊥";
  if (a_ == 0)
    return "{" + std::to_string(b_) + "}";
  if (a_ == 1 && b_ == 0)
    return "ℤ";
  return std::to_string(a_) + "ℤ+" + std::to_string(b_);
}

std::ostream &operator<<(std::ostream &os, const Congruence &c) {
  return os << c.to_string();
}
