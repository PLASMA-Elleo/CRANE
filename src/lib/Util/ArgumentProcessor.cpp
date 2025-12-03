//
// Created by kisslune on 6/11/24.
//

#include <string>
#include "Util/ExternalArgs.h"
#include "Util/Options.h"
#include <iomanip>


using namespace CREST;

/*!
 * Parse external arguments, return the vector of input files
 */
std::vector<std::string> ArgumentProcessor::processArguments(int argc, char** argv)
{
    std::vector<std::string> inputFiles;
    std::string mod = argv[0];

    for (int i = 1; i < argc; ++i)
    {
        std::string arg(argv[i]);
        if (arg[0] != '-')
        {
            /// collect input file names
            inputFiles.emplace_back(arg);
            continue;
        }

        /// parse options
        arg = arg.substr(1);
        if (arg.empty()) continue;

        std::string optName;
        std::string optValue;
        std::string::size_type asgnPos = arg.find('=');
        if (asgnPos != std::string::npos)
        {
            /// -optName=optValue
            optName = arg.substr(0, asgnPos);
            optValue = arg.substr(asgnPos + 1);
        }
        else
        {
            /// -optVale
            optName = arg;
        }

        parseOptions(mod, optName, optValue);
    }

    return inputFiles;
}


/*!
 * parse an option via optName and optValue
 */
void ArgumentProcessor::parseOptions(const std::string& mod, const std::string& optName, const std::string& optValue)
{
    std::string helpStr = " Type \033[1m" + mod + " -help\033[0m for more information.";
    /// check whether the option exists
    auto iter = Option::getOptionMap().find(optName);
    if (iter == Option::getOptionMap().end())
    {
        errmsg() << "Unknown option: \033[1m" << optName << "\033[0m!" << helpStr << std::endl;
        exit(1);
    }

    /// check whether the option is already initialized
    auto option = iter->second;
    if (option->isInitialized())
    {
        errmsg() << "Duplicate option: \033[1m" << optName << "\033!" << std::endl;
        exit(1);
    }

    /// get the kind of option
    if (option->getKind() == Option::AssignTy)
    {
        /// process different types of options
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<std::string>*>(option))
        {
            /// string options should not be empty
            if (optValue.empty())
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should not be  empty!" << helpStr
                         << std::endl;
                exit(1);
            }
            asgnOpt->setValue(optValue);
            return;
        }

        /// bool options
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<bool>*>(option))
        {
            if (optValue.empty() || optValue == "true") asgnOpt->setValue(true);
            else if (optValue == "false") asgnOpt->setValue(false);
            else
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be true or false!" << helpStr
                         << std::endl;
                exit(1);
            }
            return;
        }

        /// numeric options
        //@{
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<int32_t>*>(option))
        {
            int32_t num;
            try
            {
                num = std::stoi(optValue);
            }
            catch (const std::exception& exp)
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be a signed 32-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            asgnOpt->setValue(num);
            return;
        }
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<int64_t>*>(option))
        {
            int64_t num;
            try
            {
                num = std::stoll(optValue);
            }
            catch (const std::exception& exp)
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be a signed 64-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            asgnOpt->setValue(num);
            return;
        }
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<uint32_t>*>(option))
        {
            if (optValue[0] == '-')
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be an unsigned 32-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            uint32_t num;
            try
            {
                num = std::stoul(optValue);
            }
            catch (const std::exception& exp)
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be an unsigned 32-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            asgnOpt->setValue(num);
            return;
        }
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<uint64_t>*>(option))
        {
            if (optValue[0] == '-')
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be an unsigned 64-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            uint64_t num;
            try
            {
                num = std::stoull(optValue);
            }
            catch (const std::exception& exp)
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should be an unsigned 64-bit integer!"
                         << helpStr << std::endl;
                exit(1);
            }
            asgnOpt->setValue(num);
            return;
        }
        //@}
    }
    else if (option->getKind() == Option::SelectTy)
    {
        if (optValue.empty())
            errmsg() << "The value of option \033[1m" << optValue << "\033[0m should not be empty!" << std::endl;
        auto selectOpt = dynamic_cast<OptionSelectTy*>(option);
        if (selectOpt->selectValue(optValue))
            return;

        errmsg() << "Unexcpeted choice \033[1m" << optValue << "\033[0m for option \033[1m" << optName
                 << "\033[0m!" << helpStr << std::endl;
        exit(1);
    }
}


/**
 * Print help information
 */
void ArgumentProcessor::printHelpInfo()
{
    msg() << "Usage: cflr <GRAMMAR> <GRAPH> [OPTIONS]" << std::endl;
    msg() << "       cflr -c <GRAMMAR>        (compile grammar only)" << std::endl;

    int field_width = 25;
    for (auto& it : Option::getOptionMap())
    {
        auto opt = it.second;
        msg() << "   -" << std::setw(field_width) << std::left << opt->_name << opt->_description << std::endl;
    }
}