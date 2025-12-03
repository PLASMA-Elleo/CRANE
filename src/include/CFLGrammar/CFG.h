/**
 * CFG.h
 * @author kisslune
 * @desc The data structures and methods for context-free grammars.
 */

#ifndef CREST_CFG_H
#define CREST_CFG_H


#include "Util/Util.h"
#include "Util/WorkList.h"

namespace CREST
{
// Forward declaration to allow friend access from CFGCompiler
class CFGCompiler;

/**
 * Types of symbols of a grammar. Each distinct string symbol is allocated with an unique index.
 */
class CFGSymbTy
{
public:
    static CFGSymbTy Terminal;
    static CFGSymbTy NonTerminal;
    static CFGSymbTy Variant;
    static CFGSymbTy Target;
    static CFGSymbTy Transitive;
    static CFGSymbTy Propagate;

    std::string operator()() const
    { return _value; }

    bool operator==(const CFGSymbTy& rhs) const
    { return _id == rhs._id; }

    bool operator<(const CFGSymbTy& rhs) const
    { return _id < rhs._id; }

    struct Hash
    {
        uint64_t operator()(const CFGSymbTy& s) const
        { return s._id; }
    };

private:
    explicit CFGSymbTy(std::string tyStr) : _id(index()), _value(std::move(tyStr))
    {
        assert(newSymbTy(this) && "Duplicate CFG symbol type!");
    }

    /// Verify whether an instantiated symbol type is a new one
    static bool newSymbTy(CFGSymbTy* ty)
    {
        static std::unordered_set<std::string> valueSet;
        if (valueSet.find(ty->_value) != valueSet.end())
            return false;
        valueSet.insert(ty->_value);
        index()++;
        return true;
    }

    static uint32_t& index()
    {
        static uint32_t index = 0;
        return index;
    }

    uint32_t _id;
    std::string _value;
};


/*!
 * Context-free grammar, only for normalized grammars
 */
class CFG
{
    // Allow CFGCompiler to access internal grammar structures for code generation
    friend class CFGCompiler;
    friend class TranAwareCFG;
    friend class SkewedCFG;
    friend class CompressedCFG;
    friend class DyckAwareCFG;

public:
    using CFGRHS = std::vector<CFGSymb>;   // holding the right-hand side of a rule.
    using L2RRules = std::map<CFGSymb, std::set<CFGRHS>>;   // collection of rules, mapping the left-hand side to the right-hand sides
    using DyckContent2ParenthesesMap = std::map<CFGSymb, std::map<std::pair<CFGSymb, CFGSymb>, std::set<CFGSymb>>>;   // if A ::= a B c, then <B, <(a,c), A>>

    /// Constructor
    explicit CFG(const std::string& fname) : symbIdx(0)
    {
        parseGrammar(fname);
    }

    /// Get the LHS symbol from unary rules X ::= Y
    const std::unordered_set<CFGSymb>& getLHS(CFGSymb rhs) const;
    /// Get the LHS symbol of a binary production X ::= Y Z
    const std::unordered_set<CFGSymb>& getLHS(CFGSymb rhs1, CFGSymb rhs) const;

    /// Get the RHSs of the rules of 'n'
    const std::set<CFGRHS>& getRHSs(CFGSymb n)
    {
        assert(isaNonterminal(n) && "Querying the RHSs of a terminal!");
        return l2rRules[n];
    }

    const std::map<std::pair<CFGSymb, CFGSymb>, std::set<CFGSymb>>& getParentheses(CFGSymb s) const
    {
        static std::map<std::pair<CFGSymb, CFGSymb>, std::set<CFGSymb>> emptySet;
        auto it = dyckAwareRules.find(s);
        if (it == dyckAwareRules.end())
            return emptySet;
        return it->second;
    }

    bool hasSymbol(const std::string &s)
    { return name2idSymbMap.find(s) != name2idSymbMap.end(); }

    bool hasRule(CFGSymb lhs, const CFGRHS& rhs)
    { return l2rRules[lhs].find(rhs) != l2rRules[lhs].end(); }

    CFGSymb getSymbID(const std::string &name)
    {
        assert(hasSymbol(name) && "Attempting to access a non-existing symbol!!");
        return name2idSymbMap[name];
    }

    std::string getSymbName(CFGSymb id)
    {
        const auto &it = id2nameSymbMap.find(id);
        if (it == id2nameSymbMap.end())
            return "???";
        return id2nameSymbMap[id];
    }

    const std::unordered_set<CFGSymb>& getSymbsWithType(const CFGSymbTy& ty)
    { return typedSymbMap[ty]; }

    /// Return true if 's' is a terminal, otherwise false
    bool isaTerminal(CFGSymb s)
    {
        static auto& t = typedSymbMap[CFGSymbTy::Terminal];
        return t.find(s) != t.end();
    }

    /// Return true if 's' is a nonterminal, otherwise false
    bool isaNonterminal(CFGSymb s)
    {
        static auto& nont = typedSymbMap[CFGSymbTy::NonTerminal];
        return nont.find(s) != nont.end();
    }

    /// Return true if 's' is a variant symbol (a symbol that can have a numeric subscript), otherwise false.
    bool isaVariantSymb(CFGSymb c)
    {
        const auto &it = typedSymbMap.find(CFGSymbTy::Variant);
        if (it == typedSymbMap.end())
            return false;
        return it->second.find(c) != it->second.end();
    }

    /// Return true if 's' is a target symbol, otherwise false.
    bool isaTargetSymb(CFGSymb s)
    {
        const auto &tgtSymbs = typedSymbMap[CFGSymbTy::Target];
        return tgtSymbs.find(s) != tgtSymbs.end();
    }

    bool isaPropSymb(CFGSymb s)
    {
        const auto& tranSymbs = typedSymbMap[CFGSymbTy::Propagate];
        return tranSymbs.find(s) != tranSymbs.end();
    }

    /// Usage info of s
    //@{
    L2RRules getUsage(CFGSymb s);
    void printUsage(CFGSymb s);
    //@}

    /// Get all empty rules.
    std::unordered_set<CFGSymb>& getEmptyRules()
    { return emptyRules; }

    void printCFGInfo();   // print the information of the grammar
    void dumpCFG2File(const std::string& fname);   // dump the grammar to a file

protected:
    void parseGrammar(const std::string& fname);   // parse a grammar from a file
    void parseRule(std::string& line);   // parse a line into a rule
    void parseSymbols(std::string& line, const std::string& ty);
    void addSymb(std::string& name);
    void removeSymb(CFGSymb s);
    void addRule(CFGSymb lhs, const CFG::CFGRHS& rhs);
    void removeRule(CFGSymb lhs, const CFG::CFGRHS& rhs);
    void checkSymbTypes();   // classify symbols into different types
    bool checkNonterminal(CFGSymb s);   // check whether 's' is a nonterminal
    bool checkVariantSymb(CFGSymb s);   // check whether 's' is a variant symbol (i.e., s_i)
    bool checkPropSymb(CFGSymb s);

    /// Number of symbols
    CFGSymb symbIdx;
    const std::unordered_set<CFGSymb> emptySet;

    /// Collection of symbols
    //@{
    std::map<std::string, CFGSymb> name2idSymbMap;
    std::map<CFGSymb, std::string> id2nameSymbMap;
    std::map<CFGSymbTy, std::unordered_set<CFGSymb>> typedSymbMap;   // symbols sorted by their types
    //@}

    /// Collection of rules
    //@{
    std::unordered_set<CFGSymb> emptyRules;   // X ::= epsilon
    L2RRules l2rRules;         // X ::= ... , mapping the left to the right
    std::unordered_map<CFGSymb, std::unordered_set<CFGSymb>> r2lUnaryRules;                        // X ::= Y , mapping the right to the left
    std::unordered_map<std::pair<CFGSymb, CFGSymb>, std::unordered_set<CFGSymb>> r2lBinaryRules;   // X ::= Y Z , mapping the right to the left
    DyckContent2ParenthesesMap dyckAwareRules;   // <B, <(a,c), A>> for rules A ::= a B c
    //@}
};


/**
 * Transitive-aware grammar, where transitive symbols are annotated.
 */
class TranAwareCFG
{
public:
    /// Constructor, converting the input 'cfg' into a transitive-aware grammar.
    explicit TranAwareCFG(CFG* cfg) : _cfg(cfg)
    {
        if (!processed())
        {
            detectTransitiveSymbols();
            setProcessed();
        }
    }

    CFG* getGrammar()
    { return _cfg; }

    /// Get transitive symbols.
    const std::unordered_set<CFGSymb>& getTranSymbs()
    { return _cfg->typedSymbMap[CFGSymbTy::Transitive]; }

    bool isTransitive(CFGSymb s)
    {
        static auto& tranSymbs = _cfg->typedSymbMap[CFGSymbTy::Transitive];
        return tranSymbs.find(s) != tranSymbs.end();
    }

    /// Detect transitive symbols.
    void detectTransitiveSymbols()
    {
        for (auto& rule : _cfg->r2lBinaryRules)
        {
            for (auto lhs : rule.second)
                if (lhs == rule.first.first && lhs == rule.first.second)
                    _cfg->typedSymbMap[CFGSymbTy::Transitive].insert(lhs);
        }
    }

protected:
    static std::unordered_set<CFG*>& processedCFGs()
    {
        static std::unordered_set<CFG*> cfgs;
        return cfgs;
    }

    bool processed()
    { return processedCFGs().find(_cfg) != processedCFGs().end(); }

    void setProcessed()
    { processedCFGs().insert(_cfg); }

    CFG* _cfg;
};


/**
 * Skewed grammar.
 */
class SkewedCFG
{
public:
    using CFGRHS = CFG::CFGRHS;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

    /// Constructor, converting the input 'cfg' into a skewed grammar.
    explicit SkewedCFG(CFG* cfg) : _cfg(cfg)
    {
        if (!processed())
        {
            skewGrammar();
            setProcessed();
        }
    }

    CFG* getGrammar()
    { return _cfg; }

    const std::unordered_set<CFGSymb>& getPropSymbs()
    { return _cfg->typedSymbMap[CFGSymbTy::Propagate]; }

    bool isaPropSymb(CFGSymb s)
    {
        static auto& tranSymbs = _cfg->typedSymbMap[CFGSymbTy::Propagate];
        return tranSymbs.find(s) != tranSymbs.end();
    }

    void skewGrammar();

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

    static std::unordered_set<CFG*>& processedCFGs()
    {
        static std::unordered_set<CFG*> cfgs;
        return cfgs;
    }

    bool processed()
    { return processedCFGs().find(_cfg) != processedCFGs().end(); }

    void setProcessed()
    { processedCFGs().insert(_cfg); }

    CFG* _cfg;
};


/**
 * Compressed grammar
 */
class CompressedCFG
{
public:
    using CFGRHS = CFG::CFGRHS;
    using L2RRules = CFG::L2RRules;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

    /// Constructor, converting the input 'cfg' into a compressed grammar.
    explicit CompressedCFG(CFG* cfg) : _cfg(cfg)
    {
        if (!processed())
        {
            simplifyGrammar();
            setProcessed();
        }
    }

    void simplifyGrammar();

    CFG* getGrammar()
    { return _cfg; }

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

    /// Holder of simplified grammars
    static std::unordered_set<CFG*>& processedCFGs()
    {
        static std::unordered_set<CFG*> cfgs;
        return cfgs;
    }

    bool processed()
    { return processedCFGs().find(_cfg) != processedCFGs().end(); }

    void setProcessed()
    { processedCFGs().insert(_cfg); }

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
    using L2RRules = CFG::L2RRules;
    using RuleSet = std::set<std::pair<CFGSymb, CFGRHS>>;

    /// Constructor, converting the input 'cfg' into a compressed grammar.
    explicit DyckAwareCFG(CFG* cfg) : _cfg(cfg)
    {
        if (!processed())
        {
            optGrammar();
            setProcessed();
        }
    }

    void optGrammar();

    CFG* getGrammar()
    { return _cfg; }

private:
    void searchRpViaLp(CFGSymb n, CFGSymb lp, CFGSymb head);
    void searchLpViaRp(CFGSymb n, CFGSymb rp, CFGSymb head);

    void addDyckAwareRule(CFGSymb head, CFGSymb lp, CFGSymb ctnt, CFGSymb rp)
    {
        _cfg->dyckAwareRules[ctnt][std::make_pair(lp, rp)].insert(head);
    }

    /// Holder of simplified grammars
    static std::unordered_set<CFG*>& processedCFGs()
    {
        static std::unordered_set<CFG*> cfgs;
        return cfgs;
    }

    bool processed()
    { return processedCFGs().find(_cfg) != processedCFGs().end(); }

    void setProcessed()
    { processedCFGs().insert(_cfg); }

    CFG* _cfg;
    FIFOWorkList<CFGSymb> worklist;
    RuleSet globalRules2Add;
    RuleSet globalRules2Remove;
};
}

#endif //CREST_CFG_H
