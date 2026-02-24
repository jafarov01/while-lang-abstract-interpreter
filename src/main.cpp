/**
 * MAIN.CPP - Entry point for Abstract Interpreter
 * 
 * Complete integration of parser, CFG, and fixpoint solver.
 */

#include <iostream>
#include <fstream>
#include <memory>
#include <cstring>
#include "ast.h"
#include "ast_printer.h"
#include "cfg.h"
#include "solver.h"
#include "interval.h"

// Parser interface
extern FILE* yyin;
extern int yyparse();
extern std::unique_ptr<Program> parsed_program;
extern int yylineno;

// ============================================================================
// CONFIGURATION
// ============================================================================

struct Config {
    std::string input_file;
    bool print_ast = false;
    bool print_cfg = false;
    int interval_min = Interval::NEG_INFTY;
    int interval_max = Interval::INFTY;
    bool use_widening = true;
    bool use_narrowing = false;
    int narrowing_iterations = 3;
    bool verbose = false;
    bool trace_iterations = false;
    
    void print_usage(const char* program_name) {
        std::cerr << "Usage: " << program_name << " [OPTIONS] <input.while>\n\n"
                  << "Options:\n"
                  << "  -h, --help              Show this help message\n"
                  << "  --print-ast             Print the Abstract Syntax Tree\n"
                  << "  --print-cfg             Print the Control Flow Graph\n"
                  << "  -m <min>                Set interval domain lower bound\n"
                  << "  -n <max>                Set interval domain upper bound\n"
                  << "  --no-widening           Disable widening operator\n"
                  << "  --narrowing             Enable narrowing phase\n"
                  << "  --narrowing-iters <n>   Set narrowing iterations (default: 3)\n"
                  << "  -v, --verbose           Enable verbose output\n"
                  << "  --trace                 Trace fixpoint iterations\n\n"
                  << "Examples:\n"
                  << "  " << program_name << " test.while\n"
                  << "  " << program_name << " --print-ast test.while\n"
                  << "  " << program_name << " -m 0 -n 100 --narrowing test.while\n";
    }
};

Config parse_args(int argc, char* argv[]) {
    Config config;
    
    if (argc < 2) {
        config.print_usage(argv[0]);
        exit(1);
    }
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            config.print_usage(argv[0]);
            exit(0);
        }
        else if (arg == "--print-ast") config.print_ast = true;
        else if (arg == "--print-cfg") config.print_cfg = true;
        else if (arg == "--no-widening") config.use_widening = false;
        else if (arg == "--narrowing") config.use_narrowing = true;
        else if (arg == "-v" || arg == "--verbose") config.verbose = true;
        else if (arg == "--trace") config.trace_iterations = true;
        else if (arg == "-m") {
            if (i + 1 < argc) {
                config.interval_min = std::atoi(argv[++i]);
            }
        }
        else if (arg == "-n") {
            if (i + 1 < argc) {
                config.interval_max = std::atoi(argv[++i]);
            }
        }
        else if (arg == "--narrowing-iters") {
            if (i + 1 < argc) {
                config.narrowing_iterations = std::atoi(argv[++i]);
            }
        }
        else if (arg[0] != '-') {
            config.input_file = arg;
        }
    }
    
    if (config.input_file.empty()) {
        std::cerr << "Error: No input file specified\n";
        config.print_usage(argv[0]);
        exit(1);
    }
    
    return config;
}

// ============================================================================
// PARSING
// ============================================================================

std::unique_ptr<Program> parse_file(const std::string& filename) {
    FILE* file = fopen(filename.c_str(), "r");
    if (!file) {
        std::cerr << "Error: Cannot open file '" << filename << "'\n";
        exit(1);
    }
    
    yyin = file;
    yylineno = 1;
    
    std::cout << "Parsing '" << filename << "'...\n";
    int result = yyparse();
    fclose(file);
    
    if (result != 0 || !parsed_program) {
        std::cerr << "Error: Parsing failed\n";
        exit(1);
    }
    
    std::cout << "✓ Parsing successful\n\n";
    return std::move(parsed_program);
}

// ============================================================================
// MAIN
// ============================================================================

int main(int argc, char* argv[]) {
    std::cout << "╔══════════════════════════════════════════════════════╗\n"
              << "║   Abstract Interpreter for While Language           ║\n"
              << "║   HW2 - Software Verification (2025/26)             ║\n"
              << "╚══════════════════════════════════════════════════════╝\n\n";
    
    // Parse command line
    Config config = parse_args(argc, argv);
    
    // Configure interval domain
    Interval::set_domain_bounds(config.interval_min, config.interval_max);
    
    // Display configuration
    std::cout << "Configuration:\n";
    std::cout << "  Input file:      " << config.input_file << "\n";
    std::cout << "  Interval domain: Int[";
    
    if (config.interval_min == Interval::NEG_INFTY)
        std::cout << "-∞";
    else
        std::cout << config.interval_min;
    
    std::cout << ", ";
    
    if (config.interval_max == Interval::INFTY)
        std::cout << "+∞";
    else
        std::cout << config.interval_max;
    
    std::cout << "]\n";
    std::cout << "  Widening:        " << (config.use_widening ? "enabled" : "disabled") << "\n";
    std::cout << "  Narrowing:       " << (config.use_narrowing ? "enabled" : "disabled") << "\n";
    std::cout << "\n";
    
    // Parse program
    auto program = parse_file(config.input_file);
    
    // Print AST
    if (config.print_ast) {
        ASTPrinter printer(std::cout);
        program->accept(printer);
        std::cout << "\n";
    }
    
    // Build CFG
    std::cout << "Building Control Flow Graph...\n";
    CFGBuilder builder;
    auto cfg = builder.build(program.get());
    std::cout << "✓ CFG constructed (" << cfg->num_nodes() << " nodes, " 
              << cfg->arcs().size() << " arcs)\n\n";
    
    if (config.print_cfg) {
        cfg->print(std::cout);
        std::cout << "\n";
    }
    
    // Create initial state (all variables to top)
    AbstractState initial = AbstractState::top(cfg->variables());
    
    // Run fixpoint solver
    SolverConfig solver_config;
    solver_config.use_widening = config.use_widening;
    solver_config.use_narrowing = config.use_narrowing;
    solver_config.narrowing_iterations = config.narrowing_iterations;
    solver_config.verbose = config.verbose;
    solver_config.trace_iterations = config.trace_iterations;
    
    FixpointSolver solver(*cfg, solver_config);
    solver.solve(initial);
    
    // Print results
    solver.print_results();
    
    // Verify assertions
    std::vector<CFGArc> assertions;
    for (const auto& arc : cfg->arcs()) {
        if (arc.command.type == CommandType::ASSERT) {
            assertions.push_back(arc);
        }
    }
    solver.verify_assertions(assertions);
    
    // Check division by zero
    solver.check_division_by_zero();
    
    std::cout << "\n✓ Analysis complete\n";
    
    return 0;
}
