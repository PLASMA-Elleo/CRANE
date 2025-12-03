#include <stack>
#include <map>
#include <iostream>
#include <ostream>
#include <iterator>
#include <set>
#include <cstring>
#include <climits>
#include <cstdint>
#include <deque>
#include <iomanip>
#include <algorithm>
#include <ctime>
#include <utility>
#include <fstream>
#include <string>
#include <cassert>
#include <unistd.h>
#include <unordered_map>
#include <list>
#include <vector>
#include <chrono>
#include <unordered_set>
#include <atomic>
#include <thread>
#include <limits>

// <<ENUM_PLACEHOLDER>>
// <<MAP_PLACEHOLDER>>

template<class T>
class FIFOWorkList
{
protected:
    using DataSet = std::unordered_set<T>;
    using DataList = std::deque<T>;
public:
    inline bool empty() const
    {
        return data_list.empty();
    }
    inline uint32_t size() const
    {
        assert(data_list.size() == data_set.size() && "list and set must be the same size!");
        return data_list.size();
    }
    inline bool find(const T& data) const
    {
        return data_set.find(data) != data_set.end();
    }
    inline void clear()
    {
        data_list.clear();
        data_set.clear();
    }
    inline bool push(const T& data)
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
    inline T pop()
    {
        assert(!this->empty() && "work list is empty");
        T data = this->data_list.front();
        this->data_list.pop_front();
        this->data_set.erase(data);
        return data;
    }
protected:
    DataSet data_set;       
    DataList data_list;     
};

enum ZeroBehavior
{
    ZB_Undefined,
    ZB_Max,
    ZB_Width
};
template<typename T>
unsigned countTrailingZeros(T Val, ZeroBehavior ZB = ZB_Width)
{
    static_assert(std::numeric_limits<T>::is_integer && !std::numeric_limits<T>::is_signed,
                  "Only unsigned integral types are allowed.");
    if (!Val) return std::numeric_limits<T>::digits;
    if (Val & 0x1) return 0;
    unsigned ZeroBits = 0;
    T Shift = std::numeric_limits<T>::digits >> 1;
    T Mask = std::numeric_limits<T>::max() >> Shift;
    while (Shift)
    {
        if ((Val & Mask) == 0)
        {
            Val >>= Shift;
            ZeroBits |= Shift;
        }
        Shift >>= 1;
        Mask >>= Shift;
    }
    return ZeroBits;
}
template<typename T>
unsigned countLeadingZeros(T Val, ZeroBehavior ZB = ZB_Width)
{
    static_assert(std::numeric_limits<T>::is_integer && !std::numeric_limits<T>::is_signed,
                  "Only unsigned integral types are allowed.");
    if (!Val) return std::numeric_limits<T>::digits;
    unsigned ZeroBits = 0;
    for (T Shift = std::numeric_limits<T>::digits >> 1; Shift; Shift >>= 1)
    {
        T Tmp = Val >> Shift;
        if (Tmp)
            Val = Tmp;
        else
            ZeroBits |= Shift;
    }
    return ZeroBits;
}
template <typename T, std::size_t SizeOfT> struct PopulationCounter
{
    static unsigned count(T Value)
    {
        static_assert(SizeOfT <= 4, "Not implemented!");
        return __builtin_popcount(Value);
        uint32_t v = Value;
        v = v - ((v >> 1) & 0x55555555);
        v = (v & 0x33333333) + ((v >> 2) & 0x33333333);
        return ((v + (v >> 4) & 0xF0F0F0F) * 0x1010101) >> 24;
    }
};
template <typename T> struct PopulationCounter<T, 8>
{
    static unsigned count(T Value)
    {
        return __builtin_popcountll(Value);
        uint64_t v = Value;
        v = v - ((v >> 1) & 0x5555555555555555ULL);
        v = (v & 0x3333333333333333ULL) + ((v >> 2) & 0x3333333333333333ULL);
        v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
        return unsigned((uint64_t)(v * 0x0101010101010101ULL) >> 56);
    }
};
template <typename T>
inline unsigned countPopulation(T Value)
{
    static_assert(std::numeric_limits<T>::is_integer &&
                  !std::numeric_limits<T>::is_signed,
                  "Only unsigned integral types are allowed.");
    return PopulationCounter<T, sizeof(T)>::count(Value);
}
template<unsigned ElementSize = 128>
struct SparseBitVectorElement
{
public:
    using BitWord = unsigned long;
    using size_type = unsigned;
    enum
    {
        BITWORD_SIZE = sizeof(BitWord) * CHAR_BIT,
        BITWORDS_PER_ELEMENT = (ElementSize + BITWORD_SIZE - 1) / BITWORD_SIZE,
        BITS_PER_ELEMENT = ElementSize
    };
private:
    unsigned ElementIndex;
    BitWord Bits[BITWORDS_PER_ELEMENT];
    SparseBitVectorElement()
    {
        ElementIndex = ~0U;
        memset(&Bits[0], 0, sizeof(BitWord) * BITWORDS_PER_ELEMENT);
    }
public:
    explicit SparseBitVectorElement(unsigned Idx)
    {
        ElementIndex = Idx;
        memset(&Bits[0], 0, sizeof(BitWord) * BITWORDS_PER_ELEMENT);
    }
    bool operator==(const SparseBitVectorElement& RHS) const
    {
        if (ElementIndex != RHS.ElementIndex)
            return false;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
            if (Bits[i] != RHS.Bits[i])
                return false;
        return true;
    }
    bool operator!=(const SparseBitVectorElement& RHS) const
    {
        return !(*this == RHS);
    }
    BitWord word(unsigned Idx) const
    {
        assert(Idx < BITWORDS_PER_ELEMENT);
        return Bits[Idx];
    }
    unsigned index() const
    {
        return ElementIndex;
    }
    bool empty() const
    {
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
            if (Bits[i])
                return false;
        return true;
    }
    void set(unsigned Idx)
    {
        Bits[Idx / BITWORD_SIZE] |= 1L << (Idx % BITWORD_SIZE);
    }
    bool test_and_set(unsigned Idx)
    {
        bool old = test(Idx);
        if (!old)
        {
            set(Idx);
            return true;
        }
        return false;
    }
    void reset(unsigned Idx)
    {
        Bits[Idx / BITWORD_SIZE] &= ~(1L << (Idx % BITWORD_SIZE));
    }
    bool test(unsigned Idx) const
    {
        return Bits[Idx / BITWORD_SIZE] & (1L << (Idx % BITWORD_SIZE));
    }
    size_type count() const
    {
        unsigned NumBits = 0;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
            NumBits += countPopulation(Bits[i]);
        return NumBits;
    }
    int find_first() const
    {
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
            if (Bits[i] != 0)
                return i * BITWORD_SIZE + countTrailingZeros(Bits[i]);
        assert(false && "SparseBitVectorElement: find_first: Illegal empty element");
    }
    int find_last() const
    {
        for (unsigned I = 0; I < BITWORDS_PER_ELEMENT; ++I)
        {
            unsigned Idx = BITWORDS_PER_ELEMENT - I - 1;
            if (Bits[Idx] != 0)
                return Idx * BITWORD_SIZE + BITWORD_SIZE -
                       countLeadingZeros(Bits[Idx]) - 1;
        }
        assert(false && "SparseBitVectorElement: find_last: Illegal empty element");
    }
    int find_next(unsigned Curr) const
    {
        if (Curr >= BITS_PER_ELEMENT)
            return -1;
        unsigned WordPos = Curr / BITWORD_SIZE;
        unsigned BitPos = Curr % BITWORD_SIZE;
        BitWord Copy = Bits[WordPos];
        assert(WordPos <= BITWORDS_PER_ELEMENT
               && "Word Position outside of element");
        Copy &= ~0UL << BitPos;
        if (Copy != 0)
            return WordPos * BITWORD_SIZE + countTrailingZeros(Copy);
        for (unsigned i = WordPos + 1; i < BITWORDS_PER_ELEMENT; ++i)
            if (Bits[i] != 0)
                return i * BITWORD_SIZE + countTrailingZeros(Bits[i]);
        return -1;
    }
    bool unionWith(const SparseBitVectorElement& RHS)
    {
        bool changed = false;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
        {
            BitWord old = changed ? 0 : Bits[i];
            Bits[i] |= RHS.Bits[i];
            if (!changed && old != Bits[i])
                changed = true;
        }
        return changed;
    }
    bool intersects(const SparseBitVectorElement& RHS) const
    {
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
        {
            if (RHS.Bits[i] & Bits[i])
                return true;
        }
        return false;
    }
    bool intersectWith(const SparseBitVectorElement& RHS,
                       bool& BecameZero)
    {
        bool changed = false;
        bool allzero = true;
        BecameZero = false;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
        {
            BitWord old = changed ? 0 : Bits[i];
            Bits[i] &= RHS.Bits[i];
            if (Bits[i] != 0)
                allzero = false;
            if (!changed && old != Bits[i])
                changed = true;
        }
        BecameZero = allzero;
        return changed;
    }
    bool intersectWithComplement(const SparseBitVectorElement& RHS,
                                 bool& BecameZero)
    {
        bool changed = false;
        bool allzero = true;
        BecameZero = false;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
        {
            BitWord old = changed ? 0 : Bits[i];
            Bits[i] &= ~RHS.Bits[i];
            if (Bits[i] != 0)
                allzero = false;
            if (!changed && old != Bits[i])
                changed = true;
        }
        BecameZero = allzero;
        return changed;
    }
    void intersectWithComplement(const SparseBitVectorElement& RHS1,
                                 const SparseBitVectorElement& RHS2,
                                 bool& BecameZero)
    {
        bool allzero = true;
        BecameZero = false;
        for (unsigned i = 0; i < BITWORDS_PER_ELEMENT; ++i)
        {
            Bits[i] = RHS1.Bits[i] & ~RHS2.Bits[i];
            if (Bits[i] != 0)
                allzero = false;
        }
        BecameZero = allzero;
    }
};
template<unsigned ElementSize = 128>
class SparseBitVector
{
    using ElementList = std::list<SparseBitVectorElement<ElementSize>>;
    using ElementListIter = typename ElementList::iterator;
    using ElementListConstIter = typename ElementList::const_iterator;
    enum
    {
        BITWORD_SIZE = SparseBitVectorElement<ElementSize>::BITWORD_SIZE
    };
    ElementList Elements;
    mutable ElementListIter CurrElementIter;
    ElementListIter FindLowerBoundImpl(unsigned ElementIndex) const
    {
        ElementListIter Begin = const_cast<SparseBitVector<ElementSize>*>(this)->Elements.begin();
        ElementListIter End = const_cast<SparseBitVector<ElementSize>*>(this)->Elements.end();
        if (Elements.empty())
        {
            CurrElementIter = Begin;
            return CurrElementIter;
        }
        if (CurrElementIter == End)
            --CurrElementIter;
        ElementListIter ElementIter = CurrElementIter;
        if (CurrElementIter->index() == ElementIndex)
        {
            return ElementIter;
        }
        else if (CurrElementIter->index() > ElementIndex)
        {
            while (ElementIter != Begin
                   && ElementIter->index() > ElementIndex)
                --ElementIter;
        }
        else
        {
            while (ElementIter != End &&
                   ElementIter->index() < ElementIndex)
                ++ElementIter;
        }
        CurrElementIter = ElementIter;
        return ElementIter;
    }
    ElementListConstIter FindLowerBoundConst(unsigned ElementIndex) const
    {
        return FindLowerBoundImpl(ElementIndex);
    }
    ElementListIter FindLowerBound(unsigned ElementIndex)
    {
        return FindLowerBoundImpl(ElementIndex);
    }
    class SparseBitVectorIterator
    {
    private:
        bool AtEnd;
        const SparseBitVector<ElementSize>* BitVector = nullptr;
        ElementListConstIter Iter;
        unsigned BitNumber;
        unsigned WordNumber;
        typename SparseBitVectorElement<ElementSize>::BitWord Bits;
        void AdvanceToFirstNonZero()
        {
            if (AtEnd)
                return;
            if (BitVector->Elements.empty())
            {
                AtEnd = true;
                return;
            }
            Iter = BitVector->Elements.begin();
            BitNumber = Iter->index() * ElementSize;
            unsigned BitPos = Iter->find_first();
            BitNumber += BitPos;
            WordNumber = (BitNumber % ElementSize) / BITWORD_SIZE;
            Bits = Iter->word(WordNumber);
            Bits >>= BitPos % BITWORD_SIZE;
        }
        void AdvanceToNextNonZero()
        {
            if (AtEnd)
                return;
            while (Bits && !(Bits & 1))
            {
                Bits >>= 1;
                BitNumber += 1;
            }
            if (!Bits)
            {
                int NextSetBitNumber = Iter->find_next(BitNumber % ElementSize);
                if (NextSetBitNumber == -1 || (BitNumber % ElementSize == 0))
                {
                    ++Iter;
                    WordNumber = 0;
                    if (Iter == BitVector->Elements.end())
                    {
                        AtEnd = true;
                        return;
                    }
                    BitNumber = Iter->index() * ElementSize;
                    NextSetBitNumber = Iter->find_first();
                    BitNumber += NextSetBitNumber;
                    WordNumber = (BitNumber % ElementSize) / BITWORD_SIZE;
                    Bits = Iter->word(WordNumber);
                    Bits >>= NextSetBitNumber % BITWORD_SIZE;
                }
                else
                {
                    WordNumber = (NextSetBitNumber % ElementSize) / BITWORD_SIZE;
                    Bits = Iter->word(WordNumber);
                    Bits >>= NextSetBitNumber % BITWORD_SIZE;
                    BitNumber = Iter->index() * ElementSize;
                    BitNumber += NextSetBitNumber;
                }
            }
        }
    public:
        SparseBitVectorIterator() = default;
        SparseBitVectorIterator(const SparseBitVector<ElementSize>* RHS,
                                bool end = false) : BitVector(RHS)
        {
            Iter = BitVector->Elements.begin();
            BitNumber = 0;
            Bits = 0;
            WordNumber = ~0;
            AtEnd = end;
            AdvanceToFirstNonZero();
        }
        inline SparseBitVectorIterator& operator++()
        {
            ++BitNumber;
            Bits >>= 1;
            AdvanceToNextNonZero();
            return *this;
        }
        inline SparseBitVectorIterator operator++(int)
        {
            SparseBitVectorIterator tmp = *this;
            ++*this;
            return tmp;
        }
        unsigned operator*() const
        {
            return BitNumber;
        }
        bool operator==(const SparseBitVectorIterator& RHS) const
        {
            if (AtEnd && RHS.AtEnd)
                return true;
            return AtEnd == RHS.AtEnd && RHS.BitNumber == BitNumber;
        }
        bool operator!=(const SparseBitVectorIterator& RHS) const
        {
            return !(*this == RHS);
        }
    };
public:
    using iterator = SparseBitVectorIterator;
    SparseBitVector() : Elements(), CurrElementIter(Elements.begin())
    {}
    SparseBitVector(const SparseBitVector& RHS)
            : Elements(RHS.Elements), CurrElementIter(Elements.begin())
    {}
    SparseBitVector(SparseBitVector&& RHS)
            : Elements(std::move(RHS.Elements)), CurrElementIter(Elements.begin())
    {}
    void clear()
    {
        Elements.clear();
    }
    SparseBitVector& operator=(const SparseBitVector& RHS)
    {
        if (this == &RHS)
            return *this;
        Elements = RHS.Elements;
        CurrElementIter = Elements.begin();
        return *this;
    }
    SparseBitVector& operator=(SparseBitVector&& RHS)
    {
        Elements = std::move(RHS.Elements);
        CurrElementIter = Elements.begin();
        return *this;
    }
    bool test(unsigned Idx) const
    {
        if (Elements.empty())
            return false;
        unsigned ElementIndex = Idx / ElementSize;
        ElementListConstIter ElementIter = FindLowerBoundConst(ElementIndex);
        if (ElementIter == Elements.end() ||
            ElementIter->index() != ElementIndex)
            return false;
        return ElementIter->test(Idx % ElementSize);
    }
    void reset(unsigned Idx)
    {
        if (Elements.empty())
            return;
        unsigned ElementIndex = Idx / ElementSize;
        ElementListIter ElementIter = FindLowerBound(ElementIndex);
        if (ElementIter == Elements.end() ||
            ElementIter->index() != ElementIndex)
            return;
        ElementIter->reset(Idx % ElementSize);
        if (ElementIter->empty())
        {
            ++CurrElementIter;
            Elements.erase(ElementIter);
        }
    }
    void set(unsigned Idx)
    {
        unsigned ElementIndex = Idx / ElementSize;
        ElementListIter ElementIter;
        if (Elements.empty())
        {
            ElementIter = Elements.emplace(Elements.end(), ElementIndex);
        }
        else
        {
            ElementIter = FindLowerBound(ElementIndex);
            if (ElementIter == Elements.end() ||
                ElementIter->index() != ElementIndex)
            {
                if (ElementIter != Elements.end() &&
                    ElementIter->index() < ElementIndex)
                    ++ElementIter;
                ElementIter = Elements.emplace(ElementIter, ElementIndex);
            }
        }
        CurrElementIter = ElementIter;
        ElementIter->set(Idx % ElementSize);
    }
    bool test_and_set(unsigned Idx)
    {
        bool old = test(Idx);
        if (!old)
        {
            set(Idx);
            return true;
        }
        return false;
    }
    bool operator!=(const SparseBitVector& RHS) const
    {
        return !(*this == RHS);
    }
    bool operator==(const SparseBitVector& RHS) const
    {
        ElementListConstIter Iter1 = Elements.begin();
        ElementListConstIter Iter2 = RHS.Elements.begin();
        for (; Iter1 != Elements.end() && Iter2 != RHS.Elements.end();
               ++Iter1, ++Iter2)
        {
            if (*Iter1 != *Iter2)
                return false;
        }
        return Iter1 == Elements.end() && Iter2 == RHS.Elements.end();
    }
    bool operator|=(const SparseBitVector& RHS)
    {
        if (this == &RHS)
            return false;
        bool changed = false;
        ElementListIter Iter1 = Elements.begin();
        ElementListConstIter Iter2 = RHS.Elements.begin();
        if (RHS.Elements.empty())
            return false;
        while (Iter2 != RHS.Elements.end())
        {
            if (Iter1 == Elements.end() || Iter1->index() > Iter2->index())
            {
                Elements.insert(Iter1, *Iter2);
                ++Iter2;
                changed = true;
            }
            else if (Iter1->index() == Iter2->index())
            {
                changed |= Iter1->unionWith(*Iter2);
                ++Iter1;
                ++Iter2;
            }
            else
            {
                ++Iter1;
            }
        }
        CurrElementIter = Elements.begin();
        return changed;
    }
    bool operator&=(const SparseBitVector& RHS)
    {
        if (this == &RHS)
            return false;
        bool changed = false;
        ElementListIter Iter1 = Elements.begin();
        ElementListConstIter Iter2 = RHS.Elements.begin();
        if (Elements.empty() && RHS.Elements.empty())
            return false;
        while (Iter2 != RHS.Elements.end())
        {
            if (Iter1 == Elements.end())
            {
                CurrElementIter = Elements.begin();
                return changed;
            }
            if (Iter1->index() > Iter2->index())
            {
                ++Iter2;
            }
            else if (Iter1->index() == Iter2->index())
            {
                bool BecameZero;
                changed |= Iter1->intersectWith(*Iter2, BecameZero);
                if (BecameZero)
                {
                    ElementListIter IterTmp = Iter1;
                    ++Iter1;
                    Elements.erase(IterTmp);
                }
                else
                {
                    ++Iter1;
                }
                ++Iter2;
            }
            else
            {
                ElementListIter IterTmp = Iter1;
                ++Iter1;
                Elements.erase(IterTmp);
                changed = true;
            }
        }
        if (Iter1 != Elements.end())
        {
            Elements.erase(Iter1, Elements.end());
            changed = true;
        }
        CurrElementIter = Elements.begin();
        return changed;
    }
    bool intersectWithComplement(const SparseBitVector& RHS)
    {
        if (this == &RHS)
        {
            if (!empty())
            {
                clear();
                return true;
            }
            return false;
        }
        bool changed = false;
        ElementListIter Iter1 = Elements.begin();
        ElementListConstIter Iter2 = RHS.Elements.begin();
        if (Elements.empty() || RHS.Elements.empty())
            return false;
        while (Iter2 != RHS.Elements.end())
        {
            if (Iter1 == Elements.end())
            {
                CurrElementIter = Elements.begin();
                return changed;
            }
            if (Iter1->index() > Iter2->index())
            {
                ++Iter2;
            }
            else if (Iter1->index() == Iter2->index())
            {
                bool BecameZero;
                changed |= Iter1->intersectWithComplement(*Iter2, BecameZero);
                if (BecameZero)
                {
                    ElementListIter IterTmp = Iter1;
                    ++Iter1;
                    Elements.erase(IterTmp);
                }
                else
                {
                    ++Iter1;
                }
                ++Iter2;
            }
            else
            {
                ++Iter1;
            }
        }
        CurrElementIter = Elements.begin();
        return changed;
    }
    bool intersectWithComplement(const SparseBitVector<ElementSize>* RHS) const
    {
        return intersectWithComplement(*RHS);
    }
    void intersectWithComplement(const SparseBitVector<ElementSize>& RHS1,
                                 const SparseBitVector<ElementSize>& RHS2)
    {
        if (this == &RHS1)
        {
            intersectWithComplement(RHS2);
            return;
        }
        else if (this == &RHS2)
        {
            SparseBitVector RHS2Copy(RHS2);
            intersectWithComplement(RHS1, RHS2Copy);
            return;
        }
        Elements.clear();
        CurrElementIter = Elements.begin();
        ElementListConstIter Iter1 = RHS1.Elements.begin();
        ElementListConstIter Iter2 = RHS2.Elements.begin();
        if (RHS1.Elements.empty())
            return;
        while (Iter2 != RHS2.Elements.end())
        {
            if (Iter1 == RHS1.Elements.end())
                return;
            if (Iter1->index() > Iter2->index())
            {
                ++Iter2;
            }
            else if (Iter1->index() == Iter2->index())
            {
                bool BecameZero = false;
                Elements.emplace_back(Iter1->index());
                Elements.back().intersectWithComplement(*Iter1, *Iter2, BecameZero);
                if (BecameZero)
                    Elements.pop_back();
                ++Iter1;
                ++Iter2;
            }
            else
            {
                Elements.push_back(*Iter1++);
            }
        }
        std::copy(Iter1, RHS1.Elements.end(), std::back_inserter(Elements));
    }
    void intersectWithComplement(const SparseBitVector<ElementSize>* RHS1,
                                 const SparseBitVector<ElementSize>* RHS2)
    {
        intersectWithComplement(*RHS1, *RHS2);
    }
    bool intersects(const SparseBitVector<ElementSize>* RHS) const
    {
        return intersects(*RHS);
    }
    bool intersects(const SparseBitVector<ElementSize>& RHS) const
    {
        ElementListConstIter Iter1 = Elements.begin();
        ElementListConstIter Iter2 = RHS.Elements.begin();
        if (Elements.empty() && RHS.Elements.empty())
            return false;
        while (Iter2 != RHS.Elements.end())
        {
            if (Iter1 == Elements.end())
                return false;
            if (Iter1->index() > Iter2->index())
            {
                ++Iter2;
            }
            else if (Iter1->index() == Iter2->index())
            {
                if (Iter1->intersects(*Iter2))
                    return true;
                ++Iter1;
                ++Iter2;
            }
            else
            {
                ++Iter1;
            }
        }
        return false;
    }
    bool contains(const SparseBitVector<ElementSize>& RHS) const
    {
        SparseBitVector<ElementSize> Result(*this);
        Result &= RHS;
        return (Result == RHS);
    }
    int find_first() const
    {
        if (Elements.empty())
            return -1;
        const SparseBitVectorElement<ElementSize>& First = *(Elements.begin());
        return (First.index() * ElementSize) + First.find_first();
    }
    int find_last() const
    {
        if (Elements.empty())
            return -1;
        const SparseBitVectorElement<ElementSize>& Last = *(Elements.rbegin());
        return (Last.index() * ElementSize) + Last.find_last();
    }
    bool empty() const
    {
        return Elements.empty();
    }
    unsigned count() const
    {
        unsigned BitCount = 0;
        for (ElementListConstIter Iter = Elements.begin(); Iter != Elements.end(); ++Iter)
            BitCount += Iter->count();
        return BitCount;
    }
    iterator begin() const
    {
        return iterator(this);
    }
    iterator end() const
    {
        return iterator(this, true);
    }
};
template<unsigned ElementSize>
inline bool operator|=(SparseBitVector<ElementSize>& LHS,
                       const SparseBitVector<ElementSize>* RHS)
{
    return LHS |= *RHS;
}
template<unsigned ElementSize>
inline bool operator|=(SparseBitVector<ElementSize>* LHS,
                       const SparseBitVector<ElementSize>& RHS)
{
    return LHS->operator|=(RHS);
}
template<unsigned ElementSize>
inline bool operator&=(SparseBitVector<ElementSize>* LHS,
                       const SparseBitVector<ElementSize>& RHS)
{
    return LHS->operator&=(RHS);
}
template<unsigned ElementSize>
inline bool operator&=(SparseBitVector<ElementSize>& LHS,
                       const SparseBitVector<ElementSize>* RHS)
{
    return LHS &= *RHS;
}
template<unsigned ElementSize>
inline SparseBitVector<ElementSize>
operator|(const SparseBitVector<ElementSize>& LHS,
          const SparseBitVector<ElementSize>& RHS)
{
    SparseBitVector<ElementSize> Result(LHS);
    Result |= RHS;
    return Result;
}
template<unsigned ElementSize>
inline SparseBitVector<ElementSize>
operator&(const SparseBitVector<ElementSize>& LHS,
          const SparseBitVector<ElementSize>& RHS)
{
    SparseBitVector<ElementSize> Result(LHS);
    Result &= RHS;
    return Result;
}
template<unsigned ElementSize>
inline SparseBitVector<ElementSize>
operator-(const SparseBitVector<ElementSize>& LHS,
          const SparseBitVector<ElementSize>& RHS)
{
    SparseBitVector<ElementSize> Result;
    Result.intersectWithComplement(LHS, RHS);
    return Result;
}
template<unsigned ElementSize>
void dump(const SparseBitVector<ElementSize>& LHS, std::ostream& out)
{
    out << "[";
    typename SparseBitVector<ElementSize>::iterator bi = LHS.begin(),
            be = LHS.end();
    if (bi != be)
    {
        out << *bi;
        for (++bi; bi != be; ++bi)
        {
            out << " " << *bi;
        }
    }
    out << "]\n";
}

#define TIME_INTERVAL 1000
#define MEMORY_DIVISOR 1024
using CFGSymb = uint32_t;
using Label = std::pair<CFGSymb, uint32_t>;
using NodeID = uint32_t;
using BitVector = SparseBitVector<>;    
template<typename To, typename From>
bool isa(const From* from)
{
    return dynamic_cast<const To*>(from) != nullptr;
}
inline std::ostream& errmsg()
{
    return std::cerr << "\033[1;31mError: \033[0m";
}
inline std::ostream& wrnmsg()
{
    return std::cerr << "\033[1;35mWarning: \033[0m";
}
inline std::ostream& msg()
{
    return std::cout;
}
std::string strip(std::string& str);
std::vector<std::string> split(const std::string& str, char delimiter);
std::vector<std::string> Split(const std::string& str, char delimiter);
std::vector<std::string> Split(const std::string& str, const std::string& delimiters);
bool getCurMemUsage(uint32_t& vmrss_kb, uint32_t& vmsize_kb, uint32_t& vmpeak_kb);
template<>
struct std::hash<Label>
{
    size_t operator()(const Label& lbl) const
    {
        return ((uint64_t) lbl.first << 32) | (uint64_t) lbl.second;
    }
};

class ArgumentProcessor
{
public:
    ArgumentProcessor() = delete;
    static std::vector<std::string> processArguments(int argc, char** argv);
    static void printHelpInfo();
private:
    static void parseOptions(const std::string& mod, const std::string& optName, const std::string& optValue);
};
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
class OptionSelectTy : public Option
{
    friend class ArgumentProcessor;
public:
    using ChoiceDescription = std::tuple<std::string, uint32_t, std::string>;   
    using Choices = std::vector<ChoiceDescription>;
protected:
    uint32_t _value;
    Choices _choices;
public:
    OptionSelectTy(Name name, const std::string& description, uint32_t default_value, Choices choices) :
            Option(name, description, SelectTy), _value(default_value), _choices(std::move(choices))
    {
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

class CFLItem
{
private:
    NodeID _src;   
    NodeID _dst;   
    Label _lbl;   
    uint32_t _attr;   
public:
    CFLItem(NodeID src, NodeID dst, Label lbl, uint32_t attribute = 0) :
            _src(src), _dst(dst), _lbl(std::move(lbl)), _attr(attribute)
    {}
    inline NodeID src() const
    { return _src; }
    inline NodeID dst() const
    { return _dst; }
    inline Label label() const
    { return _lbl; }
    inline uint32_t attr() const
    { return _attr; }
    inline bool operator<(const CFLItem& rhs) const
    {
        if (_src != rhs._src) return _src < rhs._src;
        if (_dst != rhs._dst) return _dst < rhs._dst;
        return _lbl < rhs._lbl;
    }
    inline bool operator==(const CFLItem& rhs) const
    {
        return (_src == rhs._src) && (_dst == rhs._dst) && (_lbl == rhs._lbl) && (_attr == rhs._attr);
    }
};
template<>
struct std::hash<CFLItem>
{
    size_t operator()(const CFLItem& item) const
    {
        return ((uint64_t) item.src() << 32) | (uint64_t) item.dst();
    }
};

class GraphBase
{
public:
    virtual void buildGraphFromFile(const std::string &fname);
    virtual void dumpInputGraph(const std::string &fname);

    virtual void dumpGraphToFile(const std::string &fname)
    { dumpInputGraph(fname); }

    virtual uint32_t numOfNodes()
    { return _numOfNodes; }

    virtual uint64_t numOfEdges()
    { return _edgeList.size(); }

    virtual uint64_t numOfEdges(CFGSymb s)
    { return 0; }

protected:
    uint32_t _numOfNodes = 0;
    std::vector<CFLItem> _edgeList;
    std::unordered_map<uint32_t, uint32_t> _nodeMap;
    std::unordered_map<uint32_t, uint32_t> _revNodeMap;
};

void GraphBase::buildGraphFromFile(const std::string &fname)
{
    std::ifstream gFile;
    gFile.open(fname, std::ios::in);
    if (!gFile.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::string line;
    std::stringstream ss;

    while (getline(gFile, line))
    {
        uint from, to;
        std::string symb;
        uint idx = 0;

        ss.clear();
        ss << line;

        if (ss >> from)
        {
            if (_nodeMap.count(from) <= 0)
            {
                _nodeMap[from] = _numOfNodes;
                _revNodeMap[_numOfNodes] = from;
                _numOfNodes++;
            }
        }
        else
            continue;

        if (ss >> to)
        {
            if (_nodeMap.count(to) <= 0)
            {
                _nodeMap[to] = _numOfNodes;
                _revNodeMap[_numOfNodes] = to;
                _numOfNodes++;
            }
        }
        else
            continue;

        ss >> symb;
        if (symbolTable.find(symb) == symbolTable.end())
            continue;

        ss >> idx;

        Symbol symbEnum = symbolTable.at(symb);

        CFLItem newEdge(
                _nodeMap.at(from),
                _nodeMap.at(to),
                Label(
                        symbEnum,
                        idx
                )
        );

        _edgeList.push_back(newEdge);
    }
    gFile.close();
}


void GraphBase::dumpInputGraph(const std::string &fname)
{
    std::cout << "\nDump Graph to: " << fname << std::endl;
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    for (const auto &edge: _edgeList)
    {
        file << _revNodeMap[edge.src()] << '\t'
             << _revNodeMap[edge.dst()] << '\t';
        auto it = symbolNameTable.find(static_cast<Symbol>(edge.label().first));
        if (it != symbolNameTable.end())
            file << it->second;
        Symbol symb = static_cast<Symbol>(edge.label().first);
        //形如if (symb == f_i || symb == fbar_i)
        // <<VARIANT_COND_PLACEHOLDER>>
            file << '\t' << edge.label().second;
        file << std::endl;
    }
}

class CFLAdjList : public GraphBase
{
public:
    using TypedMap = std::unordered_map<Label, BitVector>;

    CFLAdjList* copy();

    /**
     * @param graph the graph to be written
     * @param graphFile the graph file name
     * @param grammar the grammar used to build the graph
     */
    void buildGraphFromFile(const std::string &graphFile) override;
    /**
     * @param graph the graph to be dumped
     * @param fname the output graph file name
     * @param grammar the grammar used in the graph
     */
    void dumpGraphToFile(const std::string &fname) override;

    class AdjListNode
    {
        friend class CFLAdjList;
        TypedMap succMap;
        TypedMap predMap;

    public:
        explicit AdjListNode() = default;

        const inline BitVector& getSuccessors(const Label& lbl)
        { return succMap[lbl]; }

        const inline BitVector& getPredecessors(const Label& lbl)
        { return predMap[lbl]; }
    };

    using AdjList = std::unordered_map<NodeID, AdjListNode>;
    using const_iterator = AdjList::const_iterator;

public:
    inline const_iterator begin() const
    { return _adjList.begin(); }

    inline const_iterator end() const
    { return _adjList.end(); }

    void addNode(NodeID n)
    {
        _adjList.emplace(n, AdjListNode());
    }

    inline const TypedMap& getSuccessors(NodeID n)
    { return _adjList[n].succMap; }

    inline const TypedMap& getPredecessors(NodeID n)
    { return _adjList[n].predMap; }

    inline const BitVector& getSuccessors(NodeID n, Label lbl)
    { return _adjList[n].succMap[lbl]; }

    inline const BitVector& getPredecessors(NodeID n, Label lbl)
    { return _adjList[n].predMap[lbl]; }

    inline void addEdge(NodeID src, NodeID dst, Label lbl)
    {
        _adjList[src].succMap[lbl].set(dst);
        _adjList[dst].predMap[lbl].set(src);
    }

    /**
     * @param src the shared source
     * @param dstSet the set of destinations, preserving only the new destinations after this method
     * @param lbl the shared label
     */
    inline void addEdges(NodeID src, BitVector& dstSet, Label lbl)
    {
        if (_adjList[src].succMap[lbl] |= dstSet)
        {
            for (NodeID dst : dstSet)
                _adjList[dst].predMap[lbl].set(src);
        }
    }

    /**
     * @param srcSet the shared sources, preserving only the new sources after this method
     * @param dst the set of shared destination,
     * @param lbl the shared label
    */
    inline void addEdges(BitVector& srcSet, NodeID dst, Label lbl)
    {
        if (_adjList[dst].predMap[lbl] |= srcSet)
        {
            for (NodeID src : srcSet)
                _adjList[src].succMap[lbl].set(dst);
        }
    }

    /**
     * Check and add single edge, return true if a new edge is added.
     */
    inline bool checkAndAddEdge(NodeID src, NodeID dst, Label lbl)
    {
        _adjList[src].succMap[lbl].test_and_set(dst);
        return _adjList[dst].predMap[lbl].test_and_set(src);
    }

    /**
     * @param src the shared source
     * @param dstSet a set of destinations
     * @param lbl the shared label
     * @return dsts of src -lbl-> dst that is not in the graph
     */
    inline BitVector checkAndAddEdges(NodeID src, const BitVector& dstSet, Label lbl)
    {
        BitVector newDsts;
        if (_adjList[src].succMap[lbl] |= dstSet)
        {
            for (const NodeID dst : dstSet)
                if (_adjList[dst].predMap[lbl].test_and_set(src))
                    newDsts.set(dst);
        }
        return newDsts;
    }

    /**
     * @param srcSet a set of sources
     * @param dst the shared destination,
     * @param lbl the shared label
     * @return srcs of src -lbl-> dst that is not in the graph
     */
    inline BitVector checkAndAddEdges(const BitVector& srcSet, NodeID dst, Label lbl)
    {
        BitVector newSrcs;
        if (_adjList[dst].predMap[lbl] |= srcSet)
        {
            for (const NodeID src : srcSet)
                if (_adjList[src].succMap[lbl].test_and_set(dst))
                    newSrcs.set(src);
        }
        return newSrcs;
    }

    inline bool hasEdge(NodeID src, NodeID dst, Label lbl)
    {
        auto iter1 = _adjList.find(src);
        if (iter1 == _adjList.end())
            return false;

        auto iter2 = iter1->second.succMap.find(lbl);
        if (iter2 == iter1->second.succMap.end())
            return false;

        return iter2->second.test(dst);
    }

    inline bool removeEdge(NodeID src, NodeID dst, Label lbl)
    {
        if (!hasEdge(src, dst, lbl))
            return false;
        _adjList[src].succMap[lbl].reset(dst);
        _adjList[dst].predMap[lbl].reset(src);
        return true;
    }

    uint32_t numOfNodes() override
    { return _adjList.size(); }

    uint64_t numOfEdges() override
    {
        uint64_t retval = 0;
        for (auto& node : _adjList)
            for (auto& succs : node.second.succMap)
                retval += succs.second.count();
        return retval;
    }

    uint64_t numOfEdges(CFGSymb s) override
    {
        uint32_t retval = 0;
        for (auto& node : _adjList)
            for (auto& succs : node.second.succMap)
                if (succs.first.first == s)
                    retval += succs.second.count();
        return retval;
    }

private:
    inline AdjListNode getNode(NodeID n)
    {
        return _adjList[n];
    }

    inline bool hasNode(NodeID n) const
    { return _adjList.find(n) != _adjList.end(); }

private:
    AdjList _adjList;
};

struct TemporalVector
{
    uint32_t OLD_END = 0;
    uint32_t NEW_END = 0;
    std::vector<uint32_t> succVec;
};


class TemporalListFwd : public GraphBase
{
    using EdgeList = std::vector<std::unordered_map<Label, TemporalVector>>;
    using EdgeSet = std::vector<std::unordered_map<Label, BitVector>>;

public:

    void buildGraphFromFile(const std::string &graphFile) override;

    void dumpGraphToFile(const std::string &fname) override;

    bool addEdge(uint32_t src, uint32_t dst, Label lbl);

    uint32_t numOfNodes() override
    { return _outEdgeList.size(); }

    uint64_t numOfEdges() override;
    uint64_t numOfEdges(CFGSymb s) override;

    EdgeList &outEdgeList()
    { return _outEdgeList; }

    EdgeSet &hashEdgeSet()
    { return _outEdgeSet; }

    std::unordered_map<Label, TemporalVector> &getSuccessors(NodeID n)
    { return _outEdgeList[n]; }

    TemporalVector &getSuccessors(NodeID n, Label l)
    { return _outEdgeList[n][l]; }

protected:
    EdgeList _outEdgeList;
    EdgeSet _outEdgeSet;
};

CFLAdjList* CFLAdjList::copy()
{
    auto retval = new CFLAdjList();
    retval->_adjList = this->_adjList;
    return retval;
}


void CFLAdjList::buildGraphFromFile(const std::string &graphFile)
{
    GraphBase::buildGraphFromFile(graphFile);

    for (auto &edge: _edgeList)
        addEdge(edge.src(), edge.dst(), edge.label());
}


void CFLAdjList::dumpGraphToFile(const std::string &fname)
{
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::map<NodeID, std::map<NodeID, std::set<Label>>> edgeSet; 

    for (auto &node: *this)
    {
        NodeID src = node.first;
        for (auto &lblSuccs: getSuccessors(src))
        {
            for (auto dst: lblSuccs.second)
                edgeSet[src][dst].insert(lblSuccs.first);
        }
    }

    for (auto &iter1: edgeSet)
    {
        for (auto &iter2: iter1.second)
        {
            for (auto iter3: iter2.second)
            {
                // std::string lbl = grammar.getSymbName(iter3.first);
                Symbol symb = static_cast<Symbol>(iter3.first);  
                std::string lbl = symbolNameTable.contains(symb) ? symbolNameTable.at(symb) : "???";
                file << iter1.first << '\t' << iter2.first << '\t' << lbl << '\t' << iter3.second << std::endl;
            }
        }
    }

    file.close();
}


bool TemporalListFwd::addEdge(uint32_t src, uint32_t dst, Label lbl)
{
    if (!_outEdgeSet[src][lbl].test(dst))
    {
        _outEdgeSet[src][lbl].set(dst);
        _outEdgeList[src][lbl].succVec.push_back(dst);
        return true;
    }
    return false;
}


uint64_t TemporalListFwd::numOfEdges()
{
    uint64_t retval = 0;
    for (const auto &nodeItr : _outEdgeList)
    {
        for (const auto &typeItr : nodeItr)
        {
            retval += typeItr.second.succVec.size();
        }
    }
    return retval;
}


uint64_t TemporalListFwd::numOfEdges(CFGSymb s)
{
    uint64_t retval = 0;
    for (const auto &nodeItr : _outEdgeList)
    {
        for (const auto &typeItr : nodeItr)
        {
            if (typeItr.first.first == s)
                retval += typeItr.second.succVec.size();
        }
    }
    return retval;
}


void TemporalListFwd::buildGraphFromFile(const std::string &graphFile)
{
    GraphBase::buildGraphFromFile(graphFile);

    _outEdgeList.assign(_numOfNodes, std::unordered_map<Label, TemporalVector>());
    _outEdgeSet.assign(_numOfNodes, std::unordered_map<Label, BitVector>());

    for (auto &edge : _edgeList)
    {
        addEdge(edge.src(), edge.dst(), edge.label());
        _outEdgeList[edge.src()][edge.label()].NEW_END++;
    }
}


void TemporalListFwd::dumpGraphToFile(const std::string &fname)
{
    std::ofstream file;
    file.open(fname, std::ios::out);
    if (!file.is_open())
    {
        errmsg() << "error opening " << fname << std::endl;
        exit(0);
    }

    std::map<NodeID, std::map<NodeID, std::set<Label>>> edgeSet; \
    for (uint32_t src = 0; src < _numOfNodes; src++)
    {
        for (auto &lblSuccs : _outEdgeList[src])
        {
            for (auto dst : lblSuccs.second.succVec)
                edgeSet[src][dst].insert(lblSuccs.first);
        }
    }
    for (auto &iter1 : edgeSet)
    {
        for (auto &iter2 : iter1.second)
        {
            for (auto iter3 : iter2.second)
            {
                Symbol symb = static_cast<Symbol>(iter3.first);  
                std::string lbl = symbolNameTable.contains(symb) ? symbolNameTable.at(symb) : "???";
                file << iter1.first << '\t' << iter2.first << '\t' << lbl << '\t' << iter3.second << std::endl;
            }
        }
    }

    file.close();
}


class Options
{
public:
    Options() = delete; 
    static const OptionAssignTy<bool> HelpInfo;
    static const OptionAssignTy<uint32_t> TimeLimit;
    static const OptionAssignTy<bool> SolveCFLR;
    static const OptionAssignTy<std::string> OutputGraphName;
    static const OptionAssignTy<bool> PerformStats;
    static OptionAssignTy<bool> OptSolver;
    static OptionAssignTy<bool> RecordPropEdges;
    static const OptionAssignTy<bool> ECGSCC;
    static const OptionAssignTy<uint32_t> NumOfThreads;
};

class CFLReachability;
class CFLRStats
{
protected:
    using IntStatMap = std::map<std::string, uint64_t>;
    using FloatStatMap = std::map<std::string, double>;
public:
    double timeOfProcess;
    std::map<NodeID, BitVector> sEdgeSet;
public:
    explicit CFLRStats(CFLReachability* p) :
            cflr(p),
            numOfStats(0),
            timeOfProcess(0)
    {
        getCurMemUsage(initVmrss, initVmsize, initVmpeak);
    }
    ~CFLRStats() = default;
    void performStats(const std::string& statsName = "");
protected:
    void printStats(const std::string& statsName = "");
    void graphStat();
    void resetData();
private:
    CFLReachability* cflr;
    uint32_t initVmrss;
    uint32_t initVmsize;
    uint32_t initVmpeak;
    uint32_t numOfStats;
    IntStatMap numStatMap;
    FloatStatMap timeStatMap;
};

class Timer
{
public:
    Timer() : _completedTask(false)
    {};
    static double getClk()
    { return (double) clock() / CLOCKS_PER_SEC; }
    template<typename T>
    static void timedTask(uint32_t timeLimit, T* task)
    {
        Timer timer;
        std::thread counter([&timer, timeLimit]() { timer.countdown(timeLimit); });
        (*task)();
        timer.taskCompleted();
        counter.join();
    }
private:
    void countdown(uint32_t t)
    {
        double start = getClk();
        while (getClk() - start < t)
        {
            if (_completedTask)
                return;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        wrnmsg() << "Exceed time limit (" << t << " seconds)! Program terminates..." << std::endl;
        exit(1);
    }
    void taskCompleted()
    {
        _completedTask = true;
    }
    std::atomic<bool> _completedTask;
};

// <<BEGIN_B_BLOCK>>
class ECG
{
public:
    enum ECGBuildTy
    {
        Static,     
        Dynamic     
    };
    struct ECGNode
    {
        NodeID id;
        std::unordered_set<ECGNode*> successors;
        std::unordered_set<ECGNode*> predecessors;
        explicit ECGNode(NodeID i) : id(i)
        {}
    };
    using ECGEdge = std::pair<ECGNode*, ECGNode*>;   
    struct VisitedStack
    {
        std::stack<ECGNode*> _stack;
        std::unordered_set<ECGNode*> _set;
        VisitedStack() = default;
        inline ECGNode* top()
        { return _stack.top(); }
        inline void push(ECGNode* n)
        {
            _set.insert(n);
            _stack.push(n);
        }
        inline void pop()
        {
            _set.erase(_stack.top());
            _stack.pop();
        }
        inline bool hasElement(ECGNode* n)
        { return _set.find(n) != _set.end(); }
    };
    uint32_t checks;
protected:
    std::unordered_map<NodeID, NodeID> nodeToRepMap;   
    std::unordered_map<NodeID, ECGNode*> idToNodeMap;   
    std::unordered_map<NodeID, BitVector> reachableMap;   
    std::unordered_map<NodeID, BitVector> newEdgeMap;
    VisitedStack* visited;
    ECGBuildTy buildTy;
public:
    explicit ECG(ECGBuildTy buildType = Static) :
            checks(0), visited(nullptr), buildTy(buildType)
    {
        assert((buildType >= Static && buildType <= Dynamic) && "Unknown ECG build type!");
    };
    inline void addNode(NodeID id)
    {
        idToNodeMap[id] = new ECGNode(id);
        setReachable(id, id);
    }
    inline NodeID repNodeID(NodeID id) const
    {
        auto it = nodeToRepMap.find(id);
        if (it == nodeToRepMap.end())
            return id;
        return it->second;
    }
    inline ECGNode* getNode(NodeID id)
    {
        auto it = idToNodeMap.find(id);
        if (buildTy != Static && it == idToNodeMap.end())
        {
            addNode(id);
            return idToNodeMap[id];
        }
        assert(it != idToNodeMap.end() && "Node not found!");
        return it->second;
    }
    inline bool hasEdge(NodeID src, NodeID dst)
    {
        ECGNode* srcNode = getNode(src);
        return srcNode->successors.find(getNode(dst)) != srcNode->successors.end();
    }
    inline void addEdge(NodeID src, NodeID dst)
    {
        ECGNode* srcNode = getNode(src);
        ECGNode* dstNode = getNode(dst);
        addEdge(srcNode, dstNode);
    }
    inline static void addEdge(ECGNode* src, ECGNode* dst)
    {
        src->successors.insert(dst);
        dst->predecessors.insert(src);
    }
    inline void removeEdge(NodeID src, NodeID dst)
    {
        ECGNode* vSrc = getNode(src);
        ECGNode* vDst = getNode(dst);
        removeEdge(vSrc, vDst);
    }
    inline static void removeEdge(ECGEdge edge)
    {
        ECGNode* vSrc = edge.first;
        ECGNode* vDst = edge.second;
        removeEdge(vSrc, vDst);
    }
    inline static void removeEdge(ECGNode* src, ECGNode* dst)
    {
        src->successors.erase(dst);
        dst->predecessors.erase(src);
    }
    inline bool isReachable(NodeID n, NodeID tgt)
    {
        checks++;
        return reachableMap[n].test(tgt);
    }
    inline void setReachable(NodeID n, NodeID tgt)
    { reachableMap[n].set(tgt); }
    inline void recordNewEdge(NodeID n, NodeID tgt)
    { newEdgeMap[n].set(tgt); }
    std::unordered_map<NodeID, BitVector>& insertForwardEdge(NodeID i, NodeID j) {
    newEdgeMap.clear();
    ECGNode* vi = getNode(i);
    ECGNode* vj = getNode(j);
    searchBackward(vi, vj);
    addEdge(vi, vj);
    return newEdgeMap;
}
    std::unordered_map<NodeID, BitVector>& insertBackEdge(NodeID i, NodeID j) {
    newEdgeMap.clear();
    ECGNode* vi = getNode(i);
    ECGNode* vj = getNode(j);
    searchBackwardInCycle(vi, vj);
    addEdge(vi, vj);
    if (Options::ECGSCC())
        simplifyCycle(vi);
    return newEdgeMap;
}
    void searchForward(ECGNode* vi, ECGNode* vj) {
    setReachable(vi->id, vj->id);
    recordNewEdge(vi->id, vj->id);
    for (auto succ : vj->successors)
    {
        if (!isReachable(vi->id, succ->id))
            searchForward(vi, succ);
    }
}
    void searchBackward(ECGNode* vi, ECGNode* vj) {
    std::stack<ECGEdge> edgesToRemove;
    for (auto succ : vi->successors)
    {
        if (isReachable(vj->id, succ->id) && vj->id != succ->id)
            edgesToRemove.emplace(vi, succ);
    }
    while (!edgesToRemove.empty())
    {
        auto edge = edgesToRemove.top();
        edgesToRemove.pop();
        removeEdge(edge);
    }
    searchForward(vi, vj);
    for (auto pred : vi->predecessors)
    {
        if (!isReachable(pred->id, vj->id))
            searchBackward(pred, vj);
    }
}
    void searchBackwardInCycle(ECGNode* vi, ECGNode* vj) {
    searchForward(vi, vj);
    for (auto pred : vi->predecessors)
    {
        if (!isReachable(pred->id, vj->id))
            searchBackwardInCycle(pred, vj);
    }
}   
    void simplifyCycle(ECGNode* vi) {
    delete visited;
    visited = new VisitedStack();
    stepInto(vi);
    if (visited->top() != vi)
        addEdge(visited->top(), vi);
}
    void stepInto(ECGNode* vi) {
    visited->push(vi);
    std::stack<ECGNode*> succsInCycle;
    for (auto vj : vi->successors)
        if (isReachable(vj->id, vi->id))
            succsInCycle.push(vj);
    while (!succsInCycle.empty())
    {
        ECGNode* vj = succsInCycle.top();
        succsInCycle.pop();
        if (visited->hasElement(vj))
            removeEdge(vi, vj);     
        else
        {
            if (visited->top() != vi)
            {
                removeEdge(vi, vj);
                addEdge(visited->top(), vj);
            }
            stepInto(vj);
        }
    }
}
    uint32_t countReachablePairs() {
    uint32_t retVal = 0;
    for (auto& iter : reachableMap)
    {
        retVal += iter.second.count();
    }
    return retVal;
}
    void countECGEdges() {
    uint32_t numOfEdges = 0;
    for (auto it : idToNodeMap)
    {
        numOfEdges += it.second->successors.size();
    }
    std::cout << "#ECGEdge" << "\t" << numOfEdges << std::endl;
}
};
// <<END_B_BLOCK>>

template<typename NodeTy>
class GeneralEdge
{
public:
    using EdgeAttribute = uint64_t;
private:
    NodeTy* _src;        
    NodeTy* _dst;        
    Label _lbl;             
    EdgeAttribute _attr;    
public:
    GeneralEdge(NodeTy* src, NodeTy* dst, Label lbl, EdgeAttribute attribute = 0)
            : _src(src), _dst(dst), _lbl(std::move(lbl)), _attr(attribute)
    {}
    virtual ~GeneralEdge() = default;
    inline NodeID getSrcID() const
    {
        return _src->id();
    }
    inline NodeID getDstID() const
    {
        return _dst->id();
    }
    inline Label getLabel() const
    {
        return _lbl;
    }
    inline EdgeAttribute getAttribute() const
    {
        return _attr;
    }
    NodeTy* getSrcNode() const
    {
        return _src;
    }
    NodeTy* getDstNode() const
    {
        return _dst;
    }
    inline bool operator<(const GeneralEdge<NodeTy>& rhs)
    {
        assert((this && rhs) && "GeneralEdge: is a nullptr!");
        if (_src->id() < rhs._src->id())
            return true;
        if (_dst->id() < rhs._dst->id())
            return true;
        return _lbl < rhs._lbl;
    }
    inline bool operator==(const GeneralEdge<NodeTy>& rhs)
    {
        return _src->id() == rhs._src->id() && _dst->id() == rhs._dst->id() && _lbl == rhs._lbl;
    }
    struct Hash
    {
        uint64_t operator()(const GeneralEdge<NodeTy>* t)
        {
            return (uint64_t) t->_src->id() << 32 | (uint64_t) t->_dst->id();
        }
    };
    struct Equal
    {
        bool operator()(const GeneralEdge<NodeTy>* lhs, const GeneralEdge<NodeTy>* rhs) const
        {
            assert((lhs && rhs) && "GeneralEdge: is a nullptr!");
            return *lhs == *rhs;
        }
    };
};
class GeneralNode
{
public:
    using EdgeTy = GeneralEdge<GeneralNode>;
    using EdgeSetTy = std::unordered_set<EdgeTy*, typename EdgeTy::Hash, typename EdgeTy::Equal>;
private:
    NodeID _id;
    EdgeSetTy _inEdges;
    EdgeSetTy _outEdges;
public:
    explicit GeneralNode(NodeID id) : _id(id)
    {}
    inline NodeID id() const
    {
        return _id;
    }
    inline const EdgeSetTy& getInEdges() const
    {
        return _inEdges;
    }
    inline const EdgeSetTy& getOutEdges() const
    {
        return _outEdges;
    }
    inline bool hasIncomingEdge() const
    {
        return _inEdges.empty();
    }
    inline bool hasOutgoingEdge() const
    {
        return _outEdges.empty();
    }
};

class StdCFLR;
class SolverBase
{
public:
    virtual uint64_t getNumOfChecks() = 0;
    virtual uint32_t getNumOfIterations() = 0;
    virtual void solve() = 0;
};
class CFLReachability
{
public:
    CFLReachability(const std::string& graph);
    ~CFLReachability();
    GraphBase *graph()
    { return _graph; }
    SolverBase *solver()
    { return _solver; }
    static std::string getGraphName(const std::vector<std::string>& inFiles);
    void run();
    void operator()()
    { analyze(); }
protected:
    void analyze();
    void initialize();
    void preProcess();
    void solve();
    void finalize();
public:
    CFLRStats* stats;   
private:
    std::string _graphName;
    GraphBase *_graph;
    SolverBase *_solver;
};

// <<BEGIN_D_BLOCK>>
class SpanForward : public SolverBase
{
public:
    SpanForward(TemporalListFwd *graph) :
            _graph(graph)
    {}

    uint64_t getNumOfChecks() override
    { return numOfChecks; }

    uint32_t getNumOfIterations() override
    { return numOfIterations; }

    void solve() override{
    initSolver();
    do
    {
        numOfIterations++;
        runSingleIteration();
    } while (reanalyze);
}

protected:
    void initSolver(){

    //形如const std::vector<Symbol> emptyRuleSymbols = { V };
    // <<EMPTY_RULE_PLACEHOLDER_1>>

    for (uint32_t nID = 0; nID < _graph->numOfNodes(); nID++)
    {
        for (auto lhs : emptyRuleSymbols)
            _graph->addEdge(nID, nID, Label(lhs, 0));
    }

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
            typeItr.second.NEW_END = typeItr.second.succVec.size();
    }
}
    virtual void runSingleIteration(){
    reanalyze = false;

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        std::unordered_map<Label, std::vector<NodeID>> edgesToAdd;
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            Label llbl = typeItr.first;
            uint32_t old_start_src = 0;
            uint32_t old_end_src = typeItr.second.OLD_END;
            for (uint32_t i = old_start_src; i < old_end_src; i++)
            {
                NodeID oldDst = typeItr.second.succVec[i];

                for (auto &typeItr2 : _graph->getSuccessors(oldDst))
                {
                    uint32_t new_start = typeItr2.second.OLD_END;
                    uint32_t new_end = typeItr2.second.NEW_END;

                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = new_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }

            uint32_t new_start_src = typeItr.second.OLD_END;
            uint32_t new_end_src = typeItr.second.NEW_END;
            for (uint32_t i = new_start_src; i < new_end_src; i++)
            {
                NodeID newDst = typeItr.second.succVec[i];
                for (Label newLbl : unarySumm(llbl))
                    edgesToAdd[newLbl].push_back(newDst);

                for (auto &typeItr2 : _graph->getSuccessors(newDst))
                {
                    uint32_t old_start = 0;
                    uint32_t new_end = typeItr2.second.NEW_END;
                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = old_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }
        }

        for (auto &typeIt : edgesToAdd)
        {
            for (auto dst : typeIt.second)
                _graph->addEdge(src, dst, typeIt.first);
        }
    }

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            typeItr.second.OLD_END = typeItr.second.NEW_END;
            typeItr.second.NEW_END = typeItr.second.succVec.size();
            if (typeItr.second.OLD_END != typeItr.second.NEW_END)
                reanalyze = true;
        }
    }
}

    // <<UNARY_PLACEHOLDER_2>>
    // <<BINARY_PLACEHOLDER_2>>
 
    uint32_t numOfIterations = 0;
    uint32_t numOfChecks = 0;
    bool reanalyze = false;

    TemporalListFwd *_graph;
};
// <<END_D_BLOCK>>

// <<BEGIN_E_BLOCK>>
class SpanForward : public SolverBase
{
public:
    SpanForward(TemporalListFwd *graph) :
            _graph(graph)
    {}

    uint64_t getNumOfChecks() override
    { return numOfChecks; }

    uint32_t getNumOfIterations() override
    { return numOfIterations; }

    void solve() override{
    initSolver();
    do
    {
        numOfIterations++;
        runSingleIteration();
    } while (reanalyze);
}

protected:
    void initSolver(){

    //形如const std::vector<Symbol> emptyRuleSymbols = { V };
    // <<EMPTY_RULE_PLACEHOLDER_2>>

    for (uint32_t nID = 0; nID < _graph->numOfNodes(); nID++)
    {
        for (auto lhs : emptyRuleSymbols)
            _graph->addEdge(nID, nID, Label(lhs, 0));
    }

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
            typeItr.second.NEW_END = typeItr.second.succVec.size();
    }
}
    virtual void runSingleIteration(){
    reanalyze = false;

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        std::unordered_map<Label, std::vector<NodeID>> edgesToAdd;
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            Label llbl = typeItr.first;
            uint32_t old_start_src = 0;
            uint32_t old_end_src = typeItr.second.OLD_END;
            for (uint32_t i = old_start_src; i < old_end_src; i++)
            {
                NodeID oldDst = typeItr.second.succVec[i];

                for (auto &typeItr2 : _graph->getSuccessors(oldDst))
                {
                    uint32_t new_start = typeItr2.second.OLD_END;
                    uint32_t new_end = typeItr2.second.NEW_END;

                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = new_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }

            uint32_t new_start_src = typeItr.second.OLD_END;
            uint32_t new_end_src = typeItr.second.NEW_END;
            for (uint32_t i = new_start_src; i < new_end_src; i++)
            {
                NodeID newDst = typeItr.second.succVec[i];
                for (Label newLbl : unarySumm(llbl))
                    edgesToAdd[newLbl].push_back(newDst);

                for (auto &typeItr2 : _graph->getSuccessors(newDst))
                {
                    uint32_t old_start = 0;
                    uint32_t new_end = typeItr2.second.NEW_END;
                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                        for (uint32_t j = old_start; j < new_end; j++)
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                }
            }
        }

        for (auto &typeIt : edgesToAdd)
        {
            for (auto dst : typeIt.second)
                _graph->addEdge(src, dst, typeIt.first);
        }
    }

    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            typeItr.second.OLD_END = typeItr.second.NEW_END;
            typeItr.second.NEW_END = typeItr.second.succVec.size();
            if (typeItr.second.OLD_END != typeItr.second.NEW_END)
                reanalyze = true;
        }
    }
}

    // <<UNARY_PLACEHOLDER_2>>
    // <<BINARY_PLACEHOLDER_2>>
 
    uint32_t numOfIterations = 0;
    uint32_t numOfChecks = 0;
    bool reanalyze = false;

    TemporalListFwd *_graph;
};
class SpanForwardParallel : public SpanForward
{
public:
    SpanForwardParallel(TemporalListFwd *graph) :
            SpanForward(graph)
    {}

protected:
    void runSingleIteration() override{
    reanalyze = false;

#pragma omp parallel for default(none) reduction(+:numOfChecks) schedule(static, 512) num_threads(Options::NumOfThreads())
    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        std::unordered_map<Label, std::vector<NodeID>> edgesToAdd;
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            Label llbl = typeItr.first;

            uint32_t old_start_src = 0;
            uint32_t old_end_src = typeItr.second.OLD_END;
            for (uint32_t i = old_start_src; i < old_end_src; i++)
            {
                NodeID oldDst = typeItr.second.succVec[i];

                for (auto &typeItr2 : _graph->getSuccessors(oldDst))
                {
                    uint32_t new_start = typeItr2.second.OLD_END;
                    uint32_t new_end = typeItr2.second.NEW_END;

                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                    {
                        numOfChecks += new_end - new_start;
                        for (uint32_t j = new_start; j < new_end; j++)
                        {
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                        }
                    }
                }
            }


            uint32_t new_start_src = typeItr.second.OLD_END;
            uint32_t new_end_src = typeItr.second.NEW_END;
            for (uint32_t i = new_start_src; i < new_end_src; i++)
            {
                NodeID newDst = typeItr.second.succVec[i];
                for (Label newLbl : unarySumm(llbl))
                {
                    numOfChecks++;
                    edgesToAdd[newLbl].push_back(newDst);
                }

                for (auto &typeItr2 : _graph->getSuccessors(newDst))
                {
                    uint32_t old_start = 0;
                    uint32_t new_end = typeItr2.second.NEW_END;
                    for (Label newlbl : binarySumm(llbl, typeItr2.first))
                    {
                        numOfChecks += new_end - old_start;
                        for (uint32_t j = old_start; j < new_end; j++)
                        {
                            edgesToAdd[newlbl].push_back(typeItr2.second.succVec[j]);
                        }
                    }
                }
            }
        }


        for (auto &typeIt : edgesToAdd)
        {
            for (auto dst : typeIt.second)
                _graph->addEdge(src, dst, typeIt.first);
        }
    }


#pragma omp parallel for default(none) schedule(static, 512) num_threads(Options::NumOfThreads())
    for (uint32_t src = 0; src < _graph->numOfNodes(); src++)
    {
        for (auto &typeItr : _graph->getSuccessors(src))
        {
            typeItr.second.OLD_END = typeItr.second.NEW_END;
            typeItr.second.NEW_END = typeItr.second.succVec.size();
            if (typeItr.second.OLD_END != typeItr.second.NEW_END)
                reanalyze = true;
        }
    }
}
};
// <<END_E_BLOCK>>


class StdCFLR : public SolverBase
{
public: StdCFLR(CFLAdjList* graph)  : _graph(graph), _secGraph(nullptr), reanalyze(false), checks(0)
{
    assert(graph && "Uninitialized graph in CFL-reachability solver!");
    if (Options::OptSolver() && Options::RecordPropEdges())
    {
        _secGraph = new CFLAdjList();
    }
}
    ~StdCFLR()
    { delete _secGraph; }
    virtual CFLAdjList* graph()
    { return _graph; }
    CFLAdjList* secGraph() {
    if (Options::OptSolver() && Options::RecordPropEdges())
        return _secGraph;
    return nullptr;
}
    void solve() override{
    initSolver();
    do
    {
        reanalyze = false;
        while (!isWorklistEmpty())
        {
            CFLItem item = popFromWorklist();
            processCFLItem(item);
        }
    } while (reanalyze);
    // return getNumOfChecks();
}
    virtual uint64_t getNumOfChecks() override
    { return checks; }
    uint32_t getNumOfIterations() override
    { return 1; }
protected:
    virtual void processCFLItem(CFLItem item) {
    for (Label newTy : unarySumm(item.label()))
        if (checkAndAddEdge(item.src(), item.dst(), newTy))
            pushIntoWorklist(item.src(), item.dst(), newTy);
    for (auto& lblSuccs : graph()->getSuccessors(item.dst()))
        propForward(item.src(), lblSuccs.second, binarySumm(item.label(), lblSuccs.first));
    for (auto& lblPreds : graph()->getPredecessors(item.src()))
        propBackward(lblPreds.second, item.dst(), binarySumm(lblPreds.first, item.label()));

    // <<BEGIN_C_BLOCK>>
    verticalProp(item);
    // <<END_C_BLOCK>>
}
    virtual inline CFLItem popFromWorklist()
    { return worklist.pop(); }
    inline bool pushIntoWorklist(CFLItem item)
    { return worklist.push(item); }
    inline bool pushIntoWorklist(NodeID src, NodeID dst, Label ty)
    { return pushIntoWorklist(CFLItem(src, dst, ty)); }
    virtual inline bool isWorklistEmpty()
    { return worklist.empty(); }
    virtual void initSolver() {
    for (auto node : *graph())
    {
        NodeID nodeId = node.first;
        for (auto& lblSuccs : graph()->getSuccessors(nodeId))
        {
            for (NodeID succ : lblSuccs.second)
                pushIntoWorklist(nodeId, succ, lblSuccs.first);
        }
    }

    //形如const std::vector<Symbol> emptyRuleSymbols = { V };
    // <<EMPTY_RULE_PLACEHOLDER_3>>

    for (auto node : *graph())
    {
        NodeID nodeId = node.first;
        for (CFGSymb lhs : emptyRuleSymbols)
        {
            graph()->addEdge(nodeId, nodeId, Label(lhs, 0));
            pushIntoWorklist(nodeId, nodeId, Label(lhs, 0));
        }
    }
}
    virtual void propForward(NodeID src, const BitVector& dsts, const std::unordered_set<Label>& lbls) {
    for (Label lbl : lbls)
    {
        for (NodeID newDst : checkAndAddEdges(src, dsts, lbl))
            pushIntoWorklist(src, newDst, lbl);
    }
}
    virtual void propBackward(const BitVector& srcs, NodeID dst, const std::unordered_set<Label>& lbls) {
    for (auto lbl : lbls)
    {
        for (NodeID newSrc : checkAndAddEdges(srcs, dst, lbl))
            pushIntoWorklist(newSrc, dst, lbl);
    }
}

// <<BEGIN_C_BLOCK>>
//形如std::unordered_set<CFGSymb> Terminals={ };
// <<TERMINALS_PLACEHOLDER>>
//形如const std::map<CFGSymb, std::map<std::pair<CFGSymb, CFGSymb>, std::set<CFGSymb>>>& parenthesesMap ={ }
// <<PARENTHESES_PLACEHOLDER>>
    virtual void verticalProp(CFLItem item) {
    if (Terminals.count(item.label().first))
        return;

    auto it = parenthesesMap.find(item.label().first);
    if (it == parenthesesMap.end())
    return;

    for (const auto& rules : it->second)
    {
        auto predSymb = rules.first.first;
        auto succSymb = rules.first.second;
        for (auto& preds : graph()->getPredecessors(item.src()))
        {
            if (preds.first.first == predSymb)
                for (auto succ : graph()->getSuccessors(item.dst(), Label(succSymb, preds.first.second)))
                    for (auto tgtSymb : rules.second)
                    {
                        for (auto newSrc : checkAndAddEdges(preds.second, succ, Label(tgtSymb, 0)))
                            pushIntoWorklist(newSrc, succ, Label(tgtSymb, 0));
                    }
        }
    }
}
// <<END_C_BLOCK>>

    //形如std::unordered_set<CFGSymb> propagateSymbols={FV_i, M, DV};
    // <<PROPAGATE_PLACEHOLDER>>

    virtual bool checkAndAddEdge(NodeID srcId, NodeID dstId, Label lbl) {
    if (!lbl.first) return false;
    checks++;
    if (Options::OptSolver() && propagateSymbols.count(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdge(srcId, dstId, lbl);
        else
            return true;
    }
    return graph()->checkAndAddEdge(srcId, dstId, lbl);
}
    virtual BitVector checkAndAddEdges(const BitVector& srcData, NodeID dstId, Label lbl) {
    if (!lbl.first) return {};
    checks += srcData.count();
    if (Options::OptSolver() && propagateSymbols.count(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdges(srcData, dstId, lbl);
        else
            return srcData;
    }
    return graph()->checkAndAddEdges(srcData, dstId, lbl);
}
    virtual BitVector checkAndAddEdges(NodeID srcId, const BitVector& dstData, Label lbl) {
    if (!lbl.first) return {};
    checks += dstData.count();
    if (Options::OptSolver() && propagateSymbols.count(lbl.first))
    {
        if (Options::RecordPropEdges())
            return _secGraph->checkAndAddEdges(srcId, dstData, lbl);
        else
            return dstData;
    }
    return graph()->checkAndAddEdges(srcId, dstData, lbl);
}
// <<UNARY_PLACEHOLDER>>
// <<BINARY_PLACEHOLDER>>

protected:
    FIFOWorkList<CFLItem> worklist;                         
    CFLAdjList* _graph;                 
    CFLAdjList* _secGraph;              
    bool reanalyze;                    
    uint64_t checks;                    
};

// <<BEGIN_B_BLOCK>>
class PocrCFLR : public StdCFLR
{
public:
    using ECGNode = ECG::ECGNode;
    using ECGMap = std::unordered_map<Label, ECG*>;
    PocrCFLR(CFLAdjList* graph) :
            StdCFLR(graph)
    {}
protected:
    enum ItemAttr
    {
        Primary = 0,
        Secondary
    };
    void processCFLItem(CFLItem item) {

    //形如static const std::unordered_set<CFGSymb> tranSymbs = {};
    // <<TRAN_SYMBS_PLACEHOLDER>>

    if (tranSymbs.count(item.label().first) && isPrimary(item))
    {
        procPrimaryItem(item);
        return;
    }
    for (Label newTy : unarySumm(item.label()))
        if (checkAndAddEdge(item.src(), item.dst(), newTy))
            pushIntoWorklist(item.src(), item.dst(), newTy, Primary);
    for (auto& lblSuccs : graph()->getSuccessors(item.dst()))
    {
        auto newLbls = binarySumm(item.label(), lblSuccs.first);
        if (newLbls.count(item.label()) && tranSymbs.count(item.label().first))
        {
            ECGNode* dst = getECG(lblSuccs.first)->getNode(item.dst());
            checkSuccs(item.label(), item.src(), dst);
            newLbls.erase(item.label());
        }
        propForward(item.src(), lblSuccs.second, newLbls);
    }
    for (auto& lblPreds : graph()->getPredecessors(item.src()))
    {
        auto newLbls = binarySumm(lblPreds.first, item.label());
        if (newLbls.count(item.label()) && tranSymbs.count(item.label().first))
        {
            ECGNode* src = getECG(lblPreds.first)->getNode(item.src());
            checkPreds(item.label(), src, item.dst());
            newLbls.erase(item.label());
        }
        propBackward(lblPreds.second, item.dst(), newLbls);
    }

    // <<BEGIN_C_BLOCK>>
    verticalProp(item);
    // <<END_C_BLOCK>>

}
    std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2) {
    auto retval = StdCFLR::binarySumm(lbl1, lbl2);
    if (lbl1 == lbl2)
        retval.erase(lbl1);
    return retval;
}
    void procPrimaryItem(CFLItem item) {
    auto lbl = item.label();
    NodeID src = item.src();
    NodeID dst = item.dst();
    if (getECG(lbl)->isReachable(src, dst))
        return;
    std::unordered_map<NodeID, BitVector>* newEdgeMapPtr;
    if (getECG(lbl)->isReachable(dst, src))    
        newEdgeMapPtr = &getECG(lbl)->insertBackEdge(src, dst);
    else
        newEdgeMapPtr = &getECG(lbl)->insertForwardEdge(src, dst);
    for (auto& it : *newEdgeMapPtr)
    {
        graph()->addEdges(it.first, it.second, item.label());
        for (auto newDst : it.second)
            pushIntoWorklist(it.first, newDst, item.label(), Secondary);
    }
}
    void checkPreds(Label newLbl, ECGNode* src, NodeID dst) {
    for (auto& pred : src->predecessors)
        if (checkAndAddEdge(pred->id, dst, newLbl))
        {
            pushIntoWorklist(pred->id, dst, newLbl, Primary);
            checkPreds(newLbl, pred, dst);
        }
}
    void checkSuccs(Label newLbl, NodeID src, ECGNode* dst) {
    for (auto& succ : dst->successors)
        if (checkAndAddEdge(src, succ->id, newLbl))
        {
            pushIntoWorklist(src, succ->id, newLbl, Primary);
            checkSuccs(newLbl, src, succ);
        }
}
    ECG* getECG(Label lbl) {
    auto iter = ecgs.find(lbl);
    if (iter == ecgs.end())
    {
        ecgs[lbl] = new ECG(ECG::Static);
        for (auto node : *graph())
            ecgs[lbl]->addNode(node.first);
    }
    return ecgs[lbl];
}
    inline bool pushIntoWorklist(NodeID src, NodeID dst, Label ty, ItemAttr attr)
    { return StdCFLR::pushIntoWorklist(CFLItem(src, dst, ty, attr)); }
    static bool isPrimary(CFLItem& item)
    { return item.attr() == Primary; }
protected:
    ECGMap ecgs;
};
// <<END_B_BLOCK>>

CFLReachability::CFLReachability(const std::string& graph) :
        stats(nullptr),
        _graph(nullptr),
        _solver(nullptr)
{
    stats = new CFLRStats(this);
    assert(split(graph, '.').back() == "dig" && "not a valid graph file!");
    _graphName = graph;
}
CFLReachability::~CFLReachability()
{
    delete stats;
    delete _graph;
    delete _solver;
}
void CFLReachability::run()
{
    if (Options::TimeLimit())
        Timer::timedTask(Options::TimeLimit(), this);
    else
        analyze();
}
void CFLReachability::analyze()
{
    initialize();
    preProcess();
    solve();
    finalize();
}
void CFLReachability::initialize()
{
    double start = Timer::getClk();

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Initialization");
}

void CFLReachability::preProcess()
{
    double start = Timer::getClk();

    // <<BEGIN_A_BLOCK>>
    msg() << "\033[1mStandard solver selected.\033[0m" << std::endl;
    _graph = new CFLAdjList();
    auto adjList = dynamic_cast<CFLAdjList *>(_graph);
    adjList->buildGraphFromFile(_graphName);
    _solver = new StdCFLR(adjList);
    // <<END_A_BLOCK>>

    // <<BEGIN_B_BLOCK>>
    msg() << "\033[1mPOCR solver selected.\033[0m" << std::endl;
    _graph = new CFLAdjList();
    auto adjList = dynamic_cast<CFLAdjList *>(_graph);
    adjList->buildGraphFromFile(_graphName);
    _solver = new PocrCFLR(adjList);
    // <<END_B_BLOCK>>

    // <<BEGIN_D_BLOCK>>
    msg() << "\033[1mSpanForward solver selected.\033[0m" << std::endl;
    _graph = new TemporalListFwd();
    auto tmpList = dynamic_cast<TemporalListFwd *>(_graph);
    tmpList->buildGraphFromFile(_graphName);
    _solver = new SpanForward(tmpList);
    // <<END_D_BLOCK>>

    // <<BEGIN_E_BLOCK>>
    msg() << "\033[1mSpanForwardParallel solver selected.\033[0m" << std::endl;
    _graph = new TemporalListFwd();
    auto tmpList = dynamic_cast<TemporalListFwd *>(_graph);
    tmpList->buildGraphFromFile(_graphName);
    _solver = new SpanForwardParallel(tmpList);
    // <<END_E_BLOCK>>

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Preprocessing");
}

void CFLReachability::solve()
{
    if (!Options::SolveCFLR())
        return;
    double start = Timer::getClk();
    msg() << std::endl;

    // <<BEGIN_A_BLOCK>>
    msg() << "\033[1mRunning standard solver...\033[0m" << std::endl;
    // <<END_A_BLOCK>>

    // <<BEGIN_B_BLOCK>>
    msg() << "\033[1mRunning POCR solver...\033[0m" << std::endl;
    // <<END_B_BLOCK>>

    // <<BEGIN_D_BLOCK>>
    msg() << "\033[1mRunning SpanForward solver...\033[0m" << std::endl;
    // <<END_D_BLOCK>>

    // <<BEGIN_E_BLOCK>>
    msg() << "\033[1mRunning SpanForwardParallel solver...\033[0m" << std::endl;
    // <<END_E_BLOCK>>
    _solver->solve();

    

    stats->timeOfProcess = Timer::getClk() - start;
    if (Options::PerformStats())
        stats->performStats("Solving");
}

void CFLReachability::finalize()
{
    if (!Options::OutputGraphName().empty())
            _graph->dumpGraphToFile(Options::OutputGraphName());

    msg() << "\033[1mAnalysis complete!\033[0m" << std::endl;
}

std::string CFLReachability::getGraphName(const std::vector<std::string>& inFiles)
{

    std::string graph;
    for (auto& fname : inFiles)
    {
        std::string suffix = split(fname, '.').back();
        if (suffix == "dig")
        {
            if (graph.empty())
                graph = fname;
            else
            {
                errmsg() << "Multiple graph files (with a '.dig' extension) provided! Consider only one."
                         << std::endl;
                exit(1);
            }
        }
    }
    if (graph.empty())
    {
        errmsg() << "Graph file (with a '.dig' extension) not provided!" << std::endl;
        exit(1);
    }
    return graph;
}

std::vector<std::string> ArgumentProcessor::processArguments(int argc, char** argv)
{
    std::vector<std::string> inputFiles;
    std::string mod = argv[0];
    for (int i = 1; i < argc; ++i)
    {
        std::string arg(argv[i]);
        if (arg[0] != '-')
        {
            inputFiles.emplace_back(arg);
            continue;
        }
        arg = arg.substr(1);
        if (arg.empty()) continue;
        std::string optName;
        std::string optValue;
        std::string::size_type asgnPos = arg.find('=');
        if (asgnPos != std::string::npos)
        {
            optName = arg.substr(0, asgnPos);
            optValue = arg.substr(asgnPos + 1);
        }
        else
        {
            optName = arg;
        }
        parseOptions(mod, optName, optValue);
    }
    return inputFiles;
}
void ArgumentProcessor::parseOptions(const std::string& mod, const std::string& optName, const std::string& optValue)
{
    std::string helpStr = " Type \033[1m" + mod + " -help\033[0m for more information.";
    auto iter = Option::getOptionMap().find(optName);
    if (iter == Option::getOptionMap().end())
    {
        errmsg() << "Unknown option: \033[1m" << optName << "\033[0m!" << helpStr << std::endl;
        exit(1);
    }
    auto option = iter->second;
    if (option->isInitialized())
    {
        errmsg() << "Duplicate option: \033[1m" << optName << "\033!" << std::endl;
        exit(1);
    }
    if (option->getKind() == Option::AssignTy)
    {
        if (auto asgnOpt = dynamic_cast<OptionAssignTy<std::string>*>(option))
        {
            if (optValue.empty())
            {
                errmsg() << "The value of option \033[1m" << optName << "\033[0m should not be  empty!" << helpStr
                         << std::endl;
                exit(1);
            }
            asgnOpt->setValue(optValue);
            return;
        }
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
void ArgumentProcessor::printHelpInfo()
{
    msg() << "Usage: cflr <GRAPH> [OPTIONS]" << std::endl;
    int field_width = 25;
    for (auto& it : Option::getOptionMap())
    {
        auto opt = it.second;
        msg() << "   -" << std::setw(field_width) << std::left << opt->_name << opt->_description << std::endl;
    }
}

void CFLRStats::printStats(const std::string& statsName)
{
    std::string name = " " + statsName + " ";
    int line_width = 40;
    int left_padding = (line_width - name.size()) / 2;
    int right_padding = line_width - name.size() - left_padding;
    msg() << std::setw(line_width) << std::setfill('-') << "" << std::endl;
    msg() << std::setfill('#') << std::setw(left_padding) << "" << name
          << std::setw(right_padding) << "" << std::endl;
    msg() << std::setw(line_width) << std::setfill('-') << "" << std::setfill(' ') << std::endl;
    int field_width = 25;
    for (auto& item : numStatMap)
    {
        msg() << std::setw(field_width) << std::left << item.first << item.second << std::endl;
    }
    for (auto& item : timeStatMap)
    {
        msg() << std::setw(field_width) << std::left << item.first << item.second << std::endl;
    }
    msg().flush();
}
void CFLRStats::graphStat()
{
    uint32_t numOfNodes = cflr->graph()->numOfNodes();
    uint32_t numOfEdges = cflr->graph()->numOfEdges();
    uint32_t numofTgtEdges = 0;

    //形如std::vector<Symbol> targetSymbols = {V};
    // <<TARGET_PLACEHOLDER>>
    for (auto s : targetSymbols)
        numofTgtEdges += cflr->graph()->numOfEdges(s);

    std::map<uint32_t, uint64_t> edgeNumMap;
    //形如std::vector<Symbol> NonTerminalSymbols = {};
    // <<NONTERMINAL_PLACEHOLDER>>
    for (auto n : NonTerminalSymbols)
        edgeNumMap[n] = cflr->graph()->numOfEdges(n);

    numStatMap["#Nodes-" + std::to_string(numOfStats)] = numOfNodes;
    numStatMap["#Edges-" + std::to_string(numOfStats)] = numOfEdges;
    numStatMap["#TgtEdges-" + std::to_string(numOfStats)] = numofTgtEdges;
    
//     for (auto &typeIt : edgeNumMap)
// {
//     if (typeIt.second)
//         numStatMap["# " + cflr->grammar()->getSymbName(typeIt.first) + "-Edges-" +
//                    std::to_string(numOfStats)] = typeIt.second;
// }
// 这里还没改成不依赖语法的版本
}
void CFLRStats::performStats(const std::string &statsName)
{
    if (cflr->graph())
        graphStat();

    uint32_t vmrss, vmsize, vmpeak;
    getCurMemUsage(vmrss, vmsize, vmpeak);

    timeStatMap["Time/s-" + std::to_string(numOfStats)] = timeOfProcess;
    timeStatMap["VmPeak/MB-" + std::to_string(numOfStats)] = (double) (vmrss - initVmrss) / MEMORY_DIVISOR;

    if (cflr->solver())
        numStatMap["#Checks"] = cflr->solver()->getNumOfChecks();

    CFLRStats::printStats(statsName);
    resetData();
    numOfStats++;
}
void CFLRStats::resetData()
{
    numStatMap.clear();
    timeStatMap.clear();
    timeOfProcess = 0;
}

const OptionAssignTy<uint32_t> Options::TimeLimit(
        "time-limit",
        "Set the time limit (seconds) of the analysis, 0 for unlimited.  Usage: -time-limit=[unsigned integer].",
        24 * 3600
);
const OptionAssignTy<bool> Options::SolveCFLR(
        "solve",
        "Perform dynamic CFL-reachability solving.  Usage: -solve=[true|false].",
        true
);
const OptionAssignTy<bool> Options::PerformStats(
        "stats",
        "Print analysis statistics.  Usage: -stats=[true|false].",
        true
);
OptionAssignTy<bool> Options::OptSolver(
        "opt-solver",
        "Optimize online solver.  Usage: -opt-solver=[true|false].",
        false
);
OptionAssignTy<bool> Options::RecordPropEdges(
        "record-prop",
        "Record propagating edges.  Usage: -record-prop=[true|false].",
        false
);
const OptionAssignTy<std::string> Options::OutputGraphName(
        "dump-graph",
        "Dump graph into a file.  Usage: -dump-graph=[file name].",
        ""
);
const OptionAssignTy<bool> Options::ECGSCC(
        "ecgscc",
        "Activate cycle elimination in edge-critical graphs.  Usage: -ecgscc=[true|false]",
        false
);
const OptionAssignTy<bool> Options::HelpInfo(
        "help",
        "Print help information.",
        false
);
const OptionAssignTy<uint32_t> Options::NumOfThreads(
        "thread",
        "Set the number of threads for parallel solvers.  Usage: -thread=[unsigned integer].",
        1
);

std::string strip(std::string& str)
{
    std::string whiteSpace = " \n\r\t\f\v";
    size_t lPos = str.find_first_not_of(whiteSpace);
    size_t rPos = str.find_last_not_of(whiteSpace);
    if (lPos != std::string::npos && rPos != std::string::npos && rPos >= lPos)
        return str.substr(lPos, rPos + 1);
    return "";
}
std::vector<std::string> split(const std::string& str, char delimiter)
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
std::vector<std::string> Split(const std::string& str, char delimiter)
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
std::vector<std::string> Split(const std::string& str, const std::string& delimiters)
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
bool getCurMemUsage(uint32_t& vmrss_kb, uint32_t& vmsize_kb, uint32_t& vmpeak_kb)
{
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

int main(int argc, char* argv[])
{
    std::vector<std::string> InFiles = ArgumentProcessor::processArguments(argc, argv);
    if (Options::HelpInfo())
    {
        ArgumentProcessor::printHelpInfo();
        exit(1);
    }
    std::string fileName = CFLReachability::getGraphName(InFiles);
    auto cflr = new CFLReachability(fileName);
    cflr->run();
    return 0;
}