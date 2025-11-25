/**
 * ECG.cpp \n
 * Created by kisslune on 7/18/24.
 */

#include "CFLGraph/ECG.h"
#include "Util/Options.h"

using namespace CREST;

std::unordered_map<NodeID, BitVector>& ECG::insertForwardEdge(NodeID i, NodeID j)
{
    newEdgeMap.clear();

    ECGNode* vi = getNode(i);
    ECGNode* vj = getNode(j);
    searchBackward(vi, vj);

    addEdge(vi, vj);

    return newEdgeMap;
}


std::unordered_map<NodeID, BitVector>& ECG::insertBackEdge(NodeID i, NodeID j)
{
    newEdgeMap.clear();

    /// Set a back edge, backSrc and backDst will change during the following two-way search
    ECGNode* vi = getNode(i);
    ECGNode* vj = getNode(j);
    searchBackwardInCycle(vi, vj);

    addEdge(vi, vj);

    if (Options::ECGSCC())
        simplifyCycle(vi);

    return newEdgeMap;
}


void ECG::searchBackward(ECGNode* vi, ECGNode* vj)
{
    /// When adding a new forth edge vi --> vj, we should remove all the edges vi' --> vj' such that
    /// vi' in pred(vi) and vj' in succ(vj).
    //@{
    std::stack<ECGEdge> edgesToRemove;
    for (auto succ : vi->successors)
    {
        if (isReachable(vj->id, succ->id) && vj->id != succ->id)
            edgesToRemove.emplace(vi, succ);
    }
    while (!edgesToRemove.empty())
    {
        auto edge = edgesToRemove.top();
        edgesToRemove.pop();
        removeEdge(edge);
    }
    //@}

    searchForward(vi, vj);

    for (auto pred : vi->predecessors)
    {
        if (!isReachable(pred->id, vj->id))
            searchBackward(pred, vj);
    }
}


void ECG::searchForward(ECGNode* vi, ECGNode* vj)
{
    setReachable(vi->id, vj->id);
    recordNewEdge(vi->id, vj->id);

    for (auto succ : vj->successors)
    {
        if (!isReachable(vi->id, succ->id))
            searchForward(vi, succ);
    }
}


void ECG::searchBackwardInCycle(ECGNode* vi, ECGNode* vj)
{
    searchForward(vi, vj);

    for (auto pred : vi->predecessors)
    {
        if (!isReachable(pred->id, vj->id))
            searchBackwardInCycle(pred, vj);
    }
}


void ECG::simplifyCycle(ECGNode* vi)
{
    /// reset visited nodes
    delete visited;
    visited = new VisitedStack();

    stepInto(vi);

    if (visited->top() != vi)
        addEdge(visited->top(), vi);
}


void ECG::stepInto(ECGNode* vi)
{
    visited->push(vi);

    /// select nodes in cycle
    std::stack<ECGNode*> succsInCycle;
    for (auto vj : vi->successors)
        if (isReachable(vj->id, vi->id))
            succsInCycle.push(vj);

    /// trim edges
    while (!succsInCycle.empty())
    {
        ECGNode* vj = succsInCycle.top();
        succsInCycle.pop();

        if (visited->hasElement(vj))
            removeEdge(vi, vj);     // remove redundant back edges
        else
        {
            if (visited->top() != vi)
            {
                /// reset a branch
                removeEdge(vi, vj);
                addEdge(visited->top(), vj);
            }
            stepInto(vj);
        }
    }
}


uint32_t ECG::countReachablePairs()
{
    uint32_t retVal = 0;
    for (auto& iter : reachableMap)
    {
        retVal += iter.second.count();
    }
    return retVal;
}


void ECG::countECGEdges()
{
    uint32_t numOfEdges = 0;
    for (auto it : idToNodeMap)
    {
        numOfEdges += it.second->successors.size();
    }
    std::cout << "#ECGEdge" << "\t" << numOfEdges << std::endl;
}
