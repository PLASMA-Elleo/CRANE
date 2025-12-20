/**
 * GraphBase.h
 * @author kisslune
 * @desc
 */

#ifndef CREST_CFLGRAPHBASE_H
#define CREST_CFLGRAPHBASE_H

#include "Util/Util.h"
#include "CFLGrammar/CFG.h"

namespace CREST
{
/*!
 * CFL-reachability worklist item. Each item is an edge containing the info of source, destination, label and attribute.
 */
class CFLItem
{
    NodeID _src;   // source
    NodeID _dst;   // destination
    Label _lbl;   // label
    uint32_t _attr = 0;   // additional attribute

public:
    /// Constructor
    CFLItem(NodeID src, NodeID dst, Label lbl, uint32_t attribute = 0) :
            _src(src), _dst(dst), _lbl(std::move(lbl)), _attr(attribute)
    {}

    inline NodeID src() const
    { return _src; }

    inline NodeID dst() const
    { return _dst; }

    inline Label label() const
    { return _lbl; }

    inline uint32_t attr() const
    { return _attr; }

    /// Methods for comparison
    //@{
    inline bool operator<(const CFLItem &rhs) const
    {
        if (_src != rhs._src) return _src < rhs._src;
        if (_dst != rhs._dst) return _dst < rhs._dst;
        return _lbl < rhs._lbl;
    }

    inline bool operator==(const CFLItem &rhs) const
    {
        return (_src == rhs._src) && (_dst == rhs._dst) && (_lbl == rhs._lbl);
    }
    //@}
};
}


/*!
 * The hash function for CFLItem
 */
template<>
struct std::hash<CREST::CFLItem>
{
    size_t operator()(const CREST::CFLItem &item) const
    { return ((uint64_t) item.src() << 32) | (uint64_t) item.dst(); }
};

namespace CREST
{
class GraphBase
{
public:
    virtual void buildGraphFromFile(const std::string &fname, CFG &grammar);
    virtual void dumpInputGraph(const std::string &fname, CFG &grammar);

    virtual void dumpGraphToFile(const std::string &fname, CFG &grammar)
    { dumpInputGraph(fname, grammar); }

    virtual uint32_t numOfNodes()
    { return _numOfNodes; }

    virtual uint64_t numOfEdges()
    { return _edgeList.size(); }

    virtual uint64_t numOfEdges(CFGSymb s)
    { return 0; }

protected:
    uint32_t _numOfNodes = 0;
    std::vector<CFLItem> _edgeList;
    std::unordered_map<uint32_t, uint32_t> _nodeMap;
    std::unordered_map<uint32_t, uint32_t> _revNodeMap;
};
}

#endif //CREST_CFLGRAPHBASE_H
