/**
 * CFGOpt.cpp
 * @author kisslune 
 */

#include "CFLGrammar/CFGOpt.h"
#include "Util/Options.h"

using namespace CREST;


// --------------------- TranAwareCFG -------------------- //

void TranAwareCFG::detectTransitiveSymbols()
{
    for (auto& rule : _cfg->r2lBinaryRules)
    {
        for (auto lhs : rule.second)
            if (lhs == rule.first.first && lhs == rule.first.second)
                _cfg->typedSymbMap[CFGSymbTy::Transitive].insert(lhs);
    }
}


// --------------------- DyckAwareCFG -------------------- //

void DyckAwareCFG::detectParentheses()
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
        if (rhs[0] == n)   // n ::= n X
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



// -------------------- SkewedCFG ------------------ //

void SkewedCFG::optimizeGrammar()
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



// ------------------- CompressedCFG ----------------- //

void CompressedCFG::optimizeGrammar()
{
    if (Options::CFGSimpTrack())
        _cfg->printCFGInfo();

    bool redo;
    do
    {
        if (Options::CFGSimpTrack())
            msg() << "\nLOOP.." << std::endl;

        redo = false;
        for (auto& it : _cfg->id2nameSymbMap)
            worklist.push(it.first);

        while (!worklist.empty())
        {
            CFGSymb s = worklist.pop();
            if (_cfg->isaTerminal(s) || _cfg->isaTargetSymb(s))
                continue;

            if (!Options::SimplifyCircularUsage() && hasCircularUsage(s))
                continue;

            bool promotable = isaRepeatSymb(s) && allUsageMonoOrRecur(s);
            if (isaPartialRepeatSymb(s) && allUsageRecursive(s))
                promotable = true;

            if (promotable)
                promoteRecur(s);
        }

        for (auto& it : _cfg->id2nameSymbMap)
        {
            CFGSymb s = it.first;
            if (_cfg->isaTerminal(s) || _cfg->isaTargetSymb(s))
                continue;

            if (promoteUnary(s))
                redo = true;
        }

        cleanGrammar();
    } while (redo);

    /// Collect propagating symbols
    for (auto& it : _cfg->id2nameSymbMap)
        if (checkPropSymb(it.first))
            _cfg->typedSymbMap[CFGSymbTy::Propagate].insert(it.first);

//    Options::OptSolver.setValue(true);
}


void CompressedCFG::promoteRecur(CFGSymb s)
{
    if (_cfg->isaTargetSymb(s) || _cfg->isaTerminal(s))
        return;

    if (Options::CFGSimpTrack())
    {
        msg() << "\nPromote recursion: " << _cfg->getSymbName(s) << std::endl;
        printUsage(s);
    }

    /// Rules to remove: s ::= s x , s ::= x s
    RuleSet rulesToRemove, rulesToAdd;
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (rhs.size() != 2)
            continue;
        if (rhs[0] == s && rhs[1] == s)
            rulesToRemove.emplace(s, rhs);
        else if (rhs[0] == s)
        {
            rulesToRemove.emplace(s, rhs);
            rulesToAdd.emplace(s, CFGRHS({rhs[1]}));
        }
        else if (rhs[1] == s)
        {
            rulesToRemove.emplace(s, rhs);
            rulesToAdd.emplace(s, CFGRHS({rhs[0]}));
        }
    }

    for (auto& rule : getUsage(s))
    {
        CFGSymb lhs = rule.first;
        if (lhs == s) continue;
        if (monoLeft(lhs, s))
            rulesToAdd.emplace(lhs, CFGRHS({s, lhs}));
        if (monoRight(lhs, s))
            rulesToAdd.emplace(lhs, CFGRHS({lhs, s}));
    }

    for (auto& rule : rulesToRemove)
        _cfg->removeRule(rule.first, rule.second);
    for (auto& rule : rulesToAdd)
        if (!_cfg->hasRule(rule.first, rule.second))
        {
            worklist.push(rule.first);
            _cfg->addRule(rule.first, rule.second);
        }

    if (Options::CFGSimpTrack())
        _cfg->printCFGInfo();
}


bool CompressedCFG::promoteUnary(CFGSymb s)
{
    if (_cfg->isaTargetSymb(s) || _cfg->isaTerminal(s))
        return false;

    RuleSet uneRules;   // unary and empty rules of s
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (std::find(rhs.begin(), rhs.end(), s) != rhs.end())
            return false;   // We do not promote if s has recursive rules
        if (rhs.empty() || rhs.size() == 1)
            uneRules.emplace(s, rhs);
    }

    if (uneRules.empty()) return false;

    if (Options::CFGSimpTrack())
    {
        msg() << "\nPromote unary: " << _cfg->getSymbName(s) << std::endl;
        printUsage(s);
    }

    RuleSet rulesToAdd;
    for (auto& rules : getUsage(s))
    {
        auto lhs = rules.first;
        if (lhs == s) continue;

        for (auto& rhs : rules.second)
            for (auto& urule : uneRules)
            {
                CFGRHS newrhs = rhs;
                if (urule.second.empty())
                {
                    auto newit = std::remove(newrhs.begin(), newrhs.end(), s);
                    newrhs.erase(newit, newrhs.end());
                }
                else
                    std::replace(newrhs.begin(), newrhs.end(), s, urule.second[0]);
                rulesToAdd.emplace(lhs, newrhs);
            }
    }

    bool retval = false;
    for (auto& rule : uneRules)
        _cfg->removeRule(rule.first, rule.second);
    for (auto& rule : rulesToAdd)
        if (!_cfg->hasRule(rule.first, rule.second))
        {
            retval = true;
            _cfg->addRule(rule.first, rule.second);
        }

    if (Options::CFGSimpTrack())
        _cfg->printCFGInfo();
    return retval;
}


void CompressedCFG::cleanGrammar()
{
    if (Options::CFGSimpTrack())
        msg() << "\nClean grammar.." << std::endl;

    BitVector symbsToRemove;
    RuleSet rulesToRemove;
    for (auto& it : _cfg->id2nameSymbMap)
    {
        CFGSymb s = it.first;
        if (!_cfg->isaNonterminal(s))
            continue;

        auto& rhsSet = _cfg->l2rRules[s];
        if (rhsSet.empty())
        {
            for (auto& rules : getUsage(s))
                for (auto& rhs : rules.second)
                    rulesToRemove.emplace(rules.first, rhs);
            symbsToRemove.set(s);
        }
        else
        {
            for (auto& rhs : rhsSet)
                if (isaTrivialRule(s, rhs))
                    rulesToRemove.emplace(s, rhs);
        }
    }

    for (auto& rule : rulesToRemove)
        _cfg->removeRule(rule.first, rule.second);

    for (auto s : symbsToRemove)
        _cfg->removeSymb(s);

    if (Options::CFGSimpTrack())
        _cfg->printCFGInfo();
}


bool CompressedCFG::checkPropSymb(CFGSymb s)
{
    if (_cfg->isaTerminal(s) || _cfg->isaTargetSymb((s)))
        return false;

    for (auto& rules : getUsage(s))
    {
        if (rules.first == s)
            return false;       // s is not a propagating symbol when s ::= s X or s ::= X s
        for (auto& rhs : rules.second)
        {
            if (rhs.size() > 2)
                return false;
            if (rhs.size() == 2)
            {
                if (rhs[0] == s && !_cfg->isaTerminal(rhs[1]))
                    return false;
                if (rhs[1] == s && !_cfg->isaTerminal(rhs[0]))
                    return false;
            }
        }
    }
    return true;
}


bool CompressedCFG::isaTrivialRule(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.empty() || rhs.size() > 2 || leftRecursive(lhs, rhs) || rightRecursive(lhs, rhs))
        return false;

    if (rhs.size() == 1)
    {
        if (_cfg->hasRule(lhs, CFGRHS({}))
            && (_cfg->hasRule(lhs, CFGRHS({lhs, rhs[0]}))
                || _cfg->hasRule(lhs, CFGRHS({rhs[0], lhs}))))
            return true;
        else
            return false;
    }

    if (_cfg->hasRule(lhs, CFGRHS({lhs, rhs[1]})) && _cfg->hasRule(lhs, CFGRHS({rhs[0]})))
        return true;
    if (_cfg->hasRule(lhs, CFGRHS({rhs[0], lhs})) && _cfg->hasRule(lhs, CFGRHS({rhs[1]})))
        return true;

    return false;
}


bool CompressedCFG::isaRepeatSymb(CFGSymb s)
{
    if (_cfg->isaTerminal(s))
        return false;

    bool left = false;
    bool right = false;
    bool hasEmpty = false;
    bool hasNonRecursive = false;

    BitVector uSymbs;  // the rhs of unary rules
    BitVector bSymbs;  // the non-recursive symbols of recursive rules
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (rhs.empty()) hasEmpty = true;
        else if (rhs.size() == 1) uSymbs.set(rhs[0]);
        else if (rhs.size() == 2)
        {
            if (rhs[0] == s && rhs[1] == s)
                return true;    // A transitive symbol is a repeat symbol
            else if (rhs[0] == s)
            {
                left = true;
                bSymbs.set(rhs[1]);
            }
            else if (rhs[1] == s)
            {
                right = true;
                bSymbs.set(rhs[0]);
            }
            else hasNonRecursive = true;
        }
        else return false;   // we do not handle rules whose RHS size is larger than 2
    }

    if (hasNonRecursive || !(left ^ right))
        return false;
    if (hasEmpty)       // unarySymbs should be a subset of binarySymbs
        return (uSymbs - bSymbs).empty();
    return bSymbs == uSymbs;
}


bool CompressedCFG::isaPartialRepeatSymb(CFGSymb s)
{
    if (_cfg->isaTerminal(s))
        return false;

    bool left = false;
    bool right = false;

    BitVector uSymbs;  // the rhs of unary rules
    BitVector bSymbs;  // the non-recursive symbols of recursive rules
    for (auto& rhs : _cfg->l2rRules[s])
    {
        if (rhs.empty()) return true;

        if (rhs.size() == 1) uSymbs.set(rhs[0]);
        else if (rhs.size() == 2)
        {
            if (rhs[0] == s && rhs[1] == s)
                return true;    // A transitive symbol is a repeat symbol
            else if (rhs[0] == s)
            {
                left = true;
                bSymbs.set(rhs[1]);
            }
            else if (rhs[1] == s)
            {
                right = true;
                bSymbs.set(rhs[0]);
            }
        }
    }

    if (!(left ^ right)) return false;
    return (bSymbs - uSymbs).empty();
}


bool CompressedCFG::hasCircularUsage(CREST::CFGSymb s)
{
    auto usages = getUsage(s);
    for (auto& rhs1 : _cfg->l2rRules[s])
    {
        for (auto r1 : rhs1)
        {
            if (r1 == s) continue;
            if (usages.count(r1))   // r1 uses s and s uses r1
                return true;
        }
    }
    return false;
}


bool CompressedCFG::allUsageRecursive(CFGSymb s)
{
    for (auto& usage : getUsage(s))
    {
        auto lhs = usage.first;
        if (!recursiveUsage(lhs, s))
            return false;
    }
    return true;
}


bool CompressedCFG::allUsageMonoOrRecur(CFGSymb s)
{
    for (auto& usage : getUsage(s))
    {
        auto user = usage.first;
        if (!recursiveUsage(user, s) && !monoLeft(user, s) && !monoRight(user, s))
            return false;
    }
    return true;
}


bool CompressedCFG::recursiveUsage(CFGSymb user, CFGSymb s)
{
    if (getUsage(s).find(user) == getUsage(s).end())
        return false;

    auto usageRHSs = getUsage(s)[user];
    bool leftRec = false, rightRec = false, leftS = false, rightS = false;
    for (auto& rhs : usageRHSs)
    {
        if (rhs.size() > 2)
            return false;
        if (rhs[0] == s)
        {
            if (rhs[1] == user)
                rightRec = true;
            else if (rhs[1] != s)
                leftS = true;
        }
        else if (rhs[1] == s)
        {
            if (rhs[0] == user)
                leftRec = true;
            else
                rightS = true;
        }
    }

    return (leftRec || rightRec) && (!leftS || rightRec) && (!rightS || leftRec);
}


bool CompressedCFG::monoLeft(CFGSymb user, CFGSymb s)
{
    /// We assume that CFG symbols are not larger than 32 bits
    BitVector unarySymbs;
    BitVector binarySymbs;
    bool sOnTheLeft = false;
    for (auto rhs : _cfg->l2rRules[user])
    {
        if (rhs.size() > 2) return false;
        if (rhs.size() == 1)
        {
            if (rhs[0] == s) sOnTheLeft = true;
            else unarySymbs.set(rhs[0]);
        }
        if (rhs.size() == 2)
        {
            if (rhs[0] == s)
            {
                if (rhs[1] == user) return true;
                sOnTheLeft = true;
            }
            else if (rhs[0] != user) return false;
            binarySymbs.set(rhs[1]);
        }
    }
    return sOnTheLeft && (unarySymbs - binarySymbs).empty();
}


bool CompressedCFG::monoRight(CFGSymb user, CFGSymb s)
{
    /// We assume that CFG symbols are not larger than 32 bits
    BitVector unarySymbs;
    BitVector binarySymbs;
    bool sOnTheRight = false;
    for (auto rhs : _cfg->l2rRules[user])
    {
        if (rhs.size() > 2) return false;
        if (rhs.size() == 1)
        {
            if (rhs[0] == s) sOnTheRight = true;
            else unarySymbs.set(rhs[0]);
        }
        if (rhs.size() == 2)
        {
            if (rhs[1] == s)
            {
                if (rhs[0] == user) return true;
                sOnTheRight = true;
            }
            else if (rhs[1] != user) return false;
            binarySymbs.set(rhs[0]);
        }
    }
    return sOnTheRight && (unarySymbs - binarySymbs).empty();
}


CompressedCFG::L2RRules CompressedCFG::getUsage(CFGSymb s)
{
    L2RRules usage;
    for (auto& rules : _cfg->l2rRules)
        for (auto& rhs : rules.second)
            if (std::find(rhs.begin(), rhs.end(), s) != rhs.end())
                usage[rules.first].insert(rhs);
    return usage;
}


bool CompressedCFG::leftRecursive(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.size() != 2)
        return false;
    return rhs[0] == lhs;
}


bool CompressedCFG::rightRecursive(CFGSymb lhs, const CFGRHS& rhs)
{
    if (rhs.size() != 2)
        return false;
    return rhs[1] == lhs;
}


void CompressedCFG::printUsage(CREST::CFGSymb s)
{
    msg() << "\nUsage of " << _cfg->getSymbName(s) << ":" << std::endl;

    for (auto& rules : getUsage(s))
    {
        for (auto& rhs : rules.second)
        {
            msg() << _cfg->getSymbName(rules.first) << " ::= ";
            for (auto r : rhs)
                msg() << _cfg->getSymbName(r) << " ";
            msg() << std::endl;
        }
    }
}