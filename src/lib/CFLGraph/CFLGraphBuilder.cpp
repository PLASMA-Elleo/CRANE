/**
 * CFLGraphBuilder.cpp
 * @author kisslune 
 */

#include "CFLGraph/CFLGraphBuilder.h"
#include "CFLGraph/AdjList.h"
#include "CFLGrammar/CFG.h"
#include <fstream>

using namespace CREST;

void CFLGraphBuilder::buildGraphFromFile(CFLAdjList* graph, const std::string& graphFile, CFG* grammar)
{
    std::ifstream gFile;
    gFile.open(graphFile, std::ios::in);
    if (!gFile.is_open())
    {
        errmsg() << "error opening " << graphFile << std::endl;
        exit(0);
    }

    if (!grammar)
    {
        wrnmsg() << "no specified grammar, no graph built!" << std::endl;
        return;
    }

    std::string line;
    while (getline(gFile, line))
    {
        std::vector<std::string> vec = Split(line, '\t');
        if (vec.empty())
            continue;

        NodeID src = stoi(vec[0]);
        NodeID dst = stoi(vec[1]);

        std::string lblString = vec[2];
        if (!grammar->hasSymbol(lblString))
            continue;

        CFGSymb symb = grammar->getSymbID(vec[2]);

        if (vec.size() == 4 && grammar->isaVariantSymb(symb))
            graph->addEdge(src, dst, Label(symb, std::stoi(vec[3])));
        else
            graph->addEdge(src, dst, Label(symb, 0));
    }

    gFile.close();
}


void CFLGraphBuilder::dumpGraphToFile(CFLAdjList* graph, const std::string& fname, CFG* grammar)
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
    for (auto& node : *graph)
    {
        NodeID src = node.first;
        for (auto& lblSuccs : graph->getSuccessors(src))
        {
            for (auto dst : lblSuccs.second)
                edgeSet[src][dst].insert(lblSuccs.first);
        }
    }
    /// Write edges
    for (auto& iter1 : edgeSet)
    {
        for (auto& iter2 : iter1.second)
        {
            for (auto iter3 : iter2.second)
            {
                std::string lbl = grammar->getSymbName(iter3.first);
                file << iter1.first << '\t' << iter2.first << '\t' << lbl << '\t' << iter3.second << std::endl;
            }
        }
    }

    file.close();
}