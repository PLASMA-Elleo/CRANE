/**
 * ExternalArgs.h
 * @author kisslune
 * @desc Worklist template for dynamic programming algorithms.
 */

#ifndef CREST_WORKLIST_H
#define CREST_WORKLIST_H

#include <unordered_set>
#include <cassert>
#include <deque>

namespace CREST
{

/**
 * Base class of worklist
 */
template<class T>
class WorkList
{
protected:
    using DataSet = std::unordered_set<T>;
    using DataList = std::deque<T>;

public:
    /// Check whether the worklist is empty.
    inline bool empty() const
    {
        return data_list.empty();
    }

    /// Return the size of the worklist.
    inline uint32_t size() const
    {
        assert(data_list.size() == data_set.size() && "list and set must be the same size!");
        return data_list.size();
    }

    /// Find an element.
    inline bool find(const T& data) const
    {
        return data_set.find(data) != data_set.end();
    }

    /// Clear the worklist
    inline void clear()
    {
        data_list.clear();
        data_set.clear();
    }

    virtual inline bool push(const T& data) = 0;
    virtual inline T pop() = 0;

protected:
    DataSet data_set;       ///< to avoid duplicate elements
    DataList data_list;     ///< to access the elements at both the beginning and the end
};


/**
 * First-in-first-out worklist
 */
template<class T>
class FIFOWorkList : public WorkList<T>
{
public:
    /// Push a data into the END work list.
    inline bool push(const T& data) override
    {
        if (!this->find(data))
        {
            this->data_list.push_back(data);
            this->data_set.insert(data);
            return true;
        }
        else
            return false;
    }

    /// Pop a data from the FRONT of work list.
    inline T pop() override
    {
        assert(!this->empty() && "work list is empty");
        T data = this->data_list.front();
        this->data_list.pop_front();
        this->data_set.erase(data);
        return data;
    }
};


/**
 * First-in-last-out worklist
 */
template<class T>
class FILOWorkList : public WorkList<T>
{
public:
    /**
     * Push a data into the END work list.
     */
    inline bool push(const T& data)
    {
        if (!this->find(data))
        {
            this->data_stack.push(data);
            this->data_set.insert(data);
            return true;
        }
        else
            return false;
    }

    /**
     * Pop a data from the END of work list.
     */
    inline T pop()
    {
        assert(!this->empty() && "work list is empty");
        T data = this->data_stack.top();
        this->data_stack.pop();
        this->data_set.erase(data);
        return data;
    }
};

}

#endif //CREST_WORKLIST_H
