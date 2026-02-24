#include "ast_printer.h"

void ASTPrinter::print_indent() {
  for (int i = 0; i < indent_level; ++i) {
    out << "  ";
  }
}

void ASTPrinter::indent() { indent_level++; }
void ASTPrinter::dedent() { indent_level--; }

ASTPrinter::ASTPrinter(std::ostream &output) : indent_level(0), out(output) {}

void ASTPrinter::visit(VarExpr &node) { out << "Var(" << node.name << ")"; }

void ASTPrinter::visit(ConstExpr &node) {
  out << "Const(" << node.value << ")";
}

void ASTPrinter::visit(IntervalExpr &node) {
  out << "Interval[" << node.lower << "," << node.upper << "]";
}

void ASTPrinter::visit(NegExpr &node) {
  out << "Neg(";
  node.operand->accept(*this);
  out << ")";
}

void ASTPrinter::visit(BinaryExpr &node) {
  out << "BinOp(" << BinaryExpr::opToString(node.op) << ", ";
  node.left->accept(*this);
  out << ", ";
  node.right->accept(*this);
  out << ")";
}

void ASTPrinter::visit(CompCond &node) {
  out << "Comp(" << CompCond::opToString(node.op) << ", ";
  node.left->accept(*this);
  out << ", ";
  node.right->accept(*this);
  out << ")";
}

void ASTPrinter::visit(NotCond &node) {
  out << "Not(";
  node.operand->accept(*this);
  out << ")";
}

void ASTPrinter::visit(AndCond &node) {
  out << "And(";
  node.left->accept(*this);
  out << ", ";
  node.right->accept(*this);
  out << ")";
}

void ASTPrinter::visit(OrCond &node) {
  out << "Or(";
  node.left->accept(*this);
  out << ", ";
  node.right->accept(*this);
  out << ")";
}

void ASTPrinter::visit(SkipStmt & /*node*/) {
  print_indent();
  out << "Skip\n";
}

void ASTPrinter::visit(AssignStmt &node) {
  print_indent();
  out << "Assign(" << node.var << " := ";
  node.expr->accept(*this);
  out << ")\n";
}

void ASTPrinter::visit(SeqStmt &node) {
  print_indent();
  out << "Seq(\n";
  indent();
  node.first->accept(*this);
  node.second->accept(*this);
  dedent();
  print_indent();
  out << ")\n";
}

void ASTPrinter::visit(IfStmt &node) {
  print_indent();
  out << "If(";
  node.condition->accept(*this);
  out << ")\n";

  indent();
  print_indent();
  out << "THEN:\n";
  indent();
  node.thenBranch->accept(*this);
  dedent();

  print_indent();
  out << "ELSE:\n";
  indent();
  node.elseBranch->accept(*this);
  dedent();
  dedent();
}

void ASTPrinter::visit(WhileStmt &node) {
  print_indent();
  out << "While(";
  node.condition->accept(*this);
  out << ")\n";

  indent();
  print_indent();
  out << "DO:\n";
  indent();
  node.body->accept(*this);
  dedent();
  dedent();
}

void ASTPrinter::visit(AssertStmt &node) {
  print_indent();
  out << "Assert(";
  node.condition->accept(*this);
  out << ")\n";
}

void ASTPrinter::visit(Program &node) {
  out << "=== PROGRAM AST ===\n";
  node.body->accept(*this);
  out << "===================\n";
}
