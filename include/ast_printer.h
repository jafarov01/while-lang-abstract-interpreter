#ifndef AST_PRINTER_H
#define AST_PRINTER_H

#include "ast.h"
#include <iostream>
#include <string>

class ASTPrinter : public ASTVisitor {
private:
  int indent_level;
  std::ostream &out;

  void print_indent();
  void indent();
  void dedent();

public:
  explicit ASTPrinter(std::ostream &output = std::cout);

  // Expressions
  void visit(VarExpr &node) override;
  void visit(ConstExpr &node) override;
  void visit(IntervalExpr &node) override;
  void visit(NegExpr &node) override;
  void visit(BinaryExpr &node) override;

  // Conditions
  void visit(CompCond &node) override;
  void visit(NotCond &node) override;
  void visit(AndCond &node) override;
  void visit(OrCond &node) override;

  // Statements
  void visit(SkipStmt &node) override;
  void visit(AssignStmt &node) override;
  void visit(SeqStmt &node) override;
  void visit(IfStmt &node) override;
  void visit(WhileStmt &node) override;
  void visit(AssertStmt &node) override;
  void visit(Program &node) override;
};

#endif // AST_PRINTER_H
