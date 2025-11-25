/**
 * ExternalArgs.h
 * @author kisslune
 * @desc Utility methods.
 */

#ifndef CREST_UTIL_H
#define CREST_UTIL_H

#include <cassert>
#include <vector>
#include <cstdint>
#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <set>
#include <map>
#include <stack>
#include <algorithm>
#include "Util/SparseBitVector.h"

#define TIME_INTERVAL 1000
#define MEMORY_DIVISOR 1024

namespace CREST
{
/// --------------------- Basic types --------------------------
using CFGSymb = uint32_t;
using Label = std::pair<CFGSymb, uint32_t>;
using NodeID = uint32_t;
using BitVector = SparseBitVector<>;    // by default, each bit vector element contains 128 bits


/// ---------------------- Basic methods ----------------------
/*!
 * isa function
 */
template<typename To, typename From>
bool isa(const From* from)
{
    return dynamic_cast<const To*>(from) != nullptr;
}

/*!
 * error message
 */
inline std::ostream& errmsg()
{
    return std::cerr << "\033[1;31mError: \033[0m";
}

/// warning message
inline std::ostream& wrnmsg()
{
    return std::cerr << "\033[1;35mWarning: \033[0m";
}

/*!
 * output message
 */
inline std::ostream& msg()
{
    return std::cout;
}

/*!
 * Remove spaces from the two ends of the input string
 */
std::string strip(std::string& str);
/// Split a string by a delimiter
std::vector<std::string> split(const std::string& str, char delimiter);
/// Split a string by a delimiter, discarding empty substrings
std::vector<std::string> Split(const std::string& str, char delimiter);
/// Split a string by a set of delimiters, discarding empty substrings
std::vector<std::string> Split(const std::string& str, const std::string& delimiters);

/// Get current memory usage, in KB
bool getCurMemUsage(uint32_t& vmrss_kb, uint32_t& vmsize_kb, uint32_t& vmpeak_kb);

} // end namespace CREST


/// hash function for Label
template<>
struct std::hash<CREST::Label>
{
    size_t operator()(const CREST::Label& lbl) const
    {
        return ((uint64_t) lbl.first << 32) | (uint64_t) lbl.second;
    }
};

#endif //CREST_UTIL_H
