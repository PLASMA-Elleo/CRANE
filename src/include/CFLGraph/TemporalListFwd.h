/**
 * FwdTemporalList.h
 * @author kisslune
 */

#ifndef CREST_TEMPORALLISTFWD_H
#define CREST_TEMPORALLISTFWD_H

#include "GraphBase.h"

namespace CREST
{
/**
 * Temporal Vector struct for edge storage with NEW/OLD sliding pointers.
 */
struct TemporalVector
{
    uint32_t OLD_END = 0;
    uint32_t NEW_END = 0;
    std::vector<uint32_t> succVec;
};


class TemporalListFwd : public GraphBase
{
    using EdgeList = std::vector<std::unordered_map<Label, TemporalVector>>;
    using EdgeSet = std::vector<std::unordered_map<Label, BitVector>>;

public:
    /**
     * @param graph the graph to be written
     * @param graphFile the graph file name
     * @param grammar the grammar used to build the graph
     */
    void buildGraphFromFile(const std::string &graphFile, CFG &grammar) override;
    /**
     * @param graph the graph to be dumped
     * @param fname the output graph file name
     * @param grammar the grammar used in the graph
     */
    void dumpGraphToFile(const std::string &fname, CFG &grammar) override;

    bool addEdge(uint32_t src, uint32_t dst, Label lbl);
    bool addEdges(uint32_t src, const BitVector& dsts, Label lbl);

    uint32_t numOfNodes() override
    { return _outEdgeList.size(); }

    uint64_t numOfEdges() override;
    uint64_t numOfEdges(CFGSymb s) override;

    EdgeList &outEdgeList()
    { return _outEdgeList; }

    EdgeSet &hashEdgeSet()
    { return _outEdgeSet; }

    std::unordered_map<Label, TemporalVector> &getSuccessors(NodeID n)
    { return _outEdgeList[n]; }

    TemporalVector &getSuccessors(NodeID n, Label l)
    { return _outEdgeList[n][l]; }

protected:
    EdgeList _outEdgeList;
    EdgeSet _outEdgeSet;
};
}

#endif //CREST_TEMPORALLISTFWD_H
