/**
 * CFLAdjList.h
 * @author kisslune
 * @desc Adjacency-list graph representation used in CFL-reachability
 */

#ifndef CREST_ADJLIST_H
#define CREST_ADJLIST_H

#include <map>
#include "Util/Util.h"
#include "GraphBase.h"

namespace CREST
{
/**
 * Adjacency-list graph representation
 */
class CFLAdjList : public GraphBase
{
public:
    using TypedMap = std::unordered_map<Label, BitVector>;

    CFLAdjList* copy();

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

    /// node type
    class AdjListNode
    {
        friend class CFLAdjList;
        TypedMap succMap;
        TypedMap predMap;

    public:
        explicit AdjListNode() = default;

        const inline BitVector& getSuccessors(const Label& lbl)
        { return succMap[lbl]; }

        const inline BitVector& getPredecessors(const Label& lbl)
        { return predMap[lbl]; }
    };

    using AdjList = std::unordered_map<NodeID, AdjListNode>;
    using const_iterator = AdjList::const_iterator;

public:
    /// iterators
    //@{
    inline const_iterator begin() const
    { return _adjList.begin(); }

    inline const_iterator end() const
    { return _adjList.end(); }
    //@}

    /// node operations
    //@{
    void addNode(NodeID n)
    {
        _adjList.emplace(n, AdjListNode());
    }

    /// Get the successor map of n (label -> successors)
    inline const TypedMap& getSuccessors(NodeID n)
    { return _adjList[n].succMap; }

    /// Get the predecessor map of n (label -> predecessors)
    inline const TypedMap& getPredecessors(NodeID n)
    { return _adjList[n].predMap; }

    /// Get the successors of n connected by edges with lbl
    inline const BitVector& getSuccessors(NodeID n, Label lbl)
    { return _adjList[n].succMap[lbl]; }

    /// Get the predecessors of n connected by edges with lbl
    inline const BitVector& getPredecessors(NodeID n, Label lbl)
    { return _adjList[n].predMap[lbl]; }
    //@}

    /// edge operations
    //@{
    inline void addEdge(NodeID src, NodeID dst, Label lbl)
    {
        _adjList[src].succMap[lbl].set(dst);
        _adjList[dst].predMap[lbl].set(src);
    }

    /**
     * @param src the shared source
     * @param dstSet the set of destinations, preserving only the new destinations after this method
     * @param lbl the shared label
     */
    inline void addEdges(NodeID src, BitVector& dstSet, Label lbl)
    {
        if (_adjList[src].succMap[lbl] |= dstSet)
        {
            for (NodeID dst : dstSet)
                _adjList[dst].predMap[lbl].set(src);
        }
    }

    /**
     * @param srcSet the shared sources, preserving only the new sources after this method
     * @param dst the set of shared destination,
     * @param lbl the shared label
    */
    inline void addEdges(BitVector& srcSet, NodeID dst, Label lbl)
    {
        if (_adjList[dst].predMap[lbl] |= srcSet)
        {
            for (NodeID src : srcSet)
                _adjList[src].succMap[lbl].set(dst);
        }
    }

    /**
     * Check and add single edge, return true if a new edge is added.
     */
    inline bool checkAndAddEdge(NodeID src, NodeID dst, Label lbl)
    {
        _adjList[src].succMap[lbl].test_and_set(dst);
        return _adjList[dst].predMap[lbl].test_and_set(src);
    }

    /**
     * @param src the shared source
     * @param dstSet a set of destinations
     * @param lbl the shared label
     * @return dsts of src -lbl-> dst that is not in the graph
     */
    inline BitVector checkAndAddEdges(NodeID src, const BitVector& dstSet, Label lbl)
    {
        BitVector newDsts;
        if (_adjList[src].succMap[lbl] |= dstSet)
        {
            for (const NodeID dst : dstSet)
                if (_adjList[dst].predMap[lbl].test_and_set(src))
                    newDsts.set(dst);
        }
        return newDsts;
    }

    /**
     * @param srcSet a set of sources
     * @param dst the shared destination,
     * @param lbl the shared label
     * @return srcs of src -lbl-> dst that is not in the graph
     */
    inline BitVector checkAndAddEdges(const BitVector& srcSet, NodeID dst, Label lbl)
    {
        BitVector newSrcs;
        if (_adjList[dst].predMap[lbl] |= srcSet)
        {
            for (const NodeID src : srcSet)
                if (_adjList[src].succMap[lbl].test_and_set(dst))
                    newSrcs.set(src);
        }
        return newSrcs;
    }

    inline bool hasEdge(NodeID src, NodeID dst, Label lbl)
    {
        auto iter1 = _adjList.find(src);
        if (iter1 == _adjList.end())
            return false;

        auto iter2 = iter1->second.succMap.find(lbl);
        if (iter2 == iter1->second.succMap.end())
            return false;

        return iter2->second.test(dst);
    }

    inline bool removeEdge(NodeID src, NodeID dst, Label lbl)
    {
        if (!hasEdge(src, dst, lbl))
            return false;
        _adjList[src].succMap[lbl].reset(dst);
        _adjList[dst].predMap[lbl].reset(src);
        return true;
    }
    //@}

    /// statistics
    //@{
    uint32_t numOfNodes() override
    { return _adjList.size(); }

    uint64_t numOfEdges() override
    {
        uint64_t retval = 0;
        for (auto& node : _adjList)
            for (auto& succs : node.second.succMap)
                retval += succs.second.count();
        return retval;
    }

    uint64_t numOfEdges(CFGSymb s) override
    {
        uint32_t retval = 0;
        for (auto& node : _adjList)
            for (auto& succs : node.second.succMap)
                if (succs.first.first == s)
                    retval += succs.second.count();
        return retval;
    }
    //@}

private:
    inline AdjListNode getNode(NodeID n)
    {
        // TODO: rep node for graph simplification
        return _adjList[n];
    }

    inline bool hasNode(NodeID n) const
    { return _adjList.find(n) != _adjList.end(); }

private:
    AdjList _adjList;
};


/*!
 * Adjacency-list graph representation (old version)
 */
class OldCFLAdjList
{
public:
    typedef std::map<const Label, BitVector> TypeMap;
    typedef std::unordered_map<NodeID, TypeMap> DataMap;
    typedef typename DataMap::iterator iterator;
    typedef typename DataMap::const_iterator const_iterator;

protected:
    DataMap succMap;
    DataMap predMap;
    const BitVector emptyData;
    BitVector diff;

public:
    // Constructor
    OldCFLAdjList()
    {}

    // Destructor
    virtual ~OldCFLAdjList() = default;

    virtual void clear()
    {
        succMap.clear();
        predMap.clear();
    }

    inline const_iterator begin() const
    {
        return succMap.begin();
    }

    inline const_iterator end() const
    {
        return succMap.end();
    }

    inline iterator begin()
    {
        return succMap.begin();
    }

    inline iterator end()
    {
        return succMap.end();
    }

    inline DataMap& getSuccMap()
    {
        return succMap;
    }

    inline DataMap& getPredMap()
    {
        return predMap;
    }

    inline TypeMap& getSuccessors(const NodeID n)
    {
        return succMap[n];
    }

    inline TypeMap& getPredecessors(const NodeID n)
    {
        return predMap[n];
    }

    inline BitVector& getSuccs(const NodeID n, const Label lbl)
    {
        return succMap[n][lbl];
    }

    inline BitVector& getPreds(const NodeID n, const Label lbl)
    {
        return predMap[n][lbl];
    }

    // Alias data operations
    //@{
    inline void addEdge(const NodeID src, const NodeID dst, const Label lbl)
    {
        succMap[src][lbl].set(dst);
        predMap[dst][lbl].set(src);
    }

    inline void addEdges(const NodeID src, const BitVector& dstSet, const Label lbl)
    {
        if (succMap[src][lbl] |= dstSet)
        {
            for (const NodeID dst : dstSet)
                predMap[dst][lbl].set(src);
        }
    }

    inline void addEdges(const BitVector& srcSet, const NodeID dst, const Label lbl)
    {
        if (predMap[dst][lbl] |= srcSet)
        {
            for (const NodeID src : srcSet)
                succMap[src][lbl].set(dst);
        }
    }

    inline bool checkAndAddEdge(const NodeID src, const NodeID dst, const Label lbl)
    {
        succMap[src][lbl].test_and_set(dst);
        return predMap[dst][lbl].test_and_set(src);
    }

    inline BitVector checkAndAddEdges(const NodeID src, const BitVector& dstSet, const Label lbl)
    {
        BitVector newDsts;
        if (succMap[src][lbl] |= dstSet)
        {
            for (const NodeID dst : dstSet)
                if (predMap[dst][lbl].test_and_set(src))
                    newDsts.set(dst);
        }
        return newDsts;
    }

    inline BitVector checkAndAddEdges(const BitVector& srcSet, const NodeID dst, const Label lbl)
    {
        BitVector newSrcs;
        if (predMap[dst][lbl] |= srcSet)
        {
            for (const NodeID src : srcSet)
                if (succMap[src][lbl].test_and_set(dst))
                    newSrcs.set(src);
        }
        return newSrcs;
    }

    inline bool hasEdge(const NodeID src, const NodeID dst, const Label lbl)
    {
        auto it1 = succMap.find(src);
        if (it1 == succMap.end())
            return false;

        auto it2 = it1->second.find(lbl);
        if (it2 == it1->second.end())
            return false;

        return it2->second.test(dst);
    }

    /* This is a dataset version, to be modified to a cflData version */
    inline void clearEdges(const NodeID n)
    {
        succMap[n].clear();
        predMap[n].clear();
    }
    //@}

    bool addNode(NodeID n)
    {
        predMap[n];
        succMap[n];
        return true;
    }
};
}

#endif //CREST_ADJLIST_H
