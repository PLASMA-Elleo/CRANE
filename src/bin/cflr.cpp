//
// Created by kisslune on 6/30/24.
//

#include <filesystem>
#include <iostream>
#include "CFLRSolver/CFLRBase.h"
#include "CFGCompiler/CFGCompiler.h"
#include "Util/Options.h"

using namespace CREST;

int main(int argc, char* argv[])
{
    // -------------------------------------------------------------
    // Mode 1: grammar compilation (original CFGCompilation)
    // Usage: cflr -c <GRAMMAR>
    // -------------------------------------------------------------
    if (argc >= 3 && std::string(argv[1]) == "-c")
    {
        std::string cfgFile = argv[2];
        // Parse options after "-c <GRAMMAR>" so that -simplify-cfg, -optimize-solver, etc. take effect
        if (argc > 3)
        {
            std::vector<char*> optArgv;
            optArgv.push_back(argv[0]); // program name placeholder
            for (int i = 3; i < argc; ++i)
            {
                optArgv.push_back(argv[i]);
            }
            int optArgc = static_cast<int>(optArgv.size());
            if (optArgc > 1)
            {
                ArgumentProcessor::processArguments(optArgc, optArgv.data());
            }
        }
        if (cfgFile.size() < 4 || cfgFile.substr(cfgFile.size() - 4) != ".cfg")
        {
            std::cerr << "The input file must end with .cfg" << std::endl;
            return 1;
        }

        CFGCompiler compiler(cfgFile);

        std::filesystem::path exeDir = std::filesystem::path(argv[0]).parent_path();
        std::filesystem::path templatePath = exeDir / "../../src/bin/cflra.cpp";

        if (!std::filesystem::exists(templatePath))
        {
            std::cerr << "Template file not found: " << templatePath << std::endl;
            return 1;
        }

    //     if (!compiler.generateFinalCode(templatePath.string(), "cflranalyzer.cpp"))
    //     {
    //         return 1;
    //     }

    //     std::cout << "Successfully generated code: cflranalyzer.cpp" << std::endl;
    //     return 0;
    // }


        if (!compiler.generateFinalCode(templatePath.string(), "cflranalyzer.cpp"))
    {
        std::cerr << "Failed to generate code: cflranalyzer.cpp" << std::endl;
        return 1;
    }
    std::string cmd = "g++ -std=c++20 -o cflranalyzer cflranalyzer.cpp -O3 -pthread";
    int ret = std::system(cmd.c_str());
    if (ret != 0)
    {
        std::cerr << "Failed to compile cflranalyzer (exit code " << ret << ")\n";
        return 1;
    }

        std::cout << "Successfully generated code: cflranalyzer.cpp" << std::endl;
        std::cout << "Successfully built executable: cflranalyzer" << std::endl;
        return 0;
}


    // -------------------------------------------------------------
    // Mode 2: original CFL reachability solving
    // Usage: cflr <GRAMMAR> <GRAPH> [OPTIONS]
    // -------------------------------------------------------------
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
