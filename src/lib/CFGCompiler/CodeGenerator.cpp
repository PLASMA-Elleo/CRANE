#include "CFGCompiler/CodeGenerator.h"
#include "Util/Options.h"

using namespace CREST;

CodeGenerator::CodeGenerator(CFG& grammar)
    : grammar(grammar)
{
}

void CodeGenerator::generateEnumCode(std::ostringstream& out) {
    out << "enum Symbol {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    " << name << " = " << id << ",\n";
    }
    out << "};\n\n";
}

void CodeGenerator::generateSymbolMapCode(std::ostringstream& out) {
    out << "std::unordered_map<std::string, Symbol> symbolTable = {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    {\"" << name << "\", " << name << "},\n";
    }
    out << "};\n\n";
}

void CodeGenerator::generateReverseSymbolMapCode(std::ostringstream& out) {
    out << "std::unordered_map<Symbol, std::string> symbolNameTable = {\n";
    for (const auto& [name, id] : grammar.name2idSymbMap) {
        out << "    {" << name << ", \"" << name << "\"},\n";
    }
    out << "};\n\n";
}

void CodeGenerator::generateEmptyRuleVectorCode(std::ostringstream& out) {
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

void CodeGenerator::generatePropagateSymbolSetCode(std::ostringstream& out) {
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

void CodeGenerator::generateTargetSymbolVectorCode(std::ostringstream& out) {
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

void CodeGenerator::generateNonTerminalSymbolVectorCode(std::ostringstream& out) {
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

void CodeGenerator::generateVariantSymbCondition(std::ostringstream& out) {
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

    out << ")\n\n";
}

void CodeGenerator::generateUnarySummCode(std::ostringstream& out, bool useVector) {
    generateUnarySummCodeImpl(out, useVector);
}

void CodeGenerator::generateUnarySummCodeImpl(std::ostringstream& out, bool useVector) {
    if (useVector) {
        out << "std::vector<Label> unarySumm(Label lbl) {\n";
        out << "    std::vector<Label> retVal;\n";
    } else {
        out << "std::unordered_set<Label> unarySumm(Label lbl) {\n";
        out << "    std::unordered_set<Label> retVal;\n";
    }

    for (const auto& [A, rhsSet] : grammar.l2rRules) {
        for (const auto& rhs : rhsSet) {
            if (rhs.size() == 1) {
                CFGSymb B = rhs[0];
                bool A_isVar = grammar.isaVariantSymb(A);
                bool B_isVar = grammar.isaVariantSymb(B);
                std::string second = (A_isVar && B_isVar) ? "lbl.second" : "0";

                out << "    if (lbl.first == " << grammar.getSymbName(B) << ")\n";
                if (useVector) {
                    out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", " << second << "));\n";
                } else {
                    out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", " << second << "));\n";
                }
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CodeGenerator::generateBinarySummCode(std::ostringstream& out, bool useVector) {
    generateBinarySummCodeImpl(out, useVector);
}

void CodeGenerator::generateBinarySummCodeImpl(std::ostringstream& out, bool useVector) {
    if (useVector) {
        out << "std::vector<Label> binarySumm(Label lbl1, Label lbl2) {\n";
        out << "    std::vector<Label> retVal;\n";
    } else {
        out << "std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2) {\n";
        out << "    std::unordered_set<Label> retVal;\n";
    }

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
                    if (useVector) {
                        out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                    } else {
                        out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                    }
                } else if (!A_isVar && B_isVar && C_isVar) {
                    condition += " && lbl1.second == lbl2.second";
                    out << "    " << condition << ")\n";
                    if (useVector) {
                        out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", 0));\n";
                    } else {
                        out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", 0));\n";
                    }
                } else if (A_isVar && B_isVar && !C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    if (useVector) {
                        out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                    } else {
                        out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl1.second));\n";
                    }
                } else if (A_isVar && !B_isVar && C_isVar) {
                    condition += ")";
                    out << "    " << condition << "\n";
                    if (useVector) {
                        out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", lbl2.second));\n";
                    } else {
                        out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", lbl2.second));\n";
                    }
                } else {
                    condition += ")";
                    out << "    " << condition << "\n";
                    if (useVector) {
                        out << "        retVal.emplace_back(Label(" << grammar.getSymbName(A) << ", 0));\n";
                    } else {
                        out << "        retVal.insert(Label(" << grammar.getSymbName(A) << ", 0));\n";
                    }
                }
            }
        }
    }
    out << "    return retVal;\n}\n\n";
}

void CodeGenerator::generateTranSymbsCode(std::ostringstream& out) {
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

void CodeGenerator::generateTerminalsCode(std::ostringstream& out) {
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

void CodeGenerator::generateParenthesesCode(std::ostringstream& out) {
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

bool CodeGenerator::generateByPlaceholder(const std::string& placeholder, std::ostringstream& out) {
    if (placeholder == "// <<ENUM_PLACEHOLDER>>") {
        generateEnumCode(out);
        return true;
    } else if (placeholder == "// <<MAP_PLACEHOLDER>>") {
        generateSymbolMapCode(out);
        generateReverseSymbolMapCode(out);
        return true;
    } else if (placeholder == "// <<EMPTY_RULE_PLACEHOLDER_1>>" || 
               placeholder == "// <<EMPTY_RULE_PLACEHOLDER_2>>" ||
               placeholder == "// <<EMPTY_RULE_PLACEHOLDER_3>>") {
        generateEmptyRuleVectorCode(out);
        return true;
    } else if (placeholder == "// <<PROPAGATE_PLACEHOLDER>>") {
        generatePropagateSymbolSetCode(out);
        return true;
    } else if (placeholder == "// <<TARGET_PLACEHOLDER>>") {
        generateTargetSymbolVectorCode(out);
        return true;
    } else if (placeholder == "// <<NONTERMINAL_PLACEHOLDER>>") {
        generateNonTerminalSymbolVectorCode(out);
        return true;
    } else if (placeholder == "// <<VARIANT_COND_PLACEHOLDER>>") {
        generateVariantSymbCondition(out);
        return true;
    } else if (placeholder == "// <<UNARY_PLACEHOLDER>>") {
        generateUnarySummCode(out, false);
        return true;
    } else if (placeholder == "// <<BINARY_PLACEHOLDER>>") {
        generateBinarySummCode(out, false);
        return true;
    } else if (placeholder == "// <<UNARY_PLACEHOLDER_2>>") {
        generateUnarySummCode(out, true);
        return true;
    } else if (placeholder == "// <<BINARY_PLACEHOLDER_2>>") {
        generateBinarySummCode(out, true);
        return true;
    } else if (placeholder == "// <<TRAN_SYMBS_PLACEHOLDER>>") {
        generateTranSymbsCode(out);
        return true;
    } else if (placeholder == "// <<TERMINALS_PLACEHOLDER>>") {
        generateTerminalsCode(out);
        return true;
    } else if (placeholder == "// <<PARENTHESES_PLACEHOLDER>>") {
        generateParenthesesCode(out);
        return true;
    }
    return false;
}
