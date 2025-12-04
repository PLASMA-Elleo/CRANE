#include "CFGCompiler/TemplateProcessor.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include "Util/Options.h"

using namespace CREST;

bool TemplateProcessor::processTemplate(
    const std::string& templateFile,
    const std::string& outFile,
    CodeGenerator& generator)
{
    std::ifstream mergedTemplate(templateFile);
    if (!mergedTemplate) {
        std::cerr << "Unable to open: " << templateFile << std::endl;
        return false;
    }

    std::ostringstream finalCode;
    std::string line;
    BlockState state;

    while (getline(mergedTemplate, line)) {

        state = updateBlockState(line, state);
        
        if (replacePlaceholder(finalCode, line, generator)) {
            continue;
        }
        
        if (shouldIncludeLine(state, line)) {
            finalCode << line << "\n";
        }
    }

    mergedTemplate.close();

    std::ofstream outF(outFile);
    if (!outF) {
        std::cerr << "Unable to write to: " << outFile << std::endl;
        return false;
    }
    outF << finalCode.str();
    outF.close();

    return true;
}

TemplateProcessor::BlockState TemplateProcessor::updateBlockState(const std::string& line, BlockState state) {
    if (line.find("// <<BEGIN_A_BLOCK>>") != std::string::npos) {
        state.inABlock = true;
    } else if (line.find("// <<BEGIN_B_BLOCK>>") != std::string::npos) {
        state.inBBlock = true;
    } else if (line.find("// <<BEGIN_D_BLOCK>>") != std::string::npos) {
        state.inDBlock = true;
    } else if (line.find("// <<BEGIN_E_BLOCK>>") != std::string::npos) {
        state.inEBlock = true;
    } else if (line.find("// <<BEGIN_C_BLOCK>>") != std::string::npos) {
        state.inCBlock = true;
        state.cInABlock = state.inABlock;
        state.cInBBlock = state.inBBlock;
    } else if (line.find("// <<END_A_BLOCK>>") != std::string::npos) {
        state.inABlock = false;
    } else if (line.find("// <<END_B_BLOCK>>") != std::string::npos) {
        state.inBBlock = false;
    } else if (line.find("// <<END_D_BLOCK>>") != std::string::npos) {
        state.inDBlock = false;
    } else if (line.find("// <<END_E_BLOCK>>") != std::string::npos) {
        state.inEBlock = false;
    } else if (line.find("// <<END_C_BLOCK>>") != std::string::npos) {
        state.inCBlock = false;
        state.cInABlock = false;
        state.cInBBlock = false;
    }
    return state;
}

bool TemplateProcessor::shouldIncludeLine(const BlockState& state, const std::string& line) {
    if (!state.inABlock && !state.inBBlock && !state.inCBlock && !state.inDBlock && !state.inEBlock) {
        return true;
    }
    
    if (state.inCBlock && Options::DyckAwareO()) {
        if ((!state.cInABlock && !state.cInBBlock) ||
            (state.cInABlock && state.inABlock && !Options::OptimizeSolver()) ||
            (state.cInBBlock && state.inBBlock && Options::OptimizeSolver())) {
            return true;
        }
        return false;
    }
    
    if (state.inABlock && !Options::OptimizeSolver() && !state.inCBlock && 
        !Options::SpanForwardS() && !Options::SpanForwardParallelS()) {
        return true;
    }

    if (state.inBBlock && Options::OptimizeSolver() && !state.inCBlock) {
        return true;
    }
    
    if (state.inDBlock && Options::SpanForwardS()) {
        return true;
    }
    
    if (state.inEBlock && Options::SpanForwardParallelS()) {
        return true;
    }
    
    return false;
}

bool TemplateProcessor::replacePlaceholder(
    std::ostringstream& out,
    const std::string& line,
    CodeGenerator& generator)
{
    std::string placeholder;
    
    if (line.find("// <<TRAN_SYMBS_PLACEHOLDER>>") != std::string::npos) {
        if (Options::OptimizeSolver()) {
            generator.generateTranSymbsCode(out);
        }
        return true;
    } else if (line.find("// <<TERMINALS_PLACEHOLDER>>") != std::string::npos) {
        if (Options::DyckAwareO()) {
            generator.generateTerminalsCode(out);
        }
        return true;
    } else if (line.find("// <<PARENTHESES_PLACEHOLDER>>") != std::string::npos) {
        if (Options::DyckAwareO()) {
            generator.generateParenthesesCode(out);
        }
        return true;
    } else if (line.find("// <<ENUM_PLACEHOLDER>>") != std::string::npos) {
        generator.generateEnumCode(out);
        return true;
    } else if (line.find("// <<MAP_PLACEHOLDER>>") != std::string::npos) {
        generator.generateSymbolMapCode(out);
        generator.generateReverseSymbolMapCode(out);
        return true;
    } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_1>>") != std::string::npos) {
        if (Options::SpanForwardS()) {
            generator.generateEmptyRuleVectorCode(out);
        }
        return true;
    } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_2>>") != std::string::npos) {
        if (Options::SpanForwardParallelS()) {
            generator.generateEmptyRuleVectorCode(out);
        }
        return true;
    } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_3>>") != std::string::npos) {
        generator.generateEmptyRuleVectorCode(out);
        return true;
    } else if (line.find("// <<PROPAGATE_PLACEHOLDER>>") != std::string::npos) {
        generator.generatePropagateSymbolSetCode(out);
        return true;
    } else if (line.find("// <<TARGET_PLACEHOLDER>>") != std::string::npos) {
        generator.generateTargetSymbolVectorCode(out);
        return true;
    } else if (line.find("// <<NONTERMINAL_PLACEHOLDER>>") != std::string::npos) {
        generator.generateNonTerminalSymbolVectorCode(out);
        return true;
    } else if (line.find("// <<VARIANT_COND_PLACEHOLDER>>") != std::string::npos) {
        generator.generateVariantSymbCondition(out);
        return true;
    } else if (line.find("// <<UNARY_PLACEHOLDER>>") != std::string::npos) {
        generator.generateUnarySummCode(out, false);
        return true;
    } else if (line.find("// <<BINARY_PLACEHOLDER>>") != std::string::npos) {
        generator.generateBinarySummCode(out, false);
        return true;
    } else if (line.find("// <<UNARY_PLACEHOLDER_2>>") != std::string::npos) {
        if (Options::SpanForwardS() || Options::SpanForwardParallelS()) {
            generator.generateUnarySummCode(out, true);
        }
        return true;
    } else if (line.find("// <<BINARY_PLACEHOLDER_2>>") != std::string::npos) {
        if (Options::SpanForwardS() || Options::SpanForwardParallelS()) {
            generator.generateBinarySummCode(out, true);
        }
        return true;
    }
    
    return false;
}

