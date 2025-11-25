//
// Created by kisslune on 6/18/24.
//

#include "Util/Util.h"
#include <string>
#include <fstream>
#include <unistd.h>

/*!
 * Remove spaces from the two ends of the input string
 */
std::string CREST::strip(std::string& str)
{
    std::string whiteSpace = " \n\r\t\f\v";

    size_t lPos = str.find_first_not_of(whiteSpace);
    size_t rPos = str.find_last_not_of(whiteSpace);

    if (lPos != std::string::npos && rPos != std::string::npos && rPos >= lPos)
        return str.substr(lPos, rPos + 1);

    return "";
}

/*!
 * Split a string into a vector by a delimiter
 */
std::vector<std::string> CREST::split(const std::string& str, char delimiter)
{
    std::vector<std::string> retval;
    std::string::size_type start = 0;
    std::string::size_type end = str.find(delimiter);

    while (end != std::string::npos)
    {
        retval.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    retval.push_back(str.substr(start));

    return retval;
}

/*!
 * Split a string into a vector by a delimiter, removing empty substrings
 */
std::vector<std::string> CREST::Split(const std::string& str, char delimiter)
{
    std::vector<std::string> retval;
    std::string::size_type start = 0;
    std::string::size_type end = str.find(delimiter);

    while (end != std::string::npos)
    {
        if (end > start)
            retval.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    if (start != str.size())
        retval.push_back(str.substr(start));

    return retval;
}

/*!
 * Split a string into a vector by a set of delimiters, removing empty substrings
 */
std::vector<std::string> CREST::Split(const std::string& str, const std::string& delimiters)
{
    std::vector<std::string> retval;
    std::string::size_type start = 0;
    std::string::size_type end = 0;

    for (; end != str.size(); end++)
    {
        if (delimiters.find(str[end]) != std::string::npos)
        {
            if (end > start)
                retval.push_back(str.substr(start, end - start));
            start = end + 1;
        }
    }
    if (start != str.size())
        retval.push_back(str.substr(start));

    return retval;
}

/*!
 * Get current memory usage in KB, from system file
 */
bool CREST::getCurMemUsage(uint32_t& vmrss_kb, uint32_t& vmsize_kb, uint32_t& vmpeak_kb)
{
    // TODO: support more platforms
    std::string fname = "/proc/self/status";
    std::ifstream file;
    file.open(fname, std::ios::in);
    if (!file.is_open())
    {
        wrnmsg() << "failed opening " << fname << std::endl;
        return false;
    }

    bool get_vmrss = false, get_vmsize = false, get_vmpeak = false;

    std::string line;
    while (std::getline(file, line))
    {
        auto vec = Split(line, " \t");
        if (vec.size() < 2)
            continue;
        if (vec[0] == "VmSize:")
        {
            vmsize_kb = std::stoi(vec[1]);
            get_vmsize = true;
        }
        if (vec[0] == "VmRSS:")
        {
            vmrss_kb = std::stoi(vec[1]);
            get_vmrss = true;
        }
        if (vec[0] == "VmPeak:")
        {
            vmpeak_kb = std::stoi(vec[1]);
            get_vmpeak = true;
        }
    }

    file.close();
    return get_vmrss && get_vmsize && get_vmpeak;
}
