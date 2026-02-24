#ifndef ABSTRACT_STATE_H
#define ABSTRACT_STATE_H

#include "ast.h"
#include "interval.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

class AbstractState {
private:
  std::map<std::string, Interval> env_; // Variable → Interval
  bool is_bottom_;

public:
  // ========================================================================
  // CONSTRUCTORS
  // ========================================================================

  AbstractState();
  explicit AbstractState(const std::map<std::string, Interval> &env);

  static AbstractState top(const std::vector<std::string> &vars);
  static AbstractState bottom();

  // ========================================================================
  // ACCESSORS
  // ========================================================================

  bool is_bottom() const;
  Interval get(const std::string &var) const;
  void set(const std::string &var, const Interval &val);
  std::vector<std::string> variables() const;
  const std::map<std::string, Interval> &environment() const;

  // ========================================================================
  // LATTICE OPERATIONS
  // ========================================================================

  bool leq(const AbstractState &other) const;
  AbstractState join(const AbstractState &other) const;
  AbstractState meet(const AbstractState &other) const;
  AbstractState widen(const AbstractState &other) const;
  AbstractState narrow(const AbstractState &other) const;

  // ========================================================================
  // FORWARD SEMANTICS: EXPRESSION EVALUATION
  // ========================================================================

  Interval eval(Expr *expr) const;

  // ========================================================================
  // BACKWARD SEMANTICS: CONDITION FILTERING
  // ========================================================================

  AbstractState filter(Cond *cond, bool assume_true = true) const;

private:
  AbstractState filter_comparison(CompCond *comp, bool assume_true) const;
  static CompCond::Op negate_op(CompCond::Op op);

public:
  // ========================================================================
  // TRANSFER FUNCTIONS
  // ========================================================================

  AbstractState assign(const std::string &var, Expr *expr) const;

  // ========================================================================
  // UTILITY
  // ========================================================================

  std::string to_string() const;
  bool equals(const AbstractState &other) const;
};

std::ostream &operator<<(std::ostream &os, const AbstractState &s);

#endif // ABSTRACT_STATE_H
