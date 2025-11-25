/**
 * ECG.h
 * @author kisslune
 * @desc Edge-critical graph, used in boosting the handling of transitive relations.
 */

#ifndef CREST_ECG_H
#define CREST_ECG_H

#include "Util/Util.h"

namespace CREST
{
/**
 * Edge-critical graph.
 */
class ECG
{
public:
    enum ECGBuildTy
    {
        Static,     ///< nodes are statically initialized and fixed throughout the lifecycle
        Dynamic     ///< nodes are dynamically created and inserted during edge insertion
    };

    /// Node type
    struct ECGNode
    {
        NodeID id;
        std::unordered_set<ECGNode*> successors;
        std::unordered_set<ECGNode*> predecessors;

        explicit ECGNode(NodeID i) : id(i)
        {}
    };

    using ECGEdge = std::pair<ECGNode*, ECGNode*>;   // first: src, second: dst

    /// Recording the visited nodes in ECG edge processing
    struct VisitedStack
    {
        std::stack<ECGNode*> _stack;
        std::unordered_set<ECGNode*> _set;

        VisitedStack() = default;

        inline ECGNode* top()
        { return _stack.top(); }

        inline void push(ECGNode* n)
        {
            _set.insert(n);
            _stack.push(n);
        }

        inline void pop()
        {
            _set.erase(_stack.top());
            _stack.pop();
        }

        inline bool hasElement(ECGNode* n)
        { return _set.find(n) != _set.end(); }
    };

    /// calculators
    uint32_t checks;

protected:
    std::unordered_map<NodeID, NodeID> nodeToRepMap;   //< mapping nodes to their representatives
    std::unordered_map<NodeID, ECGNode*> idToNodeMap;   //< collection of nodes
    std::unordered_map<NodeID, BitVector> reachableMap;   //< mapping a node to the nodes that it is reachable
    std::unordered_map<NodeID, BitVector> newEdgeMap;

    VisitedStack* visited;
    ECGBuildTy buildTy;

public:
    /// constructor
    explicit ECG(ECGBuildTy buildType = Static) :
            checks(0), visited(nullptr), buildTy(buildType)
    {
        assert((buildType >= Static && buildType <= Dynamic) && "Unknown ECG build type!");
    };

    /// node methods
    //@{
    inline void addNode(NodeID id)
    {
        idToNodeMap[id] = new ECGNode(id);
        setReachable(id, id);
    }

    inline NodeID repNodeID(NodeID id) const
    {
        auto it = nodeToRepMap.find(id);
        if (it == nodeToRepMap.end())
            return id;
        return it->second;
    }
    //@}

    /// edge methods
    //@{
    inline ECGNode* getNode(NodeID id)
    {
        auto it = idToNodeMap.find(id);
        if (buildTy != Static && it == idToNodeMap.end())
        {
            addNode(id);
            return idToNodeMap[id];
        }
        assert(it != idToNodeMap.end() && "Node not found!");
        return it->second;
    }

    inline bool hasEdge(NodeID src, NodeID dst)
    {
        ECGNode* srcNode = getNode(src);
        return srcNode->successors.find(getNode(dst)) != srcNode->successors.end();
    }

    inline void addEdge(NodeID src, NodeID dst)
    {
        ECGNode* srcNode = getNode(src);
        ECGNode* dstNode = getNode(dst);
        addEdge(srcNode, dstNode);
    }

    inline static void addEdge(ECGNode* src, ECGNode* dst)
    {
        src->successors.insert(dst);
        dst->predecessors.insert(src);
    }

    inline void removeEdge(NodeID src, NodeID dst)
    {
        ECGNode* vSrc = getNode(src);
        ECGNode* vDst = getNode(dst);
        removeEdge(vSrc, vDst);
    }

    inline static void removeEdge(ECGEdge edge)
    {
        ECGNode* vSrc = edge.first;
        ECGNode* vDst = edge.second;
        removeEdge(vSrc, vDst);
    }

    inline static void removeEdge(ECGNode* src, ECGNode* dst)
    {
        src->successors.erase(dst);
        dst->predecessors.erase(src);
    }
    //@}

    /// adjacency list methods
    //@{
    inline bool isReachable(NodeID n, NodeID tgt)
    {
        checks++;
        return reachableMap[n].test(tgt);
    }

    inline void setReachable(NodeID n, NodeID tgt)
    { reachableMap[n].set(tgt); }

    inline void recordNewEdge(NodeID n, NodeID tgt)
    { newEdgeMap[n].set(tgt); }
    //@}

    /// graph methods
    std::unordered_map<NodeID, BitVector>& insertForwardEdge(NodeID i, NodeID j);
    std::unordered_map<NodeID, BitVector>& insertBackEdge(NodeID i, NodeID j);
    void searchForward(ECGNode* vi, ECGNode* vj);
    void searchBackward(ECGNode* vi, ECGNode* vj);
    void searchBackwardInCycle(ECGNode* vi, ECGNode* vj);   // no use vj
    void simplifyCycle(ECGNode* vi);
    void stepInto(ECGNode* vi);

    /// calculator
    uint32_t countReachablePairs();
    void countECGEdges();
};
}

#endif //CREST_ECG_H
