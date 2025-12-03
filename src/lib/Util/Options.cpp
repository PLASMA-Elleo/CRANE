//
// Created by kisslune on 7/2/24.
//

#include "Util/Options.h"

using namespace CREST;

const OptionAssignTy<uint32_t> Options::TimeLimit(
        "time-limit",
        "Set the time limit (seconds) of the analysis, 0 for unlimited.  Usage: -time-limit=[unsigned integer].",
        24 * 3600
);

const OptionAssignTy<uint32_t> Options::NumOfThreads(
        "thread",
        "Set the number of threads for parallel solvers.  Usage: -thread=[unsigned integer].",
        1
);

const OptionAssignTy<bool> Options::SolveCFLR(
        "solve",
        "Perform dynamic CFL-reachability solving.  Usage: -solve=[true|false].",
        true
);

const OptionSelectTy Options::Solver(
        "solver",
        "Choose the type of online CFL-reachability solver.  Usage: -solver=[OPTION].",
        CFLRSolverTy::Standard,
        {
                {"std",    CFLRSolverTy::Standard,            "Standard CFL-reachability solver."},
                {"pocr",   CFLRSolverTy::POCR,                "POCR: partially ordered solver for boosting transitive relations."},
                {"skewed", CFLRSolverTy::Skewed,              "CFL-reachability with skewed tabulation."},
                {"npocr",  CFLRSolverTy::NPOCR,               "NPOCR: naive partially ordered solver."},
                {"span",   CFLRSolverTy::SpanForward,         "Gracfl's forward solver."},
                {"spanp",  CFLRSolverTy::SpanForwardParallel, "Gracfl's parallel forward solver."},
                {"spanpo",  CFLRSolverTy::SpanForwardParallelOpt, "Gracfl's parallel forward solver with optProp."}
        }
);

const OptionAssignTy<bool> Options::PerformStats(
        "stats",
        "Print analysis statistics.  Usage: -stats=[true|false].",
        true
);

const OptionAssignTy<bool> Options::GrammarInfo(
        "grammar-info",
        "Print grammar information.  Usage: -grammar-info=[true|false].",
        false
);

const OptionAssignTy<bool> Options::Skew(
        "skew",
        "Skewing the tabulation for CFL-reachability.  Usage: -skew=[true|false].",
        false
);

const OptionAssignTy<bool> Options::SimplifyCFG(
        "simplify-grammar",
        "Simplify context-free grammar.  Usage: -simplify-grammar=[true|false].",
        false
);

const OptionAssignTy<bool> Options::DyckAwareOpt(
        "dyck-aware",
        "Optimize the grammar into a Dyck aware form.  Usage: -dyck-aware=[true|false].",
        false
);

const OptionAssignTy<bool> Options::CFGSimpTrack(
        "track-grammar-simp",
        "Track grammar simplification steps.  Usage: -track-grammar-simp=[true|false].",
        false
);

OptionAssignTy<bool> Options::OptSolver(
        "opt-solver",
        "Optimize online solver.  Usage: -opt-solver=[true|false].",
        false
);

OptionAssignTy<bool> Options::RecordPropEdges(
        "record-prop",
        "Record propagating edges.  Usage: -record-prop=[true|false].",
        false
);

const OptionAssignTy<std::string> Options::OutputGraphName(
        "dump-graph",
        "Dump graph into a file.  Usage: -dump-graph=[file name].",
        ""
);

const OptionAssignTy<std::string> Options::OutputGrammarName(
        "dump-grammar",
        "Dump grammar into a file.  Usage: -dump-grammar=[file name].",
        ""
);

const OptionAssignTy<bool> Options::ECGSCC(
        "ecgscc",
        "Activate cycle elimination in edge-critical graphs.  Usage: -ecgscc=[true|false]",
        false
);

const OptionAssignTy<bool> Options::HelpInfo(
        "help",
        "Print help information.",
        false
);

OptionAssignTy<bool> Options::SimplifyCircularUsage{
        "simp-circ-usage",
        "Simplify circular usages of the grammar",
        true
};


const OptionAssignTy<bool> Options::SimplifyG(
        "simplify-cfg",
        "Simplify input context-free grammar.  Usage: -simplify-cfg=[true|false].",
        true
);

OptionAssignTy<bool> Options::OptimizeSolver(
        "optimize-solver",
        "Optimize the solver based on grammar",
        true
);

const OptionAssignTy<bool> Options::DyckAwareO(
        "dyck-a",
        "Optimize the grammar into a Dyck aware form.  Usage: -dyck-a=[true|false].",
        true
);

const OptionAssignTy<bool> Options::SpanForwardS(
        "span-forwards",
        "SpanForward Solver.  Usage: -span-forwards=[true|false].",
        false
);

const OptionAssignTy<bool> Options::SpanForwardParallelS(
        "span-forward-p",
        "SpanForwardParallel Solver.  Usage: -span-forward-p=[true|false].",
        false
);