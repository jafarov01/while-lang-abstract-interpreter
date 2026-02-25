#include "abstract_state.h"

AbstractState::AbstractState() : is_bottom_(true) {}

AbstractState::AbstractState(const std::map<std::string, Interval> &env)
    : env_(env), is_bottom_(false) {}

AbstractState AbstractState::top(const std::vector<std::string> &vars) {
  std::map<std::string, Interval> env;
  for (const auto &var : vars) {
    env[var] = Interval::top();
  }
  return AbstractState(env);
}

AbstractState AbstractState::bottom() {
  AbstractState s;
  s.is_bottom_ = true;
  return s;
}

bool AbstractState::is_bottom() const { return is_bottom_; }

Interval AbstractState::get(const std::string &var) const {
  if (is_bottom_)
    return Interval::bottom();

  auto it = env_.find(var);
  if (it != env_.end()) {
    return it->second;
  }
  return Interval::top();
}

void AbstractState::set(const std::string &var, const Interval &val) {
  if (is_bottom_)
    return;
  env_[var] = val;

  if (val.is_bottom()) {
    is_bottom_ = true;
  }
}

std::vector<std::string> AbstractState::variables() const {
  std::vector<std::string> vars;
  for (const auto &pair : env_) {
    vars.push_back(pair.first);
  }
  return vars;
}

const std::map<std::string, Interval> &AbstractState::environment() const {
  return env_;
}

bool AbstractState::is_less_or_equal(const AbstractState &other) const {
  if (is_bottom_)
    return true;
  if (other.is_bottom_)
    return false;

  for (const auto &[var, interval] : env_) {
    if (!interval.is_less_or_equal(other.get(var))) {
      return false;
    }
  }

  return true;
}

AbstractState AbstractState::join(const AbstractState &other) const {
  if (is_bottom_)
    return other;
  if (other.is_bottom_)
    return *this;

  std::map<std::string, Interval> new_env;

  for (const auto &[var, interval] : env_) {
    new_env[var] = interval.join(other.get(var));
  }

  // Handle variables only in 'other'
  for (const auto &[var, interval] : other.env_) {
    if (new_env.find(var) == new_env.end()) {
      new_env[var] = interval.join(get(var));
    }
  }

  return AbstractState(new_env);
}

AbstractState AbstractState::meet(const AbstractState &other) const {
  if (is_bottom_ || other.is_bottom_)
    return bottom();

  std::map<std::string, Interval> new_env;

  for (const auto &[var, interval] : env_) {
    Interval result = interval.meet(other.get(var));
    if (result.is_bottom()) {
      return bottom();
    }
    new_env[var] = result;
  }

  // Handle variables only in 'other'
  for (const auto &[var, interval] : other.env_) {
    if (new_env.find(var) == new_env.end()) {
      Interval result = interval.meet(get(var));
      if (result.is_bottom()) {
        return bottom();
      }
      new_env[var] = result;
    }
  }

  return AbstractState(new_env);
}

AbstractState AbstractState::widen(const AbstractState &other) const {
  if (is_bottom_)
    return other;
  if (other.is_bottom_)
    return *this;

  std::map<std::string, Interval> new_env;

  for (const auto &[var, interval] : env_) {
    new_env[var] = interval.widen(other.get(var));
  }

  // Handle variables only in 'other'
  for (const auto &[var, interval] : other.env_) {
    if (new_env.find(var) == new_env.end()) {
      new_env[var] = get(var).widen(interval);
    }
  }

  return AbstractState(new_env);
}

AbstractState AbstractState::narrow(const AbstractState &other) const {
  if (is_bottom_)
    return bottom();
  if (other.is_bottom_)
    return *this;

  std::map<std::string, Interval> new_env;

  for (const auto &[var, interval] : env_) {
    new_env[var] = interval.narrow(other.get(var));
  }

  return AbstractState(new_env);
}

Interval AbstractState::eval(Expr *expr) const {
  if (is_bottom_)
    return Interval::bottom();

  if (auto *var_expr = dynamic_cast<VarExpr *>(expr)) {
    return get(var_expr->name);
  } else if (auto *const_expr = dynamic_cast<ConstExpr *>(expr)) {
    return Interval::constant(const_expr->value);
  } else if (auto *interval_expr = dynamic_cast<IntervalExpr *>(expr)) {
    return Interval(interval_expr->lower, interval_expr->upper);
  } else if (auto *neg_expr = dynamic_cast<NegExpr *>(expr)) {
    return eval(neg_expr->operand.get()).negate();
  } else if (auto *bin_expr = dynamic_cast<BinaryExpr *>(expr)) {
    Interval left = eval(bin_expr->left.get());
    Interval right = eval(bin_expr->right.get());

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
      return Interval::top();
    }
  }

  return Interval::top();
}

AbstractState AbstractState::filter(Cond *cond, bool assume_true) const {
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

AbstractState AbstractState::filter_comparison(CompCond *comp,
                                               bool assume_true) const {
  AbstractState result = *this;

  VarExpr *var_expr = dynamic_cast<VarExpr *>(comp->left.get());
  Interval right_val = eval(comp->right.get());

  if (!var_expr || !right_val.is_constant()) {
    return result;
  }

  std::string var = var_expr->name;
  int c = right_val.lower();
  Interval current = result.get(var);
  Interval refined;

  CompCond::Op op = assume_true ? comp->op : negate_op(comp->op);

  switch (op) {
  case CompCond::Op::CMP_LT:
    refined = current.filter_less_than(c);
    break;
  case CompCond::Op::CMP_LE:
    refined = current.filter_less_or_equal(c);
    break;
  case CompCond::Op::CMP_EQ:
    refined = current.filter_equal(c);
    break;
  case CompCond::Op::CMP_NE:
    refined = current.filter_not_equal(c);
    break;
  case CompCond::Op::CMP_GT:
    refined = current.filter_greater_than(c);
    break;
  case CompCond::Op::CMP_GE:
    refined = current.filter_greater_or_equal(c);
    break;
  default:
    refined = current;
  }

  result.set(var, refined);
  return result;
}

CompCond::Op AbstractState::negate_op(CompCond::Op op) {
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

AbstractState AbstractState::assign(const std::string &var, Expr *expr) const {
  if (is_bottom_)
    return *this;

  AbstractState result = *this;
  Interval value = eval(expr);
  result.set(var, value);

  return result;
}

std::string AbstractState::to_string() const {
  if (is_bottom_)
    return "⊥";

  if (env_.empty())
    return "{ }";

  std::string result = "{ ";
  bool first = true;
  for (const auto &[var, interval] : env_) {
    if (!first)
      result += ", ";
    result += var + " ∈ " + interval.to_string();
    first = false;
  }
  result += " }";
  return result;
}

bool AbstractState::equals(const AbstractState &other) const {
  return is_less_or_equal(other) && other.is_less_or_equal(*this);
}

std::ostream &operator<<(std::ostream &os, const AbstractState &s) {
  return os << s.to_string();
}
