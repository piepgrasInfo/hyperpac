// Tests for engine/hcMazeChase — the maze chase in the hyperbolic plane: pellets, steering by the screen, the frame
// carried along without a turn, the hunters' targets and modes, catching and being caught, lives and levels, and the
// layers it draws. Written with the unit. The expected values come from the rules of the game and the geometry of
// the plane, not from the code's output; the game is set up by its public state where a situation is needed.

#include <gtest/gtest.h>

#include "engine/hcMazeChase.h"
#include "engine/hcConstants.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double frame = 1.0 / 60.0;

// time going on, in frames of 0.05 s: update() cuts a frame longer than 0.1 s
void run(hcMazeChase &game, double seconds)
{
	for(double t = 0.0; t < seconds - 1e-9; t += 0.05)
		game.update(0.05);
}

// a game playing, the hunters kept at home out of the way
hcMazeChase playing()
{
	hcMazeChase game;
	game.start();
	run(game, 2.05);
	for(hcMazeChase::Hunter &h : game.hunters)
	{
		h.mode  = hcMazeChase::Mode::home;
		h.timer = 1e9;
	}
	return game;
}

// a floor tile and an edge of it whose neighbour is floor, and the one beyond it straight on is floor too
struct Way{ int tile = -1, edge = -1; };
Way straightWay(const hcHypMaze &maze, int avoid)
{
	const hcHypTiling &tiling = maze.tiling;
	for(std::size_t i = 0; i < tiling.tiles.size(); ++i)
		for(int j = 0; j < 4; ++j)
		{
			const int a = static_cast<int>(i);
			const int b = tiling.tiles[i].neighbour[static_cast<std::size_t>(j)];
			if(a == avoid || b == avoid || !maze.isFloor(a) || !maze.isFloor(b))
				continue;
			const int k = tiling.tiles[i].neighbourEdge[static_cast<std::size_t>(j)];
			if(maze.isFloor(tiling.tiles[static_cast<std::size_t>(b)].neighbour[static_cast<std::size_t>((k + 2) % 4)]))
				return {a, j};
		}
	return {};
}

}	// namespace

TEST(hcMazeChase, ANewGameWaitsWithEveryPelletInPlace)
{
	const hcMazeChase game;
	EXPECT_EQ(game.state, hcMazeChase::State::attract);
	EXPECT_EQ(game.lives, hcMazeChase::startLives);
	EXPECT_EQ(game.score, 0);

	// a pellet at each floor tile's centre but the start's and the door's, one on each edge between floor tiles
	const hcHypMaze &maze = game.maze();
	int edges = 0;
	for(std::size_t i = 0; i < maze.tiling.tiles.size(); ++i)
		if(maze.isFloor(static_cast<int>(i)))
			for(const int n : maze.tiling.tiles[i].neighbour)
				edges += maze.isFloor(n);
	EXPECT_EQ(static_cast<int>(game.pellets.size()), maze.floorCount() - 2 + edges / 2);
	EXPECT_EQ(game.pelletsLeft, static_cast<int>(game.pellets.size()));
	EXPECT_EQ(std::count_if(game.pellets.begin(), game.pellets.end(), [](const hcMazeChase::Pellet &p){ return p.power; }), 4);
	EXPECT_LT(hypDistance(game.position(game.player), maze.tiling.tiles[static_cast<std::size_t>(maze.playerStart)].centre), 1e-12);
}

TEST(hcMazeChase, EnterStartsAndTheChaseFollowsReady)
{
	hcMazeChase game;
	game.update(1.0);
	EXPECT_EQ(game.state, hcMazeChase::State::attract)											<< "nothing until Enter";
	game.start();
	EXPECT_EQ(game.state, hcMazeChase::State::ready);
	run(game, 1.9);
	EXPECT_EQ(game.state, hcMazeChase::State::ready)											<< "two seconds of it";
	run(game, 0.15);
	EXPECT_EQ(game.state, hcMazeChase::State::playing);
	game.start();
	EXPECT_EQ(game.state, hcMazeChase::State::playing)											<< "Enter does nothing during a game";
}

TEST(hcMazeChase, PausedNothingMoves)
{
	hcMazeChase game = playing();
	game.togglePause();
	const double before = game.stateTime;
	game.update(0.5);
	EXPECT_EQ(game.stateTime, before);
	game.togglePause();
	game.update(0.05);
	EXPECT_NEAR(game.stateTime - before, 0.05, 1e-12);
}

TEST(hcMazeChase, FollowedTheScreensDirectionsAreTheTilesEdgesTurnedByThePlayersQuarter)
{
	hcMazeChase game;
	for(const int q : {0, 1, 3})
	{
		game.player.quarter = q;
		for(int d = 0; d < 4; ++d)
			EXPECT_EQ(game.edgeFor(d), (d + q) % 4)												<< "quarter " << q << ", direction " << d;
	}
	game.following = false;
	game.player.quarter = 2;
	for(int d = 0; d < 4; ++d)
		EXPECT_GE(game.edgeFor(d), 0);
}

TEST(hcMazeChase, TheFrameIsCarriedAlongWithoutATurnAcrossEdges)
{
	hcMazeChase game = playing();
	const Way way = straightWay(game.maze(), game.maze().playerStart);
	ASSERT_GE(way.tile, 0);
	game.player             = hcMazeMover{};
	game.player.from        = way.tile;
	game.player.edge        = way.edge;
	game.player.quarter     = 1;
	game.player.progress    = 0.99;
	game.wanted             = -1;
	game.direction          = (way.edge - 1 + 4) % 4;

	// the frame after a frame is the one before, translated along its own way - also when it crossed into the next
	// tile, whose frame is turned against this one's
	const hcHypIsometry before = game.playerFrame();
	game.update(frame);
	ASSERT_NE(game.player.from, way.tile)														<< "crossed";
	const hcHypIsometry moved = before.inverse() * game.playerFrame();
	const double distance = 3.0 * frame * hcHypTiling::step();								// 3 tiles a second at level 1
	const hcHypIsometry expected = hcHypIsometry::translation(game.direction * PI / 2.0, distance);
	for(std::size_t i = 0; i < 3; ++i)
		for(std::size_t j = 0; j < 3; ++j)
			EXPECT_NEAR(moved.m[i][j], expected.m[i][j], 1e-9);
}

TEST(hcMazeChase, ThePlayerGoesWhereItIsSteeredEatingOnTheWay)
{
	hcMazeChase game = playing();
	const hcHypMaze &maze = game.maze();
	int open = -1;
	for(int d = 0; d < 4 && open < 0; ++d)
		if(maze.isFloor(maze.tiling.tiles[static_cast<std::size_t>(maze.playerStart)].neighbour[static_cast<std::size_t>(game.edgeFor(d))]))
			open = d;
	ASSERT_GE(open, 0);
	game.steer(open);
	game.update(frame);
	EXPECT_EQ(game.player.edge, game.edgeFor(open));
	EXPECT_EQ(game.direction, open);
	const int score = game.score;
	for(int i = 0; i < 12; ++i)																// past the edge's midpoint at 3 tiles a second
		game.update(frame);
	EXPECT_EQ(game.score, score + hcMazeChase::pelletScore);
	EXPECT_EQ(game.pelletsLeft, static_cast<int>(game.pellets.size()) - 1);

	// back the way it came, at once
	game.steer((open + 2) % 4);
	game.update(frame);
	EXPECT_EQ(game.direction, (open + 2) % 4);
}

TEST(hcMazeChase, TheHuntersScatterThenChaseOnTheirSchedule)
{
	hcMazeChase game;
	game.modeTime = 0.0;
	EXPECT_FALSE(game.chasing());
	game.modeTime = 7.5;
	EXPECT_TRUE(game.chasing());
	game.modeTime = 27.5;
	EXPECT_FALSE(game.chasing());
	game.modeTime = 1000.0;
	EXPECT_TRUE(game.chasing())																	<< "the last chase has no end";

	game.modeTime = 0.0;
	for(const hcMazeChase::Hunter &h : game.hunters)
	{
		const hcHypPoint corner = game.target(h);
		const hcHypPoint origin;
		double outermost = 0.0;
		for(std::size_t i = 0; i < game.maze().tiling.tiles.size(); ++i)
			if(game.maze().isFloor(static_cast<int>(i)))
				outermost = std::max(outermost, hypDistance(game.maze().tiling.tiles[i].centre, origin));
		EXPECT_GT(hypDistance(corner, origin), outermost)										<< "beyond the maze";
	}
}

TEST(hcMazeChase, EachHunterChasesInItsOwnWay)
{
	hcMazeChase game;
	game.modeTime = 10.0;
	const hcHypPoint at = game.position(game.player);
	const double step = hcHypTiling::step();
	EXPECT_LT(hypDistance(game.target(game.hunters[0]), at), 1e-12)							<< "the hound: the player";
	EXPECT_NEAR(hypDistance(game.target(game.hunters[1]), at), 3.0 * step, 1e-9)				<< "the lurker: three steps ahead";

	// the mirror: the hound's place reflected in the point one and a half steps ahead
	const hcHypPoint pivot = game.playerFrame()(hypPolar(game.direction * PI / 2.0, 1.5 * step));
	const hcHypPoint mirrored = game.target(game.hunters[2]);
	const hcHypPoint hound = game.position(game.hunters[0]);
	EXPECT_NEAR(hypDistance(pivot, mirrored), hypDistance(pivot, hound), 1e-9);
	EXPECT_LT(hypDistance(hypLerp(hound, mirrored, 0.5), pivot), 1e-9);

	// the drifter: the player from afar, its corner when near
	hcMazeChase::Hunter drifter = game.hunters[3];
	drifter.mode = hcMazeChase::Mode::roaming;
	drifter.mover.from = game.player.from;
	game.modeTime = 0.0;
	const hcHypPoint corner = game.target(drifter);
	game.modeTime = 10.0;
	EXPECT_LT(hypDistance(game.target(drifter), corner), 1e-12);
}

TEST(hcMazeChase, APowerPelletFrightensTheHuntersAndAFrightenedOneIsEaten)
{
	hcMazeChase game = playing();
	const hcHypMaze &maze = game.maze();
	const int power = maze.powerTiles[0];
	int from = -1, edge = -1;
	for(std::size_t j = 0; j < 4 && from < 0; ++j)
	{
		const int n = maze.tiling.tiles[static_cast<std::size_t>(power)].neighbour[j];
		if(maze.isFloor(n))
		{
			from = n;
			edge = maze.tiling.tiles[static_cast<std::size_t>(power)].neighbourEdge[j];
		}
	}
	ASSERT_GE(from, 0);
	game.player = hcMazeMover{from, edge, 0.95, 0, -1};
	game.hunters[0].mode = hcMazeChase::Mode::roaming;
	game.hunters[0].mover = hcMazeMover{maze.doorTile, -1, 0.0, 0, -1};
	const int score = game.score;
	game.update(frame * 6);
	EXPECT_EQ(game.score, score + hcMazeChase::powerScore);
	EXPECT_GT(game.frightTime, 0.0);
	for(const hcMazeChase::Hunter &h : game.hunters)
		EXPECT_TRUE(h.frightened);

	game.hunters[1].mode = hcMazeChase::Mode::roaming;
	game.hunters[1].mover = game.player;
	game.update(frame);
	EXPECT_EQ(game.hunters[1].mode, hcMazeChase::Mode::eyes);
	EXPECT_EQ(game.score, score + hcMazeChase::powerScore + 200);
}

TEST(hcMazeChase, CaughtThePlayerLosesALifeAndTheLastEndsTheGame)
{
	hcMazeChase game = playing();
	const auto catchIt = [&]
	{
		game.hunters[0].mode = hcMazeChase::Mode::roaming;
		game.hunters[0].frightened = false;
		game.hunters[0].mover = game.player;
		game.update(frame);
		EXPECT_EQ(game.state, hcMazeChase::State::dying);
		run(game, 2.0);
	};
	catchIt();
	EXPECT_EQ(game.lives, hcMazeChase::startLives - 1);
	EXPECT_EQ(game.state, hcMazeChase::State::ready);
	EXPECT_EQ(game.player.from, game.maze().playerStart)										<< "back at the start";
	run(game, 2.1);
	catchIt();
	run(game, 2.1);
	catchIt();
	EXPECT_EQ(game.lives, 0);
	EXPECT_EQ(game.state, hcMazeChase::State::over);
	EXPECT_EQ(game.highScore, game.score);
	game.start();
	EXPECT_EQ(game.state, hcMazeChase::State::ready);
	EXPECT_EQ(game.lives, hcMazeChase::startLives);
}

TEST(hcMazeChase, TheLastPelletClearsTheLevelAndTheNextHasThemAllAgain)
{
	hcMazeChase game = playing();
	const Way way = straightWay(game.maze(), -1);
	ASSERT_GE(way.tile, 0);
	game.player = hcMazeMover{way.tile, way.edge, 0.45, 0, -1};
	const hcHypPoint mid = game.maze().tiling.edgeMidpoint(way.tile, way.edge);
	for(hcMazeChase::Pellet &p : game.pellets)
		p.eaten = hypDistance(p.pos, mid) > 1e-9;                                       // all but the edge's
	game.pelletsLeft = static_cast<int>(std::count_if(game.pellets.begin(), game.pellets.end(),
													  [](const hcMazeChase::Pellet &p){ return !p.eaten; }));
	ASSERT_EQ(game.pelletsLeft, 1);
	game.update(frame * 3);
	EXPECT_EQ(game.state, hcMazeChase::State::cleared);
	run(game, 2.1);
	EXPECT_EQ(game.level, 2);
	EXPECT_EQ(game.state, hcMazeChase::State::ready);
	EXPECT_EQ(game.pelletsLeft, static_cast<int>(game.pellets.size()));
}

TEST(hcMazeChase, TenThousandPointsGiveALifeOnce)
{
	hcMazeChase game = playing();
	game.score = hcMazeChase::extraLifeScore - 5;
	const Way way = straightWay(game.maze(), game.maze().playerStart);
	game.player = hcMazeMover{way.tile, way.edge, 0.45, 0, -1};
	game.update(frame * 3);
	EXPECT_EQ(game.lives, hcMazeChase::startLives + 1);
	EXPECT_TRUE(game.extraLifeGiven);
}

TEST(hcMazeChase, TheZoomGoesFromTheClosestViewToASeventhOfItInSteps)
{
	hcMazeChase game;
	EXPECT_EQ(game.zoom, 1.0)																	<< "the closest at the start";
	EXPECT_EQ(game.viewpoint(), 1.0)															<< "the Poincaré disc";
	game.zoomIn();
	EXPECT_EQ(game.zoom, 1.0)																	<< "no closer";
	game.zoomOut();
	EXPECT_DOUBLE_EQ(game.zoom, 0.8);
	EXPECT_DOUBLE_EQ(game.viewpoint(), 1.5);
	for(int i = 0; i < 20; ++i)
		game.zoomOut();
	EXPECT_EQ(game.zoom, hcMazeChase::minZoom);
	EXPECT_DOUBLE_EQ(game.viewpoint(), 2.0 / 0.15 - 1.0);
}

TEST(hcMazeChase, ZoomedOutWhatIsNearShrinksByTheZoomAndTheMazesRimComesIntoSight)
{
	hcMazeChase game;
	const hcHypMaze &maze = game.maze();
	const hcHypIsometry camera = game.camera();
	// the scale at the player's place is half the zoom: 1 / (1 + s)
	const hcHypPoint near = game.playerFrame()(hypPolar(0.0, 1e-6));
	game.zoom = 0.5;
	EXPECT_NEAR(hypProject(camera(near), game.viewpoint())[0] / 1e-6, 0.25, 1e-6);

	// seen from the house, the farthest floor tile is at the rim at the closest zoom and well inside it at the farthest
	double outermost = 0.0;
	const hcHypPoint origin;
	for(std::size_t i = 0; i < maze.tiling.tiles.size(); ++i)
		if(maze.isFloor(static_cast<int>(i)))
			outermost = std::max(outermost, hypDistance(maze.tiling.tiles[i].centre, origin));
	const hcHypPoint far = hypPolar(0.0, outermost);
	EXPECT_GT(hypProject(far, 1.0)[0], 0.98);
	game.zoom = hcMazeChase::minZoom;
	EXPECT_LT(hypProject(far, game.viewpoint())[0], 0.9);
}

TEST(hcMazeChase, TheLayersAreInTheDiscAndTheirIndicesFit)
{
	hcMazeChase game = playing();
	for(const bool following : {true, false})
	for(const double zoom : {1.0, hcMazeChase::minZoom})
	{
		game.following = following;
		game.zoom = zoom;
		const auto layers = game.draw(0.5, 0.9);
		ASSERT_GT(layers.size(), 5u);
		EXPECT_TRUE(layers.front().triangles)													<< "the disc first";
		for(const hcMazeLayer &layer : layers)
		{
			const std::size_t n = layer.xy.size() / 2;
			EXPECT_EQ(layer.indices.size() % (layer.triangles ? 3 : 2), 0u);
			for(const unsigned int i : layer.indices)
				ASSERT_LT(i, n);
			for(std::size_t i = 0; i < n; ++i)
			{
				const double u = layer.xy[2 * i] / 0.5, v = layer.xy[2 * i + 1] / 0.9;
				ASSERT_LE(u * u + v * v, 1.0 + 1e-5)											<< "in the disc";
			}
		}
	}
}

TEST(hcMazeChase, TheTextsSayWhereTheGameIs)
{
	hcMazeChase game;
	EXPECT_NE(game.messageText().find("Enter"), std::string::npos);
	EXPECT_EQ(game.statusText(), "SCORE 0    HIGH 0    LEVEL 1    LIVES 3");
	game.start();
	EXPECT_EQ(game.messageText(), "READY");
	run(game, 2.1);
	EXPECT_EQ(game.messageText(), "");
}
