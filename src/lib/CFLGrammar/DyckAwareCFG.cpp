/**
 * DyckAwareCFG.cpp
 * @author kisslune
 */

#include "CFLGrammar/CFG.h"

using namespace CREST;

void DyckAwareCFG::optGrammar()
{
    for (auto n : _cfg->getSymbsWithType(CFGSymbTy::NonTerminal))
    {
        for (auto& rules : _cfg->getUsage(n))
        {
            for (auto& rhs : rules.second)
            {
                if (rhs.size() != 2)
                    continue;
                if (_cfg->isaTerminal(rhs[0]) && rhs[1] != rules.first)   // A ::= lp B
                    searchRpViaLp(rhs[1], rhs[0], rules.first);
                else if (_cfg->isaTerminal(rhs[1]) && rhs[0] != rules.first)   // A ::= B rp
                    searchLpViaRp(rhs[0], rhs[1], rules.first);
            }
        }
    }

    for (auto& rule : globalRules2Add)
    {
        _cfg->addRule(rule.first, rule.second);
        auto& rhs = rule.second;
        if (rule.second.size() == 3 && _cfg->isaTerminal(rhs[0]) && _cfg->isaTerminal(rhs[2]))
            addDyckAwareRule(rule.first, rhs[0], rhs[1], rhs[2]);
    }

    for (auto& rule : globalRules2Remove)
        _cfg->removeRule(rule.first, rule.second);
}


void DyckAwareCFG::searchLpViaRp(CFGSymb n, CFGSymb rp, CFGSymb head)
{
    for (auto& rules : _cfg->getUsage(n))
        if (rules.first != n && rules.first != head)   // n is used somewhere other than n and head
            return;

    bool leftRecursive = false;
    for (auto& rhs : _cfg->getRHSs(n))
    {
        if (rhs[1] == n)   // n ::= X n
            return;
        if (rhs.size() == 2 && rhs[0] == n)
            leftRecursive = true;
    }

    BitVector lpCandidates;
    RuleSet rules2Add;
    RuleSet rules2Remove;

    for (auto& rhs : _cfg->getRHSs(n))
    {
        if (rhs.empty())
            continue;

        if (rhs.size() > 2)
        {
            if (leftRecursive)
                continue;
            else
                return;
        }

        if (rhs.size() == 1)
        {
            if (_cfg->isaTerminal(rhs[0]) && leftRecursive)   // n ::= a
            {
                lpCandidates.set(rhs[0]);
                rules2Add.insert({n, {}});
                rules2Remove.insert({n, rhs});
            }
            else
                return;
        }

        if (rhs.size() == 2)
        {
            if (_cfg->isaTerminal(rhs[0]))   // n ::= a X
            {
                if (leftRecursive)
                {
                    lpCandidates.set(rhs[0]);
                    rules2Add.insert({n, {rhs[1]}});
                    rules2Remove.insert({n, rhs});
                }
                else
                {
                    rules2Add.insert({head, {rhs[0], rhs[1], rp}});
                    rules2Remove.insert({n, rhs});
                }
            }
            else if (!leftRecursive)   // n ::= Y X
                return;
        }
    }

    if (lpCandidates.empty() && leftRecursive)
        return;

    for (auto lp : lpCandidates)
        rules2Add.insert({head, {lp, n, rp}});

    globalRules2Remove.insert({head, {n, rp}});

    for (auto& rules : rules2Add)
        globalRules2Add.insert(rules);

    for (auto& rules : rules2Remove)
        globalRules2Remove.insert(rules);
}


void DyckAwareCFG::searchRpViaLp(CFGSymb n, CFGSymb lp, CFGSymb head)
{
    for (auto& rules : _cfg->getUsage(n))
        if (rules.first != n && rules.first != head)   // n is used somewhere other than n and head
            return;

    bool rightRecursive = false;
    for (auto& rhs : _cfg->getRHSs(n))
    {
        // if (rhs[0] == n)   // n ::= n X
        if (!rhs.empty() && rhs[0] == n)
            return;
        if (rhs.size() == 2 && rhs[1] == n)
            rightRecursive = true;
    }

    BitVector rpCandidates;
    RuleSet rules2Add;
    RuleSet rules2Remove;

    for (auto& rhs : _cfg->getRHSs(n))
    {
        if (rhs.empty())
            continue;

        if (rhs.size() > 2)
        {
            if (rightRecursive)
                continue;
            else
                return;
        }

        if (rhs.size() == 1)
        {
            if (_cfg->isaTerminal(rhs[0]) && rightRecursive)   // n ::= a
            {
                rpCandidates.set(rhs[0]);
                rules2Add.insert({n, {}});
                rules2Remove.insert({n, rhs});
            }
            else
                return;
        }

        if (rhs.size() == 2)
        {
            if (_cfg->isaTerminal(rhs[1]))   // n ::= X a
            {
                if (rightRecursive)
                {
                    rpCandidates.set(rhs[1]);
                    rules2Add.insert({n, {rhs[0]}});
                    rules2Remove.insert({n, rhs});
                }
                else
                {

                    rules2Add.insert({head, {rhs[0], rhs[1], lp}});
                    rules2Remove.insert({n, rhs});
                }
            }
            else if (!rightRecursive)   // n ::= Y X
                return;
        }
    }

    if (rpCandidates.empty() && rightRecursive)
        return;

    for (auto rp : rpCandidates)
        rules2Add.insert({head, {lp, n, rp}});

    globalRules2Remove.insert({head, {lp, n}});

    for (auto& rule : rules2Add)
        globalRules2Add.insert(rule);

    for (auto& rule : rules2Remove)
        globalRules2Remove.insert(rule);
}

