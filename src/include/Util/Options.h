/**
 * Options.h
 * @author kisslune
 * @desc Options
 */

#ifndef CREST_OPTIONS_H
#define CREST_OPTIONS_H

#include "Util/ExternalArgs.h"
#include "Util/Util.h"

namespace CREST
{

namespace CFLRSolverTy
{
enum TypeName
{
    Standard,
    POCR,
    Skewed,
    NPOCR,
    SpanForward,
    SpanForwardParallel,
    SpanForwardParallelOpt,
};
}

class Options
{
public:
    Options() = delete; // we do not want to create any Options instance

    static const OptionAssignTy<bool> HelpInfo;
    static const OptionAssignTy<bool> SolveCFLR;
    static const OptionSelectTy Solver;
    static const OptionAssignTy<std::string> OutputGraphName;
    static const OptionAssignTy<std::string> OutputGrammarName;
    static const OptionAssignTy<bool> PerformStats;
    static const OptionAssignTy<bool> GrammarInfo;
    static const OptionAssignTy<bool> Skew;
    static const OptionAssignTy<bool> SimplifyCFG;
    static const OptionAssignTy<bool> DyckAwareOpt;
    static const OptionAssignTy<bool> CFGSimpTrack;
    static OptionAssignTy<bool> OptSolver;
    static OptionAssignTy<bool> RecordPropEdges;
    static OptionAssignTy<bool> SimplifyCircularUsage;
    static const OptionAssignTy<uint32_t> TimeLimit;
    static const OptionAssignTy<uint32_t> NumOfThreads;

    /// Activate cycle elimination in edge-critical graphs
    static const OptionAssignTy<bool> ECGSCC;

    static const OptionAssignTy<bool>SimplifyG;
    static OptionAssignTy<bool> OptimizeSolver;
    static const OptionAssignTy<bool> DyckAwareO;
    static const OptionAssignTy<bool> SpanForwardS;
    static const OptionAssignTy<bool> SpanForwardParallelS;

};

} // end namespace CREST

#endif //CREST_OPTIONS_H
