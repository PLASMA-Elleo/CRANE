/**
 * SpanForwardParallelOpt.cpp
 * @author kisslune 
 */

#include "CFLRSolver/SpanSolvers.h"
#include "Util/Options.h"

using namespace CREST;

void SpanForwardParallelOpt::runSingleIteration()
{
    reanalyze = false;

#pragma omp parallel for default(none) reduction(+:numOfChecks) schedule(static, 512) num_threads(Options::NumOfThreads())
    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        std::unordered_map<Label, BitVector> edgesToAdd;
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
                    {
                        numOfChecks += new_end - new_start;
                        for (uint32_t j = new_start; j < new_end; j++)
                        {
                            edgesToAdd[newlbl].set(typeItr2.second.succVec[j]);
                        }
                    }
                }
            }

            // new + old and new
            uint32_t new_start_src = typeItr.second.OLD_END;
            uint32_t new_end_src = typeItr.second.NEW_END;
            for (uint32_t i = new_start_src; i < new_end_src; i++)
            {
                NodeID newDst = typeItr.second.succVec[i];
                for (Label newLbl : unarySumm(llbl))
                {
                    numOfChecks++;
                    edgesToAdd[newLbl].set(newDst);
                }
                // old and new
                for (auto &typeItr2 : _graph->getSuccessors(newDst))
                {
                    uint32_t old_start = 0;
                    uint32_t new_end = typeItr2.second.NEW_END;
                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                    {
                        numOfChecks += new_end - old_start;
                        for (uint32_t j = old_start; j < new_end; j++)
                        {
                            edgesToAdd[newlbl].set(typeItr2.second.succVec[j]);
                        }
                    }
                }
            }
        }

        // Add edges
        for (auto &typeIt : edgesToAdd)
        {
            _graph->addEdges(src, typeIt.second, typeIt.first);
        }
    }

    // update old and new
#pragma omp parallel for default(none) schedule(static, 512) num_threads(Options::NumOfThreads())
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