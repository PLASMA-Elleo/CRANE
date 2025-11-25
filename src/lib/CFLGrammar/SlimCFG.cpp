/**
 * SlimCFG.cpp
 * @author kisslune 
 */
#include "CFLGrammar/CFG.h"
#include "Util/Options.h"

using namespace CREST;


void CompressedCFG::simplifyGrammar()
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


/**
 * Promote recursive behavior of s to its user
 */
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


/**
 * Promote unary rules of s to its user
 */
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


/**
 * Nonterminals with no rules are removed with all its usage
 */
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


/**
 * Identify propagating symbol
 */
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


/**
 * lhs ::= a b is trivial if there are lhs ::= lhs b and lhs ::= a, where a can be eplison
 */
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


/**
 * A repeat symbol is a nonterminal that derives a series of repeated terminals, e.g., (abc)*, (a|b)*, (a|b)+.
 */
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


/**
 * Optional recursive symbol: s ::= A B* | B* A where the symbols in B is covered by A
 */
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


/**
 * Check whether all users of s recursively uses s
 */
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


/**
 * All nonterminals using s (except s itself) are monolithic derivative
 */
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


/**
 * Check whether lhs recursively uses s
 */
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


/**
 * All rules of lhs must be convertable to lhs ::= s X or lhs ::= s? X or lhs ::= s* X
 */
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


/**
 * All rules of lhs must be convertable to lhs ::= X s or lhs ::= X s? or lhs ::= X s*
 */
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


/**
 * Get usage of s
 */
CompressedCFG::L2RRules CompressedCFG::getUsage(CFGSymb s)
{
    L2RRules usage;
    for (auto& rules : _cfg->l2rRules)
        for (auto& rhs : rules.second)
            if (std::find(rhs.begin(), rhs.end(), s) != rhs.end())
                usage[rules.first].insert(rhs);
    return usage;
}


/// Identify left or right recursive
//@{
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
//@}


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