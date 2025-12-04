#ifndef TEMPLATEPROCESSOR_H
#define TEMPLATEPROCESSOR_H

#include <string>
#include "CFGCompiler/CodeGenerator.h"

namespace CREST {

class TemplateProcessor {
public:
    struct BlockState {
        bool inABlock = false;
        bool inBBlock = false;
        bool inCBlock = false;
        bool inDBlock = false;
        bool inEBlock = false;
        bool cInABlock = false;
        bool cInBBlock = false;
    };
    
    bool processTemplate(
        const std::string& templateFile,
        const std::string& outFile,
        CodeGenerator& generator
    );
    
private:
    BlockState updateBlockState(const std::string& line, BlockState state);
    bool shouldIncludeLine(const BlockState& state, const std::string& line);
    bool replacePlaceholder(
        std::ostringstream& out,
        const std::string& line,
        CodeGenerator& generator
    );
};

} // namespace CREST

#endif // TEMPLATEPROCESSOR_H

