/**
 * AdjList.cpp
 * @author kisslune 
 */
#include "CFLGraph/AdjList.h"
#include <fstream>

using namespace CREST;


CFLAdjList* CFLAdjList::copy()
{
    auto retval = new CFLAdjList();
    retval->_adjList = this->_adjList;
    return retval;
}


void CFLAdjList::buildGraphFromFile(const std::string &graphFile, CFG& grammar)
{
    GraphBase::buildGraphFromFile(graphFile,grammar);

    for (auto &edge: _edgeList)
        addEdge(edge.src(), edge.dst(), edge.label());
}


void CFLAdjList::dumpGraphToFile(const std::string &fname, CFG& grammar)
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
    for (auto &node: *this)
    {
        NodeID src = node.first;
        for (auto &lblSuccs: getSuccessors(src))
        {
            for (auto dst: lblSuccs.second)
                edgeSet[src][dst].insert(lblSuccs.first);
        }
    }
    /// Write edges
    for (auto &iter1: edgeSet)
    {
        for (auto &iter2: iter1.second)
        {
            for (auto iter3: iter2.second)
            {
                std::string lbl = grammar.getSymbName(iter3.first);
                file << iter1.first << '\t' << iter2.first << '\t' << lbl << '\t' << iter3.second << std::endl;
            }
        }
    }

    file.close();
}