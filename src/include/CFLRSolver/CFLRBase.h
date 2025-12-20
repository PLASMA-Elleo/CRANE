/**
 * CFLRBase.h
 * @author kisslune
 * @desc The basic framework of CFL-reachability, involving input, preprocessing, solving, and output.
 */

#ifndef CREST_CFLRBASE_H
#define CREST_CFLRBASE_H

#include "Util/Util.h"
#include "CFLGraph/AdjList.h"
#include "CFLGrammar/CFGOpt.h"
#include "CFLRSolver/CFLRStats.h"

namespace CREST
{
class SolverBase;

/**
 * Basis of CFL-reachability handler
 */
class CFLReachability
{
public:
    /// Constructor
    CFLReachability(const std::string& grammar, const std::string& graph);

    /// Destructor
    ~CFLReachability();

    /// Get the grammar.
    CFG* grammar()
    { return _grammar; }

    /// Get the graph.
    GraphBase *graph()
    { return _graph; }

    /// Get the solver.
    SolverBase *solver()
    { return _solver; }

    /// Parse the input file names
    /// @return File names of grammar (first) and graph (second)
    static std::pair<std::string, std::string> getGrammarAndGraphNames(const std::vector<std::string>& inFiles);

    /// Run CFL-reachability analysis
    void run();

    /// operator (): perform analysis
    void operator()()
    { analyze(); }

protected:
    /// The whole process of CFL-reachability
    void analyze();
    /// Initialization
    void initialize();
    /// Preprocessing
    void preProcess();
    /// Solve CFL-reachability relations
    void solve();
    /// Finalize
    void finalize();

public:
    CFLRStats* stats;   ///< statistic instantiation

private:
    std::string _grammarName;
    std::string _graphName;
    CFG* _grammar;
    GraphBase *_graph;
    SolverBase *_solver;
};

}   // end namespace CREST

#endif //CREST_CFLRBASE_H
