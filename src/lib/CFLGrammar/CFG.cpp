/**
 * CFG.cpp
 * @author kisslune
 */

#include "CFLGrammar/CFG.h"
#include <fstream>
#include <iomanip>

using namespace CREST;

CFGSymbTy CFGSymbTy::Terminal("Terminal");
CFGSymbTy CFGSymbTy::NonTerminal("Nonterminal");
CFGSymbTy CFGSymbTy::Variant("Variant");
CFGSymbTy CFGSymbTy::Target("Target");
CFGSymbTy CFGSymbTy::Transitive("Transitive");
CFGSymbTy CFGSymbTy::Propagate("Propagate");


void CFG::parseGrammar(const std::string& fname)
{
    std::ifstream gFile;
    gFile.open(fname, std::ios::in);
    if (!gFile.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::string lineTy = "Production:";
    std::string line;
    while (getline(gFile, line))
    {
        line = strip(line);

        /// Switch line types
        if (line.back() == ':')
        {
            lineTy = line;
            continue;
        }

        if (lineTy == "Production:")
            parseRule(line);
        else
            parseSymbols(line, lineTy);
    }

    gFile.close();
    checkSymbTypes();
}


void CFG::parseRule(std::string& line)
{
    std::vector<std::string> vec = Split(line, '\t');
    if (vec.empty())
        return;

    /// Record all the symbols in the line
    for (auto& s : vec)
        addSymb(s);

    /// Record rules
    CFGRHS rhs;
    for (uint32_t i = 1; i < vec.size(); ++i)
        rhs.emplace_back(getSymbID(vec[i]));
    addRule(getSymbID(vec[0]), rhs);
}


void CFG::parseSymbols(std::string& line, const std::string& ty)
{
    std::unordered_set<CFGSymb>* symbSetPtr = nullptr;
    if (ty == "Target:")
        symbSetPtr = &typedSymbMap[CFGSymbTy::Target];

    if (!symbSetPtr)
        return;

    std::vector<std::string> vec = Split(line, ',');
    for (auto& it : vec)
    {
        std::string symbStr = strip(it);
        addSymb(symbStr);
        symbSetPtr->insert(getSymbID(symbStr));
    }
}


void CFG::checkSymbTypes()
{
    for (auto& it : id2nameSymbMap)
    {
        CFGSymb s = it.first;
        if (checkVariantSymb(s))
            typedSymbMap[CFGSymbTy::Variant].insert(s);

        if (checkNonterminal(s))
            typedSymbMap[CFGSymbTy::NonTerminal].insert(s);
        else
            typedSymbMap[CFGSymbTy::Terminal].insert(s);
    }

    for (auto& it : id2nameSymbMap)
    {
        CFGSymb s = it.first;
        if (checkPropSymb(s))
            typedSymbMap[CFGSymbTy::Propagate].insert(s);
    }
}


bool CFG::checkNonterminal(CFGSymb s)
{
    if (emptyRules.find(s) != emptyRules.end())
        return true;

    for (auto& rule : r2lUnaryRules)
        if (rule.second.find(s) != rule.second.end())
            return true;

    for (auto& rule : r2lBinaryRules)
        if (rule.second.find(s) != rule.second.end())
            return true;

    return false;
}


bool CFG::checkVariantSymb(CFGSymb s)
{
    auto it = id2nameSymbMap.find(s);
    assert(it != id2nameSymbMap.end() && "Nonexistent symbol!");

    auto& name = it->second;
    return name.find("_i") == name.size() - 2 && name.find("_i") != -1;
}


void CFG::addSymb(std::string& name)
{
    if (hasSymbol(name))
        return;
    symbIdx++;
    name2idSymbMap[name] = symbIdx;
    id2nameSymbMap[symbIdx] = name;
}


void CFG::removeSymb(CFGSymb s)
{
    if (id2nameSymbMap.find(s) == id2nameSymbMap.end())
        return;

    auto sname = getSymbName(s);
    id2nameSymbMap.erase(s);
    name2idSymbMap.erase(sname);
    for (auto& type : typedSymbMap)
        type.second.erase(s);
}


void CFG::addRule(CFGSymb lhs, const CFG::CFGRHS& rhs)
{
    if (rhs.size() == 1 && rhs[0] == lhs)
        return;   // avoid adding X ::= X
    l2rRules[lhs].insert(rhs);
    if (rhs.empty())
        emptyRules.insert(lhs);
    else if (rhs.size() == 1)
        r2lUnaryRules[rhs[0]].insert(lhs);
    else if (rhs.size() == 2)
        r2lBinaryRules[std::make_pair(rhs[0], rhs[1])].insert(lhs);
    // TODO: We do not handle rules whose RHS size is larger than 2
}


void CFG::removeRule(CFGSymb lhs, const CFG::CFGRHS& rhs)
{
    l2rRules[lhs].erase(rhs);
    if (rhs.empty())
        emptyRules.erase(lhs);
    else if (rhs.size() == 1)
        r2lUnaryRules[rhs[0]].erase(lhs);
    else if (rhs.size() == 2)
        r2lBinaryRules[std::make_pair(rhs[0], rhs[1])].erase(lhs);
    // TODO: We do not handle rules whose RHS size is larger than 2
}


const std::unordered_set<CFGSymb>& CFG::getLHS(CFGSymb rhs) const
{
    auto it = r2lUnaryRules.find(rhs);
    if (it == r2lUnaryRules.end())
        return emptySet;
    return it->second;
}


const std::unordered_set<CFGSymb>& CFG::getLHS(CFGSymb rhs1, CFGSymb rhs2) const
{
    auto it = r2lBinaryRules.find(std::make_pair(rhs1, rhs2));
    if (it == r2lBinaryRules.end())
        return emptySet;
    return it->second;
}


CFG::L2RRules CFG::getUsage(CFGSymb s)
{
    L2RRules usage;
    for (auto& rules : l2rRules)
        for (auto& rhs : rules.second)
            if (std::find(rhs.begin(), rhs.end(), s) != rhs.end())
                usage[rules.first].insert(rhs);
    return usage;
}


void CFG::printUsage(CREST::CFGSymb s)
{
    msg() << "\nUsage of " << getSymbName(s) << ":" << std::endl;

    for (auto& rules : getUsage(s))
    {
        for (auto& rhs : rules.second)
        {
            msg() << getSymbName(rules.first) << " ::= ";
            for (auto r : rhs)
                msg() << getSymbName(r) << " ";
            msg() << std::endl;
        }
    }
}


bool CFG::checkPropSymb(CFGSymb s)
{
    if (isaTerminal(s) || isaTargetSymb(s))
        return false;

    for (auto& rule : getUsage(s))
    {
        for (auto& rhs : rule.second)
        {
            if (rhs.size() > 2)
                return false;
            if (rhs.size() == 2)
            {
                if (!isaTerminal(rhs[0]) && !isaTerminal(rhs[1]))
                    return false;
            }
        }
    }
    return true;
}


void CFG::printCFGInfo()
{
    uint32_t numOfSymbols = id2nameSymbMap.size();
    uint32_t numOfRules = 0;
    numOfRules += emptyRules.size();
    for (auto& rule : r2lUnaryRules)
        numOfRules += rule.second.size();

    for (auto& rule : r2lBinaryRules)
        numOfRules += rule.second.size();

    int symb_width = 8;
    int head_width = 25;

    msg() << std::endl;
    msg() << "\033[1mGrammar Info:\033[0m" << std::endl;
    msg() << "#Symbol = " << numOfSymbols << std::endl;
    msg() << "#Rule = " << numOfRules << std::endl;

    msg() << "Symbols:" << std::endl;
    for (auto& it : id2nameSymbMap)
        msg() << std::setw(symb_width) << std::right << it.second;
    msg() << std::endl;
    for (auto& it : id2nameSymbMap)
        msg() << std::setw(symb_width) << std::right << it.first;
    msg() << std::endl;

    for (auto& typedSymbs : typedSymbMap)
    {
        msg() << std::setw(head_width) << std::left << typedSymbs.first() + " symbols:";
        for (auto it : typedSymbs.second)
            msg() << std::setw(symb_width) << std::left << getSymbName(it);
        msg() << std::endl;
    }
    msg() << std::endl;

    msg() << "Rules:" << std::endl;
    for (auto& it : l2rRules)
    {
        for (auto& rhs : it.second)
        {
            msg() << std::setw(symb_width) << std::right << getSymbName(it.first) << "  ::=  ";
            for (auto s : rhs)
                msg() << getSymbName(s) + "  ";
            msg() << std::endl;
        }
    }

    msg().flush();
}


void CFG::dumpCFG2File(const std::string& fname)
{
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    for (auto& it : l2rRules)
    {
        for (auto& rhs : it.second)
        {
            file << getSymbName(it.first) << "\t";
            for (auto s : rhs)
                file << getSymbName(s) << "\t";
            file << std::endl;
        }
    }

    file << "\nTarget:" << std::endl;
    for (auto s : typedSymbMap[CFGSymbTy::Target])
        file << getSymbName(s) << ", ";
    file << std::endl;

    file.close();
}