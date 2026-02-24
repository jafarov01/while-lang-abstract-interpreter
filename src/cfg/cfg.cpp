#include "cfg.h"

// ========================================================================
// COMMAND
// ========================================================================

Command::Command(CommandType t) : type(t) {}

Command Command::skip() { return Command(CommandType::SKIP); }

Command Command::assign(const std::string &v, Expr *e) {
  Command cmd(CommandType::ASSIGN);
  cmd.var = v;
  cmd.expr = e;
  return cmd;
}

Command Command::assume(Cond *c, bool assume_true) {
  Command cmd(CommandType::ASSUME);
  cmd.condition = c;
  cmd.assume_true = assume_true;
  return cmd;
}

Command Command::assert_cmd(Cond *c) {
  Command cmd(CommandType::ASSERT);
  cmd.condition = c;
  return cmd;
}

std::string Command::to_string() const {
  switch (type) {
  case CommandType::SKIP:
    return "skip";
  case CommandType::ASSIGN:
    return var + " := <expr>";
  case CommandType::ASSUME:
    return std::string("assume(") + (assume_true ? "" : "!") + "<cond>)";
  case CommandType::ASSERT:
    return "assert(<cond>)";
  default:
    return "?";
  }
}

// ========================================================================
// CFG ARC
// ========================================================================

CFGArc::CFGArc(int s, int t, const Command &c)
    : source(s), target(t), command(c) {}

// ========================================================================
// CONTROL FLOW GRAPH
// ========================================================================

CFG::CFG(int entry, int exit, int num_nodes, const std::vector<CFGArc> &arcs,
         const std::vector<std::string> &vars)
    : arcs_(arcs), entry_(entry), exit_(exit), num_nodes_(num_nodes),
      variables_(vars) {}

int CFG::entry() const { return entry_; }
int CFG::exit() const { return exit_; }
int CFG::num_nodes() const { return num_nodes_; }
const std::vector<CFGArc> &CFG::arcs() const { return arcs_; }
const std::vector<std::string> &CFG::variables() const { return variables_; }

std::vector<int> CFG::successors(int node) const {
  std::vector<int> succs;
  for (const auto &arc : arcs_) {
    if (arc.source == node) {
      succs.push_back(arc.target);
    }
  }
  return succs;
}

std::vector<int> CFG::predecessors(int node) const {
  std::vector<int> preds;
  for (const auto &arc : arcs_) {
    if (arc.target == node) {
      preds.push_back(arc.source);
    }
  }
  return preds;
}

std::vector<CFGArc> CFG::incoming_arcs(int node) const {
  std::vector<CFGArc> result;
  for (const auto &arc : arcs_) {
    if (arc.target == node) {
      result.push_back(arc);
    }
  }
  return result;
}

std::set<int> CFG::find_loop_heads() const {
  std::set<int> loop_heads;
  for (int i = 0; i < num_nodes_; ++i) {
    for (int pred : predecessors(i)) {
      if (pred >= i) {
        loop_heads.insert(i);
      }
    }
  }
  return loop_heads;
}

void CFG::print(std::ostream &os) const {
  os << "CFG:\n";
  os << "  Entry: " << entry_ << "\n";
  os << "  Exit: " << exit_ << "\n";
  os << "  Nodes: " << num_nodes_ << "\n";
  os << "  Variables: ";
  for (const auto &var : variables_) {
    os << var << " ";
  }
  os << "\n\n";

  os << "Arcs:\n";
  for (const auto &arc : arcs_) {
    os << "  " << arc.source << " --[" << arc.command.to_string() << "]--> "
       << arc.target << "\n";
  }
}

// ========================================================================
// CFG BUILDER
// ========================================================================

CFGBuilder::CFGBuilder() : next_label_(0), entry_(0), exit_(0) {}

int CFGBuilder::new_label() { return next_label_++; }

int CFGBuilder::entry() const { return entry_; }
int CFGBuilder::exit() const { return exit_; }

std::unique_ptr<CFG> CFGBuilder::build(Program *program) {
  program->body->accept(*this);
  std::vector<std::string> var_list(variables_.begin(), variables_.end());
  return std::make_unique<CFG>(entry_, exit_, next_label_, arcs_, var_list);
}

void CFGBuilder::visit(SkipStmt &node) {
  (void)node;
  entry_ = new_label();
  exit_ = new_label();
  arcs_.push_back(CFGArc(entry_, exit_, Command::skip()));
}

void CFGBuilder::visit(AssignStmt &node) {
  entry_ = new_label();
  exit_ = new_label();
  arcs_.push_back(
      CFGArc(entry_, exit_, Command::assign(node.var, node.expr.get())));
  variables_.insert(node.var);
}

void CFGBuilder::visit(SeqStmt &node) {
  node.first->accept(*this);
  int first_entry = entry_;
  int first_exit = exit_;

  node.second->accept(*this);
  int second_entry = entry_;
  int second_exit = exit_;

  arcs_.push_back(CFGArc(first_exit, second_entry, Command::skip()));

  entry_ = first_entry;
  exit_ = second_exit;
}

void CFGBuilder::visit(IfStmt &node) {
  int if_entry = new_label();
  int if_exit = new_label();

  node.thenBranch->accept(*this);
  int then_entry = entry_;
  int then_exit = exit_;

  node.elseBranch->accept(*this);
  int else_entry = entry_;
  int else_exit = exit_;

  arcs_.push_back(
      CFGArc(if_entry, then_entry, Command::assume(node.condition.get())));
  arcs_.push_back(CFGArc(if_entry, else_entry,
                         Command::assume(node.condition.get(), false)));
  arcs_.push_back(CFGArc(then_exit, if_exit, Command::skip()));
  arcs_.push_back(CFGArc(else_exit, if_exit, Command::skip()));

  entry_ = if_entry;
  exit_ = if_exit;
}

void CFGBuilder::visit(WhileStmt &node) {
  int loop_entry = new_label();
  int loop_exit = new_label();

  node.body->accept(*this);
  int body_entry = entry_;
  int body_exit = exit_;

  arcs_.push_back(
      CFGArc(loop_entry, body_entry, Command::assume(node.condition.get())));
  arcs_.push_back(CFGArc(body_exit, loop_entry, Command::skip()));
  arcs_.push_back(CFGArc(loop_entry, loop_exit,
                         Command::assume(node.condition.get(), false)));

  entry_ = loop_entry;
  exit_ = loop_exit;
}

void CFGBuilder::visit(AssertStmt &node) {
  entry_ = new_label();
  exit_ = new_label();
  arcs_.push_back(
      CFGArc(entry_, exit_, Command::assert_cmd(node.condition.get())));
}

void CFGBuilder::visit(Program &node) { node.body->accept(*this); }

void CFGBuilder::visit(VarExpr &node) { (void)node; }
void CFGBuilder::visit(ConstExpr &node) { (void)node; }
void CFGBuilder::visit(IntervalExpr &node) { (void)node; }
void CFGBuilder::visit(NegExpr &node) { (void)node; }
void CFGBuilder::visit(BinaryExpr &node) { (void)node; }
void CFGBuilder::visit(CompCond &node) { (void)node; }
void CFGBuilder::visit(NotCond &node) { (void)node; }
void CFGBuilder::visit(AndCond &node) { (void)node; }
void CFGBuilder::visit(OrCond &node) { (void)node; }
