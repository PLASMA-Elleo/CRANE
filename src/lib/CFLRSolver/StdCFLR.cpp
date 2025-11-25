/**
 * StdCFLR.cpp
 * @author kisslune
 */

#include "CFLRSolver/CFLRSolvers.h"
#include "Util/Options.h"

using namespace CREST;

StdCFLR::StdCFLR(CFG* grammar, CFLAdjList* graph) :
        _grammar(grammar), _graph(graph), _secGraph(nullptr), reanalyze(false), checks(0)
{
    assert(grammar && "Uninitialized grammar in CFL-reachability solver!");
    assert(graph && "Uninitialized graph in CFL-reachability solver!");

    if (Options::OptSolver() && Options::RecordPropEdges())
    {
        _secGraph = new CFLAdjList();
    }
}


uint64_t StdCFLR::solve()
{
    initSolver();
    do
    {
        reanalyze = false;
        while (!isWorklistEmpty())
        {
            CFLItem item = popFromWorklist();
            processCFLItem(item);
        }
    } while (reanalyze);

    return getNumOfChecks();
}


void StdCFLR::initSolver()
{
    /// Add all edges in the graph into the worklist
    for (auto node : *graph())
    {
        NodeID nodeId = node.first;
        for (auto& lblSuccs : graph()->getSuccessors(nodeId))
        {
            for (NodeID succ : lblSuccs.second)
                pushIntoWorklist(nodeId, succ, lblSuccs.first);
        }
    }

    /// Add self-cycles for empty rules, i.e., X ::= epsilon
    for (auto node : *graph())
    {
        NodeID nodeId = node.first;
        for (CFGSymb lhs : grammar()->getEmptyRules())
        {
            graph()->addEdge(nodeId, nodeId, Label(lhs, 0));
            pushIntoWorklist(nodeId, nodeId, Label(lhs, 0));
        }
    }
}


void StdCFLR::processCFLItem(CFLItem item)
{
    /// Derive edges via unary production rules
    for (Label newTy : unarySumm(item.label()))
        if (checkAndAddEdge(item.src(), item.dst(), newTy))
            pushIntoWorklist(item.src(), item.dst(), newTy);

    /// Derive edges via binary production rules
    //@{
    for (auto& lblSuccs : graph()->getSuccessors(item.dst()))
        propForward(item.src(), lblSuccs.second, binarySumm(item.label(), lblSuccs.first));

    for (auto& lblPreds : graph()->getPredecessors(item.src()))
        propBackward(lblPreds.second, item.dst(), binarySumm(lblPreds.first, item.label()));
    //@}

    /// Derive edges via dyck aware rules (if available)
    if (Options::DyckAwareOpt())
        verticalProp(item);
}


void StdCFLR::propForward(NodeID src, const BitVector& dsts, const std::unordered_set<Label>& lbls)
{
    for (Label lbl : lbls)
    {
        for (NodeID newDst : checkAndAddEdges(src, dsts, lbl))
            pushIntoWorklist(src, newDst, lbl);

        /// naive solution
//            for (NodeID dst : iter.second)
//            {
//                if (checkAndAddEdge(item.src(), dst, newLbl))
//                    pushIntoWorklist(item.src(), dst, newLbl);
//
//            }
    }
}


void StdCFLR::propBackward(const BitVector& srcs, NodeID dst, const std::unordered_set<Label>& lbls)
{
    for (auto lbl : lbls)
    {
        for (NodeID newSrc : checkAndAddEdges(srcs, dst, lbl))
            pushIntoWorklist(newSrc, dst, lbl);

        /// naive solution
//            for (NodeID src : iter.second)
//            {
//                if (checkAndAddEdge(src, item.dst(), newLbl))
//                    pushIntoWorklist(src, item.dst(), newLbl);
//            }
    }
}


void StdCFLR::verticalProp(CFLItem item)
{
    if (grammar()->isaTerminal(item.label().first))
        return;

    for (auto& rules : grammar()->getParentheses(item.label().first))
    {
        auto predSymb = rules.first.first;
        auto succSymb = rules.first.second;

        for (auto& preds : graph()->getPredecessors(item.src()))
        {
            if (preds.first.first == predSymb)
                for (auto succ : graph()->getSuccessors(item.dst(), Label(succSymb, preds.first.second)))
                    for (auto tgtSymb : rules.second)
                    {
                        // TODO: handle more subscript calculations
                        for (auto newSrc : checkAndAddEdges(preds.second, succ, Label(tgtSymb, 0)))
                            pushIntoWorklist(newSrc, succ, Label(tgtSymb, 0));
                    }
        }
    }
}


std::unordered_set<Label> StdCFLR::unarySumm(Label lbl)
{
    std::unordered_set<Label> retVal;
    auto& lhsSet = grammar()->getLHS(lbl.first);

    for (auto lhs : lhsSet)
    {
        if (!lhs)
            continue;

        if (grammar()->isaVariantSymb(lhs) && grammar()->isaVariantSymb(lbl.first))
            retVal.insert(Label(lhs, lbl.second));
        else
            retVal.insert(Label(lhs, 0));
    }

    return retVal;
}


std::unordered_set<Label> StdCFLR::binarySumm(Label lbl1, Label lbl2)
{
    std::unordered_set<Label> retVal;
    auto lhsSet = grammar()->getLHS(lbl1.first, lbl2.first);

    for (auto lhs : lhsSet)
    {
        if (!lhs)       // a fault label
            continue;

        if (grammar()->isaVariantSymb(lbl1.first))
        {
            if ((grammar()->isaVariantSymb(lbl2.first) && lbl1.second == lbl2.second)
                || !grammar()->isaVariantSymb(lbl2.first))
            {
                if (grammar()->isaVariantSymb(lhs))
                    retVal.insert(Label(lhs, lbl1.second));
                else
                    retVal.insert(Label(lhs, 0));
            }
        }
        else if (grammar()->isaVariantSymb(lbl2.first))
        {
            if (grammar()->isaVariantSymb(lhs))
                retVal.insert(Label(lhs, lbl2.second));
            else
                retVal.insert(Label(lhs, 0));
        }
        else
            retVal.insert(Label(lhs, 0));
    }

    return retVal;
}


bool StdCFLR::checkAndAddEdge(NodeID srcId, NodeID dstId, Label lbl)
{
    if (!lbl.first) return false;
    checks++;

    // TODO: store prop edges?

    if (Options::OptSolver() && CompressedCFG(_grammar).isaPropSymb(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdge(srcId, dstId, lbl);
        else
            return true;
    }

    return graph()->checkAndAddEdge(srcId, dstId, lbl);
}


BitVector StdCFLR::checkAndAddEdges(NodeID srcId, const BitVector& dstData, Label lbl)
{
    if (!lbl.first) return {};
    checks += dstData.count();

    if (Options::OptSolver() && CompressedCFG(_grammar).isaPropSymb(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdges(srcId, dstData, lbl);
        else
            return dstData;
    }

    return graph()->checkAndAddEdges(srcId, dstData, lbl);
}


BitVector StdCFLR::checkAndAddEdges(const BitVector& srcData, NodeID dstId, Label lbl)
{
    if (!lbl.first) return {};
    checks += srcData.count();

    if (Options::OptSolver() && CompressedCFG(_grammar).isaPropSymb(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdges(srcData, dstId, lbl);
        else
            return srcData;
    }

    return graph()->checkAndAddEdges(srcData, dstId, lbl);
}


CFLAdjList* StdCFLR::secGraph()
{
    if (Options::OptSolver() && Options::RecordPropEdges())
        return _secGraph;
    return nullptr;
}