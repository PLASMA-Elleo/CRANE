/**
 * PocrCFLR.cpp
 * @author kisslune
 */

#include "CFLRSolver/CFLRSolvers.h"
#include "Util/Options.h"

using namespace CREST;

/*!
 * Deactivate transitive rules
 */
std::unordered_set<Label> PocrCFLR::binarySumm(Label lbl1, Label lbl2)
{
    auto retval = StdCFLR::binarySumm(lbl1, lbl2);
    if (lbl1 == lbl2)
        retval.erase(lbl1);
    return retval;
}


/*!
 * Process an item popped from the worklist
 */
void PocrCFLR::processCFLItem(CFLItem item)
{
    /// Process primary transitive items based on the ordered CFL-reachability scheme of POCR
    if (TranAwareCFG(grammar()).isTransitive(item.label().first) && isPrimary(item))
    {
        procPrimaryItem(item);
        return;
    }

    /// Process other items
    for (Label newTy : unarySumm(item.label()))
        if (checkAndAddEdge(item.src(), item.dst(), newTy))
            pushIntoWorklist(item.src(), item.dst(), newTy, Primary);

    for (auto& lblSuccs : graph()->getSuccessors(item.dst()))
    {
        auto newLbls = binarySumm(item.label(), lblSuccs.first);
        /// Handle X ::= X A
        if (newLbls.count(item.label()) && TranAwareCFG(grammar()).isTransitive(lblSuccs.first.first))
        {
            ECGNode* dst = getECG(lblSuccs.first)->getNode(item.dst());
            checkSuccs(item.label(), item.src(), dst);
            newLbls.erase(item.label());
        }
        propForward(item.src(), lblSuccs.second, newLbls);
    }

    for (auto& lblPreds : graph()->getPredecessors(item.src()))
    {
        auto newLbls = binarySumm(lblPreds.first, item.label());
        /// Handle X ::= A X
        if (newLbls.count(item.label()) && TranAwareCFG(grammar()).isTransitive(lblPreds.first.first))
        {
            ECGNode* src = getECG(lblPreds.first)->getNode(item.src());
            checkPreds(item.label(), src, item.dst());
            newLbls.erase(item.label());
        }
        propBackward(lblPreds.second, item.dst(), newLbls);
    }

    /// Derive edges via dyck aware rules (if available)
    if (Options::DyckAwareOpt())
        verticalProp(item);
}


/*!
 * Transitive items generated in this methods are marked as secondary
 */
void PocrCFLR::procPrimaryItem(CFLItem item)
{
    auto lbl = item.label();
    NodeID src = item.src();
    NodeID dst = item.dst();

    if (getECG(lbl)->isReachable(src, dst))
        return;

    std::unordered_map<NodeID, BitVector>* newEdgeMapPtr;

    if (getECG(lbl)->isReachable(dst, src))    // src --> dst is a back edge
        newEdgeMapPtr = &getECG(lbl)->insertBackEdge(src, dst);
    else
        newEdgeMapPtr = &getECG(lbl)->insertForwardEdge(src, dst);

    for (auto& it : *newEdgeMapPtr)
    {
        graph()->addEdges(it.first, it.second, item.label());
        for (auto newDst : it.second)
            pushIntoWorklist(it.first, newDst, item.label(), Secondary);
    }
}


/*!
 * Process X ::= A X using ECGs
 */
void PocrCFLR::checkPreds(Label newLbl, ECGNode* src, NodeID dst)
{
    for (auto& pred : src->predecessors)
        if (checkAndAddEdge(pred->id, dst, newLbl))
        {
            pushIntoWorklist(pred->id, dst, newLbl, Primary);
            checkPreds(newLbl, pred, dst);
        }
}


/*!
 * Process X ::= A X using ECGs
 */
void PocrCFLR::checkSuccs(Label newLbl, NodeID src, ECGNode* dst)
{
    for (auto& succ : dst->successors)
        if (checkAndAddEdge(src, succ->id, newLbl))
        {
            pushIntoWorklist(src, succ->id, newLbl, Primary);
            checkSuccs(newLbl, src, succ);
        }
}


ECG* PocrCFLR::getECG(Label lbl)
{
    auto iter = ecgs.find(lbl);
    if (iter == ecgs.end())
    {
        ecgs[lbl] = new ECG(ECG::Static);
        for (auto& node : *graph())
            ecgs[lbl]->addNode(node.first);
    }
    return ecgs[lbl];
}