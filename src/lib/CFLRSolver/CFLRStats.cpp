//
// Created by kisslune on 7/3/24.
//

#include "CFLRSolver/CFLRStats.h"
#include "CFLRSolver/CFLRBase.h"
#include "CFLRSolver/CFLRSolvers.h"
#include "Util/Options.h"
#include <iomanip>

using namespace CREST;

void CFLRStats::printStats(const std::string &statsName)
{
    std::string name = " " + statsName + " ";

    int line_width = 40;
    int left_padding = (line_width - name.size()) / 2;
    int right_padding = line_width - name.size() - left_padding;

    msg() << std::setw(line_width) << std::setfill('-') << "" << std::endl;
    msg() << std::setfill('#') << std::setw(left_padding) << "" << name
          << std::setw(right_padding) << "" << std::endl;
    msg() << std::setw(line_width) << std::setfill('-') << "" << std::setfill(' ') << std::endl;

    int field_width = 25;
    for (auto &item : numStatMap)
    {
        /// format out put with width 20 space
        msg() << std::setw(field_width) << std::left << item.first << item.second << std::endl;
    }
    for (auto &item : timeStatMap)
    {
        /// format out put with width 20 space
        msg() << std::setw(field_width) << std::left << item.first << item.second << std::endl;
    }

    msg().flush();
}


void CFLRStats::graphStat()
{
    uint32_t numOfNodes = cflr->graph()->numOfNodes();
    uint32_t numOfEdges = cflr->graph()->numOfEdges();
    uint32_t numofTgtEdges = 0;

    for (auto s : cflr->grammar()->getSymbsWithType(CFGSymbTy::Target))
        numofTgtEdges += cflr->graph()->numOfEdges(s);

    std::map<uint32_t, uint64_t> edgeNumMap;
    for (auto n : cflr->grammar()->getSymbsWithType(CFGSymbTy::Terminal))
        edgeNumMap[n] = cflr->graph()->numOfEdges(n);
    for (auto n : cflr->grammar()->getSymbsWithType(CFGSymbTy::NonTerminal))
        edgeNumMap[n] = cflr->graph()->numOfEdges(n);

//    if (Options::OptSolver() && Options::RecordPropEdges() && cflr->solver())
//    {
//        numOfEdges += cflr->solver()->secGraph()->numOfEdges();
//        numStatMap["#SecEdges-" + std::to_string(numOfStats)] = cflr->solver()->secGraph()->numOfEdges();
//    }

    numStatMap["#Nodes-" + std::to_string(numOfStats)] = numOfNodes;
    numStatMap["#Edges-" + std::to_string(numOfStats)] = numOfEdges;
    numStatMap["#TgtEdges-" + std::to_string(numOfStats)] = numofTgtEdges;
    for (auto &typeIt : edgeNumMap)
    {
        if (typeIt.second)
            numStatMap["# " + cflr->grammar()->getSymbName(typeIt.first) + "-Edges-" +
                       std::to_string(numOfStats)] = typeIt.second;
    }
}


void CFLRStats::performStats(const std::string &statsName)
{
    if (cflr->graph())
        graphStat();

    uint32_t vmrss, vmsize, vmpeak;
    getCurMemUsage(vmrss, vmsize, vmpeak);

    timeStatMap["Time/s-" + std::to_string(numOfStats)] = timeOfProcess;
    timeStatMap["VmPeak/MB-" + std::to_string(numOfStats)] = (double) (vmrss - initVmrss) / MEMORY_DIVISOR;

    if (cflr->solver())
        numStatMap["#Checks"] = cflr->solver()->getNumOfChecks();

    CFLRStats::printStats(statsName);
    resetData();
    numOfStats++;
}


void CFLRStats::resetData()
{
    numStatMap.clear();
    timeStatMap.clear();
    timeOfProcess = 0;
}