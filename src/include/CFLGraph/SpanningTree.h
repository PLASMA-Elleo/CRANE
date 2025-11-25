/**
 * SpanningTree.h
 * @author kisslune
 * @desc Spanning trees, used in boosting the handling of transitive relations.
 */

#ifndef CREST_SPANNINGTREE_H
#define CREST_SPANNINGTREE_H

#include "Util/Util.h"

namespace CREST
{
class SpanningTree
{
public:
    struct TreeNode
    {
        NodeID id;
        std::unordered_set<TreeNode*> children;

        explicit TreeNode(NodeID nId) : id(nId)
        {}

        inline bool operator==(const TreeNode& rhs) const
        { return id == rhs.id; }

        inline bool operator<(const TreeNode& rhs) const
        { return id < rhs.id; }
    };

    uint32_t checks;

    std::unordered_map<NodeID, std::unordered_map<NodeID, TreeNode*>> indMap;   // indMap[v][u] points to node v in tree(u)

private:
    std::unordered_map<NodeID, BitVector> newEdgeMap;

public:
    SpanningTree() : checks(0)
    {}

    ~SpanningTree()
    {
        for (auto iter1 : indMap)
        {
            for (auto iter2 : iter1.second)
                delete iter2.second;
        }
    }

    inline bool hasInd(NodeID src, NodeID dst)
    {
        checks++;
        auto it = indMap.find(dst);
        if (it == indMap.end())
            return false;
        return (it->second.find(src) != it->second.end());
    }

    /// Add a node dst to tree(src)
    inline TreeNode* addInd(NodeID src, NodeID dst)
    {
        checks++;
        auto resIns = indMap[dst].insert(std::make_pair(src, new TreeNode(dst)));
        if (resIns.second)
            return resIns.first->second;
        return nullptr;
    }

    /// Get the node dst in tree(src)
    inline TreeNode* getNode(NodeID src, NodeID dst)
    { return indMap[dst][src]; }

    /// add v into desc(x) as a child of u
    inline void insertTreeEdge(TreeNode* u, TreeNode* v)
    { u->children.insert(v); }

    std::unordered_map<NodeID, BitVector>& addArc(NodeID src, NodeID dst)
    {
        newEdgeMap.clear();

        if (!hasInd(src, dst))
        {
            for (auto iter : indMap[src])
                meld(iter.first, getNode(iter.first, src), getNode(dst, dst));
        }

        return newEdgeMap;
    }

    void meld(NodeID x, TreeNode* uNode, TreeNode* vNode)
    {
        TreeNode* newVNode = addInd(x, vNode->id);
        if (!newVNode)
            return;

        insertTreeEdge(uNode, newVNode);
        newEdgeMap[x].set(vNode->id);

        for (TreeNode* vChild : vNode->children)
            meld(x, newVNode, vChild);
    }
};

}

#endif //CREST_SPANNINGTREE_H
