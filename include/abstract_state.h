#ifndef ABSTRACT_STATE_H
#define ABSTRACT_STATE_H

#include "ast.h"
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

template <typename B> class AbstractState {
private:
  std::map<std::string, B> env_;
  bool is_bottom_;

public:
  // constructors

  AbstractState() : is_bottom_(true) {}

  explicit AbstractState(const std::map<std::string, B> &env)
      : env_(env), is_bottom_(false) {}

  static AbstractState top(const std::vector<std::string> &vars) {
    std::map<std::string, B> env;
    for (const auto &var : vars) {
      env[var] = B::top();
    }
    return AbstractState(env);
  }

  static AbstractState bottom() {
    AbstractState s;
    s.is_bottom_ = true;
    return s;
  }

  // accessors

  bool is_bottom() const { return is_bottom_; }

  B get(const std::string &var) const {
    if (is_bottom_)
      return B::bottom();
    auto it = env_.find(var);
    if (it != env_.end())
      return it->second;
    return B::top();
  }

  void set(const std::string &var, const B &val) {
    if (is_bottom_)
      return;
    env_[var] = val;
    if (val.is_bottom())
      is_bottom_ = true;
  }

  std::vector<std::string> variables() const {
    std::vector<std::string> vars;
    for (const auto &pair : env_)
      vars.push_back(pair.first);
    return vars;
  }

  const std::map<std::string, B> &environment() const { return env_; }

  // lattice operations

  bool is_less_or_equal(const AbstractState &other) const {
    if (is_bottom_)
      return true;
    if (other.is_bottom_)
      return false;
    for (const auto &[var, val] : env_) {
      if (!val.is_less_or_equal(other.get(var)))
        return false;
    }
    return true;
  }

  AbstractState join(const AbstractState &other) const {
    if (is_bottom_)
      return other;
    if (other.is_bottom_)
      return *this;
    std::map<std::string, B> new_env;
    for (const auto &[var, val] : env_)
      new_env[var] = val.join(other.get(var));
    for (const auto &[var, val] : other.env_) {
      if (new_env.find(var) == new_env.end())
        new_env[var] = val.join(get(var));
    }
    return AbstractState(new_env);
  }

  AbstractState meet(const AbstractState &other) const {
    if (is_bottom_ || other.is_bottom_)
      return bottom();
    std::map<std::string, B> new_env;
    for (const auto &[var, val] : env_) {
      B result = val.meet(other.get(var));
      if (result.is_bottom())
        return bottom();
      new_env[var] = result;
    }
    for (const auto &[var, val] : other.env_) {
      if (new_env.find(var) == new_env.end()) {
        B result = val.meet(get(var));
        if (result.is_bottom())
          return bottom();
        new_env[var] = result;
      }
    }
    return AbstractState(new_env);
  }

  AbstractState widen(const AbstractState &other) const {
    if (is_bottom_)
      return other;
    if (other.is_bottom_)
      return *this;
    std::map<std::string, B> new_env;
    for (const auto &[var, val] : env_)
      new_env[var] = val.widen(other.get(var));
    for (const auto &[var, val] : other.env_) {
      if (new_env.find(var) == new_env.end())
        new_env[var] = get(var).widen(val);
    }
    return AbstractState(new_env);
  }

  AbstractState narrow(const AbstractState &other) const {
    if (is_bottom_)
      return bottom();
    if (other.is_bottom_)
      return *this;
    std::map<std::string, B> new_env;
    for (const auto &[var, val] : env_)
      new_env[var] = val.narrow(other.get(var));
    return AbstractState(new_env);
  }

  // FORWARD SEMANTICS: EXPRESSION EVALUATION

  B eval(Expr *expr) const {
    if (is_bottom_)
      return B::bottom();

    if (auto *var_expr = dynamic_cast<VarExpr *>(expr)) {
      return get(var_expr->name);
    } else if (auto *const_expr = dynamic_cast<ConstExpr *>(expr)) {
      return B::constant(const_expr->value);
    } else if (auto *interval_expr = dynamic_cast<IntervalExpr *>(expr)) {
      return B::range(interval_expr->lower, interval_expr->upper);
    } else if (auto *neg_expr = dynamic_cast<NegExpr *>(expr)) {
      return eval(neg_expr->operand.get()).negate();
    } else if (auto *bin_expr = dynamic_cast<BinaryExpr *>(expr)) {
      B left = eval(bin_expr->left.get());
      B right = eval(bin_expr->right.get());
      switch (bin_expr->op) {
      case BinaryExpr::Op::ADD:
        return left.add(right);
      case BinaryExpr::Op::SUB:
        return left.sub(right);
      case BinaryExpr::Op::MUL:
        return left.mul(right);
      case BinaryExpr::Op::DIV:
        return left.div(right);
      default:
        return B::top();
      }
    }
    return B::top();
  }

  // BACKWARD SEMANTICS: CONDITION FILTERING

  AbstractState filter(Cond *cond, bool assume_true = true) const {
    if (is_bottom_)
      return *this;

    if (auto *comp = dynamic_cast<CompCond *>(cond)) {
      return filter_comparison(comp, assume_true);
    } else if (auto *not_cond = dynamic_cast<NotCond *>(cond)) {
      return filter(not_cond->operand.get(), !assume_true);
    } else if (auto *and_cond = dynamic_cast<AndCond *>(cond)) {
      if (assume_true) {
        return filter(and_cond->left.get(), true)
            .filter(and_cond->right.get(), true);
      } else {
        return *this;
      }
    } else if (auto *or_cond = dynamic_cast<OrCond *>(cond)) {
      if (assume_true) {
        return *this;
      } else {
        return filter(or_cond->left.get(), false)
            .filter(or_cond->right.get(), false);
      }
    }
    return *this;
  }

  // transfer functions

  AbstractState assign(const std::string &var, Expr *expr) const {
    if (is_bottom_)
      return *this;
    AbstractState result = *this;
    B value = eval(expr);
    result.set(var, value);
    return result;
  }

  // utility

  std::string to_string() const {
    if (is_bottom_)
      return "⊥";
    if (env_.empty())
      return "{ }";
    std::string result = "{ ";
    bool first = true;
    for (const auto &[var, val] : env_) {
      if (!first)
        result += ", ";
      result += var + " ∈ " + val.to_string();
      first = false;
    }
    result += " }";
    return result;
  }

  bool equals(const AbstractState &other) const {
    return is_less_or_equal(other) && other.is_less_or_equal(*this);
  }

private:
  AbstractState filter_comparison(CompCond *comp, bool assume_true) const {
    if (is_bottom())
      return *this;

    AbstractState result = *this;
    CompCond::Op op = assume_true ? comp->op : negate_op(comp->op);

    Expr *lhs = comp->left.get();
    Expr *rhs = comp->right.get();

    // Step 1: forward bottom-up evaluation
    B lhs_val = eval(lhs);
    B rhs_val = eval(rhs);

    // Step 2: compute filtered intervals using domain-generic filter methods
    B lhs_target;
    B rhs_target;
    switch (op) {
    case CompCond::Op::CMP_LT:
      lhs_target = lhs_val.filter_lt(rhs_val);
      rhs_target = rhs_val.filter_gt(lhs_val);
      break;
    case CompCond::Op::CMP_LE:
      lhs_target = lhs_val.filter_le(rhs_val);
      rhs_target = rhs_val.filter_ge(lhs_val);
      break;
    case CompCond::Op::CMP_GT:
      lhs_target = lhs_val.filter_gt(rhs_val);
      rhs_target = rhs_val.filter_lt(lhs_val);
      break;
    case CompCond::Op::CMP_GE:
      lhs_target = lhs_val.filter_ge(rhs_val);
      rhs_target = rhs_val.filter_le(lhs_val);
      break;
    case CompCond::Op::CMP_EQ:
      lhs_target = lhs_val.filter_eq(rhs_val);
      rhs_target = rhs_val.filter_eq(lhs_val);
      break;
    case CompCond::Op::CMP_NE:
      lhs_target = lhs_val.filter_ne(rhs_val);
      rhs_target = rhs_val.filter_ne(lhs_val);
      break;
    default:
      return result;
    }

    if (lhs_target.is_bottom() || rhs_target.is_bottom())
      return AbstractState::bottom();

    // Step 3: backward propagation — refine variables
    refineExprNode(lhs, lhs_target, result);
    refineExprNode(rhs, rhs_target, result);

    return result;
  }

  static CompCond::Op negate_op(CompCond::Op op) {
    switch (op) {
    case CompCond::Op::CMP_LT:
      return CompCond::Op::CMP_GE;
    case CompCond::Op::CMP_LE:
      return CompCond::Op::CMP_GT;
    case CompCond::Op::CMP_EQ:
      return CompCond::Op::CMP_NE;
    case CompCond::Op::CMP_NE:
      return CompCond::Op::CMP_EQ;
    case CompCond::Op::CMP_GT:
      return CompCond::Op::CMP_LE;
    case CompCond::Op::CMP_GE:
      return CompCond::Op::CMP_LT;
    default:
      return op;
    }
  }

  void refineExprNode(Expr *expr, B target, AbstractState &result) const {
    if (result.is_bottom())
      return;
    if (target.is_bottom()) {
      result = AbstractState::bottom();
      return;
    }

    if (auto *var = dynamic_cast<VarExpr *>(expr)) {
      B refined = result.get(var->name).meet(target);
      result.set(var->name, refined);
      if (refined.is_bottom())
        result = AbstractState::bottom();
      return;
    }

    if (auto *c = dynamic_cast<ConstExpr *>(expr)) {
      B cv = B::constant(c->value);
      if (cv.meet(target).is_bottom())
        result = AbstractState::bottom();
      return;
    }

    if (auto *iv = dynamic_cast<IntervalExpr *>(expr)) {
      B cv = B::range(iv->lower, iv->upper);
      if (cv.meet(target).is_bottom())
        result = AbstractState::bottom();
      return;
    }

    if (auto *neg = dynamic_cast<NegExpr *>(expr)) {
      refineExprNode(neg->operand.get(), target.negate(), result);
      return;
    }

    if (auto *bin = dynamic_cast<BinaryExpr *>(expr)) {
      B left_val = eval(bin->left.get());
      B right_val = eval(bin->right.get());

      switch (bin->op) {
      case BinaryExpr::Op::ADD:
        refineExprNode(bin->left.get(), target.sub(right_val), result);
        refineExprNode(bin->right.get(), target.sub(left_val), result);
        break;
      case BinaryExpr::Op::SUB:
        refineExprNode(bin->left.get(), target.add(right_val), result);
        refineExprNode(bin->right.get(), left_val.sub(target), result);
        break;
      case BinaryExpr::Op::MUL:
        if (!right_val.contains(0))
          refineExprNode(bin->left.get(), target.div(right_val), result);
        if (!left_val.contains(0))
          refineExprNode(bin->right.get(), target.div(left_val), result);
        break;
      case BinaryExpr::Op::DIV:
        refineExprNode(bin->left.get(), target.mul(right_val), result);
        break;
      }
      return;
    }
    // sound fallback — do nothing
  }
};

template <typename B>
std::ostream &operator<<(std::ostream &os, const AbstractState<B> &s) {
  return os << s.to_string();
}

#endif // ABSTRACT_STATE_H
