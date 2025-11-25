/**
 * CFLRStats.h
 * @author kisslune
 * @desc Statistics of CFL-reachability.
 */

#ifndef CREST_CFLRSTATS_H
#define CREST_CFLRSTATS_H

#include "Util/Util.h"

namespace CREST
{
class CFLReachability;

class CFLRStats
{
protected:
    using IntStatMap = std::map<std::string, uint64_t>;
    using FloatStatMap = std::map<std::string, double>;

public:
    /// time counters
    double timeOfProcess;

    /// A set for S edges
    std::map<NodeID, BitVector> sEdgeSet;

public:
    explicit CFLRStats(CFLReachability* p) :
            cflr(p),
            numOfStats(0),
            timeOfProcess(0)
    {
        getCurMemUsage(initVmrss, initVmsize, initVmpeak);
    }

    ~CFLRStats() = default;

    void performStats(const std::string& statsName = "");

protected:
    void printStats(const std::string& statsName = "");
    void graphStat();
    void resetData();

private:
    CFLReachability* cflr;

    /// Memory statistics
    uint32_t initVmrss;
    uint32_t initVmsize;
    uint32_t initVmpeak;

    /// Number and time statistics
    uint32_t numOfStats;
    IntStatMap numStatMap;
    FloatStatMap timeStatMap;
};

}

#endif //CREST_CFLRSTATS_H
