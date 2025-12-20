//
// Created by kisslune on 6/30/24.
//

#include "CFLRSolver/CFLRBase.h"
#include "Util/Options.h"

using namespace CREST;

int main(int argc, char* argv[])
{
    std::vector<std::string> InFiles = ArgumentProcessor::processArguments(argc, argv);

    if (Options::HelpInfo())
    {
        ArgumentProcessor::printHelpInfo();
        exit(1);
    }

    std::pair<std::string, std::string> fileNames = CFLReachability::getGrammarAndGraphNames(InFiles);

    auto cflr = new CFLReachability(fileNames.first, fileNames.second);
    cflr->run();

    return 0;
}
