/**
 * CFGOpt.h
 * @author kisslune 
 */

#ifndef CREST_CFGOPT_H
#define CREST_CFGOPT_H

#include "CFG.h"

namespace CREST
{
class CFG;
/**
 * Transitive-aware grammar, where transitive symbols are annotated.
 */
class TranAwareCFG
{
public:
    explicit TranAwareCFG(CFG* cfg) : _cfg(cfg)
    {}

    /// Detect transitive symbols.
    void detectTransitiveSymbols();

protected:
    CFG* _cfg;
};


/**
 * Skewed grammar.
 */
class SkewedCFG
{
    using CFGRHS = CFG::CFGRHS;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

public:
    explicit SkewedCFG(CFG* cfg) : _cfg(cfg)
    {}

    void optimizeGrammar();

private:
    void promoteRecursive(CFGSymb s);
    void promoteNonRecursive(CFGSymb s);
    bool checkPropSymb(CFGSymb s);
    bool isCyclic(CFGSymb s);
    static bool leftRecursive(CFGSymb lhs, const CFGRHS& rhs);    ///< X ::= X Y
    static bool rightRecursive(CFGSymb lhs, const CFGRHS& rhs);   ///< X ::= Y X
    static bool transitive(CFGSymb lhs, const CFGRHS& rhs);       ///< X ::= X X
    RuleSet getUsage(CFGSymb s);
    bool allUsageRecursive(CFGSymb s);

    CFG* _cfg;
};


/**
 * Compressed grammar
 */
class CompressedCFG
{
    using CFGRHS = CFG::CFGRHS;
    using L2RRules = CFG::L2RRules;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

public:
    explicit CompressedCFG(CFG* cfg) : _cfg(cfg)
    {}

    void optimizeGrammar();

    /// Propagating symbol info
    //@{
    const std::unordered_set<CFGSymb>& getPropSymbs()
    { return _cfg->typedSymbMap[CFGSymbTy::Propagate]; }

    bool isaPropSymb(CFGSymb s)
    {
        static auto& propSymbs = _cfg->typedSymbMap[CFGSymbTy::Propagate];
        return propSymbs.find(s) != propSymbs.end();
    }
    //@}

private:
    /// Check the property of a symbol
    //@{
    /// A repeat symbol is a nonterminal that derives a series of repeated terminals.
    bool isaRepeatSymb(CFGSymb s);
    /// Optional recursive symbol: s ::= A B* | B* A where the symbols in B is covered by A
    bool isaPartialRepeatSymb(CFGSymb s);
    /// Check whether the input symbol s has circular usage: e.g., both s ::= A ... and A ::= s ... exist.
    bool hasCircularUsage(CFGSymb s);
    //@}

    /// Check the usage of a symbol
    //@{
    /// All users of s recursively uses s
    bool allUsageRecursive(CFGSymb s);
    /// All nonterminals using s (except s itself) are monolithic derivative
    bool allUsageMonoOrRecur(CFGSymb s);
    /// Check whether user recursively uses s
    bool recursiveUsage(CFGSymb user, CFGSymb s);
    /// All rules of lhs must be convertable to lhs ::= s X or lhs ::= s? X
    bool monoLeft(CFGSymb user, CFGSymb s);
    /// All rules of lhs must be convertable to lhs ::= X s or lhs ::= X s?
    bool monoRight(CFGSymb user, CFGSymb s);
    //@}

    /// Identifiers of rules
    //@{
    static bool leftRecursive(CFGSymb lhs, const CFGRHS& rhs);
    static bool rightRecursive(CFGSymb lhs, const CFGRHS& rhs);
    bool isaTrivialRule(CFGSymb lhs, const CFGRHS& rhs);
    //@}

    /// Usage info of s
    //@{
    L2RRules getUsage(CFGSymb s);
    void printUsage(CFGSymb s);
    //@}

    /// Grammar rewriting methos
    //@{
    /// Promote recursive behavior of s
    void promoteRecur(CFGSymb s);
    /// Promote unary rules of s
    bool promoteUnary(CFGSymb s);
    /// Remove trivial rules and symbols
    void cleanGrammar();
    /// Identify propagating symbol
    bool checkPropSymb(CFGSymb s);
    //@}

    CFG* _cfg;
    FIFOWorkList<CFGSymb> worklist;
};


/**
 * CFG with explicit parentheses, should always be put after any kind of grammar optimization, if used.
 */
class DyckAwareCFG
{
public:
    using CFGRHS = CFG::CFGRHS;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

    /// Constructor, converting the input 'cfg' into a compressed grammar.
    explicit DyckAwareCFG(CFG* cfg) : _cfg(cfg)
    {}

    void detectParentheses();

private:
    void searchRpViaLp(CFGSymb n, CFGSymb lp, CFGSymb head);
    void searchLpViaRp(CFGSymb n, CFGSymb rp, CFGSymb head);

    void addDyckAwareRule(CFGSymb head, CFGSymb lp, CFGSymb ctnt, CFGSymb rp)
    {
        _cfg->dyckAwareRules[ctnt][std::make_pair(lp, rp)].insert(head);
    }

    CFG* _cfg;
    FIFOWorkList<CFGSymb> worklist;
    RuleSet globalRules2Add;
    RuleSet globalRules2Remove;
};
}

#endif //CREST_CFGOPT_H
