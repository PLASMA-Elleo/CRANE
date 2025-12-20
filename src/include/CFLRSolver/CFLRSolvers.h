/**
 * CFLRSolvers.h
 * @author kisslune
 * @desc Classes of CFL-reachability solvers, variants inherit the basic class StdCFL
 */

#ifndef CREST_CFLRSOLVERS_H
#define CREST_CFLRSOLVERS_H

#include "CFLGrammar/CFGOpt.h"
#include "CFLGraph/AdjList.h"
#include "Util/WorkList.h"
#include "CFLGraph/ECG.h"
#include "CFLGraph/SpanningTree.h"

namespace CREST
{
class SolverBase
{
public:
    /// Get number of new edge checks
    virtual uint64_t getNumOfChecks() = 0;
    /// Get number of iterations
    virtual uint32_t getNumOfIterations() = 0;
    /// solve
    virtual void solve() = 0;
};

/*!
 * Standard CFL-reachability solver
 */
class StdCFLR : public SolverBase
{
public:
    StdCFLR(CFG* grammar, CFLAdjList* graph);

    ~StdCFLR()
    { delete _secGraph; }

    /// Get the grammar.
    virtual CFG* grammar()
    { return _grammar; }

    /// Get the graph. Overload this method if a derived class does not use the original graph
    virtual CFLAdjList* graph()
    { return _graph; }

    /// Get secondary graph
    CFLAdjList* secGraph();

    /// Solve worklist
    void solve() override;

    /// Get the number of checks
    uint64_t getNumOfChecks() override
    { return checks; }

    uint32_t getNumOfIterations() override
    { return 1; }

protected:
    /// Process worklist items
    virtual void processCFLItem(CFLItem item);

    /// worklist operations
    //@{
    virtual inline CFLItem popFromWorklist()
    { return worklist.pop(); }

    inline bool pushIntoWorklist(CFLItem item)
    { return worklist.push(item); }

    inline bool pushIntoWorklist(NodeID src, NodeID dst, Label ty)
    { return pushIntoWorklist(CFLItem(src, dst, ty)); }

    virtual inline bool isWorklistEmpty()
    { return worklist.empty(); }
    //@}

    /// Initialize the worklist with grammar and graph
    virtual void initSolver();

    /// Reachability propagation operations
    virtual void propForward(NodeID src, const BitVector& dsts, const std::unordered_set<Label>& lbls);
    virtual void propBackward(const BitVector& srcs, NodeID dst, const std::unordered_set<Label>& lbls);
    virtual void verticalProp(CFLItem item);
    virtual bool checkAndAddEdge(NodeID srcId, NodeID dstId, Label lbl);
    virtual BitVector checkAndAddEdges(NodeID srcId, const BitVector& dstData, Label lbl);
    virtual BitVector checkAndAddEdges(const BitVector& srcData, NodeID dstId, Label lbl);

    /// summarizations via production rules
    //@{
    /// Get X-s from productions X ::= lbl
    virtual std::unordered_set<Label> unarySumm(Label lbl);
    /// Get X-s from productions X ::= lbl1 lbl2
    virtual std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2);
    //@}

protected:
    FIFOWorkList<CFLItem> worklist;     // worklist
    CFG* _grammar;                      // grammar
    CFLAdjList* _graph;                 // main graph
    CFLAdjList* _secGraph;              // secondary graph
    bool reanalyze;                    // flag for iterative schemes
    uint64_t checks;                    // number of checks used by solving
};


/*!
 * POCR solver, using edge-critical graphs to boost transitive relation solving
 */
class PocrCFLR : public StdCFLR
{
public:
    using ECGNode = ECG::ECGNode;
    using ECGMap = std::unordered_map<Label, ECG*>;

    PocrCFLR(CFG* grammar, CFLAdjList* graph) :
            StdCFLR(grammar, graph)
    {}

protected:
    /// Attribute of worklist item
    enum ItemAttr
    {
        Primary = 0,
        Secondary
    };

    void processCFLItem(CFLItem item) override;
    std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2) override;

    /// ECG methods
    void procPrimaryItem(CFLItem item);
    void checkPreds(Label newLbl, ECGNode* src, NodeID dst);
    void checkSuccs(Label newLbl, NodeID src, ECGNode* dst);
    ECG* getECG(Label lbl);

    inline bool pushIntoWorklist(NodeID src, NodeID dst, Label ty, ItemAttr attr)
    { return StdCFLR::pushIntoWorklist(CFLItem(src, dst, ty, attr)); }

    static bool isPrimary(CFLItem& item)
    { return item.attr() == Primary; }

protected:
    ECGMap ecgs;
};


/*!
 * Naive POCR solver, using spanning trees to boost transitive relation solving
 */
class NPocrCFLR : public StdCFLR
{
public:
    using TreeNode = SpanningTree::TreeNode;
    using TransitiveLblMap = std::unordered_map<CFGSymb, SpanningTree*>;

    NPocrCFLR(CFG* grammar, CFLAdjList* graph) :
            StdCFLR(grammar, graph)
    {}

protected:
    /// Attribute of worklist item
    enum WlItemAttr
    {
        Primary = 0,
        Secondary
    };

    void initSolver() override;
    void procPrimaryItem(CFLItem item);
    void processCFLItem(CFLItem item) override;

    inline bool pushIntoWorklist(NodeID src, NodeID dst, Label ty, WlItemAttr attr)
    { return StdCFLR::pushIntoWorklist(CFLItem(src, dst, ty, attr)); }

    static bool isPrimary(CFLItem& item)
    { return item.attr() == Primary; }

    /// Spanning tree methods
    void checkPtree(Label newLbl, TreeNode* src, NodeID dst);
    void checkStree(Label newLbl, NodeID src, TreeNode* dst);
    std::unordered_set<Label> binarySumm(Label lbl1, Label lbl2) override;
    void traversePtree(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy);
    void traverseStree(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy);
    bool updateTrEdge(char lbl, NodeID px, TreeNode* py, NodeID sx, TreeNode* sy);

    uint64_t getNumOfChecks() override;

protected:
    TransitiveLblMap ptrees;
    TransitiveLblMap strees;
};

}

#endif //CREST_CFLRSOLVERS_H
