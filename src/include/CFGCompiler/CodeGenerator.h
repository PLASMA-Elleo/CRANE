#ifndef CODEGENERATOR_H
#define CODEGENERATOR_H

#include <sstream>
#include <string>
#include <unordered_map>
#include <functional>

#include "CFLGrammar/CFG.h"

namespace CREST {

class CodeGenerator {
public:
    explicit CodeGenerator(CFG& grammar);
    
    void generateEnumCode(std::ostringstream& out);
    void generateSymbolMapCode(std::ostringstream& out);
    void generateReverseSymbolMapCode(std::ostringstream& out);
    
    void generateEmptyRuleVectorCode(std::ostringstream& out);
    void generatePropagateSymbolSetCode(std::ostringstream& out);
    void generateTargetSymbolVectorCode(std::ostringstream& out);
    void generateNonTerminalSymbolVectorCode(std::ostringstream& out);
    void generateVariantSymbCondition(std::ostringstream& out);

    void generateUnarySummCode(std::ostringstream& out, bool useVector = false);
    void generateBinarySummCode(std::ostringstream& out, bool useVector = false);

    void generateTranSymbsCode(std::ostringstream& out);
    void generateTerminalsCode(std::ostringstream& out);
    void generateParenthesesCode(std::ostringstream& out);
    
    bool generateByPlaceholder(const std::string& placeholder, std::ostringstream& out);
    
private:
    CFG& grammar; 
    
    void generateUnarySummCodeImpl(std::ostringstream& out, bool useVector);
    void generateBinarySummCodeImpl(std::ostringstream& out, bool useVector);
};

} // namespace CREST

#endif // CODEGENERATOR_H

