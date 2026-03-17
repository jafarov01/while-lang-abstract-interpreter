#include "interval.h"

int Interval::domain_min_ = Interval::NEG_INFTY;
int Interval::domain_max_ = Interval::INFTY;

Interval::Interval() : lower_(0), upper_(0), is_bottom_(true) {}

Interval::Interval(int a, int b) : lower_(a), upper_(b), is_bottom_(false) {
  if (a > b) {
    is_bottom_ = true;
  }
}

Interval Interval::constant(int c) { return Interval(c, c); }

Interval Interval::top() { return Interval(NEG_INFTY, INFTY); }

Interval Interval::bottom() {
  Interval i;
  i.is_bottom_ = true;
  return i;
}

void Interval::set_domain_bounds(int m, int n) {
  domain_min_ = m;
  domain_max_ = n;
}

int Interval::get_domain_min() { return domain_min_; }
int Interval::get_domain_max() { return domain_max_; }

int Interval::lower() const { return lower_; }
int Interval::upper() const { return upper_; }
bool Interval::is_bottom() const { return is_bottom_; }
bool Interval::is_top() const {
  return !is_bottom_ && lower_ == NEG_INFTY && upper_ == INFTY;
}
bool Interval::is_constant() const {
  return !is_bottom_ && lower_ == upper_ && lower_ != NEG_INFTY;
}

bool Interval::is_less_or_equal(const Interval &other) const {
  if (is_bottom_)
    return true;
  if (other.is_bottom_)
    return false;
  return lower_ >= other.lower_ && upper_ <= other.upper_;
}

Interval Interval::join(const Interval &other) const {
  if (is_bottom_)
    return other;
  if (other.is_bottom_)
    return *this;

  int new_lower = std::min(lower_, other.lower_);
  int new_upper = std::max(upper_, other.upper_);

  return Interval(new_lower, new_upper);
}

Interval Interval::meet(const Interval &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  int new_lower = std::max(lower_, other.lower_);
  int new_upper = std::min(upper_, other.upper_);

  if (new_lower > new_upper)
    return bottom();
  return Interval(new_lower, new_upper);
}

Interval Interval::add(const Interval &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  int new_lower = add_with_infinity(lower_, other.lower_);
  int new_upper = add_with_infinity(upper_, other.upper_);

  return Interval(new_lower, new_upper);
}

Interval Interval::sub(const Interval &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  int new_lower = sub_with_infinity(lower_, other.upper_);
  int new_upper = sub_with_infinity(upper_, other.lower_);

  return Interval(new_lower, new_upper);
}

Interval Interval::mul(const Interval &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  int ac = mul_with_infinity(lower_, other.lower_);
  int ad = mul_with_infinity(lower_, other.upper_);
  int bc = mul_with_infinity(upper_, other.lower_);
  int bd = mul_with_infinity(upper_, other.upper_);

  int new_lower = std::min({ac, ad, bc, bd});
  int new_upper = std::max({ac, ad, bc, bd});

  return Interval(new_lower, new_upper);
}

Interval Interval::div(const Interval &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  if (other.contains(0)) {
    if (other.lower_ == 0 && other.upper_ == 0) {
      return bottom();
    }
    return top();
  }

  int ac = div_with_infinity(lower_, other.lower_);
  int ad = div_with_infinity(lower_, other.upper_);
  int bc = div_with_infinity(upper_, other.lower_);
  int bd = div_with_infinity(upper_, other.upper_);

  int new_lower = std::min({ac, ad, bc, bd});
  int new_upper = std::max({ac, ad, bc, bd});

  return Interval(new_lower, new_upper);
}

Interval Interval::negate() const {
  if (is_bottom_)
    return bottom();
  return Interval(negate_infinity(upper_), negate_infinity(lower_));
}

Interval Interval::filter_less_than(int c) const {
  if (is_bottom_)
    return bottom();
  return meet(Interval(NEG_INFTY, c - 1));
}

Interval Interval::filter_less_or_equal(int c) const {
  if (is_bottom_)
    return bottom();
  return meet(Interval(NEG_INFTY, c));
}

Interval Interval::filter_greater_than(int c) const {
  if (is_bottom_)
    return bottom();
  return meet(Interval(c + 1, INFTY));
}

Interval Interval::filter_greater_or_equal(int c) const {
  if (is_bottom_)
    return bottom();
  return meet(Interval(c, INFTY));
}

Interval Interval::filter_equal(int c) const {
  if (is_bottom_)
    return bottom();
  if (contains(c))
    return constant(c);
  return bottom();
}

Interval Interval::filter_not_equal(int c) const {
  if (is_bottom_)
    return bottom();
  if (is_constant() && lower_ == c)
    return bottom();
  return *this;
}

Interval Interval::widen(const Interval &other) const {
  if (is_bottom_)
    return other;
  if (other.is_bottom_)
    return *this;

  int new_lower = lower_;
  if (other.lower_ < lower_) {
    if (domain_min_ != NEG_INFTY && other.lower_ >= domain_min_) {
      new_lower = domain_min_;
    } else {
      new_lower = NEG_INFTY;
    }
  }

  int new_upper = upper_;
  if (other.upper_ > upper_) {
    if (domain_max_ != INFTY && other.upper_ <= domain_max_) {
      new_upper = domain_max_;
    } else {
      new_upper = INFTY;
    }
  }

  return Interval(new_lower, new_upper);
}

Interval
Interval::widen_with_thresholds(const Interval &other,
                                const std::set<int> &thresholds) const {
  if (is_bottom_)
    return other;
  if (other.is_bottom_)
    return *this;

  int new_lower = lower_;
  if (other.lower_ < lower_) {
    new_lower = NEG_INFTY;
    for (int t : thresholds) {
      if (t < lower_ && t >= other.lower_) {
        new_lower = t;
      }
    }
  }

  int new_upper = upper_;
  if (other.upper_ > upper_) {
    new_upper = INFTY;
    for (int t : thresholds) {
      if (t > upper_ && t <= other.upper_) {
        new_upper = t;
        break;
      }
    }
  }

  return Interval(new_lower, new_upper);
}

Interval Interval::narrow(const Interval &other) const {
  if (is_bottom_)
    return bottom();
  if (other.is_bottom_)
    return *this;

  int new_lower = (lower_ == NEG_INFTY) ? other.lower_ : lower_;
  int new_upper = (upper_ == INFTY) ? other.upper_ : upper_;

  return Interval(new_lower, new_upper);
}

bool Interval::contains(int value) const {
  if (is_bottom_)
    return false;
  return value >= lower_ && value <= upper_;
}

std::string Interval::to_string() const {
  if (is_bottom_)
    return "⊥";
  if (is_top())
    return "⊤";

  std::string result = "[";
  result += (lower_ == NEG_INFTY) ? "-∞" : std::to_string(lower_);
  result += ", ";
  result += (upper_ == INFTY) ? "+∞" : std::to_string(upper_);
  result += "]";
  return result;
}

int Interval::add_with_infinity(int a, int b) {
  if (a == NEG_INFTY || b == NEG_INFTY)
    return NEG_INFTY;
  if (a == INFTY || b == INFTY)
    return INFTY;
  return a + b;
}

int Interval::sub_with_infinity(int a, int b) {
  if (a == NEG_INFTY)
    return NEG_INFTY;
  if (a == INFTY)
    return INFTY;
  if (b == INFTY)
    return NEG_INFTY;
  if (b == NEG_INFTY)
    return INFTY;
  return a - b;
}

int Interval::mul_with_infinity(int a, int b) {
  if (a == 0 || b == 0)
    return 0;

  bool a_neg = (a == NEG_INFTY || (a != INFTY && a < 0));
  bool b_neg = (b == NEG_INFTY || (b != INFTY && b < 0));
  bool result_neg = (a_neg != b_neg);

  bool a_inf = (a == NEG_INFTY || a == INFTY);
  bool b_inf = (b == NEG_INFTY || b == INFTY);

  if (a_inf || b_inf) {
    return result_neg ? NEG_INFTY : INFTY;
  }

  return a * b;
}

int Interval::div_with_infinity(int a, int b) {
  if (b == 0)
    return INFTY;
  if (a == 0)
    return 0;

  bool a_neg = (a == NEG_INFTY || a < 0);
  bool b_neg = (b == NEG_INFTY || b < 0);
  bool result_neg = (a_neg != b_neg);

  bool a_inf = (a == NEG_INFTY || a == INFTY);

  if (a_inf) {
    return result_neg ? NEG_INFTY : INFTY;
  }

  return a / b;
}

int Interval::negate_infinity(int a) {
  if (a == NEG_INFTY)
    return INFTY;
  if (a == INFTY)
    return NEG_INFTY;
  return -a;
}

// Generic comparison filters (for abstract domain interface)

Interval Interval::range(int lo, int hi) { return Interval(lo, hi); }

Interval Interval::filter_lt(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  int ub = (rhs.upper_ == NEG_INFTY) ? NEG_INFTY
         : (rhs.upper_ == INFTY)     ? INFTY
                                      : rhs.upper_ - 1;
  return meet(Interval(NEG_INFTY, ub));
}

Interval Interval::filter_le(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  return meet(Interval(NEG_INFTY, rhs.upper_));
}

Interval Interval::filter_gt(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  int lb = (rhs.lower_ == INFTY)     ? INFTY
         : (rhs.lower_ == NEG_INFTY) ? NEG_INFTY
                                      : rhs.lower_ + 1;
  return meet(Interval(lb, INFTY));
}

Interval Interval::filter_ge(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  return meet(Interval(rhs.lower_, INFTY));
}

Interval Interval::filter_eq(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  return meet(rhs);
}

Interval Interval::filter_ne(const Interval &rhs) const {
  if (is_bottom_ || rhs.is_bottom_)
    return bottom();
  return *this; // sound fallback
}

Interval operator+(const Interval &a, const Interval &b) { return a.add(b); }
Interval operator-(const Interval &a, const Interval &b) { return a.sub(b); }
Interval operator*(const Interval &a, const Interval &b) { return a.mul(b); }
Interval operator/(const Interval &a, const Interval &b) { return a.div(b); }
Interval operator-(const Interval &a) { return a.negate(); }

std::ostream &operator<<(std::ostream &os, const Interval &i) {
  return os << i.to_string();
}
