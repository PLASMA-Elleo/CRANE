/**
 * GeneralGraph.h
 * @author kisslune
 * @desc Generic graph type.
 */

#ifndef CREST_GENERALGRAPH_H
#define CREST_GENERALGRAPH_H

#include <utility>

#include "Util/Util.h"

namespace CREST
{

template<typename NodeTy>
class GeneralEdge
{
public:
    using EdgeAttribute = uint64_t;

private:
    NodeTy* _src;        // source node
    NodeTy* _dst;        // destination node
    Label _lbl;             // edge label
    EdgeAttribute _attr;    // edge attribute

public:
    /// Constructor
    GeneralEdge(NodeTy* src, NodeTy* dst, Label lbl, EdgeAttribute attribute = 0)
            : _src(src), _dst(dst), _lbl(std::move(lbl)), _attr(attribute)
    {}

    /// Destructor
    virtual ~GeneralEdge() = default;

    ///  get methods of the components
    //@{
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
    //@}

    /// Operators for comparing pointers, used in set and map
    //@{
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
    //@}
};


//template<typename EdgeTy>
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


//template<typename NodeTy = GeneralNode<>, EdgeTy = GeneralEdge<>>
//class
//{
//
//};

}

#endif //CREST_GENERALGRAPH_H
