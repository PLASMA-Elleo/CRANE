/**
 * ExternalArgs.h
 * @author kisslune
 * @desc Processing of external arguments.
 */

#ifndef CREST_EXTERNALARGS_H
#define CREST_EXTERNALARGS_H

#include <utility>
#include <vector>
#include "Util/Util.h"

namespace CREST
{
/**
 * Argument processor.
 */
class ArgumentProcessor
{
public:
    ArgumentProcessor() = delete;
    /// Parse external arguments, return the vector of input files
    static std::vector<std::string> processArguments(int argc, char** argv);
    /// Print help information.
    static void printHelpInfo();

private:
    /// Process options starting with '-'
    static void parseOptions(const std::string& mod, const std::string& optName, const std::string& optValue);
};


/**
 * Basic option type
 */
class Option
{
    friend class ArgumentProcessor;

public:
    using Name = const std::string&;
    enum OptionKind
    {
        Base,
        AssignTy,
        SelectTy
    };

protected:
    std::string _name;
    std::string _description;
    OptionKind _kind;
    bool _initialized;

public:
    /// Construct and register to the option map
    Option(Name name, std::string description, OptionKind kind = Base)
            : _name(name), _description(std::move(description)), _kind(kind), _initialized(false)
    {
        for (auto c : name)
            assert(c != ' ' && "Option name contains an empty space!!");

        if (getOptionMap().find(name) != getOptionMap().end())
        {
            errmsg() << "Duplicate option name: " << name << "!!" << std::endl;
            exit(1);
        }

        if (!name.empty()) getOptionMap()[name] = this;
    }

    /// Get the map mapping names to options
    static std::unordered_map<std::string, Option*>& getOptionMap()
    {
        static std::unordered_map<std::string, Option*> optionMap;
        return optionMap;
    }

    OptionKind getKind() const
    {
        return _kind;
    }

    bool isInitialized() const
    {
        return _initialized;
    }

    void setInitialized()
    {
        _initialized = true;
    }

    virtual std::string getValueType() = 0;
    virtual bool selectValue(std::string inval) = 0;
};


/**
 * The option value is directly assigned from the input, i.e., optionName=optionValue
 */
template<typename T>
class OptionAssignTy : public Option
{
protected:
    T _value;

public:
    OptionAssignTy(Name name, const std::string& description, T default_value) :
            Option(name, description, AssignTy), _value(default_value)
    {}

    const T& operator()() const
    {
        return _value;
    }

    void setValue(T value)
    {
        _value = value;
        _initialized = true;
    }

    std::string getValueType() override
    {
        return typeid(T).name();
    }

    bool selectValue(std::string inval) override
    {
        return false;
    }
};


/**
 * The option value can only be selected from some predefined values
 */
class OptionSelectTy : public Option
{
    friend class ArgumentProcessor;
public:
    /// name -> value -> description
    using ChoiceDescription = std::tuple<std::string, uint32_t, std::string>;   ///< <name, value, description>
    using Choices = std::vector<ChoiceDescription>;

protected:
    uint32_t _value;
    Choices _choices;

public:
    OptionSelectTy(Name name, const std::string& description, uint32_t default_value, Choices choices) :
            Option(name, description, SelectTy), _value(default_value), _choices(std::move(choices))
    {
        /// Avoid duplicate choice names
        std::set<std::string> choiceNames;
        for (auto c : _choices)
        {
            auto cname = std::get<0>(c);
            if (choiceNames.count(cname))
            {
                errmsg() << "Duplicate choice \033[1m" << cname << "\033[0m for option \033[1m" << name
                         << "\033[0m!" << std::endl;
                exit(1);
            }
            choiceNames.insert(cname);
        }
    }

    uint32_t operator()() const
    {
        return _value;
    }

    std::string getValueType() override
    {
        return typeid(uint32_t).name();
    }

    bool selectValue(std::string inval) override
    {
        for (auto& choice : _choices)
            if (inval == std::get<0>(choice))
            {
                _value = std::get<1>(choice);
                _initialized = true;
                return true;
            }
        return false;
    }
};

}

#endif //CREST_EXTERNALARGS_H
