/**
 * AST.H - Abstract Syntax Tree Definitions for While Language
 *
 * Defines all node types for:
 *   - Expressions (arithmetic)
 *   - Conditions (boolean)
 *   - Statements (commands)
 *
 * Based on While language specification from homework.
 */

#ifndef AST_H
#define AST_H

#include <limits>
#include <memory>
#include <string>
#include <vector>

// Forward declarations
class ASTVisitor;

// ============================================================================
// BASE CLASSES
// ============================================================================

/**
 * Base class for all AST nodes
 */
class ASTNode {
public:
  virtual ~ASTNode() = default;
  virtual void accept(ASTVisitor &visitor) = 0;
};

/**
 * Base class for expressions (produce integer values)
 */
class Expr : public ASTNode {
public:
  virtual ~Expr() = default;
};

/**
 * Base class for conditions (produce boolean values)
 */
class Cond : public ASTNode {
public:
  virtual ~Cond() = default;
};

/**
 * Base class for statements (commands)
 */
class Stmt : public ASTNode {
public:
  int label = -1; // CFG node label (assigned during CFG construction)
  virtual ~Stmt() = default;
};

// ============================================================================
// EXPRESSION NODES
// ============================================================================

/**
 * Variable reference: V
 */
class VarExpr : public Expr {
public:
  std::string name;

  explicit VarExpr(const std::string &n) : name(n) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Integer constant: c
 */
class ConstExpr : public Expr {
public:
  int value;

  explicit ConstExpr(int v) : value(v) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Interval constant: [c1, c2]
 * Non-deterministic choice from interval
 */
class IntervalExpr : public Expr {
public:
  int lower;
  int upper;

  IntervalExpr(int l, int u) : lower(l), upper(u) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Unary minus: -expr
 */
class NegExpr : public Expr {
public:
  std::unique_ptr<Expr> operand;

  explicit NegExpr(std::unique_ptr<Expr> op) : operand(std::move(op)) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Binary operation: expr ⊕ expr
 * where ⊕ ∈ {+, -, ×, /}
 */
class BinaryExpr : public Expr {
public:
  enum class Op { ADD, SUB, MUL, DIV };

  Op op;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;

  BinaryExpr(Op o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
      : op(o), left(std::move(l)), right(std::move(r)) {}

  void accept(ASTVisitor &visitor) override;

  static std::string opToString(Op o) {
    switch (o) {
    case Op::ADD:
      return "+";
    case Op::SUB:
      return "-";
    case Op::MUL:
      return "*";
    case Op::DIV:
      return "/";
    default:
      return "?";
    }
  }
};

// ============================================================================
// CONDITION NODES
// ============================================================================

/**
 * Comparison: expr ◁ expr
 * where ◁ ∈ {<, ≤, =, ≠, >, ≥}
 */
class CompCond : public Cond {
public:
  enum class Op { CMP_LT, CMP_LE, CMP_EQ, CMP_NE, CMP_GT, CMP_GE };

  Op op;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;

  CompCond(Op o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
      : op(o), left(std::move(l)), right(std::move(r)) {}

  void accept(ASTVisitor &visitor) override;

  static std::string opToString(Op o) {
    switch (o) {
    case Op::CMP_LT:
      return "<";
    case Op::CMP_LE:
      return "<=";
    case Op::CMP_EQ:
      return "==";
    case Op::CMP_NE:
      return "!=";
    case Op::CMP_GT:
      return ">";
    case Op::CMP_GE:
      return ">=";
    default:
      return "?";
    }
  }
};

/**
 * Logical negation: ¬cond
 */
class NotCond : public Cond {
public:
  std::unique_ptr<Cond> operand;

  explicit NotCond(std::unique_ptr<Cond> op) : operand(std::move(op)) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Logical AND: cond ∧ cond
 */
class AndCond : public Cond {
public:
  std::unique_ptr<Cond> left;
  std::unique_ptr<Cond> right;

  AndCond(std::unique_ptr<Cond> l, std::unique_ptr<Cond> r)
      : left(std::move(l)), right(std::move(r)) {}

  void accept(ASTVisitor &visitor) override;
};

/**
 * Logical OR: cond ∨ cond
 */
class OrCond : public Cond {
public:
  std::unique_ptr<Cond> left;
  std::unique_ptr<Cond> right;

  OrCond(std::unique_ptr<Cond> l, std::unique_ptr<Cond> r)
      : left(std::move(l)), right(std::move(r)) {}

  void accept(ASTVisitor &visitor) override;
};

// ============================================================================
// STATEMENT NODES
// ============================================================================

/**
 * Skip statement (no-op)
 */
class SkipStmt : public Stmt {
public:
  SkipStmt() = default;
  void accept(ASTVisitor &visitor) override;
};

/**
 * Assignment: V := expr
 */
class AssignStmt : public Stmt {
public:
  std::string var;
  std::unique_ptr<Expr> expr;

  AssignStmt(const std::string &v, std::unique_ptr<Expr> e)
      : var(v), expr(std::move(e)) {}

  void accept(ASTVisitor &visitor) override;
};

/**
 * Sequential composition: stat ; stat
 */
class SeqStmt : public Stmt {
public:
  std::unique_ptr<Stmt> first;
  std::unique_ptr<Stmt> second;

  SeqStmt(std::unique_ptr<Stmt> f, std::unique_ptr<Stmt> s)
      : first(std::move(f)), second(std::move(s)) {}

  void accept(ASTVisitor &visitor) override;
};

/**
 * Conditional: if cond then stat else stat endif
 */
class IfStmt : public Stmt {
public:
  std::unique_ptr<Cond> condition;
  std::unique_ptr<Stmt> thenBranch;
  std::unique_ptr<Stmt> elseBranch;

  IfStmt(std::unique_ptr<Cond> c, std::unique_ptr<Stmt> t,
         std::unique_ptr<Stmt> e)
      : condition(std::move(c)), thenBranch(std::move(t)),
        elseBranch(std::move(e)) {}

  void accept(ASTVisitor &visitor) override;
};

/**
 * While loop: while cond do stat done
 */
class WhileStmt : public Stmt {
public:
  std::unique_ptr<Cond> condition;
  std::unique_ptr<Stmt> body;

  WhileStmt(std::unique_ptr<Cond> c, std::unique_ptr<Stmt> b)
      : condition(std::move(c)), body(std::move(b)) {}

  void accept(ASTVisitor &visitor) override;
};

/**
 * Assertion: assert cond
 * Used to verify properties
 */
class AssertStmt : public Stmt {
public:
  std::unique_ptr<Cond> condition;

  explicit AssertStmt(std::unique_ptr<Cond> c) : condition(std::move(c)) {}
  void accept(ASTVisitor &visitor) override;
};

/**
 * Program root node
 */
class Program : public ASTNode {
public:
  std::unique_ptr<Stmt> body;
  std::vector<std::string> variables; // Extracted during semantic analysis

  explicit Program(std::unique_ptr<Stmt> b) : body(std::move(b)) {}
  void accept(ASTVisitor &visitor) override;
};

// ============================================================================
// VISITOR INTERFACE (for traversal/analysis)
// ============================================================================

class ASTVisitor {
public:
  virtual ~ASTVisitor() = default;

  // Expressions
  virtual void visit(VarExpr &node) = 0;
  virtual void visit(ConstExpr &node) = 0;
  virtual void visit(IntervalExpr &node) = 0;
  virtual void visit(NegExpr &node) = 0;
  virtual void visit(BinaryExpr &node) = 0;

  // Conditions
  virtual void visit(CompCond &node) = 0;
  virtual void visit(NotCond &node) = 0;
  virtual void visit(AndCond &node) = 0;
  virtual void visit(OrCond &node) = 0;

  // Statements
  virtual void visit(SkipStmt &node) = 0;
  virtual void visit(AssignStmt &node) = 0;
  virtual void visit(SeqStmt &node) = 0;
  virtual void visit(IfStmt &node) = 0;
  virtual void visit(WhileStmt &node) = 0;
  virtual void visit(AssertStmt &node) = 0;
  virtual void visit(Program &node) = 0;
};

#endif // AST_H
