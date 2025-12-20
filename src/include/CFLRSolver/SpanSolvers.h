/**
 * SpanForward.h
 * @author kisslune
 */

#ifndef CREST_SPANSOLVERS_H
#define CREST_SPANSOLVERS_H

#include "CFLRSolvers.h"
#include "CFLGraph/TemporalListFwd.h"

namespace CREST
{
class SpanForward : public SolverBase
{
public:
    SpanForward(CFG *grammar, TemporalListFwd *graph) :
            _grammar(grammar), _graph(graph)
    {}

    uint64_t getNumOfChecks() override
    { return numOfChecks; }

    uint32_t getNumOfIterations() override
    { return numOfIterations; }

    void solve() override;

protected:
    void initSolver();
    virtual void runSingleIteration();
    /// summarizations via production rules
    //@{
    /// Get X-s from productions X ::= lbl
    std::vector<Label> unarySumm(Label lbl);
    /// Get X-s from productions X ::= lbl1 lbl2
    std::vector<Label> binarySumm(Label lbl1, Label lbl2);
    //@}

    uint32_t numOfIterations = 0;
    uint64_t numOfChecks = 0;
    bool reanalyze = false;

    CFG *_grammar;
    TemporalListFwd *_graph;
};


class SpanForwardParallel : public SpanForward
{
public:
    SpanForwardParallel(CFG *grammar, TemporalListFwd *graph) :
            SpanForward(grammar, graph)
    {}

protected:
    void runSingleIteration() override;
};


class SpanForwardParallelOpt : public SpanForwardParallel
{
public:
    SpanForwardParallelOpt(CFG *grammar, TemporalListFwd *graph) :
            SpanForwardParallel(grammar, graph)
    {}

protected:
    void runSingleIteration() override;
};

}

#endif //CREST_SPANSOLVERS_H
