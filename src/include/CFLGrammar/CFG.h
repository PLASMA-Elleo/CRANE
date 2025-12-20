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

    bool hasSymbol(const std::string& s)
    { return name2idSymbMap.find(s) != name2idSymbMap.end(); }

    bool hasRule(CFGSymb lhs, const CFGRHS& rhs)
    { return l2rRules[lhs].find(rhs) != l2rRules[lhs].end(); }

    CFGSymb getSymbID(const std::string& name)
    {
        assert(hasSymbol(name) && "Attempting to access a non-existing symbol!!");
        return name2idSymbMap[name];
    }

    std::string getSymbName(CFGSymb id)
    {
        const auto& it = id2nameSymbMap.find(id);
        if (it == id2nameSymbMap.end())
            return "???";
        return id2nameSymbMap[id];
    }

    /// Get specific types of symbols
    //@{
    const std::unordered_set<CFGSymb>& getSymbsWithType(const CFGSymbTy& ty)
    { return typedSymbMap[ty]; }

    /// Return true if 's' is a terminal, otherwise false
    bool isaTerminal(CFGSymb s)
    {
        const auto& t = typedSymbMap[CFGSymbTy::Terminal];
        return t.find(s) != t.end();
    }

    /// Return true if 's' is a nonterminal, otherwise false
    bool isaNonterminal(CFGSymb s)
    {
        const auto& nont = typedSymbMap[CFGSymbTy::NonTerminal];
        return nont.find(s) != nont.end();
    }

    /// Return true if 's' is a variant symbol (a symbol that can have a numeric subscript), otherwise false.
    bool isaVariantSymb(CFGSymb c)
    {
        const auto& it = typedSymbMap.find(CFGSymbTy::Variant);
        if (it == typedSymbMap.end())
            return false;
        return it->second.find(c) != it->second.end();
    }

    /// Return true if 's' is a target symbol, otherwise false.
    bool isaTargetSymb(CFGSymb s)
    {
        const auto& tgtSymbs = typedSymbMap[CFGSymbTy::Target];
        return tgtSymbs.find(s) != tgtSymbs.end();
    }

    bool isaPropSymb(CFGSymb s)
    {
        const auto& tranSymbs = typedSymbMap[CFGSymbTy::Propagate];
        return tranSymbs.find(s) != tranSymbs.end();
    }

    /// Get transitive symbols.
    const std::unordered_set<CFGSymb>& getTranSymbs()
    { return typedSymbMap[CFGSymbTy::Transitive]; }

    bool isTransitive(CFGSymb s)
    {
        const auto& tranSymbs = typedSymbMap[CFGSymbTy::Transitive];
        return tranSymbs.find(s) != tranSymbs.end();
    }
    //@}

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

}

#endif //CREST_CFG_H
