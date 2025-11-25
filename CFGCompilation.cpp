#include <iostream>
#include "CFGCompiler/CFGCompiler.h"
#include "Util/Options.h"

using namespace CREST;
int main(int argc, char* argv[]) {
        
    ArgumentProcessor::processArguments(argc, argv);

    std::string cfgFile = argv[1];
    if (cfgFile.size() < 4 || cfgFile.substr(cfgFile.size() - 4) != ".cfg") {
        std::cerr << "The input file must end with .cfg" << std::endl;
        return 1;
    }

    CFGCompiler compiler(cfgFile);
    if (!compiler.generateFinalCode("merged.cpp", "generated.cpp")) {
        return 1;
    }

    std::cout << "Successfully generated code: generated.cpp" << std::endl;
    return 0;
}