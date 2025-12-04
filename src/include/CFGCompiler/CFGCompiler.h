#ifndef CFGCOMPILER_H
#define CFGCOMPILER_H

#include <string>
#include <memory>

#include "CFLGrammar/CFG.h"
#include "CFGCompiler/CodeGenerator.h"
#include "CFGCompiler/TemplateProcessor.h"

namespace CREST {

class CFGCompiler {
public:
    explicit CFGCompiler(const std::string& fname);
    bool generateFinalCode(const std::string& templateFile, const std::string& outFile);
    const CFG& getGrammar() const { return grammar; }

private:
    CFG grammar;
    std::unique_ptr<CompressedCFG> compressed;
    std::unique_ptr<TranAwareCFG> tranAware;
    std::unique_ptr<DyckAwareCFG> dyckAware;
    
    CodeGenerator codeGenerator;  
    TemplateProcessor templateProcessor;  
    
    void initializeOptimizations();
    void printGrammarInfo();
};

} 

#endif