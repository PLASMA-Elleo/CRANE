#include "CFGCompiler/CFGCompiler.h"
#include <fstream>
#include <iostream>
#include "Util/Options.h"

using namespace CREST;

CFGCompiler::CFGCompiler(const std::string& fname)
    : grammar(fname)
{
    if (Options::SimplifyG()) {
        compressed = std::make_unique<CompressedCFG>(&grammar);
    } 

    if (Options::OptimizeSolver()) {
        tranAware = std::make_unique<TranAwareCFG>(&grammar);
    }
    
    if (Options::DyckAwareO()) {
        dyckAware = std::make_unique<DyckAwareCFG>(&grammar);
    }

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

void CFGCompiler::generateEnumCode(std::ostringstream& out) const {
    out << "enum Symbol {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    " << name << " = " << id << ",\n";
    }
    out << "};\n\n";
}

void CFGCompiler::generateSymbolMapCode(std::ostringstream& out) const {
    out << "std::unordered_map<std::string, Symbol> symbolTable = {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    {\"" << name << "\", " << name << "},\n";
    }
    out << "};\n\n";
}

void CFGCompiler::generateReverseSymbolMapCode(std::ostringstream& out) const {
    out << "std::unordered_map<Symbol, std::string> symbolNameTable = {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    {" << name << ", \"" << name << "\"},\n";
    }
    out << "};\n\n";
}

void CFGCompiler::generateEmptyRuleVectorCode(std::ostringstream& out) {
    out << "const std::vector<Symbol> emptyRuleSymbols = { ";
    bool first = true;
    for (const auto& symb : grammar.getEmptyRules()) {
        if (!first) {
            out << ", ";
        }
        out << grammar.getSymbName(symb);
        first = false;
    }
    out << " };\n\n";
}

void CFGCompiler::generatePropagateSymbolSetCode(std::ostringstream& out) {
    out << "std::unordered_set<CFGSymb> propagateSymbols = { ";
    bool first = true;
    auto it = grammar.typedSymbMap.find(CFGSymbTy::Propagate);
    if (it != grammar.typedSymbMap.end()) {
        for (const auto& symb : it->second) {
            if (!first) {
                out << ", ";
            }
            out << grammar.getSymbName(symb);
            first = false;
        }
    }
    out << " };\n\n";
}

void CFGCompiler::generateTargetSymbolVectorCode(std::ostringstream& out) {
    out << "std::vector<Symbol> targetSymbols = { ";
    bool first = true;
    for (const auto& symb : grammar.getSymbsWithType(CFGSymbTy::Target)) {
        if (!first) {
            out << ", ";
        }
        out << grammar.getSymbName(symb);
        first = false;
    }
    out << " };\n\n";
}

void CFGCompiler::generateNonTerminalSymbolVectorCode(std::ostringstream& out) {
    out << "std::vector<Symbol> NonTerminalSymbols = { ";
    bool first = true;
    for (const auto& symb : grammar.getSymbsWithType(CFGSymbTy::NonTerminal)) {
        if (!first) {
            out << ", ";
        }
        out << grammar.getSymbName(symb);
        first = false;
    }
    out << " };\n\n";
}

void CFGCompiler::generateVariantSymbCondition(std::ostringstream& out) {
    // out << "if (vec.size() == 4 && (";
    out << "if (";

    auto it = grammar.typedSymbMap.find(CFGSymbTy::Variant);
    if (it != grammar.typedSymbMap.end()) {
        const auto& variantSet = it->second;
        bool first = true;
        for (const auto& symb : variantSet) {
            if (!first) {
                out << " || ";
            }
            out << "symb == " << grammar.getSymbName(symb);
            first = false;
        }
    }

    // out << "))\n\n";
    out << ")\n\n";
}
void CFGCompiler::generateUnarySummCode(std::ostringstream& out) {
    out << "std::unordered_set<Label> unarySumm(Label lbl) {\n";
    // out << "std::unordered_set<Label> StdCFLR::unarySumm(Label lbl)\n";
    out << "    std::unordered_set<Label> retVal;\n";

    for (const auto& [A, rhsSet] : grammar.l2rRules) {
        for (const auto& rhs : rhsSet) {
            if (rhs.size() == 1) {
                CFGSymb B = rhs[0];
                bool A_isVar = grammar.isaVariantSymb(A);
                bool B_isVar = grammar.isaVariantSymb(B);
                std::string second = (A_isVar && B_isVar) ? "lbl.second" : "0";

                out << "    if (lbl.first == " << grammar.getSymbName(B) << ")\n";
                out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", " << second << "));\n";
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CFGCompiler::generateBinarySummCode(std::ostringstream& out) {
    out << "std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2) {\n";
    // out << "std::unordered_set<Label> StdCFLR::binarySumm(Label lbl1, Label lbl2) {\n";
    out << "    std::unordered_set<Label> retVal;\n";

    for (const auto& [A, rhsSet] : grammar.l2rRules) {
        for (const auto& rhs : rhsSet) {
            if (rhs.size() == 2) {
                CFGSymb B = rhs[0], C = rhs[1];
                bool A_isVar = grammar.isaVariantSymb(A);
                bool B_isVar = grammar.isaVariantSymb(B);
                bool C_isVar = grammar.isaVariantSymb(C);

                std::string condition = "if (lbl1.first == " + grammar.getSymbName(B) +
                                        " && lbl2.first == " + grammar.getSymbName(C);
                if (A_isVar && B_isVar && C_isVar) {
                    condition += " && lbl1.second == lbl2.second";
                    out << "    " << condition << ")\n";
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                } else if (!A_isVar && B_isVar && C_isVar) {
                    condition += " && lbl1.second == lbl2.second";
                    out << "    " << condition << ")\n";
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", 0));\n";
                } else if (A_isVar && B_isVar && !C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                } else if (A_isVar && !B_isVar && C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl2.second));\n";
                } else {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", 0));\n";
                }
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CFGCompiler::generateUnarySummCode2(std::ostringstream& out) {
    out << "std::vector<Label> unarySumm(Label lbl) {\n";
    // out << "std::unordered_set<Label> StdCFLR::unarySumm(Label lbl)\n";
    out << "    std::vector<Label> retVal;\n";

    for (const auto& [A, rhsSet] : grammar.l2rRules) {
        for (const auto& rhs : rhsSet) {
            if (rhs.size() == 1) {
                CFGSymb B = rhs[0];
                bool A_isVar = grammar.isaVariantSymb(A);
                bool B_isVar = grammar.isaVariantSymb(B);
                std::string second = (A_isVar && B_isVar) ? "lbl.second" : "0";

                out << "    if (lbl.first == " << grammar.getSymbName(B) << ")\n";
                out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", " << second << "));\n";
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CFGCompiler::generateBinarySummCode2(std::ostringstream& out) {
    out << "std::vector<Label> binarySumm(Label lbl1, Label lbl2) {\n";
    // out << "std::unordered_set<Label> StdCFLR::binarySumm(Label lbl1, Label lbl2) {\n";
    out << "    std::vector<Label> retVal;\n";

    for (const auto& [A, rhsSet] : grammar.l2rRules) {
        for (const auto& rhs : rhsSet) {
            if (rhs.size() == 2) {
                CFGSymb B = rhs[0], C = rhs[1];
                bool A_isVar = grammar.isaVariantSymb(A);
                bool B_isVar = grammar.isaVariantSymb(B);
                bool C_isVar = grammar.isaVariantSymb(C);

                std::string condition = "if (lbl1.first == " + grammar.getSymbName(B) +
                                        " && lbl2.first == " + grammar.getSymbName(C);
                if (A_isVar && B_isVar && C_isVar) {
                    condition += " && lbl1.second == lbl2.second";
                    out << "    " << condition << ")\n";
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                } else if (!A_isVar && B_isVar && C_isVar) {
                    condition += " && lbl1.second == lbl2.second";
                    out << "    " << condition << ")\n";
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", 0));\n";
                } else if (A_isVar && B_isVar && !C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                } else if (A_isVar && !B_isVar && C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl2.second));\n";
                } else {
                    condition += ")";
                    out << "    " << condition << "\n";
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", 0));\n";
                }
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CFGCompiler::generateTranSymbsCode(std::ostringstream& out) {
    out << "static const std::unordered_set<CFGSymb> tranSymbs = { ";
    bool first = true;
        for (const auto& symb : grammar.getSymbsWithType(CFGSymbTy::Transitive)) {
            if (!first) {
                out << ", ";
            }
            out << grammar.getSymbName(symb);
            first = false;
        }
    out << " };\n\n";

}

void CFGCompiler::generateTerminalsCode(std::ostringstream& out) {
    out << "std::unordered_set<CFGSymb> Terminals={ ";
    bool first = true;
    for (const auto& symb : grammar.getSymbsWithType(CFGSymbTy::Terminal)) {
        if (!first) {
            out << ", ";
        }
        out << grammar.getSymbName(symb);
        first = false;
    }
    out << " };\n\n";
}

void CFGCompiler::generateParenthesesCode(std::ostringstream& out) {
    out << "const std::map<CFGSymb, std::map<std::pair<CFGSymb, CFGSymb>, std::set<CFGSymb>>> parenthesesMap = {\n";
    const auto& dyck = grammar.dyckAwareRules;
    for (const auto& ctntEntry : dyck) {
        const CFGSymb& ctnt = ctntEntry.first;
        const auto& innerMap = ctntEntry.second;

        out << "    { " << ctnt << ", {\n";

        for (const auto& parenEntry : innerMap) {
            const auto& parenPair = parenEntry.first;
            const auto& heads = parenEntry.second;

            out << "        { { " << parenPair.first << ", " << parenPair.second << " }, { ";
            bool first = true;
            for (const auto& head : heads) {
                if (!first) out << ", ";
                out << head;
                first = false;
            }
            out << " } },\n";
        }

        out << "    } },\n";
    }

    out << "};\n";
}

bool CFGCompiler::generateFinalCode(const std::string& templateFile, const std::string& outFile) {
    std::ifstream mergedTemplate(templateFile);
    if (!mergedTemplate) {
        std::cerr << "Unable to open: " << templateFile << std::endl;
        return false;
    }

    std::ostringstream enumCode, mapCode, reverseMapCode, emptyRuleCode, propagateSymbCode, targetSymbolsCode, nonterminalSymbolsCode, variantSymbCondCode,
    unaryCode, binaryCode, unaryCode2, binaryCode2, tranSymbsCode, terminalsCode, parenthesesMapCode, finalCode;
    generateEnumCode(enumCode);
    generateSymbolMapCode(mapCode);
    generateReverseSymbolMapCode(reverseMapCode);
    generateEmptyRuleVectorCode(emptyRuleCode);
    generatePropagateSymbolSetCode(propagateSymbCode);
    generateTargetSymbolVectorCode(targetSymbolsCode);
    generateNonTerminalSymbolVectorCode(nonterminalSymbolsCode);
    generateVariantSymbCondition(variantSymbCondCode);
    generateUnarySummCode(unaryCode);
    generateBinarySummCode(binaryCode);
    generateUnarySummCode2(unaryCode2);
    generateBinarySummCode2(binaryCode2);
    if (Options::OptimizeSolver()) {
        generateTranSymbsCode(tranSymbsCode);
    }
    if (Options::DyckAwareO()) {
        generateTerminalsCode(terminalsCode);
    }
    if (Options::DyckAwareO()) {
        generateParenthesesCode(parenthesesMapCode);
    }

    std::string line;

    bool inABlock = false;
    bool inBBlock = false;
    bool inCBlock = false;
    bool inDBlock = false;
    bool inEBlock = false;

    bool cInABlock = false;
    bool cInBBlock = false;

    while (getline(mergedTemplate, line)) {
        if (line.find("// <<BEGIN_A_BLOCK>>") != std::string::npos) {
            inABlock = true;
            //inBBlock = false;
            //inCBlock = false;
            continue;
        } else if (line.find("// <<BEGIN_B_BLOCK>>") != std::string::npos) {
            //inABlock = false;
            inBBlock = true;
            //inCBlock = false;
            continue;
        } else if (line.find("// <<BEGIN_D_BLOCK>>") != std::string::npos) {  
            inDBlock = true;  
            continue;
        } else if (line.find("// <<BEGIN_E_BLOCK>>") != std::string::npos) {  
            inEBlock = true;  
            continue;
        } else if (line.find("// <<BEGIN_C_BLOCK>>") != std::string::npos) {
            //inABlock = false;
            //inBBlock = false;
            inCBlock = true;
            cInABlock = inABlock;
            cInBBlock = inBBlock;
            continue;
        } else if (line.find("// <<END_A_BLOCK>>") != std::string::npos) {
            inABlock = false;
            //inBBlock = false;
            //inCBlock = false;
            continue;
        } else if (line.find("// <<END_B_BLOCK>>") != std::string::npos) {
            //inABlock = false;
            inBBlock = false;
            //inCBlock = false;
            continue;
        } else if (line.find("// <<END_D_BLOCK>>") != std::string::npos) {  
            inDBlock = false;  
            continue;
        } else if (line.find("// <<END_E_BLOCK>>") != std::string::npos) {  
            inEBlock = false;  
            continue;
        } else if (line.find("// <<END_C_BLOCK>>") != std::string::npos) {
            //inABlock = false;
            //inBBlock = false;
            inCBlock = false;
            cInABlock = false;
            cInBBlock = false;
            continue;
        }

        if (line.find("// <<TRAN_SYMBS_PLACEHOLDER>>") != std::string::npos && Options::OptimizeSolver()) {
            finalCode << tranSymbsCode.str();
            continue;
        } else if (line.find("// <<TERMINALS_PLACEHOLDER>>") != std::string::npos && Options::DyckAwareO()) {
            finalCode << terminalsCode.str();
            continue;
        } else if (line.find("// <<PARENTHESES_PLACEHOLDER>>") != std::string::npos && Options::DyckAwareO()) {
            finalCode << parenthesesMapCode.str();
            continue;
        } else if (line.find("// <<ENUM_PLACEHOLDER>>") != std::string::npos) {
            finalCode << enumCode.str();
        } else if (line.find("// <<MAP_PLACEHOLDER>>") != std::string::npos) {
            finalCode << mapCode.str();
            finalCode << reverseMapCode.str();
        } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_1>>") != std::string::npos && Options::SpanForwardS()) {
            finalCode << emptyRuleCode.str();
        } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_2>>") != std::string::npos && Options::SpanForwardParallelS()) {
            finalCode << emptyRuleCode.str();
        } else if (line.find("// <<EMPTY_RULE_PLACEHOLDER_3>>") != std::string::npos) {
            finalCode << emptyRuleCode.str();
        } else if (line.find("// <<PROPAGATE_PLACEHOLDER>>") != std::string::npos) {
            finalCode << propagateSymbCode.str();
        } else if (line.find("// <<TARGET_PLACEHOLDER>>") != std::string::npos) {
            finalCode << targetSymbolsCode.str();
        } else if (line.find("// <<NONTERMINAL_PLACEHOLDER>>") != std::string::npos) {
            finalCode << nonterminalSymbolsCode.str();
        } else if (line.find("// <<VARIANT_COND_PLACEHOLDER>>") != std::string::npos) {
            finalCode << variantSymbCondCode.str();
        } else if (line.find("// <<UNARY_PLACEHOLDER>>") != std::string::npos) {
            finalCode << unaryCode.str();
        } else if (line.find("// <<BINARY_PLACEHOLDER>>") != std::string::npos) {
            finalCode << binaryCode.str();
        } else if (line.find("// <<UNARY_PLACEHOLDER_2>>") != std::string::npos && (Options::SpanForwardS()||Options::SpanForwardParallelS())) {
            finalCode << unaryCode2.str();
        } else if (line.find("// <<BINARY_PLACEHOLDER_2>>") != std::string::npos && (Options::SpanForwardS()||Options::SpanForwardParallelS())) {
            finalCode << binaryCode2.str();
        }
        
        if (inCBlock && Options::DyckAwareO()) {
            if ((!cInABlock && !cInBBlock ) ||
                (cInABlock && inABlock && !Options::OptimizeSolver()) ||
                (cInBBlock && inBBlock && Options::OptimizeSolver())) {
                    finalCode << line << "\n";
                }
        } else if (inABlock && !Options::OptimizeSolver() &&!inCBlock && !Options::SpanForwardS() && !Options::SpanForwardParallelS()) {
            finalCode << line << "\n";
        } else if (inBBlock && Options::OptimizeSolver() &&!inCBlock) {
            finalCode << line << "\n";
        } else if (inDBlock && Options::SpanForwardS()) {  
            finalCode << line << "\n";
        } else if (inEBlock && Options::SpanForwardParallelS()) {  
            finalCode << line << "\n";
        } else if (!inABlock && !inBBlock && !inCBlock && !inDBlock && !inEBlock) {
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