/**
 * FwdTemporalList.cpp
 * @author kisslune
 */
#include "CFLGraph/TemporalListFwd.h"
#include <fstream>

using namespace CREST;

bool TemporalListFwd::addEdge(uint32_t src, uint32_t dst, CREST::Label lbl)
{
    if (!_outEdgeSet[src][lbl].test(dst))
    {
        _outEdgeSet[src][lbl].set(dst);
        _outEdgeList[src][lbl].succVec.push_back(dst);
        return true;
    }
    return false;
}


bool TemporalListFwd::addEdges(uint32_t src, const BitVector &dsts, CREST::Label lbl)
{
    BitVector newDsts;
    newDsts.intersectWithComplement(dsts, _outEdgeSet[src][lbl]);
    _outEdgeSet[src][lbl] |= newDsts;
    for (auto dst : newDsts)
        _outEdgeList[src][lbl].succVec.push_back(dst);
    return !newDsts.empty();
}


uint64_t TemporalListFwd::numOfEdges()
{
    uint64_t retval = 0;
    for (const auto &nodeItr : _outEdgeList)
    {
        for (const auto &typeItr : nodeItr)
        {
            retval += typeItr.second.succVec.size();
        }
    }
    return retval;
}


uint64_t TemporalListFwd::numOfEdges(CFGSymb s)
{
    uint64_t retval = 0;
    for (const auto &nodeItr : _outEdgeList)
    {
        for (const auto &typeItr : nodeItr)
        {
            if (typeItr.first.first == s)
                retval += typeItr.second.succVec.size();
        }
    }
    return retval;
}


void TemporalListFwd::buildGraphFromFile(const std::string &graphFile, CFG &grammar)
{
    GraphBase::buildGraphFromFile(graphFile, grammar);

    // preallocate
    _outEdgeList.assign(_numOfNodes, std::unordered_map<Label, TemporalVector>());
    _outEdgeSet.assign(_numOfNodes, std::unordered_map<Label, BitVector>());

    // add initial edges
    for (auto &edge : _edgeList)
    {
        addEdge(edge.src(), edge.dst(), edge.label());
        _outEdgeList[edge.src()][edge.label()].NEW_END++;
    }
}


void TemporalListFwd::dumpGraphToFile(const std::string &fname, CREST::CFG &grammar)
{
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::map<NodeID, std::map<NodeID, std::set<Label>>> edgeSet;  // ordered edge set
    /// Collect edges
    for (uint32_t src = 0; src < _numOfNodes; src++)
    {
        for (auto &lblSuccs : _outEdgeList[src])
        {
            for (auto dst : lblSuccs.second.succVec)
                edgeSet[src][dst].insert(lblSuccs.first);
        }
    }
    /// Write edges
    for (auto &iter1 : edgeSet)
    {
        for (auto &iter2 : iter1.second)
        {
            for (auto iter3 : iter2.second)
            {
                std::string lbl = grammar.getSymbName(iter3.first);
                file << iter1.first << '\t' << iter2.first << '\t' << lbl << '\t' << iter3.second << std::endl;
            }
        }
    }

    file.close();
}