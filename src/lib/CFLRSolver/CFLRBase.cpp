//
// Created by kisslune on 7/1/24.
//

#include "CFLRSolver/CFLRBase.h"
#include "Util/Options.h"
#include "Util/Timer.h"
#include "CFLRSolver/CFLRSolvers.h"
#include "CFLRSolver/SpanSolvers.h"

using namespace CREST;

std::chrono::time_point<std::chrono::high_resolution_clock> Timer::initTime =  std::chrono::high_resolution_clock::now();

CFLReachability::CFLReachability(const std::string &grammar, const std::string &graph) :
        stats(nullptr),
        _grammar(nullptr),
        _graph(nullptr),
        _solver(nullptr)
{
    stats = new CFLRStats(this);

    assert(split(grammar, '.').back() == "cfg" && "not a valid grammar file!");
    _grammarName = grammar;
    assert(split(graph, '.').back() == "dig" && "not a valid graph file!");
    _graphName = graph;
}


CFLReachability::~CFLReachability()
{
    delete stats;
    delete _graph;
    delete _grammar;
    delete _solver;
}


void CFLReachability::run()
{
    if (Options::TimeLimit())
        Timer::timedTask(Options::TimeLimit(), this);
    else
        analyze();
}


void CFLReachability::analyze()
{
    initialize();
    preProcess();
    solve();
    finalize();
}


void CFLReachability::initialize()
{
    double start = Timer::getClk();

    _grammar = new CFG(_grammarName);

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Initialization");
}


void CFLReachability::preProcess()
{
    double start = Timer::getClk();

    // grammar operations
    if (Options::Skew())
    {
        SkewedCFG(_grammar).optimizeGrammar();
    }
    else if (Options::SimplifyCFG())
    {
        CompressedCFG(_grammar).optimizeGrammar();
    }
    if (Options::DyckAwareOpt())
    {
        DyckAwareCFG(_grammar).detectParentheses();
    }
    if (Options::Solver() == CFLRSolverTy::POCR || Options::Solver() == CFLRSolverTy::NPOCR)
    {
        TranAwareCFG(_grammar).detectTransitiveSymbols();
    }

    // solver selection
    msg() << std::endl;
    if (Options::Solver() == CFLRSolverTy::Standard)
    {
        msg() << "\033[1mStandard solver selected.\033[0m" << std::endl;
        _graph = new CFLAdjList();
        auto adjList = dynamic_cast<CFLAdjList *>(_graph);
        adjList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new StdCFLR(grammar(), adjList);
    }
    else if (Options::Solver() == CFLRSolverTy::POCR)
    {
        msg() << "\033[1mPOCR solver selected.\033[0m" << std::endl;
        _graph = new CFLAdjList();
        auto adjList = dynamic_cast<CFLAdjList *>(_graph);
        adjList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new PocrCFLR(grammar(), adjList);
    }
    else if (Options::Solver() == CFLRSolverTy::NPOCR)
    {
        msg() << "\033[1mNPOCR solver selected.\033[0m" << std::endl;
        _graph = new CFLAdjList();
        auto adjList = dynamic_cast<CFLAdjList *>(_graph);
        adjList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new NPocrCFLR(grammar(), adjList);
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForward)
    {
        msg() << "\033[1mSpanForward solver selected.\033[0m" << std::endl;
        _graph = new TemporalListFwd();
        auto tmpList = dynamic_cast<TemporalListFwd *>(_graph);
        tmpList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new SpanForward(grammar(), tmpList);
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForwardParallel)
    {
        msg() << "\033[1mSpanForwardParallel solver selected.\033[0m" << std::endl;
        _graph = new TemporalListFwd();
        auto tmpList = dynamic_cast<TemporalListFwd *>(_graph);
        tmpList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new SpanForwardParallel(grammar(), tmpList);
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForwardParallelOpt)
    {
        msg() << "\033[1mSpanForwardParallelOpt solver selected.\033[0m" << std::endl;
        _graph = new TemporalListFwd();
        auto tmpList = dynamic_cast<TemporalListFwd *>(_graph);
        tmpList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new SpanForwardParallelOpt(grammar(), tmpList);
    }
    else
    {
        msg() << "\033[1mStandard solver selected.\033[0m" << std::endl;
        _graph = new CFLAdjList();
        auto adjList = dynamic_cast<CFLAdjList *>(_graph);
        adjList->buildGraphFromFile(_graphName, *_grammar);
        _solver = new StdCFLR(grammar(), adjList);
    }

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Preprocessing");
    if (Options::GrammarInfo())
        _grammar->printCFGInfo();
}


/*!
 * Invoke solvers to solve reachability relations
 */
void CFLReachability::solve()
{
    if (!Options::SolveCFLR())
        return;

    double start = Timer::getClk();

    msg() << std::endl;
    if (Options::Solver() == CFLRSolverTy::Standard)
    {
        msg() << "\033[1mRunning standard solver...\033[0m" << std::endl;
    }
    else if (Options::Solver() == CFLRSolverTy::POCR)
    {
        msg() << "\033[1mRunning POCR solver...\033[0m" << std::endl;
    }
    else if (Options::Solver() == CFLRSolverTy::NPOCR)
    {
        msg() << "\033[1mRunning NPOCR solver...\033[0m" << std::endl;
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForward)
    {
        msg() << "\033[1mRunning SpanForward solver...\033[0m" << std::endl;
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForwardParallel)
    {
        msg() << "\033[1mRunning SpanForwardParallel solver...\033[0m" << std::endl;
    }
    else if (Options::Solver() == CFLRSolverTy::SpanForwardParallelOpt)
    {
        msg() << "\033[1mRunning SpanForwardParallelOpt solver...\033[0m" << std::endl;
    }
    else
    {
        msg() << "\033[1mRunning standard solver...\033[0m" << std::endl;
    }
    _solver->solve();

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Solving");
}


void CFLReachability::finalize()
{
    if (!Options::OutputGrammarName().empty())
        _grammar->dumpCFG2File(Options::OutputGrammarName());

    if (!Options::OutputGraphName().empty())
    {
        msg() << "Writing graph into " << Options::OutputGraphName() << "..." << std::endl;
        _graph->dumpGraphToFile(Options::OutputGraphName(), *_grammar);
    }

    msg() << "\033[1mAnalysis complete!\033[0m" << std::endl;
}


/**
 * Parse the input file names
 * @return File names of grammar (first) and graph (second)
 */
std::pair<std::string, std::string> CFLReachability::getGrammarAndGraphNames(const std::vector<std::string> &inFiles)
{
    std::string grammar;
    std::string graph;

    for (auto &fname : inFiles)
    {
        std::string suffix = split(fname, '.').back();
        if (suffix == "cfg")
        {
            if (grammar.empty())
                grammar = fname;
            else
            {
                errmsg() << "Multiple grammar files (with a '.cfg' extension) provided! Consider only one."
                         << std::endl;
                exit(1);
            }
        }
        if (suffix == "dig")
        {
            if (graph.empty())
                graph = fname;
            else
            {
                errmsg() << "Multiple graph files (with a '.dig' extension) provided! Consider only one."
                         << std::endl;
                exit(1);
            }
        }
    }
    if (grammar.empty())
    {
        errmsg() << "Context-free grammar file (with a '.cfg' extension) not provided!" << std::endl;
        exit(1);
    }
    if (graph.empty())
    {
        errmsg() << "Graph file (with a '.dig' extension) not provided!" << std::endl;
        exit(1);
    }

    return std::make_pair(grammar, graph);
}
