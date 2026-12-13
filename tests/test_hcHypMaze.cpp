// Tests for engine/hcHypMaze — the {4,5} tiling of the hyperbolic plane and the maze cut from it. Written with the
// unit. The tiling's measures come from the right triangle of a square's centre, an edge's midpoint and a corner
// (angles pi/4 and pi/5); the maze's rules are checked by code of the test's own, not by rulesKept(); the walls'
// outlines by the distance of their points from the floor.

#include <gtest/gtest.h>

#include "engine/hcHypMaze.h"
#include "engine/hcConstants.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <vector>

namespace {

// the maze of the default parameters, made once: its outlines take a tenth of a second
const hcHypMaze &theMaze()
{
	static const hcHypMaze maze{hcHypMaze::Parameters()};
	return maze;
}

}	// namespace

TEST(hcHypTiling, TheSquaresMeasuresAreThoseOfTheTriangleWithAnglesOfAQuarterAndAFifthOfPi)
{
	// cosh(inradius) = cos(pi/5) / sin(pi/4), cosh(circumradius) = cot(pi/4) cot(pi/5), cosh(edge/2) = cos(pi/4) / sin(pi/5)
	EXPECT_NEAR(std::cosh(hcHypTiling::inradius()), std::cos(PI / 5.0) * std::sqrt(2.0), 1e-12);
	EXPECT_NEAR(std::cosh(hcHypTiling::circumradius()), 1.0 / std::tan(PI / 5.0), 1e-12);
	EXPECT_NEAR(std::cosh(hcHypTiling::edgeLength() / 2.0), std::sqrt(0.5) / std::sin(PI / 5.0), 1e-12);
	EXPECT_DOUBLE_EQ(hcHypTiling::step(), 2.0 * hcHypTiling::inradius());
	EXPECT_NEAR(hcHypTiling::inradius(), 0.5306, 1e-4);
}

TEST(hcHypTiling, BreadthFirstTheLayersGrowAsThe45TilingDoes)
{
	const hcHypTiling tiling(5.5);
	std::vector<int> depth(tiling.tiles.size(), -1);
	std::vector<int> layer{0};
	depth[0] = 0;
	std::vector<std::size_t> sizes;
	for(int d = 0; d <= 5; ++d)
	{
		sizes.push_back(layer.size());
		std::vector<int> next;
		for(const int t : layer)
			for(const int n : tiling.tiles[static_cast<std::size_t>(t)].neighbour)
				if(n >= 0 && depth[static_cast<std::size_t>(n)] < 0)
				{
					depth[static_cast<std::size_t>(n)] = d + 1;
					next.push_back(n);
				}
		layer = next;
	}
	EXPECT_EQ(sizes, (std::vector<std::size_t>{1, 4, 12, 28, 64, 148}));
}

TEST(hcHypTiling, NeighboursShareAnEdgeBothWaysAndFiveSquaresMeetAtACorner)
{
	const hcHypTiling tiling(3.5);
	const hcHypPoint origin;
	for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
	{
		const hcHypTile &tile = tiling.tiles[i];
		for(std::size_t j = 0; j < 4; ++j)
		{
			EXPECT_NEAR(hypDistance(tile.centre, tiling.edgeMidpoint(static_cast<int>(i), static_cast<int>(j))),
						hcHypTiling::inradius(), 1e-7);
			const int n = tile.neighbour[j];
			if(n < 0)
				continue;
			EXPECT_NEAR(hypDistance(tile.centre, tiling.tiles[static_cast<std::size_t>(n)].centre), hcHypTiling::step(), 1e-7);
			const int k = tile.neighbourEdge[j];
			EXPECT_EQ(tiling.tiles[static_cast<std::size_t>(n)].neighbour[static_cast<std::size_t>(k)], static_cast<int>(i));
		}
	}
	for(const hcHypVertex &v : tiling.vertices)
		if(hypDistance(v.pos, origin) < 2.0)
			EXPECT_EQ(v.tiles.size(), 5u)														<< "a corner well inside";
}

TEST(hcHypTiling, TheTileAtAPointIsTheOneWhoseCentreIsNearest)
{
	const hcHypTiling tiling(4.0);
	for(const int t : {0, 3, 17, 60})
	{
		const hcHypTile &tile = tiling.tiles[static_cast<std::size_t>(t)];
		EXPECT_EQ(tiling.tileAt(tile.centre), t);
		EXPECT_EQ(tiling.tileAt(tile.frame(hypPolar(0.3, 0.4))), t)							<< "inside, off the centre";
		EXPECT_EQ(tiling.tileWithCentre(tile.centre), t);
		const int q = tiling.quarterTurned(t);
		ASSERT_GE(q, 0);
		const hcHypPoint turned = hcHypIsometry::rotation(PI / 2.0)(tile.centre);
		EXPECT_LT(hypDistance(tiling.tiles[static_cast<std::size_t>(q)].centre, turned), 1e-7);
	}
}

TEST(hcHypMaze, TheFloorKeepsTheRules)
{
	const hcHypMaze &maze = theMaze();
	const hcHypTiling &tiling = maze.tiling;
	EXPECT_TRUE(maze.rulesKept());
	EXPECT_GE(maze.floorCount(), hcHypMaze::minimumFloor);

	// at every corner that touches floor: five tiles, the walls one run - not none, not two
	for(const hcHypVertex &v : tiling.vertices)
	{
		if(std::none_of(v.tiles.begin(), v.tiles.end(), [&](int t){ return maze.isFloor(t); }))
			continue;
		ASSERT_EQ(v.tiles.size(), 5u);
		int runs = 0;
		for(std::size_t a = 0; a < 5; ++a)
			runs += maze.blocks(v.tiles[a]) && !maze.blocks(v.tiles[(a + 4) % 5]);
		EXPECT_EQ(runs, 1);
	}

	// no dead ends, and one floor
	std::vector<int> floor;
	for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
		if(maze.isFloor(static_cast<int>(i)))
		{
			floor.push_back(static_cast<int>(i));
			int neighbours = 0;
			for(const int n : tiling.tiles[i].neighbour)
				neighbours += maze.isFloor(n);
			EXPECT_GE(neighbours, 2)																<< "tile " << i;
		}
	std::set<int> reached{floor[0]};
	std::vector<int> stack{floor[0]};
	while(!stack.empty())
	{
		const int t = stack.back();
		stack.pop_back();
		for(const int n : tiling.tiles[static_cast<std::size_t>(t)].neighbour)
			if(maze.isFloor(n) && reached.insert(n).second)
				stack.push_back(n);
	}
	EXPECT_EQ(reached.size(), floor.size());
}

TEST(hcHypMaze, ItIsSymmetricUnderTheQuarterTurnAboutTheHouse)
{
	const hcHypMaze &maze = theMaze();
	EXPECT_EQ(maze.cells[static_cast<std::size_t>(maze.house)], hcMazeCell::house);
	EXPECT_LT(hypDistance(maze.tiling.tiles[static_cast<std::size_t>(maze.house)].centre, hcHypPoint{}), 1e-12);
	for(std::size_t i = 0; i < maze.tiling.tiles.size(); ++i)
		if(maze.isFloor(static_cast<int>(i)))
			EXPECT_TRUE(maze.isFloor(maze.tiling.quarterTurned(static_cast<int>(i))))			<< "tile " << i;
}

TEST(hcHypMaze, TheDoorTheStartAndThePowerTilesAreFloor)
{
	const hcHypMaze &maze = theMaze();
	const hcHypTile &house = maze.tiling.tiles[static_cast<std::size_t>(maze.house)];
	EXPECT_EQ(maze.doorTile, house.neighbour[static_cast<std::size_t>(maze.doorEdge)]);
	EXPECT_TRUE(maze.isFloor(maze.doorTile));
	EXPECT_TRUE(maze.isFloor(maze.playerStart));
	EXPECT_LT(maze.tiling.tiles[static_cast<std::size_t>(maze.playerStart)].centre.y, 0.0)		<< "below the house";
	for(std::size_t q = 0; q < 4; ++q)
	{
		EXPECT_TRUE(maze.isFloor(maze.powerTiles[q]));
		EXPECT_EQ(maze.tiling.quarterTurned(maze.powerTiles[q]), maze.powerTiles[(q + 1) % 4])	<< "an orbit";
	}
}

TEST(hcHypMaze, TheSameParametersMakeTheSameMaze)
{
	hcHypMaze::Parameters parameters;
	parameters.radius = 4.5;                                                       // the smallest that fits corridors
	const hcHypMaze a(parameters), b(parameters);
	EXPECT_EQ(a.cells, b.cells);
	EXPECT_EQ(a.seedUsed, b.seedUsed);
	EXPECT_TRUE(a.rulesKept());
}

TEST(hcHypMaze, TheOutlinesKeepTheirDistanceFromTheFloorInsideTheWalls)
{
	const hcHypMaze &maze = theMaze();
	const hcHypTiling &tiling = maze.tiling;
	constexpr double offset = 0.1;
	const auto outlines = maze.outlines(offset);
	ASSERT_FALSE(outlines.empty());
	EXPECT_TRUE(std::any_of(outlines.begin(), outlines.end(), [](const hcHypMaze::Outline &o){ return o.door; }));

	// the distance from a point to the floor: to the nearest edge between a floor tile and one that blocks
	const auto toFloor = [&](const hcHypPoint &p)
	{
		const int at = tiling.tileAt(p);
		double nearest = 1e9;
		for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
		{
			if(!maze.isFloor(static_cast<int>(i)) || hypDistance(tiling.tiles[i].centre, tiling.tiles[static_cast<std::size_t>(at)].centre) > 2.5)
				continue;
			const hcHypTile &tile = tiling.tiles[i];
			for(std::size_t j = 0; j < 4; ++j)
				if(maze.blocks(tile.neighbour[j]))
				{
					const hcHypPoint a = tiling.vertices[static_cast<std::size_t>(tile.vertex[(j + 3) % 4])].pos;
					const hcHypPoint b = tiling.vertices[static_cast<std::size_t>(tile.vertex[j])].pos;
					nearest = std::min(nearest, hcHypSegment(a, b).distance(p));
				}
		}
		return nearest;
	};
	int checked = 0;
	for(std::size_t o = 0; o < outlines.size(); o += 5)
		for(std::size_t k = 0; k < outlines[o].points.size(); k += 3)
		{
			const hcHypPoint &p = outlines[o].points[k];
			EXPECT_TRUE(maze.inWall(p, 0))														<< "outline " << o << " point " << k;
			EXPECT_NEAR(toFloor(p), offset, 2e-3)												<< "outline " << o << " point " << k;
			++checked;
		}
	EXPECT_GT(checked, 50);
}

TEST(hcHypMaze, TheWallFillsAreClosedFansAboutTilesThatBlock)
{
	const hcHypMaze &maze = theMaze();
	const auto fans = maze.wallFills(0.1);
	ASSERT_FALSE(fans.empty());
	for(const hcHypMaze::Fan &f : fans)
	{
		const int t = maze.tiling.tileWithCentre(f.centre);
		ASSERT_GE(t, 0);
		EXPECT_TRUE(maze.blocks(t));
		ASSERT_GE(f.rim.size(), 4u);
		EXPECT_NEAR(f.rim.front().x, f.rim.back().x, 1e-9 * f.centre.t)							<< "closed";
		EXPECT_NEAR(f.rim.front().y, f.rim.back().y, 1e-9 * f.centre.t);
	}
}
