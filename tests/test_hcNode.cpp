// Characterization tests for engine/hcNode — a tree of named nodes, each owning its children (the base of the
// skeleton's transformation tree), and the A* search that grows such a tree over engine/math/hcGraph's weighted,
// directed nodes. Written before the refactoring, against the code as it was (refactor/units/engine/hcNode/plan.md).
// Where that behaviour was a bug, the test describes the correct behaviour and names the bug's id (N1-N10: the plan
// and refactor/BUGS.md); each was shown failing before its fix. hcAstarGraphSearch, declared only before, is tested
// as defined since.

#include <gtest/gtest.h>

#include "engine/hcNode.h"
#include "engine/math/hcGraph.h"

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include <cmath>
#include <cstring>
#include <cstdio>
#include <functional>
#include <new>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace {

uint childCount(const hcNode &node)
{
	return static_cast<uint>(node.children.size());
}

hcNode *child(const hcNode &node, uint i)
{
	return node.children[i].get();
}

const hcNode *found(const hcNode &tree, const std::string &name)
{
	return tree.findNodeByName(name);
}

std::string printedBy(const std::function<void()> &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

std::string errorsBy(const std::function<void()> &run)
{
	testing::internal::CaptureStderr();
	run();
	return testing::internal::GetCapturedStderr();
}

// root(a(a1), b), the names set
void growAB(hcNode &root)
{
	root.init(2, nullptr);
	root.name = "root";
	child(root, 0)->init(1, &root);
	child(root, 0)->name = "a";
	child(*child(root, 0), 0)->name = "a1";
	child(root, 1)->name = "b";
}

// a small directed graph: start -> a -> goal costs 1 + 5, start -> b -> goal 2 + 1; the heuristic admissible.
// A* must take b, although a looks better at first
struct Diamond
{
	hcGraphNode_YdirYweight start{4}, a{4}, b{4}, goal{4};

	Diamond()
	{
		start.setName("start");	start.forwardCost	= 3.0f;
		a.setName("a");			a.forwardCost		= 1.0f;
		b.setName("b");			b.forwardCost		= 1.0f;
		goal.setName("goal");	goal.forwardCost	= 0.0f;
		start.setNeighbor(&a, 1.0f, 1);
		start.setNeighbor(&b, 2.0f, 1);
		a.setNeighbor(&goal, 5.0f, 1);
		b.setNeighbor(&goal, 1.0f, 1);
	}
};

// start <-> a, both ways; the goal reached by nothing
struct NoWayThrough
{
	hcGraphNode_YdirYweight start{4}, a{4}, goal{4};

	NoWayThrough()
	{
		start.setName("start");	start.forwardCost	= 2.0f;
		a.setName("a");			a.forwardCost		= 1.0f;
		goal.setName("goal");	goal.forwardCost	= 0.0f;
		start.setNeighbor(&a, 1.0f, 0);
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the tree

TEST(hcNode, ADefaultNodeIsANamelessRoot)
{
	const hcNode node;
	EXPECT_EQ(node.name, "noName");
	EXPECT_EQ(node.parent, nullptr);
	EXPECT_EQ(childCount(node), 0u);
}

TEST(hcNode, ANodeMadeWithChildrenOwnsThem)
{
	hcNode parent;
	const hcNode node(&parent, 3);
	EXPECT_EQ(node.parent, &parent);
	ASSERT_EQ(childCount(node), 3u);
	for(uint i=0; i<3; ++i)
	{
		ASSERT_NE(child(node, i), nullptr);
		EXPECT_EQ(child(node, i)->name, "noName");
		EXPECT_EQ(childCount(*child(node, i)), 0u);
	}
}

TEST(hcNode, ANodeIsFoundByNameInItsSubtree)
{
	hcNode root;
	growAB(root);
	EXPECT_EQ(found(root, "root"), &root);
	EXPECT_EQ(found(root, "a"), child(root, 0));
	EXPECT_EQ(found(root, "a1"), child(*child(root, 0), 0));
	EXPECT_EQ(found(root, "b"), child(root, 1));
	EXPECT_EQ(found(root, "c"), nullptr);
	EXPECT_EQ(found(*child(root, 0), "b"), nullptr)													<< "only below";
}

TEST(hcNode, TheFirstNodeOfANameIsFound)
{
	hcNode root(nullptr, 2);
	child(root, 0)->name = "twin";
	child(root, 1)->name = "twin";
	EXPECT_EQ(found(root, "twin"), child(root, 0));
}

TEST(hcNode, ClearingEmptiesTheNode)
{
	hcNode parent;
	hcNode node(&parent, 2);
	node.name = "named";
	node.clear();
	EXPECT_EQ(node.name, "noName");
	EXPECT_EQ(node.parent, nullptr);
	EXPECT_EQ(childCount(node), 0u);
}

TEST(hcNode, InitReplacesTheChildren)
{
	hcNode node(nullptr, 3);
	child(node, 0)->name = "old";
	hcNode parent;
	node.init(1, &parent);
	EXPECT_EQ(node.parent, &parent);
	ASSERT_EQ(childCount(node), 1u);
	EXPECT_EQ(child(node, 0)->name, "noName");
}

TEST(hcNode, DumpNamesTheParentAndTheChildren)
{
	hcNode root;
	growAB(root);
	EXPECT_EQ(printedBy([&] { child(root, 0)->dump(); }),
			  "Dumping hcNode a\nparent: root\nnumChildren: 1\nchild 0: a1\n");
}

TEST(hcNode, AClonedNodeIsANode)
{
	hcNode root;
	growAB(root);
	const std::unique_ptr<hcNode> clone = root.clone();
	ASSERT_NE(clone, nullptr);
	EXPECT_NE(clone.get(), &root);
	EXPECT_EQ(typeid(*clone), typeid(hcNode));
	EXPECT_EQ(childCount(*clone), 2u);
}

//------------------------------------------------------------------------------------------------------------
// the bugs: the tree

TEST(hcNode, ACopyIsTheWholeTree)
{
	// N1: each child was copied from a pointer, which the non-explicit hcNode(hcNode *parent, uint) turned into an
	// empty node: the subtree lost, the children renamed, their parent the original's child; the root renamed
	hcNode root;
	growAB(root);
	hcNode outer;
	root.parent = &outer;
	const hcNode copy(root);
	EXPECT_EQ(copy.name, "root");
	EXPECT_EQ(copy.parent, nullptr)																	<< "a tree of its own";
	ASSERT_EQ(childCount(copy), 2u);
	EXPECT_EQ(child(copy, 0)->name, "a");
	EXPECT_EQ(child(copy, 1)->name, "b");
	EXPECT_EQ(child(copy, 0)->parent, &copy);
	EXPECT_NE(child(copy, 0), child(root, 0));
	ASSERT_EQ(childCount(*child(copy, 0)), 1u)														<< "the subtree is there";
	EXPECT_EQ(child(*child(copy, 0), 0)->name, "a1");
	EXPECT_EQ(child(*child(copy, 0), 0)->parent, child(copy, 0));
}

TEST(hcNode, ChildrenKnowTheirNode)
{
	// N9: the children hcNode(parent, n) and init() made had no parent
	hcNode parent;
	const hcNode node(&parent, 2);
	EXPECT_EQ(child(node, 0)->parent, &node);
	EXPECT_EQ(child(node, 1)->parent, &node);
	hcNode other;
	other.init(1, &parent);
	EXPECT_EQ(child(other, 0)->parent, &other);
}

TEST(hcNode, TheLeavesAreCounted)
{
	// N2: getNumLeaves counted every node
	hcNode root;
	growAB(root);
	EXPECT_EQ(root.getNumLeaves(), 2u)																<< "a1 and b";
	EXPECT_EQ(child(root, 1)->getNumLeaves(), 1u)													<< "a leaf is one";
}

TEST(hcNode, ARootsDumpSaysItHasNoParent)
{
	// N3: the dump printed its parent's name through a null pointer
	hcNode root;
	root.name = "root";
	EXPECT_EQ(printedBy([&] { root.dump(); }), "Dumping hcNode root\nparent: none\nnumChildren: 0\n");

	hcAstarNode start;
	start.name = "start";
	EXPECT_EQ(printedBy([&] { start.dump(); }),
			  "Dumping hcAstarNode start\nparent: none\nBackward cost: 0.000000E+00, Forward cost: 0.000000E+00\n"
			  "numChildren: 0\n");
}

//------------------------------------------------------------------------------------------------------------
// the search nodes

TEST(hcAstarNode, ADefaultSearchNodeCostsNothing)
{
	const hcAstarNode node;
	EXPECT_EQ(node.forwardCost, 0.0f);
	EXPECT_EQ(node.backwardCost, 0.0f);
	EXPECT_EQ(node.name, "noName");
	EXPECT_EQ(childCount(node), 0u);
}

TEST(hcAstarNode, ASearchNodeStartsWithItsParentAndTheCostSoFar)
{
	hcAstarNode parent;
	const hcAstarNode node(&parent, 2.5f);
	EXPECT_EQ(node.parent, &parent);
	EXPECT_EQ(node.backwardCost, 2.5f);
	EXPECT_EQ(node.forwardCost, 0.0f);
	EXPECT_EQ(node.name, "noName");
	EXPECT_EQ(childCount(node), 0u);
}

TEST(hcAstarNode, SearchNodesAreTheSameByName)
{
	hcAstarNode a, b, c;
	a.name = "x";
	b.name = "x";
	c.name = "y";
	b.backwardCost = 3.0f;
	EXPECT_TRUE(a.sameAs(b));
	EXPECT_FALSE(a.sameAs(c));
}

TEST(hcAstarNode, ASearchNodeOfAGraphNodeTakesItsNameAndHeuristic)
{
	Diamond g;
	hcAstarNode_dirGraph parent(nullptr, &g.start, 0.0f);
	const hcAstarNode_dirGraph node(&parent, &g.a, 1.5f);
	EXPECT_EQ(node.name, "a");
	EXPECT_EQ(node.graphNode, &g.a);
	EXPECT_EQ(node.forwardCost, 1.0f);
	EXPECT_EQ(node.backwardCost, 1.5f);
	EXPECT_EQ(node.parent, &parent);
	EXPECT_EQ(childCount(node), 0u);
}

TEST(hcAstarNode, GraphSearchNodesAreTheSameByGraphNode)
{
	Diamond g;
	hcAstarNode_dirGraph one(nullptr, &g.a, 0.0f), other(nullptr, &g.a, 7.0f), b(nullptr, &g.b, 0.0f);
	EXPECT_TRUE(one.sameAs(other));
	EXPECT_FALSE(one.sameAs(b));
}

TEST(hcAstarNode, ExpandingFollowsTheOutgoingEdges)
{
	Diamond g;
	hcAstarNode_dirGraph node(nullptr, &g.start, 0.5f);
	node.expand();
	ASSERT_EQ(childCount(node), 2u);
	const auto *a = dynamic_cast<const hcAstarNode_dirGraph *>(child(node, 0));
	const auto *b = dynamic_cast<const hcAstarNode_dirGraph *>(child(node, 1));
	ASSERT_NE(a, nullptr)																			<< "children of its own type";
	ASSERT_NE(b, nullptr);
	EXPECT_EQ(a->graphNode, &g.a);
	EXPECT_EQ(a->backwardCost, 1.5f)																<< "the cost so far plus the edge";
	EXPECT_EQ(a->forwardCost, 1.0f);
	EXPECT_EQ(a->parent, &node);
	EXPECT_EQ(b->graphNode, &g.b);
	EXPECT_EQ(b->backwardCost, 2.5f);

	hcAstarNode_dirGraph goal(nullptr, &g.goal, 0.0f);
	goal.expand();
	EXPECT_EQ(childCount(goal), 0u)																	<< "incoming edges only";
}

TEST(hcAstarNode, AnExpandedNodeIsNotExpandedAgain)
{
	Diamond g;
	hcAstarNode_dirGraph node(nullptr, &g.start, 0.0f);
	node.expand();
	const hcNode *first = child(node, 0);
	const std::string reported = errorsBy([&] { node.expand(); });
	EXPECT_NE(reported.find("has children already"), std::string::npos)								<< reported;
	ASSERT_EQ(childCount(node), 2u);
	EXPECT_EQ(child(node, 0), first);
}

TEST(hcAstarNode, ASetOfSearchNodesFindsThemByValue)
{
	hcAstarNode a, twin, other;
	a.name = "x";
	twin.name = "x";
	other.name = "y";
	hcAstarNodeSet set(4);
	set.appendElement(a);
	EXPECT_EQ(set.findElement(twin), 0)																<< "the same by name";
	EXPECT_TRUE(set.hasElement(twin));
	EXPECT_EQ(set.findElement(other), -1);
	EXPECT_FALSE(set.hasElement(other));
	EXPECT_EQ(set.removeElement(twin), -1)															<< "removed by address only";
}

//------------------------------------------------------------------------------------------------------------
// the bugs: the search nodes

TEST(hcAstarNode, ADefaultGraphSearchNodeStandsForNoGraphNode)
{
	// N8: the default constructor left graphNode as the memory was - built here over 0xA5 bytes to show it
	alignas(hcAstarNode_dirGraph) unsigned char storage[sizeof(hcAstarNode_dirGraph)];
	std::memset(storage, 0xA5, sizeof storage);
	const auto *node = new(storage) hcAstarNode_dirGraph;
	EXPECT_EQ(node->graphNode, nullptr);
	node->~hcAstarNode_dirGraph();
}

TEST(hcAstarNode, AnExpandedNodeLeaksNothing)
{
	// N7: expand() replaced the node's empty child array without freeing it
#if defined(__SANITIZE_ADDRESS__)
	Diamond g;
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nothing leaked before";
	{
		hcAstarNode_dirGraph node(nullptr, &g.start, 0.0f);
		node.expand();
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nor by an expanded node";
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

//------------------------------------------------------------------------------------------------------------
// the search

TEST(hcAstarSearch, AFreshSearchHoldsACopyOfItsRoot)
{
	Diamond g;
	const hcAstarNode_dirGraph start(nullptr, &g.start, 0.0f);
	const hcAstarSearch search(start);
	ASSERT_NE(search.root, nullptr);
	EXPECT_NE(search.root.get(), &start);
	EXPECT_EQ(search.root->forwardCost, 3.0f);
	EXPECT_EQ(search.goalNode, nullptr);
	EXPECT_EQ(search.numStepsToGoal(), 0u);
	EXPECT_TRUE(search.pathToGoal.empty());
	EXPECT_TRUE(std::isinf(search.solutionCost));
}

TEST(hcAstarSearch, TheTreeSearchFindsTheCheapestPath)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	ASSERT_NE(search.goalNode, nullptr);
	EXPECT_EQ(dynamic_cast<hcAstarNode_dirGraph &>(*search.goalNode).graphNode, &g.goal);
	EXPECT_EQ(search.solutionCost, 3.0f)															<< "through b: 2 + 1";
	ASSERT_EQ(search.numStepsToGoal(), 3u)															<< "start, b, goal";
	EXPECT_EQ(search.pathToGoal[0], 1u)																<< "b, start's second child";
	EXPECT_EQ(search.pathToGoal[1], 0u)																<< "the goal, b's only one";
	EXPECT_EQ(child(*search.root, 1), search.goalNode->parent);
}

TEST(hcAstarSearch, TheGraphSearchFindsTheCheapestPath)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.graphSearch());
	EXPECT_EQ(search.solutionCost, 3.0f);
	ASSERT_EQ(search.numStepsToGoal(), 3u);
	EXPECT_EQ(search.pathToGoal[0], 1u);
	EXPECT_EQ(search.pathToGoal[1], 0u);
}

TEST(hcAstarSearch, TheGraphSearchExpandsAPlaceOnce)
{
	// a cycle: start <-> a <-> goal, both ways; the tree search would walk back and forth, the graph search does not
	hcGraphNode_YdirYweight start(4), a(4), goal(4);
	start.setName("start");	start.forwardCost	= 2.0f;
	a.setName("a");			a.forwardCost		= 1.0f;
	start.setNeighbor(&a, 1.0f, 0);
	a.setNeighbor(&goal, 1.0f, 0);
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &start, 0.0f));
	ASSERT_TRUE(search.graphSearch());
	EXPECT_EQ(search.solutionCost, 2.0f);
	EXPECT_EQ(search.numStepsToGoal(), 3u);
}

TEST(hcAstarSearch, AGoalBeyondReachIsNotFoundByTheTreeSearch)
{
	hcGraphNode_YdirYweight start(4), a(4), goal(4);
	start.setName("start");	start.forwardCost	= 2.0f;
	a.setName("a");			a.forwardCost		= 1.0f;
	start.setNeighbor(&a, 1.0f, 1);
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &start, 0.0f));
	EXPECT_FALSE(search.treeSearch());
	EXPECT_EQ(search.goalNode, nullptr);
	EXPECT_TRUE(std::isinf(search.solutionCost));
	EXPECT_EQ(printedBy([&] { search.dump(); }), "Solution could not be found! Cost: INF\n");
}

TEST(hcAstarSearch, TheRootCanBeTheGoal)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.goal, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	EXPECT_EQ(search.goalNode, search.root.get());
	EXPECT_EQ(search.numStepsToGoal(), 1u);
	EXPECT_EQ(search.solutionCost, 0.0f);
}

TEST(hcAstarSearch, TheDumpWalksThePath)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	EXPECT_EQ(printedBy([&] { search.dump(); }),
			  "Step 0, name: start,  forward cost: 3.000000E+00, backward cost: 0.000000E+00\n"
			  "Step 1, name: b,  forward cost: 1.000000E+00, backward cost: 2.000000E+00\n"
			  "Step 2, name: goal,  forward cost: 0.000000E+00, backward cost: 3.000000E+00\n"
			  "Solution costs: 3.000000E+00\n");
}

TEST(hcAstarSearch, CleaningUpKeepsOnlyThePath)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	search.clearUpSolution();
	ASSERT_EQ(childCount(*search.root), 2u);
	EXPECT_EQ(child(*search.root, 0), nullptr)														<< "a, off the path";
	ASSERT_NE(child(*search.root, 1), nullptr);
	EXPECT_EQ(child(*search.root, 1)->name, "b");
	EXPECT_EQ(search.solutionCost, 3.0f);
	EXPECT_NE(printedBy([&] { search.dump(); }).find("Step 2, name: goal"), std::string::npos);
}

TEST(hcAstarSearch, ASecondSearchFindsTheSamePath)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	ASSERT_TRUE(search.graphSearch());
	EXPECT_EQ(search.solutionCost, 3.0f);
	EXPECT_EQ(search.numStepsToGoal(), 3u);
	EXPECT_EQ(search.pathToGoal[0], 1u);
}

//------------------------------------------------------------------------------------------------------------
// the bugs: the search

TEST(hcAstarSearch, APrunedTreeCanBeWalked)
{
	// N10: clearUpSolution left null slots, which findNodeByName, getNumLeaves and the dumps dereferenced
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	search.clearUpSolution();
	EXPECT_EQ(found(*search.root, "goal"), search.goalNode);
	EXPECT_EQ(found(*search.root, "a"), nullptr)													<< "pruned";
	EXPECT_EQ(search.root->getNumLeaves(), 1u)														<< "the goal";
	EXPECT_NE(printedBy([&] { search.root->dump(); }).find("b"), std::string::npos);

	const std::unique_ptr<hcNode> copy = search.root->clone();
	ASSERT_EQ(childCount(*copy), 2u)																<< "the same shape";
	EXPECT_EQ(child(*copy, 0), nullptr);
	ASSERT_NE(child(*copy, 1), nullptr);
	EXPECT_EQ(child(*copy, 1)->name, "b");
}

TEST(hcAstarSearch, ASecondSearchLeaksNothing)
{
	// N4: the reset before a second search set numChildren = 0 inside the loop deleting the old root's children
#if defined(__SANITIZE_ADDRESS__)
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nothing leaked before";
	ASSERT_TRUE(search.treeSearch());
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nor by searching again";
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST(hcAstarSearch, AGoalBeyondReachIsNotFoundByTheGraphSearch)
{
	// N5: the graph search bound a reference to a null node and reported the ordinary result as impossible
	NoWayThrough g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	bool result = true;
	EXPECT_EQ(errorsBy([&] { result = search.graphSearch(); }), "")								<< "no error";
	EXPECT_FALSE(result);
	EXPECT_EQ(search.goalNode, nullptr);
}

TEST(hcAstarSearch, ForgettingTheSolutionLeavesNothingToFreeTwice)
{
	// N6: saveSolution(nullptr) freed the path and kept pointing at it; the destructor freed it again
	Diamond g;
	auto *search = new hcAstarSearch(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search->treeSearch());
	search->saveSolution(nullptr);
	EXPECT_EQ(search->goalNode, nullptr);
	EXPECT_EQ(search->numStepsToGoal(), 0u);
	EXPECT_TRUE(std::isinf(search->solutionCost));
	delete search;																					// ASan: the double free
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST(hcNode, ACopyIsIndependentOfItsOriginal)
{
	hcNode root;
	growAB(root);
	const hcNode copy(root);
	child(root, 0)->name = "renamed";
	child(*child(root, 0), 0)->init(2, child(root, 0));
	EXPECT_EQ(child(copy, 0)->name, "a");
	EXPECT_EQ(childCount(*child(copy, 0)), 1u);
	EXPECT_EQ(child(*child(copy, 0), 0)->name, "a1");
}

TEST(hcNode, AMoveIsACopy)
{
	// a move would have to re-point the children at their new node: there is none, a move copies
	hcNode root;
	growAB(root);
	const hcNode moved(std::move(root));
	EXPECT_EQ(childCount(moved), 2u);
	EXPECT_EQ(child(moved, 0)->parent, &moved);
	EXPECT_EQ(childCount(root), 2u)																	<< "the original kept";
	EXPECT_EQ(child(root, 0)->parent, &root);
}

TEST(hcNode, ReinitialisingReplacesTheSubtree)
{
	// LeakSanitizer watches the old subtree go
	hcNode root;
	growAB(root);
	root.init(1, nullptr);
	EXPECT_EQ(root.name, "noName");
	ASSERT_EQ(childCount(root), 1u);
	EXPECT_EQ(childCount(*child(root, 0)), 0u);
	EXPECT_EQ(root.getNumLeaves(), 1u);
}

TEST(hcAstarNode, ACopiedSearchTreeKeepsItsNodesAndCosts)
{
	Diamond g;
	hcAstarNode_dirGraph start(nullptr, &g.start, 0.5f);
	start.expand();
	child(start, 1)->name = "b, renamed";
	const std::unique_ptr<hcNode> copy = start.clone();
	const auto &root = dynamic_cast<const hcAstarNode_dirGraph &>(*copy);
	EXPECT_EQ(root.graphNode, &g.start);
	EXPECT_EQ(root.backwardCost, 0.5f);
	EXPECT_EQ(root.forwardCost, 3.0f);
	ASSERT_EQ(childCount(root), 2u);
	const auto *b = dynamic_cast<const hcAstarNode_dirGraph *>(child(root, 1));
	ASSERT_NE(b, nullptr)																			<< "the children as what they are";
	EXPECT_EQ(b->name, "b, renamed");
	EXPECT_EQ(b->graphNode, &g.b);
	EXPECT_EQ(b->backwardCost, 2.5f);
	EXPECT_EQ(b->parent, &root);
}

TEST(hcAstarSearch, ASearchStartsAgainFromAnotherStart)
{
	Diamond g;
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_TRUE(search.treeSearch());
	search.init(hcAstarNode_dirGraph(nullptr, &g.b, 0.0f));
	EXPECT_EQ(search.goalNode, nullptr)																<< "the solution gone";
	EXPECT_EQ(search.root->name, "b");
	ASSERT_TRUE(search.treeSearch());
	EXPECT_EQ(search.solutionCost, 1.0f);
	EXPECT_EQ(search.numStepsToGoal(), 2u);

	search.clear();
	EXPECT_EQ(search.root, nullptr);
	EXPECT_TRUE(search.pathToGoal.empty());
	EXPECT_TRUE(std::isinf(search.solutionCost));
}

TEST(hcAstarSearch, AStartGivenWithChildrenIsSearchedFromAlone)
{
	Diamond g;
	hcAstarNode_dirGraph start(nullptr, &g.start, 0.0f);
	start.expand();
	hcAstarSearch search(start);
	EXPECT_EQ(childCount(*search.root), 2u)															<< "copied as given";
	ASSERT_TRUE(search.graphSearch());
	EXPECT_EQ(search.solutionCost, 3.0f);
	EXPECT_EQ(childCount(start), 2u)																<< "the start untouched";
}

TEST(hcAstarSearch, AFringeOfInfiniteCostsEndsTheTreeSearch)
{
	hcGraphNode_YdirYweight start(4), far(4);
	start.setName("start");	start.forwardCost	= 1.0f;
	far.setName("far");		far.forwardCost		= INFINITY;
	start.setNeighbor(&far, 1.0f, 1);
	hcAstarSearch search(hcAstarNode_dirGraph(nullptr, &start, 0.0f));
	bool result = true;
	const std::string reported = errorsBy([&] { result = search.treeSearch(); });
	EXPECT_FALSE(result);
	EXPECT_NE(reported.find("no node on the fringe has a finite estimated cost"), std::string::npos)	<< reported;
}

// explicit: N1 was a pointer silently made a node; not assignable; destroyed through the base
static_assert(!std::is_convertible_v<hcNode *, hcNode>);
static_assert(!std::is_convertible_v<uint, hcAstarNodeSet>);
static_assert(!std::is_convertible_v<hcAstarNode, hcAstarSearch>);
static_assert(std::is_copy_constructible_v<hcNode> && !std::is_copy_assignable_v<hcNode>);
static_assert(std::is_copy_constructible_v<hcAstarNode_dirGraph> && !std::is_copy_assignable_v<hcAstarNode_dirGraph>);
static_assert(std::has_virtual_destructor_v<hcNode>);
static_assert(!std::is_copy_constructible_v<hcAstarSearch> && !std::is_copy_assignable_v<hcAstarSearch>);

//------------------------------------------------------------------------------------------------------------
// the graph search object, declared only before the refactoring and defined as decided

TEST(hcAstarGraphSearch, ItFindsTheGoalAndKeepsWhatItClosed)
{
	Diamond g;
	hcAstarGraphSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	const hcAstarNode *goal = search.search();
	ASSERT_NE(goal, nullptr);
	EXPECT_EQ(goal, search.goalNode);
	EXPECT_EQ(dynamic_cast<const hcAstarNode_dirGraph &>(*goal).graphNode, &g.goal);
	EXPECT_EQ(search.solutionCost, 3.0f);
	EXPECT_EQ(search.closed.numOccupiedSlots, 3u)													<< "start, a, b: expanded before the goal";
	EXPECT_TRUE(search.closed.hasElement(hcAstarNode_dirGraph(nullptr, &g.a, 0.0f)));
	EXPECT_FALSE(search.closed.hasElement(hcAstarNode_dirGraph(nullptr, &g.goal, 0.0f)));
}

TEST(hcAstarGraphSearch, ASecondSearchClosesAfresh)
{
	Diamond g;
	hcAstarGraphSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_NE(search.search(), nullptr);
	ASSERT_NE(search.search(), nullptr);
	EXPECT_EQ(search.closed.numOccupiedSlots, 3u);
	EXPECT_EQ(search.solutionCost, 3.0f);
}

TEST(hcAstarGraphSearch, AGoalBeyondReachIsNoNode)
{
	NoWayThrough g;
	hcAstarGraphSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	EXPECT_EQ(search.search(), nullptr);
	EXPECT_EQ(search.closed.numOccupiedSlots, 2u)													<< "start and a";
}

TEST(hcAstarGraphSearch, TheDumpCountsTheClosedNodes)
{
	Diamond g;
	hcAstarGraphSearch search(hcAstarNode_dirGraph(nullptr, &g.start, 0.0f));
	ASSERT_NE(search.search(), nullptr);
	const hcAstarSearch &base = search;
	const std::string printed = printedBy([&] { base.dump(); });
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcAstarGraphSearch: 3 nodes closed")	<< "through the base";
	EXPECT_NE(printed.find("Solution costs: 3.000000E+00"), std::string::npos);
}

static_assert(!std::is_copy_constructible_v<hcAstarGraphSearch> && !std::is_copy_assignable_v<hcAstarGraphSearch>);
static_assert(std::has_virtual_destructor_v<hcAstarSearch>);
