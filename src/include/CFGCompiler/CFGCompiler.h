#ifndef CFGCOMPILER_H
#define CFGCOMPILER_H

#include <sstream>
#include <string>
#include <memory>

#include "CFLGrammar/CFG.h"

namespace CREST {

class CFGCompiler {
public:
    explicit CFGCompiler(const std::string& fname);

    void generateEnumCode(std::ostringstream& out) const;
    void generateSymbolMapCode(std::ostringstream& out) const;
    void generateReverseSymbolMapCode(std::ostringstream& out) const;
    void generateEmptyRuleVectorCode(std::ostringstream& out);
    void generatePropagateSymbolSetCode(std::ostringstream& out);
    void generateTargetSymbolVectorCode(std::ostringstream& out);
    void generateNonTerminalSymbolVectorCode(std::ostringstream& out);
    void generateVariantSymbCondition(std::ostringstream& out) ;
    void generateUnarySummCode(std::ostringstream& out);
    void generateBinarySummCode(std::ostringstream& out);
    void generateUnarySummCode2(std::ostringstream& out);
    void generateBinarySummCode2(std::ostringstream& out);
    void generateTranSymbsCode(std::ostringstream& out);
    void generateTerminalsCode(std::ostringstream& out);
    void generateParenthesesCode(std::ostringstream& out);
    bool generateFinalCode(const std::string& templateFile, const std::string& outFile);

private:
    CFG grammar; 
    std::unique_ptr<CompressedCFG> compressed;  
    std::unique_ptr<TranAwareCFG> tranAware; 
    std::unique_ptr<DyckAwareCFG> dyckAware;
};

} 

#endif