#include "CFGCompiler/CFGCompiler.h"
#include <iostream>
#include "Util/Options.h"

using namespace CREST;

CFGCompiler::CFGCompiler(const std::string& fname)
    : grammar(fname), codeGenerator(grammar)
{
    initializeOptimizations();
    printGrammarInfo();
}

void CFGCompiler::initializeOptimizations() {
    if (Options::SimplifyG()) {
        compressed = std::make_unique<CompressedCFG>(&grammar);
    } 

    if (Options::OptimizeSolver()) {
        tranAware = std::make_unique<TranAwareCFG>(&grammar);
    }
    
    if (Options::DyckAwareO()) {
        dyckAware = std::make_unique<DyckAwareCFG>(&grammar);
    }
}

void CFGCompiler::printGrammarInfo() {
    std::cout << "[CFGCompiler] Simplified Grammar Rules:\n";
    for (const auto& [lhs, rhsSet] : grammar.l2rRules) {
        std::string lhsName = grammar.getSymbName(lhs);
        for (const auto& rhs : rhsSet) {
            std::cout << "  " << lhsName << " ::= ";
            for (const auto& symb : rhs) {
                std::cout << grammar.getSymbName(symb) << " ";
            }
            std::cout << "\n";
        }
    }
    std::cout << "----------------------------------------\n";
}

bool CFGCompiler::generateFinalCode(const std::string& templateFile, const std::string& outFile) {
    return templateProcessor.processTemplate(templateFile, outFile, codeGenerator);
}