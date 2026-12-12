#include "engine/hcNode.h"
#include "engine/hcTools.h"
#include "engine/math/hcGraph.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace {

// a copy of a search node, as the search node it is
std::unique_ptr<hcAstarNode> copyOf(const hcAstarNode &node)
{
    return std::unique_ptr<hcAstarNode>(static_cast<hcAstarNode*>(node.clone().release()));
}

// the node on the fringe of the lowest estimated total cost (the cost so far plus the heuristic), taken off it; null
// when none has a finite one, an empty fringe included
hcAstarNode *takeCheapest(hcAstarNodeSet &fringe)
{
    hcAstarNode *cheapest   = nullptr;
    float lowest            = INFINITY;

    for(uint i=0;i<=fringe.lastOccSlot;++i)
        if(fringe.occupied[i] && fringe[i].forwardCost + fringe[i].backwardCost < lowest)
        {
            cheapest    = &fringe[i];
            lowest      = cheapest->forwardCost + cheapest->backwardCost;
        }

    if(cheapest != nullptr)
        fringe.removeElement(*cheapest);
    return cheapest;
}

// the children of a node just expanded, onto the fringe
void appendChildren(hcAstarNodeSet &fringe, const hcAstarNode &node)
{
    for(const auto &child : node.children)
        fringe.appendElement(static_cast<hcAstarNode &>(*child));      // a search node's children are search nodes
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Node
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcNode::hcNode(hcNode *parentNode, uint numChildNodes){

    init(numChildNodes, parentNode);
}

hcNode::hcNode(const hcNode &other) :
    name(other.name)                                // a tree of its own: no parent
{
    children.reserve(other.children.size());
    for(const auto &child : other.children)
    {
        children.push_back(child != nullptr ? child->clone() : nullptr);    // a pruned slot stays empty
        if(children.back() != nullptr)
            children.back()->parent = this;         // each child as what it is, with its subtree
    }
}

void hcNode::clear(){

    children.clear();                               // each deletes its own subtree
    parent  = nullptr;
    name    = "noName";
}

void hcNode::init(uint numChildNodes, hcNode *parentNode){

    clear();

    parent = parentNode;
    children.reserve(numChildNodes);
    for(uint i=0;i<numChildNodes;++i)
    {
        children.push_back(std::make_unique<hcNode>());
        children.back()->parent = this;
    }
}

uint hcNode::getNumLeaves() const{

    uint numLeaves = 0;
    for(const auto &child : children)
        if(child != nullptr)                        // a pruned slot is empty
            numLeaves += child->getNumLeaves();

    return numLeaves > 0 ? numLeaves : 1;           // no child: a leaf
}

const hcNode *hcNode::findNodeByName(const std::string &nodeName) const
{
    if(nodeName == name)
        return this;

    for(const auto &child : children)
        if(child != nullptr)                        // a pruned slot is empty
        {
            const hcNode *result = std::as_const(*child).findNodeByName(nodeName);
            if(result != nullptr)
                return result;
        }

    return nullptr;
}

hcNode *hcNode::findNodeByName(const std::string &nodeName)
{
    return const_cast<hcNode *>(std::as_const(*this).findNodeByName(nodeName));     // this is not const
}

void hcNode::dump() const{

    printf("Dumping hcNode %s\n", name.c_str());
    printf("parent: %s\n", parent != nullptr ? parent->name.c_str() : "none");
    printf("numChildren: %zu\n", children.size());
    for(uint i=0;i<children.size();++i)
        if(children[i] != nullptr)
            printf("child %u: %s\n", i, children[i]->name.c_str());
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAstarNode
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAstarNode::hcAstarNode(hcAstarNode *parentNode, float costSoFar) :
    hcNode(parentNode),
    backwardCost(costSoFar)
{}

bool hcAstarNode::sameAs(const hcAstarNode &other) const
{
    return (name == other.name);
}

void hcAstarNode::dump() const{

    printf("Dumping hcAstarNode %s\n", name.c_str());
    printf("parent: %s\n", parent != nullptr ? parent->name.c_str() : "none");
    printf("Backward cost: %E, Forward cost: %E\n", backwardCost, forwardCost);
    printf("numChildren: %zu\n", children.size());
    for(uint i=0;i<children.size();++i)
        if(children[i] != nullptr)
            printf("child %u: %s\n", i, children[i]->name.c_str());
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAstarNode_dirGraph
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAstarNode_dirGraph::hcAstarNode_dirGraph(hcAstarNode_dirGraph *parentNode, hcGraphNode_YdirYweight *node, float costSoFar) :
    hcAstarNode(parentNode, costSoFar),
    graphNode(node)
{
    name        = node->name;
    forwardCost = node->forwardCost;
}

void hcAstarNode_dirGraph::expand(){

    if(!children.empty())
    {
        PRINTERR("search node '" + name + "' has children already: it is not expanded again");
        return;
    }

    for(uint i=0;i<graphNode->numMaxSlots;++i)
        if(graphNode->occupied[i])
            if(graphNode->elements[i]->edgeDir >= 0)         // edge is outgoing or omnidirectional
                children.push_back(std::make_unique<hcAstarNode_dirGraph>(
                            this, graphNode->elements[i]->neighbor,
                            backwardCost + graphNode->elements[i]->edgeWeight));
}

bool hcAstarNode_dirGraph::sameAs(const hcAstarNode &other) const{

    return graphNode == static_cast<const hcAstarNode_dirGraph &>(other).graphNode;     // one search's nodes are one type
}

void hcAstarNode_dirGraph::dump() const{

    printf("Dumping hcAstarNode_dirGraph %s\n", name.c_str());
    printf("parent: %s\n", parent != nullptr ? parent->name.c_str() : "none");
    printf("Backward cost: %E, Forward cost: %E\n", backwardCost, forwardCost);
    printf("numChildren: %zu\n", children.size());
    for(uint i=0;i<children.size();++i)
        if(children[i] != nullptr)
            printf("child %u: %s\n", i, children[i]->name.c_str());
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAstarNodeSet
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAstarNodeSet::hcAstarNodeSet(uint numSlots) : hcSet<hcAstarNode>(numSlots){}

int hcAstarNodeSet::findElement(const hcAstarNode &object) const {

    for(uint i=0;i<=lastOccSlot;++i)
        if(occupied[i])
        {
            if(elements[i]->sameAs(object))
                return static_cast<int>(i);
        }
    return -1;
}

bool hcAstarNodeSet::hasElement(const hcAstarNode &object) const {

    return findElement(object) > -1;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAstarSearch
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAstarSearch::hcAstarSearch(const hcAstarNode &start) :
    root(copyOf(start))
{}

void hcAstarSearch::clear(){

    root.reset();
    pathToGoal.clear();
    goalNode        = nullptr;
    solutionCost    = INFINITY;
}

void hcAstarSearch::init(const hcAstarNode &start){

    clear();
    root = copyOf(start);
}

void hcAstarSearch::restart(){

    root->children.clear();                         // the tree of the last search
    saveSolution(nullptr);
}

bool hcAstarSearch::treeSearch(){

    // clear the structure if a search has already been performed
    if(!root->children.empty())
        restart();

    hcAstarNodeSet fringe(numFringeSlots);
    fringe.appendElement(*root);

    while(fringe.numOccupiedSlots > 0)
    {
        hcAstarNode *bestBet = takeCheapest(fringe);
        if(bestBet == nullptr)
        {
            PRINTERR("no node on the fringe has a finite estimated cost: the tree search ends without a goal");
            return false;
        }

        if(bestBet->forwardCost == 0.0f)            // the goal
        {
            saveSolution(bestBet);
            return true;
        }

        bestBet->expand();
        appendChildren(fringe, *bestBet);
    }

    return false;
}

bool hcAstarSearch::graphSearch(){

    hcAstarNodeSet closed(numFringeSlots);
    return graphSearch(closed);
}

bool hcAstarSearch::graphSearch(hcAstarNodeSet &closed){

    // clear the structure if a search has already been performed
    if(!root->children.empty())
        restart();

    hcAstarNodeSet fringe(numFringeSlots);
    fringe.appendElement(*root);

    while(fringe.numOccupiedSlots > 0)
    {
        hcAstarNode *bestBet = takeCheapest(fringe);
        while(bestBet != nullptr && closed.hasElement(*bestBet))       // a place expanded before: the next
            bestBet = takeCheapest(fringe);

        if(bestBet == nullptr)                      // nothing left to expand: the goal cannot be reached
            return false;

        if(bestBet->forwardCost == 0.0f)            // the goal
        {
            saveSolution(bestBet);
            return true;
        }

        closed.appendElement(*bestBet);
        bestBet->expand();
        appendChildren(fringe, *bestBet);
    }
    return false;
}

void hcAstarSearch::saveSolution(hcAstarNode *goal){

    pathToGoal.clear();                             // no solution, unless one is saved below
    solutionCost    = INFINITY;
    goalNode        = goal;

    if(goal == nullptr)
        return;

    solutionCost = goal->backwardCost;

    // from the goal up: which of its parent's children each node is; the goal's own entry 0
    pathToGoal.push_back(0);
    for(const hcNode *node = goal; node->parent != nullptr; node = node->parent)
    {
        const auto &siblings    = node->parent->children;
        const auto it           = std::find_if(siblings.begin(), siblings.end(),
                                               [node](const std::unique_ptr<hcNode> &sibling){ return sibling.get() == node; });
        if(it == siblings.end())
        {
            PRINTERR("search node '" + node->name + "' is not among its parent's children: the path ends there");
            return;
        }
        pathToGoal.push_back(static_cast<uint>(it - siblings.begin()));
    }
    std::reverse(pathToGoal.begin(), pathToGoal.end());   // from the root down
}

void hcAstarSearch::clearUpSolution(){

    if(goalNode == nullptr)
    {
        restart();
        return;
    }

    hcNode *tempNode = root.get();

    for(uint counter=0; counter<pathToGoal.size(); ++counter)
    {
        for(uint j=0;j<tempNode->children.size();++j)
            if(j != pathToGoal[counter])
                tempNode->children[j].reset();      // the slot stays empty: pathToGoal still names the step

        if(counter + 1 < pathToGoal.size())
            tempNode = tempNode->children[pathToGoal[counter]].get();
    }
}

void hcAstarSearch::dump() const{

    if(goalNode == nullptr)
    {
        printf("Solution could not be found! Cost: %E\n", solutionCost);
        return;
    }

    const hcAstarNode *tempNode = root.get();

    for(uint counter=0; counter<pathToGoal.size(); ++counter)
    {
        printf("Step %u, name: %s,  forward cost: %E, backward cost: %E\n",
               counter,tempNode->name.c_str(), tempNode->forwardCost, tempNode->backwardCost);

        if(counter + 1 < pathToGoal.size())
            tempNode = static_cast<const hcAstarNode*>(tempNode->children[pathToGoal[counter]].get());
    }
    printf("Solution costs: %E\n", solutionCost);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAstarGraphSearch
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAstarGraphSearch::hcAstarGraphSearch(const hcAstarNode &start) :
    hcAstarSearch(start)
{}

hcAstarNode *hcAstarGraphSearch::search(){

    closed.init(numFringeSlots);                    // the last search's nodes forgotten
    return graphSearch(closed) ? goalNode : nullptr;
}

void hcAstarGraphSearch::dump() const{

    printf("Dumping hcAstarGraphSearch: %u nodes closed\n", closed.numOccupiedSlots);
    hcAstarSearch::dump();
}
