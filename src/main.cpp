/**
 * MAIN.CPP - Entry point for Abstract Interpreter
 *
 * Complete integration of parser, CFG, and fixpoint solver.
 */

#include "ast.h"
#include "ast_printer.h"
#include "cfg.h"
#include "congruence.h"
#include "interval.h"
#include "solver.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <regex>

// implicit parser variables
extern FILE *yyin;    // original input file stream
extern int yyparse(); // original parsing function
extern std::unique_ptr<Program> parsed_program;
extern int yylineno; // original line number

// readable aliases
auto &lexer_input_file = yyin;
auto &lexer_current_line = yylineno;

inline int parse_program() { return yyparse(); }

// configuration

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
  std::string init_state_str;
  std::string domain = "interval";

  void print_usage(const char *program_name) {
    std::cerr
        << "Usage: " << program_name << " [OPTIONS] <input.while>\n\n"
        << "Options:\n"
        << "  -h, --help              Show this help message\n"
        << "  --print-ast             Print the Abstract Syntax Tree\n"
        << "  --print-cfg             Print the Control Flow Graph\n"
        << "  -m <min>                Set interval domain lower bound\n"
        << "  -n <max>                Set interval domain upper bound\n"
        << "  --no-widening           Disable widening operator\n"
        << "  --narrowing             Enable narrowing phase\n"
        << "  --narrowing-iters <n>   Set narrowing iterations (default: 3)\n"
        << "  --init <state>          Set initial bounds (e.g. \"X=[1,1] "
           "I=[0,0]\")\n"
        << "  -v, --verbose           Enable verbose output\n"
        << "  --domain <name>         Abstract domain: interval (default), congruence\n"
        << "  --trace                 Trace fixpoint iterations\n\n"
        << "Examples:\n"
        << "  " << program_name << " test.while\n"
        << "  " << program_name << " --print-ast test.while\n"
        << "  " << program_name << " -m 0 -n 100 --narrowing test.while\n";
  }
};

Config parse_args(int argc, char *argv[]) {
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
    } else if (arg == "--print-ast")
      config.print_ast = true;
    else if (arg == "--print-cfg")
      config.print_cfg = true;
    else if (arg == "--no-widening")
      config.use_widening = false;
    else if (arg == "--narrowing")
      config.use_narrowing = true;
    else if (arg == "-v" || arg == "--verbose")
      config.verbose = true;
    else if (arg == "--trace")
      config.trace_iterations = true;
    else if (arg == "-m") {
      if (i + 1 < argc) {
        config.interval_min = std::atoi(argv[++i]);
      }
    } else if (arg == "-n") {
      if (i + 1 < argc) {
        config.interval_max = std::atoi(argv[++i]);
      }
    } else if (arg == "--narrowing-iters") {
      if (i + 1 < argc) {
        config.narrowing_iterations = std::atoi(argv[++i]);
      }
    } else if (arg == "--domain") {
      if (i + 1 < argc) {
        config.domain = argv[++i];
      }
    } else if (arg == "--init") {
      if (i + 1 < argc) {
        config.init_state_str = argv[++i];
      }
    } else if (arg[0] != '-') {
      config.input_file = arg;
    } else {
      std::cerr << "Warning: Unknown option '" << arg << "' ignored.\n";
    }
  }

  if (config.input_file.empty()) {
    std::cerr << "Error: No input file specified\n";
    config.print_usage(argv[0]);
    exit(1);
  }

  return config;
}

// parsing

std::unique_ptr<Program> parse_file(const std::string &filename) {
  FILE *file = fopen(filename.c_str(), "r");
  if (!file) {
    std::cerr << "Error: Cannot open file '" << filename << "'\n";
    exit(1);
  }

  lexer_input_file = file;
  lexer_current_line = 1;

  std::cout << "Parsing '" << filename << "'...\n";
  int result = parse_program();
  fclose(file);

  if (result != 0 || !parsed_program) {
    std::cerr << "Error: Parsing failed\n";
    exit(1);
  }

  std::cout << "✓ Parsing successful\n\n";
  return std::move(parsed_program);
}

// main

int main(int argc, char *argv[]) {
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
  std::cout << "  Widening:        "
            << (config.use_widening ? "enabled" : "disabled") << "\n";
  std::cout << "  Narrowing:       "
            << (config.use_narrowing ? "enabled" : "disabled") << "\n";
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

  // Build solver config
  SolverConfig solver_config;
  solver_config.use_widening = config.use_widening;
  solver_config.use_narrowing = config.use_narrowing;
  solver_config.narrowing_iterations = config.narrowing_iterations;
  solver_config.verbose = config.verbose;
  solver_config.trace_iterations = config.trace_iterations;

  // Collect assertions
  std::vector<CFGArc> assertions;
  for (const auto &arc : cfg->arcs()) {
    if (arc.command.type == CommandType::ASSERT)
      assertions.push_back(arc);
  }

  if (config.domain == "congruence") {
    // Congruence domain
    AbstractState<Congruence> initial =
        AbstractState<Congruence>::top(cfg->variables());

    FixpointSolver<Congruence> solver(*cfg, solver_config);
    solver.solve(initial);
    solver.print_results();
    solver.verify_assertions(assertions);
    solver.check_division_by_zero();
  } else {
    // Interval domain (default)
    AbstractState<Interval> initial =
        AbstractState<Interval>::top(cfg->variables());

    // Override with requested initial states if any
    if (!config.init_state_str.empty()) {
      std::regex re("([a-zA-Z_][a-zA-Z0-9_]*)=\\[([^,\\]]+),([^,\\]]+)\\]");
      auto it = std::sregex_iterator(config.init_state_str.begin(),
                                     config.init_state_str.end(), re);
      auto end = std::sregex_iterator();

      for (; it != end; ++it) {
        std::string var = (*it)[1];
        auto parse_bound = [](std::string t) {
          t.erase(0, t.find_first_not_of(" \t"));
          t.erase(t.find_last_not_of(" \t") + 1);
          if (t == "-inf" || t == "-infty" || t == "-∞")
            return Interval::NEG_INFTY;
          if (t == "+inf" || t == "inf" || t == "+infty" || t == "infty" ||
              t == "∞" || t == "+∞")
            return Interval::INFTY;
          try {
            return std::stoi(t);
          } catch (...) {
            return 0;
          }
        };
        initial.set(var,
                    Interval(parse_bound((*it)[2]), parse_bound((*it)[3])));
      }
    }

    FixpointSolver<Interval> solver(*cfg, solver_config);
    solver.solve(initial);
    solver.print_results();
    solver.verify_assertions(assertions);
    solver.check_division_by_zero();
  }

  std::cout << "\n✓ Analysis complete\n";

  return 0;
}
