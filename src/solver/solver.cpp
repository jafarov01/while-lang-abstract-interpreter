#include "solver.h"

FixpointSolver::FixpointSolver(const CFG &cfg, const SolverConfig &config)
    : cfg_(cfg), config_(config), num_iterations_(0), num_widenings_(0) {
  widening_points_ = cfg_.find_loop_heads();

  if (config_.verbose) {
    std::cout << "Widening points: ";
    for (int wp : widening_points_) {
      std::cout << wp << " ";
    }
    std::cout << "\n";
  }
}

void FixpointSolver::solve(const AbstractState &initial_state) {
  initial_state_ = initial_state;
  if (config_.verbose) {
    std::cout << "\n=== STARTING FIXPOINT COMPUTATION ===\n";
    std::cout << "Initial state: " << initial_state_ << "\n\n";
  }

  ascending_iterations();

  if (config_.verbose) {
    std::cout << "\n=== ASCENDING PHASE COMPLETE ===\n";
    std::cout << "Iterations: " << num_iterations_ << "\n";
    std::cout << "Widenings: " << num_widenings_ << "\n\n";
  }

  if (config_.use_narrowing) {
    descending_iterations();

    if (config_.verbose) {
      std::cout << "\n=== NARROWING PHASE COMPLETE ===\n\n";
    }
  }

  if (config_.verbose) {
    std::cout << "=== FIXPOINT REACHED ===\n";
    print_results();
  }
}

void FixpointSolver::ascending_iterations() {
  for (int i = 0; i < cfg_.num_nodes(); ++i) {
    invariants_[i] = AbstractState::bottom();
  }

  std::queue<int> worklist;
  std::set<int> in_worklist;

  worklist.push(cfg_.entry());
  in_worklist.insert(cfg_.entry());

  num_iterations_ = 0;

  while (!worklist.empty()) {
    int node = worklist.front();
    worklist.pop();
    in_worklist.erase(node);

    num_iterations_++;

    if (config_.trace_iterations) {
      std::cout << "Iteration " << num_iterations_ << ": Processing node "
                << node << "\n";
    }

    AbstractState old_value = invariants_[node];
    AbstractState new_value = compute_node_value(node, initial_state_);

    if (config_.use_widening && widening_points_.count(node)) {
      if (!new_value.is_less_or_equal(old_value)) {
        new_value = old_value.widen(new_value);
        num_widenings_++;

        if (config_.trace_iterations) {
          std::cout << "  Applied widening at node " << node << "\n";
          std::cout << "  Old: " << old_value << "\n";
          std::cout << "  New: " << new_value << "\n";
        }
      }
    }

    if (!new_value.equals(old_value)) {
      invariants_[node] = new_value;

      if (config_.trace_iterations) {
        std::cout << "  Value changed: " << new_value << "\n";
      }

      for (int succ : cfg_.successors(node)) {
        if (in_worklist.find(succ) == in_worklist.end()) {
          worklist.push(succ);
          in_worklist.insert(succ);
        }
      }
    }
  }
}

void FixpointSolver::descending_iterations() {
  for (int iter = 0; iter < config_.narrowing_iterations; ++iter) {
    if (config_.verbose) {
      std::cout << "Narrowing iteration " << (iter + 1) << "\n";
    }

    bool changed = false;

    for (int node = 0; node < cfg_.num_nodes(); ++node) {
      AbstractState old_value = invariants_[node];
      AbstractState new_value = compute_node_value(node, initial_state_);

      new_value = old_value.narrow(new_value);

      if (!new_value.equals(old_value)) {
        invariants_[node] = new_value;
        changed = true;
      }
    }

    if (!changed) {
      if (config_.verbose) {
        std::cout << "Narrowing converged after " << (iter + 1)
                  << " iterations\n";
      }
      break;
    }
  }
}

AbstractState
FixpointSolver::compute_node_value(int node,
                                   const AbstractState &initial_state) {
  AbstractState result =
      (node == cfg_.entry()) ? initial_state : AbstractState::bottom();

  for (const auto &arc : cfg_.incoming_arcs(node)) {
    AbstractState pred_state = invariants_[arc.source];
    AbstractState transferred = transfer(pred_state, arc.command);
    result = result.join(transferred);
  }

  return result;
}

AbstractState FixpointSolver::transfer(const AbstractState &state,
                                       const Command &cmd) {
  if (state.is_bottom())
    return state;

  if (config_.trace_iterations) {
    std::cout << "  Transferring " << cmd.to_string() << "...\n";
  }

  switch (cmd.type) {
  case CommandType::SKIP:
    return state;

  case CommandType::ASSIGN:
    return state.assign(cmd.var, cmd.expr);

  case CommandType::ASSUME:
    if (!cmd.condition) {
      std::cerr << "Error: Null condition in ASSUME command\n";
      return state;
    }
    return state.filter(cmd.condition, cmd.assume_true);

  case CommandType::ASSERT:
    if (!cmd.condition) {
      std::cerr << "Error: Null condition in ASSERT command\n";
      return state;
    }

    {
      AbstractState filtered = state.filter(cmd.condition, false);
      if (!filtered.is_bottom()) {
        std::cout << "\n⚠️  WARNING: Assertion may fail!\n";
        std::cout << "   State where assertion fails: " << filtered << "\n";
      }
    }
    return state;

  default:
    return state;
  }
}

AbstractState FixpointSolver::get_invariant(int node) const {
  auto it = invariants_.find(node);
  if (it != invariants_.end()) {
    return it->second;
  }
  return AbstractState::bottom();
}

const std::map<int, AbstractState> &FixpointSolver::all_invariants() const {
  return invariants_;
}

void FixpointSolver::print_results(std::ostream &os) const {
  os << "\n╔════════════════════════════════════════════════════════╗\n";
  os << "║           ABSTRACT INTERPRETATION RESULTS             ║\n";
  os << "╚════════════════════════════════════════════════════════╝\n\n";

  os << "Statistics:\n";
  os << "  Total iterations: " << num_iterations_ << "\n";
  os << "  Widenings applied: " << num_widenings_ << "\n\n";

  os << "Invariants at each program point:\n";
  os << "─────────────────────────────────────────────────────────\n";

  for (int i = 0; i < cfg_.num_nodes(); ++i) {
    auto it = invariants_.find(i);
    if (it != invariants_.end()) {
      os << "  @" << std::setw(3) << i << ": " << it->second << "\n";
    }
  }

  os << "─────────────────────────────────────────────────────────\n";
}

void FixpointSolver::verify_assertions(
    const std::vector<CFGArc> &assertions) const {
  std::cout << "\n╔════════════════════════════════════════════════════════╗\n";
  std::cout << "║              ASSERTION VERIFICATION                    ║\n";
  std::cout << "╚════════════════════════════════════════════════════════╝\n\n";

  if (assertions.empty()) {
    std::cout << "No assertions to verify.\n";
    return;
  }

  for (const auto &arc : assertions) {
    if (arc.command.type != CommandType::ASSERT)
      continue;

    AbstractState state = get_invariant(arc.source);

    std::cout << "Assertion at node " << arc.source << ":\n";
    std::cout << "  State: " << state << "\n";

    AbstractState violated = state.filter(arc.command.condition, false);

    if (violated.is_bottom()) {
      std::cout << "  ✓ SAFE: Assertion always holds\n\n";
    } else {
      std::cout << "  ✗ UNSAFE: Assertion may fail\n";
      std::cout << "  Counterexample state: " << violated << "\n\n";
    }
  }
}

void FixpointSolver::check_division_by_zero() const {
  std::cout << "\n╔════════════════════════════════════════════════════════╗\n";
  std::cout << "║           DIVISION BY ZERO ANALYSIS                    ║\n";
  std::cout << "╚════════════════════════════════════════════════════════╝\n\n";

  bool found_error = false;

  for (const auto &arc : cfg_.arcs()) {
    if (arc.command.type != CommandType::ASSIGN)
      continue;

    if (auto *bin_expr = dynamic_cast<BinaryExpr *>(arc.command.expr)) {
      if (bin_expr->op == BinaryExpr::Op::DIV) {
        AbstractState state = get_invariant(arc.source);
        Interval divisor = state.eval(bin_expr->right.get());

        if (divisor.contains(0)) {
          std::cout << "⚠️  Potential division by zero at node " << arc.source
                    << "\n";
          std::cout << "   Expression: " << arc.command.var
                    << " := <expr> / <expr>\n";
          std::cout << "   Divisor range: " << divisor << "\n\n";
          found_error = true;
        }
      }
    }
  }

  if (!found_error) {
    std::cout << "✓ No division by zero detected.\n";
  }
}
