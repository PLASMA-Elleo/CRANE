/**
 * CFLGraphBuilder.h
 * @author kisslune
 * @desc Graph builder for CFL-reachability
 */

#ifndef CREST_CFLGRAPHBUILDER_H
#define CREST_CFLGRAPHBUILDER_H

#include "Util/Util.h"

namespace CREST
{
class CFLAdjList;
class CFG;

class CFLGraphBuilder
{
public:
    CFLGraphBuilder() = delete;

    /**
     * @param graph the graph to be written
     * @param graphFile the graph file name
     * @param grammar the grammar used to build the graph
     */
    static void buildGraphFromFile(CFLAdjList* graph, const std::string& graphFile, CFG* grammar);
    /**
     * @param graph the graph to be dumped
     * @param fname the output graph file name
     * @param grammar the grammar used in the graph
     */
    static void dumpGraphToFile(CFLAdjList* graph, const std::string& fname, CFG* grammar);
};
}

#endif //CREST_CFLGRAPHBUILDER_H
