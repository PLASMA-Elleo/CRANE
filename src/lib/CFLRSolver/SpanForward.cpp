/**
 * SpanForward.cpp
 * @author kisslune
 */
#include "CFLRSolver/SpanSolvers.h"

using namespace CREST;


void SpanForward::solve()
{
    initSolver();
    do
    {
        numOfIterations++;
//        msg() << "Iteration: " << numOfIterations << std::endl;
        runSingleIteration();
    } while (reanalyze);
    msg() << "TotalIterations: " << numOfIterations << std::endl;
}


void SpanForward::initSolver()
{
    for (uint32_t nID = 0; nID < _graph->numOfNodes(); nID++)
    {
        for (auto lhs : _grammar->getEmptyRules())
            _graph->addEdge(nID, nID, Label(lhs, 0));
    }

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
            typeItr.second.NEW_END = typeItr.second.succVec.size();
    }
}


void SpanForward::runSingleIteration()
{
    reanalyze = false;

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        std::unordered_map<Label, std::vector<NodeID>> edgesToAdd;
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            Label llbl = typeItr.first;
            // old + new
            uint32_t old_start_src = 0;
            uint32_t old_end_src = typeItr.second.OLD_END;
            for (uint32_t i = old_start_src; i < old_end_src; i++)
            {
                NodeID oldDst = typeItr.second.succVec[i];
                // new
                for (auto &typeItr2 : _graph->getSuccessors(oldDst))
                {
                    uint32_t new_start = typeItr2.second.OLD_END;
                    uint32_t new_end = typeItr2.second.NEW_END;

                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = new_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }

            // new + old and new
            uint32_t new_start_src = typeItr.second.OLD_END;
            uint32_t new_end_src = typeItr.second.NEW_END;
            for (uint32_t i = new_start_src; i < new_end_src; i++)
            {
                NodeID newDst = typeItr.second.succVec[i];
                for (Label newLbl : unarySumm(llbl))
                    edgesToAdd[newLbl].push_back(newDst);
                // old and new
                for (auto &typeItr2 : _graph->getSuccessors(newDst))
                {
                    uint32_t old_start = 0;
                    uint32_t new_end = typeItr2.second.NEW_END;
                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = old_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }
        }

        // Add edges
        for (auto &typeIt : edgesToAdd)
        {
            for (auto dst : typeIt.second)
                _graph->addEdge(src, dst, typeIt.first);
        }
    }

    // update old and new
    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            typeItr.second.OLD_END = typeItr.second.NEW_END;
            typeItr.second.NEW_END = typeItr.second.succVec.size();
            if (typeItr.second.OLD_END != typeItr.second.NEW_END)
                reanalyze = true;
        }
    }
}


std::vector<Label> SpanForward::unarySumm(Label lbl)
{
    std::vector<Label> retVal;
    auto &lhsSet = _grammar->getLHS(lbl.first);

    for (auto lhs : lhsSet)
    {
        if (_grammar->isaVariantSymb(lhs) && _grammar->isaVariantSymb(lbl.first))
            retVal.emplace_back(lhs, lbl.second);
        else
            retVal.emplace_back(lhs, 0);
    }

    return retVal;
}


std::vector<Label> SpanForward::binarySumm(Label lbl1, Label lbl2)
{
    std::vector<Label> retVal;
    auto lhsSet = _grammar->getLHS(lbl1.first, lbl2.first);

    for (auto lhs : lhsSet)
    {
        if (_grammar->isaVariantSymb(lbl1.first))
        {
            if ((_grammar->isaVariantSymb(lbl2.first) && lbl1.second == lbl2.second)
                || !_grammar->isaVariantSymb(lbl2.first))
            {
                if (_grammar->isaVariantSymb(lhs))
                    retVal.emplace_back(lhs, lbl1.second);
                else
                    retVal.emplace_back(lhs, 0);
            }
        }
        else if (_grammar->isaVariantSymb(lbl2.first))
        {
            if (_grammar->isaVariantSymb(lhs))
                retVal.emplace_back(lhs, lbl2.second);
            else
                retVal.emplace_back(lhs, 0);
        }
        else
            retVal.emplace_back(lhs, 0);
    }

    return retVal;
}
