#ifndef CFG_H
#define CFG_H

#include "abstract_state.h"
#include "ast.h"
#include <memory>
#include <set>
#include <vector>

// Forward declaration
class CFGBuilder;

// ========================================================================
// CFG COMMAND (Arc Label)
// ========================================================================

enum class CommandType {
  SKIP,
  ASSIGN,
  ASSUME, // Guard (condition assumed true)
  ASSERT  // Assertion check
};

struct Command {
  CommandType type;
  bool assume_true = true; // For ASSUME

  // For ASSIGN
  std::string var;
  Expr *expr = nullptr;

  // For ASSUME/ASSERT
  Cond *condition = nullptr;

  explicit Command(CommandType t);

  static Command skip();
  static Command assign(const std::string &v, Expr *e);
  static Command assume(Cond *c, bool assume_true = true);
  static Command assert_cmd(Cond *c);

  std::string to_string() const;
};

// ========================================================================
// CFG ARC
// ========================================================================

struct CFGArc {
  int source;
  int target;
  Command command;

  CFGArc(int s, int t, const Command &c);
};

// ========================================================================
// CONTROL FLOW GRAPH
// ========================================================================

class CFG {
private:
  std::vector<CFGArc> arcs_;
  int entry_;
  int exit_;
  int num_nodes_;
  std::vector<std::string> variables_;

public:
  CFG(int entry, int exit, int num_nodes, const std::vector<CFGArc> &arcs,
      const std::vector<std::string> &vars);

  int entry() const;
  int exit() const;
  int num_nodes() const;
  const std::vector<CFGArc> &arcs() const;
  const std::vector<std::string> &variables() const;

  std::vector<int> successors(int node) const;
  std::vector<int> predecessors(int node) const;
  std::vector<CFGArc> incoming_arcs(int node) const;
  std::set<int> find_loop_heads() const;

  void print(std::ostream &os) const;
};

// ========================================================================
// CFG BUILDER (Visitor)
// ========================================================================

class CFGBuilder : public ASTVisitor {
private:
  std::vector<CFGArc> arcs_;
  int next_label_;
  std::set<std::string> variables_;

  int entry_;
  int exit_;

public:
  CFGBuilder();

  int new_label();

  int entry() const;
  int exit() const;

  std::unique_ptr<CFG> build(Program *program);

  // Statements
  void visit(SkipStmt &node) override;
  void visit(AssignStmt &node) override;
  void visit(SeqStmt &node) override;
  void visit(IfStmt &node) override;
  void visit(WhileStmt &node) override;
  void visit(AssertStmt &node) override;
  void visit(Program &node) override;

  // Expressions and conditions (not needed for CFG)
  void visit(VarExpr &node) override;
  void visit(ConstExpr &node) override;
  void visit(IntervalExpr &node) override;
  void visit(NegExpr &node) override;
  void visit(BinaryExpr &node) override;
  void visit(CompCond &node) override;
  void visit(NotCond &node) override;
  void visit(AndCond &node) override;
  void visit(OrCond &node) override;
};

#endif // CFG_H
