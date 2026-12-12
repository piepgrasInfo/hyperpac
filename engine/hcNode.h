#ifndef HCNODE_H
#define HCNODE_H

/*!	\file
 * 	\brief a tree of named nodes, and the A* search that grows one over a weighted, directed graph
 *
 * 	**The tree.** An hcNode owns its children and knows its parent; the skeleton's transformation tree
 * 	(engine/skeleton) derives from it. **The search.** hcAstarSearch grows a tree of hcAstarNode from a start: each
 * 	node a state, its children the states one step on (hcAstarNode::expand()), each with the cost of the path so far
 * 	and an estimate of the cost still to go (the heuristic). hcAstarNode_dirGraph is such a node for the weighted,
 * 	directed graphs of engine/math/hcGraph. The search is parked: only engine/testEnv's testAstar() runs it.
 */

#include "engine/hcSet.h"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

/*!	\brief a node of a tree: a name, the children it owns, the parent it belongs to
 *
 * 	A node owns its children, and each child's \c parent is the node: the constructors, init(), copies and
 * 	hcAstarNode_dirGraph::expand() keep that so. The parent is not owned; a root has none. A slot of \c children may
 * 	be empty — hcAstarSearch::clearUpSolution() prunes a search tree so — and every walk of the tree skips empty slots.
 *
 * 	**Copies** are deep — each child cloned as what it is (clone()), with its subtree and its name — and a tree of
 * 	their own: the copy has no parent. Not assignable, and not moved: a move is a copy (the children point back at the
 * 	node). Derived nodes override clone(), so a copied tree keeps its nodes' types. The public data are for the
 * 	trees' builders: the skeleton fills \c children itself. Not synchronised.
 */
class hcNode{
public:

    std::string name = "noName";                    /*!< \brief what findNodeByName() looks for; need not be unique			*/
    hcNode *parent = nullptr;                       /*!< \brief the node this one is a child of; not owned; null for a root	*/
    std::vector<std::unique_ptr<hcNode>> children;  /*!< \brief the children, owned; a slot may be empty (class doc)			*/

    hcNode() = default;                             /*!< \brief a root named "noName", without children						*/

    /*!	\brief a node with children named "noName", which have none
     * 	\param	parentNode		its parent, not owned; null for a root
     * 	\param	numChildNodes	how many children to make
     */
    explicit hcNode(hcNode *parentNode, uint numChildNodes = 0);

    /*!	\brief a deep copy, without parent (class doc)
     * 	\param	other	the node to copy
     */
    hcNode(const hcNode &other);

    virtual ~hcNode() = default;                    /*!< \brief deletes the subtree											*/

    hcNode &operator=(const hcNode &other) = delete;

    void clear();                                   /*!< \brief deletes the children; the name "noName" again, no parent	*/

    /*!	\brief clears the node, then gives it a parent and children, as the constructor does
     * 	\param	numChildNodes	how many children to make
     * 	\param	parentNode		its parent, not owned; null for a root
     */
    void init(uint numChildNodes, hcNode *parentNode);

    /*!	\brief a deep copy as the type the node is
     * 	\return	the copy, owned by the caller
     */
    [[nodiscard]] virtual std::unique_ptr<hcNode> clone() const{return std::make_unique<hcNode>(*this);}

    /*!	\brief the first node of a name in this subtree, depth first, this node first
     * 	\param	nodeName	the name
     * 	\return	the node; null if none has the name
     */
    [[nodiscard]] hcNode *findNodeByName(const std::string &nodeName);

    /*!	\brief as the other findNodeByName(), in a const tree
     * 	\param	nodeName	the name
     * 	\return	the node; null if none has the name
     */
    [[nodiscard]] const hcNode *findNodeByName(const std::string &nodeName) const;

    /*!	\brief the leaves of this subtree: the nodes without children
     * 	\return	their number; a node without children is one
     */
    [[nodiscard]] uint getNumLeaves() const;

    virtual void dump() const;                      /*!< \brief prints its name, its parent's and its children's to stdout	*/
};

/*!	\brief a node of an A* search tree: a state, the cost of reaching it, and the estimated cost still to go
 *
 * 	hcAstarSearch orders the nodes by \c backwardCost + \c forwardCost and takes a node whose \c forwardCost is 0 for a
 * 	goal: the heuristic marks the goals. A derived node says what its children are (expand()) and when two nodes are
 * 	one state (sameAs(); this one compares names). Copies as hcNode's, the costs with them; not assignable.
 */
class hcAstarNode : public hcNode{
public:

    float forwardCost = 0.0f;                       /*!< \brief the heuristic: the estimated cost from here to a goal; 0 at a goal	*/
    float backwardCost = 0.0f;                      /*!< \brief the cost of the path from the root to here					*/

    hcAstarNode() = default;                        /*!< \brief a root of no cost, named "noName"							*/

    /*!	\brief a node one step on from another
     * 	\param	parentNode	the node it is a child of, not owned; null for a root
     * 	\param	costSoFar	the cost of the path from the root to here
     */
    hcAstarNode(hcAstarNode *parentNode, float costSoFar);

    /*!	\brief a deep copy, as hcNode's, with the costs
     * 	\param	other	the node to copy
     */
    hcAstarNode(const hcAstarNode &other) = default;

    ~hcAstarNode() override = default;              /*!< \brief deletes the subtree											*/

    hcAstarNode &operator=(const hcAstarNode &other) = delete;

    /*!	\brief a deep copy as an hcAstarNode
     * 	\return	the copy, owned by the caller
     */
    [[nodiscard]] std::unique_ptr<hcNode> clone() const override{return std::make_unique<hcAstarNode>(*this);}

    virtual void expand(){}                         /*!< \brief makes the children, the states one step on: none here		*/

    /*!	\brief whether two nodes are one state, as the graph search's closed set asks
     * 	\param	other	the other node
     * 	\return	whether their names are equal
     */
    [[nodiscard]] virtual bool sameAs(const hcAstarNode &other) const;

    void dump() const override;                     /*!< \brief prints its name, its parent's, its costs and its children's	*/
};

class hcGraphNode_YdirYweight;

/*!	\brief an A* search node standing for a node of a weighted, directed graph (engine/math/hcGraph)
 *
 * 	Its name and its heuristic are the graph node's. expand() makes a child for each edge that can be left by, its
 * 	cost so far the parent's plus the edge's weight. Two nodes are one state when they stand for one graph node. The
 * 	graph node is not owned and must outlive the search; every node of one search is of this type (sameAs()).
 */
class hcAstarNode_dirGraph : public hcAstarNode{
public:

    hcGraphNode_YdirYweight *graphNode = nullptr;   /*!< \brief the graph node it stands for; not owned; null by default	*/

    hcAstarNode_dirGraph() = default;               /*!< \brief a node standing for no graph node							*/

    /*!	\brief the node of a graph node, one step on from another
     * 	\param	parentNode	the node it is a child of, not owned; null for the start
     * 	\param	node		the graph node it stands for, its name and heuristic taken; not owned, not null
     * 	\param	costSoFar	the cost of the path from the root to here
     */
    hcAstarNode_dirGraph(hcAstarNode_dirGraph *parentNode, hcGraphNode_YdirYweight *node, float costSoFar);

    /*!	\brief a deep copy, standing for the same graph node
     * 	\param	other	the node to copy
     */
    hcAstarNode_dirGraph(const hcAstarNode_dirGraph &other) = default;

    ~hcAstarNode_dirGraph() override = default;     /*!< \brief deletes the subtree											*/

    hcAstarNode_dirGraph &operator=(const hcAstarNode_dirGraph &other) = delete;

    /*!	\brief a deep copy as an hcAstarNode_dirGraph
     * 	\return	the copy, owned by the caller
     */
    [[nodiscard]] std::unique_ptr<hcNode> clone() const override {return std::make_unique<hcAstarNode_dirGraph>(*this);}

    /*!	\brief a child for each outgoing or two-way edge, in the graph node's slot order; a node that has children
     * 		   already is reported and left as it is
     */
    void expand() override;

    /*!	\brief whether two nodes stand for one graph node
     * 	\param	other	another hcAstarNode_dirGraph
     * 	\return	whether their graph nodes are the same, by address
     */
    [[nodiscard]] bool sameAs(const hcAstarNode &other) const override;

    void dump() const override;                     /*!< \brief as hcAstarNode::dump()										*/
};

/*!	\brief a set of search nodes found by value: the graph search's fringe and closed set
 *
 * 	An hcSet, which does not own its elements. findElement() and hasElement() compare with hcAstarNode::sameAs(), so a
 * 	node equal to one in the set is found; removeElement() still removes by address.
 */
class hcAstarNodeSet : public hcSet<hcAstarNode>{
public:

    /*!	\brief an empty set
     * 	\param	numSlots	the first room; the set grows
     */
    explicit hcAstarNodeSet(uint numSlots = 1);

    /*!	\brief the slot of a node equal by value
     * 	\param	object	the node to compare with
     * 	\return	the first slot holding one, or -1
     */
    [[nodiscard]] int findElement(const hcAstarNode &object) const override;

    /*!	\brief whether a node equal by value is in the set
     * 	\param	object	the node to compare with
     * 	\return	whether one is
     */
    [[nodiscard]] bool hasElement(const hcAstarNode &object) const override;
};

/*!	\brief an A* search: grows a tree from a start until it takes a goal, and keeps the path to it
 *
 * 	The search owns its tree, \c root, grown from a copy of the start. treeSearch() and graphSearch() take the node of
 * 	the lowest \c backwardCost + \c forwardCost off the fringe until it is a goal (\c forwardCost 0), expanding the
 * 	others; the goal, the path to it and its cost are then the solution. A search over a root searched before starts
 * 	from the root alone again. The heuristic must be 0 at the goals only: with 0 everywhere, the root is the goal —
 * 	there is no uniform-cost search here.
 *
 * 	Not copyable. The solution points into the tree, so it is valid until the next search, clear() or init();
 * 	clearUpSolution() keeps the path's nodes. Not synchronised.
 */
class hcAstarSearch{
public:

    std::unique_ptr<hcAstarNode> root;              /*!< \brief the search tree, grown from a copy of the start; owned			*/
    hcAstarNode *goalNode = nullptr;                /*!< \brief the goal taken, in the tree; null without solution				*/
    std::vector<uint> pathToGoal;                   /*!< \brief from the root, at each node of the path, which child is the next; the goal's entry 0; empty without solution	*/
    float solutionCost = INFINITY;                  /*!< \brief the goal's \c backwardCost; infinite without solution			*/

    /*!	\brief a search from a start, not run yet
     * 	\param	start	the start, copied with its subtree, as the type it is
     */
    explicit hcAstarSearch(const hcAstarNode &start);

    hcAstarSearch(const hcAstarSearch &other) = delete;
    virtual ~hcAstarSearch() = default;             /*!< \brief deletes the tree											*/

    hcAstarSearch &operator=(const hcAstarSearch &other) = delete;

    void clear();                                   /*!< \brief deletes the tree and the solution; init() starts again		*/

    /*!	\brief starts again from another start
     * 	\param	start	the start, copied as the constructor does
     */
    void init(const hcAstarNode &start);

    /*!	\brief the nodes on the path from the root to the goal
     * 	\return	their number, the root and the goal included; 0 without solution
     */
    [[nodiscard]] uint numStepsToGoal() const{return static_cast<uint>(pathToGoal.size());}

    /*!	\brief the A* tree search: a state reached twice is expanded twice. Optimal when the heuristic is admissible
     * 		   — it never overestimates the cost still to go. On a graph with cycles and no goal it does not end.
     * 	\return	whether a goal was taken; reported when no node on the fringe has a finite estimated cost
     */
    bool treeSearch();

    /*!	\brief the A* graph search: each state expanded once (hcAstarNode::sameAs()). Optimal when the heuristic is
     * 		   consistent — at no node more than an edge's cost plus the heuristic at the edge's end.
     * 	\return	whether a goal was taken; false, quietly, when none can be reached
     */
    bool graphSearch();

    /*!	\brief records a goal: the path to it and its cost; with null, forgets the solution
     * 	\param	goal	a node of the tree, or null
     */
    void saveSolution(hcAstarNode *goal);

    /*!	\brief keeps the solution's path only: every node off it deleted, its slot left empty, so \c pathToGoal still
     * 		   reads; without solution, the whole tree below the root
     */
    void clearUpSolution();

    virtual void dump() const;                      /*!< \brief prints each node of the path and the cost, or that there is no solution	*/

protected:

    static constexpr uint numFringeSlots = 1000;    /*!< \brief the fringe's and the closed set's first room; they grow		*/

    /*!	\brief the graph search, as graphSearch(), the nodes it expands collected
     * 	\param	closed	the closed set, filled
     * 	\return	whether a goal was taken
     */
    bool graphSearch(hcAstarNodeSet &closed);

private:

    void restart();                                 // the root alone again, no solution
};

/*!	\brief the A* graph search as an object that keeps what it closed
 *
 * 	search() runs hcAstarSearch's graph search and keeps the nodes it expanded in \c closed. They are nodes of the
 * 	tree, valid as long as the solution is (hcAstarSearch). Not copyable.
 */
class hcAstarGraphSearch : public hcAstarSearch{
public:

    hcAstarNodeSet closed{numFringeSlots};          /*!< \brief the nodes the last search() expanded; in the tree, not owned	*/

    /*!	\brief a search from a start, not run yet
     * 	\param	start	the start, copied as hcAstarSearch's constructor does
     */
    explicit hcAstarGraphSearch(const hcAstarNode &start);

    /*!	\brief runs the graph search, keeping what it closes
     * 	\return	the goal taken, in the tree; null when none can be reached
     */
    [[nodiscard]] virtual hcAstarNode *search();

    void dump() const override;                     /*!< \brief prints how many nodes were closed, then as hcAstarSearch::dump()	*/
};

#endif // HCNODE_H
