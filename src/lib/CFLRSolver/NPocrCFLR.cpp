/**
 * NPocrCFLR.cpp
 * @author kisslune
 */

#include "CFLRSolver/CFLRSolvers.h"

using namespace CREST;


/*!
 * Deactivate transitive rules
 */
std::unordered_set<Label> NPocrCFLR::binarySumm(Label lbl1, Label lbl2)
{
    auto retval = StdCFLR::binarySumm(lbl1, lbl2);
    if (lbl1 == lbl2)
        retval.erase(lbl1);
    return retval;
}


void NPocrCFLR::initSolver()
{
    StdCFLR::initSolver();

    /// Initialize spanning trees for each node
    for (auto lbl : TranAwareCFG(grammar()).getTranSymbs())
    {
        ptrees[lbl] = new SpanningTree();
        strees[lbl] = new SpanningTree();
    }
    for (auto it : *graph())
    {
        for (auto lbl : TranAwareCFG(grammar()).getTranSymbs())
        {
            NodeID nId = it.first;
            ptrees[lbl]->addInd(nId, nId);
            strees[lbl]->addInd(nId, nId);
        }
    }
}


void NPocrCFLR::processCFLItem(CFLItem item)
{
    /// Process primary items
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
            TreeNode* dst = strees[lblSuccs.first.first]->getNode(item.dst(), item.dst());
            checkStree(item.label(), item.src(), dst);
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
            TreeNode* src = ptrees[lblPreds.first.first]->getNode(item.src(), item.src());
            checkPtree(item.label(), src, item.dst());
            newLbls.erase(item.label());
        }
        propBackward(lblPreds.second, item.dst(), newLbls);
    }
}


void NPocrCFLR::procPrimaryItem(CFLItem item)
{
    char lbl = item.label().first;
    NodeID px = item.dst();
    NodeID sx = item.src();
    /// py is the root of ptree(item.src())
    TreeNode* py = ptrees[lbl]->getNode(item.src(), item.src());
    /// sy is the root of stree(item.dst())
    TreeNode* sy = strees[lbl]->getNode(item.dst(), item.dst());

    traverseStree(lbl, px, py, sx, sy);
}


void NPocrCFLR::traverseStree(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy)
{
    traversePtree(lbl, px, py, sx, sy);

    for (auto sz : sy->children)
    {
        if (!strees[lbl]->hasInd(py->id, sz->id))
            /// Only handle sz when py -lbl-> sz does not exist
            traverseStree(lbl, px, py, sy->id, sz);
    }
}


void NPocrCFLR::traversePtree(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy)
{
    updateTrEdge(lbl, px, py, sx, sy);

    for (auto pz : py->children)
    {
        if (!ptrees[lbl]->hasInd(sy->id, pz->id))
            /// Only handle pz when pz -lbl->sy does not exist
            traversePtree(lbl, py->id, pz, sx, sy);
    }
}


/*!
 * Add a node py to ptree(sy) as a child of px; \n
 * add a node sy to stree(py) as a child of sx.
 */
bool NPocrCFLR::updateTrEdge(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy)
{
    TreeNode* newPy = ptrees[lbl]->addInd(sy->id, py->id);
    if (!newPy)
        return false;   // the node py is already in ptree(sy)

    /// ptrees[lbl]->getNode(sy->id, px) refers to the node px in ptree(sy)
    ptrees[lbl]->insertTreeEdge(ptrees[lbl]->getNode(sy->id, px), newPy);

    TreeNode* newSy = strees[lbl]->addInd(py->id, sy->id);
    /// strees[lbl]->getNode(py->id, sx) refers to the node sx in stree(py)
    strees[lbl]->insertTreeEdge(strees[lbl]->getNode(py->id, sx), newSy);
    /// Update adjacency lists
    graph()->addEdge(py->id, sy->id, Label(lbl, 0));
    /// Push the new edge into worklist as a secondary edge
    pushIntoWorklist(py->id, sy->id, Label(lbl, 0), Secondary);

    return true;
}


void NPocrCFLR::checkPtree(Label newLbl, TreeNode* src, NodeID dst)
{
    for (auto child : src->children)
        if (checkAndAddEdge(child->id, dst, newLbl))
        {
            pushIntoWorklist(child->id, dst, newLbl, Primary);
            checkPtree(newLbl, child, dst);
        }
}


void NPocrCFLR::checkStree(Label newLbl, NodeID src, TreeNode* dst)
{
    for (auto child : dst->children)
        if (checkAndAddEdge(src, child->id, newLbl))
        {
            pushIntoWorklist(src, child->id, newLbl, Primary);
            checkStree(newLbl, src, child);
        }
}


uint64_t NPocrCFLR::getNumOfChecks()
{
    uint64_t retval = checks;
    for (auto it : ptrees)
        retval += it.second->checks;
    for (auto it : strees)
        retval += it.second->checks;
    return retval;
}