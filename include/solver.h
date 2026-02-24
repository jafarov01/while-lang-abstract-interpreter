#ifndef SOLVER_H
#define SOLVER_H

#include "abstract_state.h"
#include "cfg.h"
#include "interval.h"
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <set>

struct SolverConfig {
  bool use_widening = true;
  bool use_narrowing = false;
  int narrowing_iterations = 3;
  bool verbose = false;
  bool trace_iterations = false;
};

class FixpointSolver {
private:
  const CFG &cfg_;
  SolverConfig config_;

  // Abstract invariants at each program point
  std::map<int, AbstractState> invariants_;

  // Widening points (loop heads)
  std::set<int> widening_points_;

  // Statistics
  int num_iterations_;
  int num_widenings_;

  // Initial state for entry node
  AbstractState initial_state_;

public:
  FixpointSolver(const CFG &cfg, const SolverConfig &config = SolverConfig());

  // ========================================================================
  // MAIN SOLVE METHOD
  // ========================================================================

  void solve(const AbstractState &initial_state);

private:
  // ========================================================================
  // ASCENDING ITERATIONS (with widening)
  // ========================================================================

  void ascending_iterations();

  // ========================================================================
  // DESCENDING ITERATIONS (narrowing)
  // ========================================================================

  void descending_iterations();

  // ========================================================================
  // TRANSFER FUNCTIONS
  // ========================================================================

  AbstractState compute_node_value(int node,
                                   const AbstractState &initial_state);

  AbstractState transfer(const AbstractState &state, const Command &cmd);

public:
  // ========================================================================
  // RESULTS ACCESS
  // ========================================================================

  AbstractState get_invariant(int node) const;
  const std::map<int, AbstractState> &all_invariants() const;

  void print_results(std::ostream &os = std::cout) const;

  // ========================================================================
  // ASSERTION VERIFICATION
  // ========================================================================

  void verify_assertions(const std::vector<CFGArc> &assertions) const;

  // ========================================================================
  // DIVISION BY ZERO DETECTION
  // ========================================================================

  void check_division_by_zero() const;
};

#endif // SOLVER_H
