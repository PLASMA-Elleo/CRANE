/**
 * SkewedCFG.cpp
 * @author kisslune 
 */
#include "CFLGrammar/CFG.h"
#include <algorithm>

using namespace CREST;

/*!
 * Naive CFLSkewed method
 */
void SkewedCFG::skewGrammar()
{
    for (auto& it : _cfg->id2nameSymbMap)
    {
        CFGSymb s = it.first;
        bool shouldReduce = false;
        for (auto& rule : getUsage(s))
            if (_cfg->isaTargetSymb(rule.first))
                shouldReduce = true;
        if (shouldReduce)
        {
            /// Promote recursions for symbols used in nonrecursive rules
            promoteNonRecursive(s);
            /// Promote recursions for symbols used in recursive rules
            promoteRecursive(s);
        }
    }

    BitVector symbsToRemove;
    for (auto& it : _cfg->id2nameSymbMap)
        if (_cfg->l2rRules[it.first].empty() && getUsage(it.first).empty())
            symbsToRemove.set(it.first);
    for (auto s : symbsToRemove)
        _cfg->removeSymb(s);

    /// Collect propagating nonterminals
    for (auto& it : _cfg->id2nameSymbMap)
        if (checkPropSymb(it.first))
            _cfg->typedSymbMap[CFGSymbTy::Propagate].insert(it.first);
}


void SkewedCFG::promoteRecursive(CFGSymb s)
{
    if (_cfg->isaTargetSymb(s) || !allUsageRecursive(s))
        return;

    /// First, we remove transitive rules and empty rule
    _cfg->removeRule(s, {s, s});
    _cfg->removeRule(s, {});

    /// Collect rules to remove
    std::set<std::pair<CFGSymb, CFGRHS>> rulesToRemove;
    std::set<std::pair<CFGSymb, CFGRHS>> rulesToAdd;
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (rhs.size() == 1)
        {
            auto newSymb = rhs[0];
            rulesToRemove.emplace(s, rhs);
            for (auto& rule : getUsage(s))
            {
                auto& rhs2 = rule.second;
                if (rhs2[0] == s)
                    rulesToAdd.emplace(rhs2[1], CFGRHS({newSymb, rhs2[1]}));
                else
                    rulesToAdd.emplace(rhs2[0], CFGRHS({rhs2[0], newSymb}));
            }
        }
        else if (leftRecursive(s, rhs) || rightRecursive(s, rhs))
        {
            auto newSymb = leftRecursive(s, rhs) ? rhs[1] : rhs[0];
            rulesToRemove.emplace(s, rhs);
            for (auto& rule : getUsage(s))
            {
                auto& rhs2 = rule.second;
                if (rhs2[0] == s)
                    rulesToAdd.emplace(rhs2[1], CFGRHS({newSymb, rhs2[1]}));
                else
                    rulesToAdd.emplace(rhs2[0], CFGRHS({rhs2[0], newSymb}));
            }
        }
    }

    for (auto& rule : rulesToRemove)
        _cfg->removeRule(rule.first, rule.second);
    for (auto& rule : rulesToAdd)
        _cfg->addRule(rule.first, rule.second);
    /// If s no longer has any rule, remove all its usage
    if (_cfg->l2rRules[s].empty())
        for (auto& rule : getUsage(s))
            _cfg->removeRule(rule.first, rule.second);
}


void SkewedCFG::promoteNonRecursive(CFGSymb s)
{
    if (_cfg->isaTargetSymb(s) || !isCyclic(s))
        return;

    /// The rules of the nonterminals using s must be all X ::= A s or all X ::= s A
    for (auto& rule : getUsage(s))
    {
        auto lhs = rule.first;
        if (lhs == s)
            continue;
        bool left = false;
        bool right = false;
        for (auto& rhs : _cfg->l2rRules[lhs])
        {
            if (rhs.size() != 2) return;
            if (rhs[0] == s)
            {
                if (right) return;
                left = true;
            }
            else if (rhs[1] == s)
            {
                if (left) return;
                right = true;
            }
            else return;
        }
    }

    /// First, we remove transitive rule and empty rule
    _cfg->removeRule(s, {s, s});
    _cfg->removeRule(s, {});

    /// Naive CFLSkew implementation.
    std::set<std::pair<CFGSymb, CFGRHS>> rulesToRemove;
    std::set<std::pair<CFGSymb, CFGRHS>> rulesToAdd;
    /// Collect rules to remove
    for (auto& rule : getUsage(s))
    {
        if (rule.first == s)
            continue;
        rulesToRemove.emplace(rule);
        CFGSymb lhs = rule.first;
        auto& rhs = rule.second;
        for (auto& rhs1 : _cfg->l2rRules[s])
        {
            rulesToRemove.emplace(s, rhs1);
            CFGSymb newSymb = rhs1[0];
            if (rhs1.size() == 2 && rhs1[0] == s)
                newSymb = rhs1[1];

            if (rhs[0] == s)
            {
                rulesToAdd.emplace(lhs, CFGRHS({newSymb, lhs}));
                rulesToAdd.emplace(lhs, CFGRHS({rhs[1]}));
            }
            else if (rhs[1] == s)
            {
                rulesToAdd.emplace(lhs, CFGRHS({lhs, newSymb}));
                rulesToAdd.emplace(lhs, CFGRHS({rhs[0]}));
            }
        }
    }

    for (auto& rule : rulesToRemove)
        _cfg->removeRule(rule.first, rule.second);
    for (auto& rule : rulesToAdd)
        _cfg->addRule(rule.first, rule.second);
}


bool SkewedCFG::checkPropSymb(CFGSymb s)
{
    if (_cfg->isaTerminal(s) || _cfg->isaTargetSymb(s))
        return false;

    for (auto& rule : getUsage(s))
    {
        if (rule.second.size() > 2)
            return false;
        if (rule.second.size() == 2)
        {
            if (rule.second[0] == s && !_cfg->isaTerminal(rule.second[1]))
                return false;
            if (rule.second[1] == s && !_cfg->isaTerminal(rule.second[0]))
                return false;
        }
    }
    return true;
}


/**
 * For a cyclic nonterminal, the rules must be empty/unary/recursive
 */
bool SkewedCFG::isCyclic(CFGSymb s)
{
    if (_cfg->isaTerminal(s))
        return false;

    bool left = false;
    bool right = false;

    BitVector solitSymbs;  // the rhs of unary rules
    BitVector heteroSymbs;  // the non-recursive symbols of recursive rules
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (rhs.empty()) continue;
        else if (rhs.size() != 2) return false;

        /// Transitive is isCyclic
        if (rhs[0] == s && rhs[1] == s)
            continue;
        else if (rhs[0] == s)
            left = true;
        else if (rhs[1] == s)
            right = true;
        else return false;
    }
    return left ^ right;
}


inline bool SkewedCFG::leftRecursive(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.size() != 2) return false;
    return rhs[0] == lhs;
}


inline bool SkewedCFG::rightRecursive(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.size() != 2) return false;
    return rhs[1] == lhs;
}


inline bool SkewedCFG::transitive(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.size() != 2) return false;
    return rhs[0] == lhs && rhs[1] == lhs;
}


SkewedCFG::RuleSet SkewedCFG::getUsage(CFGSymb s)
{
    RuleSet usage;
    for (auto& rules : _cfg->l2rRules)
        for (auto& rhs : rules.second)
            if (std::find(rhs.begin(), rhs.end(), s) != rhs.end())
                usage.emplace(rules.first, rhs);
    return usage;
}


bool SkewedCFG::allUsageRecursive(CFGSymb s)
{
    auto usage = getUsage(s);
    for (auto& rule : usage)
        if (!transitive(rule.first, rule.second)
            && !leftRecursive(rule.first, rule.second)
            && !rightRecursive(rule.first, rule.second))
            return false;
    return true;
}
