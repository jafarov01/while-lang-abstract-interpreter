/**
 * WHILE.Y - Bison Parser for While Language
 * 
 * Grammar specification for the While language.
 * Builds an AST from the token stream provided by Flex.
 * 
 * Compatible with Bison 2.3+
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <memory>
#include <string>
#include "ast.h"

// Lexer interface
extern int yylex();
extern int yylineno;
extern FILE* yyin;

// Error reporting
void yyerror(const char* msg);

// Result of parsing
std::unique_ptr<Program> parsed_program;
%}

/* Enable verbose error messages (Bison 2.3 syntax) */
%error-verbose

/* Union type for semantic values */
%union {
    int num;
    std::string* str;
    Expr* expr;
    Cond* cond;
    Stmt* stmt;
    Program* program;
}

/* Terminal symbols */
%token IF THEN ELSE ENDIF
%token WHILE DO DONE
%token SKIP ASSERT
%token ASSIGN
%token PLUS MINUS TIMES DIVIDE
%token LT LE EQ NE GT GE
%token AND OR NOT
%token LPAREN RPAREN LBRACKET RBRACKET
%token SEMICOLON COMMA
%token ERROR

%token <num> NUMBER
%token <str> IDENTIFIER

/* Non-terminal symbols with types */
%type <program> program
%type <stmt> statement
%type <expr> expression
%type <cond> condition

/* Operator precedence and associativity */

/* Logical operators (lowest precedence) */
%left OR
%left AND
%right NOT

/* Comparison operators */
%left LT LE EQ NE GT GE

/* Arithmetic operators */
%left PLUS MINUS
%left TIMES DIVIDE
%right UMINUS  /* Unary minus */

/* Statement composition */
%left SEMICOLON

%%

/* ========================================================================== */
/* TOP-LEVEL PROGRAM                                                          */
/* ========================================================================== */

program:
    statement {
        parsed_program = std::make_unique<Program>(std::unique_ptr<Stmt>($1));
        $$ = parsed_program.get();
    }
    ;

/* ========================================================================== */
/* STATEMENTS                                                                 */
/* ========================================================================== */

statement:
    SKIP {
        $$ = new SkipStmt();
    }
    | IDENTIFIER ASSIGN expression {
        $$ = new AssignStmt(*$1, std::unique_ptr<Expr>($3));
        delete $1;
    }
    | statement SEMICOLON statement {
        $$ = new SeqStmt(std::unique_ptr<Stmt>($1), std::unique_ptr<Stmt>($3));
    }
    | IF condition THEN statement ELSE statement ENDIF {
        $$ = new IfStmt(std::unique_ptr<Cond>($2), 
                        std::unique_ptr<Stmt>($4), 
                        std::unique_ptr<Stmt>($6));
    }
    | IF condition THEN statement ENDIF {
        /* If without else => else skip */
        $$ = new IfStmt(std::unique_ptr<Cond>($2), 
                        std::unique_ptr<Stmt>($4), 
                        std::make_unique<SkipStmt>());
    }
    | WHILE condition DO statement DONE {
        $$ = new WhileStmt(std::unique_ptr<Cond>($2), 
                           std::unique_ptr<Stmt>($4));
    }
    | ASSERT condition {
        $$ = new AssertStmt(std::unique_ptr<Cond>($2));
    }
    | LPAREN statement RPAREN {
        $$ = $2;
    }
    ;

/* ========================================================================== */
/* EXPRESSIONS                                                                */
/* ========================================================================== */

expression:
    IDENTIFIER {
        $$ = new VarExpr(*$1);
        delete $1;
    }
    | NUMBER {
        $$ = new ConstExpr($1);
    }
    | LBRACKET NUMBER COMMA NUMBER RBRACKET {
        $$ = new IntervalExpr($2, $4);
    }
    | MINUS expression %prec UMINUS {
        $$ = new NegExpr(std::unique_ptr<Expr>($2));
    }
    | expression PLUS expression {
        $$ = new BinaryExpr(BinaryExpr::Op::ADD, 
                            std::unique_ptr<Expr>($1), 
                            std::unique_ptr<Expr>($3));
    }
    | expression MINUS expression {
        $$ = new BinaryExpr(BinaryExpr::Op::SUB, 
                            std::unique_ptr<Expr>($1), 
                            std::unique_ptr<Expr>($3));
    }
    | expression TIMES expression {
        $$ = new BinaryExpr(BinaryExpr::Op::MUL, 
                            std::unique_ptr<Expr>($1), 
                            std::unique_ptr<Expr>($3));
    }
    | expression DIVIDE expression {
        $$ = new BinaryExpr(BinaryExpr::Op::DIV, 
                            std::unique_ptr<Expr>($1), 
                            std::unique_ptr<Expr>($3));
    }
    | LPAREN expression RPAREN {
        $$ = $2;
    }
    ;

/* ========================================================================== */
/* CONDITIONS                                                                 */
/* ========================================================================== */

condition:
    expression LT expression {
        $$ = new CompCond(CompCond::Op::CMP_LT, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | expression LE expression {
        $$ = new CompCond(CompCond::Op::CMP_LE, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | expression EQ expression {
        $$ = new CompCond(CompCond::Op::CMP_EQ, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | expression NE expression {
        $$ = new CompCond(CompCond::Op::CMP_NE, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | expression GT expression {
        $$ = new CompCond(CompCond::Op::CMP_GT, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | expression GE expression {
        $$ = new CompCond(CompCond::Op::CMP_GE, 
                          std::unique_ptr<Expr>($1), 
                          std::unique_ptr<Expr>($3));
    }
    | NOT condition {
        $$ = new NotCond(std::unique_ptr<Cond>($2));
    }
    | condition AND condition {
        $$ = new AndCond(std::unique_ptr<Cond>($1), 
                         std::unique_ptr<Cond>($3));
    }
    | condition OR condition {
        $$ = new OrCond(std::unique_ptr<Cond>($1), 
                        std::unique_ptr<Cond>($3));
    }
    | LPAREN condition RPAREN {
        $$ = $2;
    }
    ;

%%

/* ========================================================================== */
/* ERROR HANDLING                                                             */
/* ========================================================================== */

void yyerror(const char* msg) {
    fprintf(stderr, "Parse error at line %d: %s\n", yylineno, msg);
}
