/**
 * GraphBase.cpp
 * @author kisslune
 * @desc
 */

#include <fstream>
#include <sstream>
#include "CFLGraph/GraphBase.h"

using namespace CREST;

void GraphBase::buildGraphFromFile(const std::string &fname, CFG& grammar)
{
    std::ifstream gFile;
    gFile.open(fname, std::ios::in);
    if (!gFile.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::string line;
    std::stringstream ss;

    while (getline(gFile, line))
    {
        uint from, to;
        std::string symb;
        uint idx = 0;

        ss.clear();
        ss << line;

        if (ss >> from)
        {
            if (_nodeMap.count(from) <= 0)
            {
                _nodeMap[from] = _numOfNodes;
                _revNodeMap[_numOfNodes] = from;
                _numOfNodes++;
            }
        }
        else
            continue;

        if (ss >> to)
        {
            if (_nodeMap.count(to) <= 0)
            {
                _nodeMap[to] = _numOfNodes;
                _revNodeMap[_numOfNodes] = to;
                _numOfNodes++;
            }
        }
        else
            continue;

        ss >> symb;
        if (!grammar.hasSymbol(symb))
            continue;

        ss >> idx;

        CFLItem newEdge(
                _nodeMap.at(from),
                _nodeMap.at(to),
                Label(
                        grammar.getSymbID(symb),
                        idx
                )
        );

        _edgeList.push_back(newEdge);
    }
    gFile.close();
}


void GraphBase::dumpInputGraph(const std::string &fname, CFG& grammar)
{
    std::cout << "\nDump Graph to: " << fname << std::endl;
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    for (const auto &edge: _edgeList)
    {
        file << _revNodeMap[edge.src()] << '\t'
             << _revNodeMap[edge.dst()] << '\t'
             << grammar.getSymbName(edge.label().first);
        if (grammar.isaVariantSymb(edge.label().first))
            file << '\t' << edge.label().second;
        file << std::endl;
    }
}