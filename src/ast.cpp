/**
 * AST.CPP - Implementation of AST accept methods
 * 
 * Implements the visitor pattern accept() methods for all AST nodes.
 * Each node delegates to the appropriate visitor method.
 */

#include "ast.h"

// ============================================================================
// EXPRESSION NODES
// ============================================================================

void VarExpr::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void ConstExpr::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void IntervalExpr::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void NegExpr::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void BinaryExpr::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

// ============================================================================
// CONDITION NODES
// ============================================================================

void CompCond::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void NotCond::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void AndCond::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void OrCond::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

// ============================================================================
// STATEMENT NODES
// ============================================================================

void SkipStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void AssignStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void SeqStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void IfStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void WhileStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void AssertStmt::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}

void Program::accept(ASTVisitor& visitor) {
    visitor.visit(*this);
}
