// hcWrapTriangle: Jonathan Shewchuk's Triangle wrapped for the spherical Delaunay triangulation - the points'
// stereographic projections in, a planar Delaunay triangulation and its neighbours out, made into DelVert triangles.
// Characterization first, against the code as it was (refactor/units/src/wrTriangle/plan.md).

#include <gtest/gtest.h>

#include "src/wrTriangle.h"
#include "engine/hcConstants.h"
#include "engine/hcProjection.h"

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

namespace {

// six points around (1.5, 0.15), projected onto the plane tangent there
class WrapTriangle : public ::testing::Test
{
protected:
	const double pos[6][2] = {{1.5, 0.0}, {1.5, 0.3}, {1.2, 0.15}, {1.8, 0.15}, {1.4, -0.2}, {1.6, 0.4}};
	std::vector<std::unique_ptr<DelPoint>> points;
	hcProjectionStereo projection{Vec2D(1.5, 0.15), Vec3D(0.0, 0.0, 0.0), 1.0};
	hcSetStorage<DelPointPr> projected{8};

	void SetUp() override
	{
		DelPoint::resetID();
		DelVert::resetID();
		for (const auto &p : pos)
			points.push_back(std::make_unique<DelPoint>(Vec3D(r_sol, p[0], p[1])));
		for (const auto &p : points)
			projected.appendElement(*std::make_unique<DelPointPr>(p.get(), &projection).release());
	}
};

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

}	// namespace

TEST_F(WrapTriangle, ANewWrapperHasNothing)
{
	const hcWrapTriangle wrapper;
	EXPECT_EQ(wrapper.in.numberofpoints, 0);
	EXPECT_EQ(wrapper.in.pointlist, nullptr);
	EXPECT_EQ(wrapper.out.numberoftriangles, 0);
	EXPECT_EQ(wrapper.out.trianglelist, nullptr);
	EXPECT_EQ(wrapper.vorout.pointlist, nullptr);
	EXPECT_TRUE(wrapper.delPointArray.empty());
}

TEST_F(WrapTriangle, ThePointsGoInAsTheirPlanarPositionsWithTheirPoints)
{
	// WT1: the wrapper freed nothing - Triangle's lists and its own leaked (LeakSanitizer); these run under it now
	hcWrapTriangle wrapper;
	wrapper.init(projected);
	ASSERT_EQ(wrapper.in.numberofpoints, 6);
	for (int i = 0; i < 6; ++i)
	{
		EXPECT_DOUBLE_EQ(wrapper.in.pointlist[2 * i], projected[static_cast<uint>(i)].planarPos[0]);
		EXPECT_DOUBLE_EQ(wrapper.in.pointlist[2 * i + 1], projected[static_cast<uint>(i)].planarPos[1]);
		EXPECT_EQ(wrapper.delPointArray[i], points[static_cast<size_t>(i)].get());
	}
}

TEST_F(WrapTriangle, TriangleGivesTheDelaunayTrianglesAndTheirNeighbours)
{
	hcWrapTriangle wrapper;
	wrapper.init(projected);
	const std::string out = quietly([&] { wrapper.triang(); });
	EXPECT_NE(out.find("Mesh triangles: 6"), std::string::npos)										<< out;
	ASSERT_EQ(wrapper.out.numberoftriangles, 6)														<< "6 points, 4 on the hull: 2*6 - 2 - 4";
	ASSERT_NE(wrapper.out.trianglelist, nullptr);
	ASSERT_NE(wrapper.out.neighborlist, nullptr)													<< "the n switch";
	for (int t = 0; t < 6; ++t)
		for (int c = 0; c < 3; ++c)
		{
			EXPECT_GE(wrapper.out.trianglelist[3 * t + c], 0)										<< "the z switch: from 0";
			EXPECT_LT(wrapper.out.trianglelist[3 * t + c], 6);
			EXPECT_GE(wrapper.out.neighborlist[3 * t + c], -1)										<< "-1 on the hull";
			EXPECT_LT(wrapper.out.neighborlist[3 * t + c], 6);
		}
}

TEST_F(WrapTriangle, TheTrianglesAreMadeFromTheirPointsAndLinked)
{
	hcWrapTriangle wrapper;
	wrapper.init(projected);
	hcSetStorage<DelVert> vertices(2);
	const std::string out = quietly([&] {
		wrapper.triang();
		wrapper.createDelVertices(vertices, 1);
	});
	EXPECT_NE(out.find("Export triangles to DelVertices"), std::string::npos)						<< out;
	ASSERT_EQ(vertices.numOccupiedSlots, 6u);
	for (uint t = 0; t < 6; ++t)
	{
		const DelVert &v = vertices[t];
		std::set<DelPoint *> fromTriangle, fromVertex = {v.point0, v.point1, v.point2};
		for (int c = 0; c < 3; ++c)
			fromTriangle.insert(wrapper.delPointArray[wrapper.out.trianglelist[3 * t + c]]);
		EXPECT_EQ(fromVertex, fromTriangle)																<< "triangle " << t;
		EXPECT_NE(v.payload, nullptr)																	<< "a field-line triangulation's";
		uint linked = 0, hull = 0;
		for (int c = 0; c < 3; ++c)
			hull += wrapper.out.neighborlist[3 * t + c] == -1 ? 1u : 0u;
		for (DelVert *n : {v.vert0, v.vert1, v.vert2})
			if (n != nullptr)
			{
				++linked;
				EXPECT_TRUE(v.shareEdge(*n));
			}
		EXPECT_EQ(linked + hull, 3u)																	<< "triangle " << t;
	}
}

TEST_F(WrapTriangle, AWrapperInitialisedAgainTakesTheNewPoints)
{
	// WT5: clear(triangulateio &) freed the point array, and clear() calls it for in, out and vorout - a second
	// init() freed it three times (ASan: double-free)
	hcWrapTriangle wrapper;
	wrapper.init(projected);
	wrapper.init(projected);
	ASSERT_EQ(wrapper.in.numberofpoints, 6);
	EXPECT_EQ(wrapper.delPointArray[5], points[5].get());
}

TEST_F(WrapTriangle, APlainTriangulationsTrianglesCarryNoPayload)
{
	// WT3: every triangle got a field-line payload (triangulation 1), whatever the triangulation
	hcWrapTriangle wrapper;
	wrapper.init(projected);
	hcSetStorage<DelVert> vertices(2);
	quietly([&] {
		wrapper.triang();
		wrapper.createDelVertices(vertices, 0);
	});
	ASSERT_EQ(vertices.numOccupiedSlots, 6u);
	for (uint t = 0; t < 6; ++t)
		EXPECT_EQ(vertices[t].payload, nullptr)														<< "triangle " << t;
}

TEST_F(WrapTriangle, WithoutTrianglesNothingIsMade)
{
	hcWrapTriangle wrapper;
	hcSetStorage<DelVert> vertices(2);
	testing::internal::CaptureStderr();
	quietly([&] { wrapper.createDelVertices(vertices, 0); });
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("Number of triangles = 0"), std::string::npos)								<< err;
	EXPECT_EQ(vertices.numOccupiedSlots, 0u);
}

TEST_F(WrapTriangle, ItsDumpGivesTheCounts)
{
	hcWrapTriangle wrapper;
	const std::string out = quietly([&] { wrapper.dump(wrapper.in); });
	EXPECT_NE(out.find("# points:\t\t0\n"), std::string::npos)										<< out;
	EXPECT_NE(out.find("# edges:\t\t0\n"), std::string::npos)										<< out;
}

// WT4: the copies were the compiler's - the malloc'd lists shared, freed twice with WT1's destructor. Nothing copies a
// wrapper.
static_assert(!std::is_copy_constructible_v<hcWrapTriangle> && !std::is_copy_assignable_v<hcWrapTriangle>,
			  "a wrapper is not copied");

// WT2: the switches were {'z', 'n'} with no NUL, and Triangle reads its switch string to a NUL - past the array into
// the stack. Not observable on demand (Triangle is built without the sanitizers); the constant is checked instead.
static_assert(sizeof(hcWrapTriangle::triangleSwitches) == 3 && hcWrapTriangle::triangleSwitches[0] == 'z'
			  && hcWrapTriangle::triangleSwitches[1] == 'n' && hcWrapTriangle::triangleSwitches[2] == '\0',
			  "z (from 0) and n (neighbours), terminated");

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_move_constructible_v<hcWrapTriangle> && !std::is_move_assignable_v<hcWrapTriangle>,
			  "nor moved: the structs' lists have one owner");

TEST_F(WrapTriangle, AWrapperUsedTwiceFreesItsFirstTriangulation)
{
	// under LeakSanitizer: init() frees the first run's lists, Triangle's included
	hcWrapTriangle wrapper;
	hcSetStorage<DelVert> vertices(2);
	quietly([&] {
		wrapper.init(projected);
		wrapper.triang();
		wrapper.init(projected);
		EXPECT_EQ(wrapper.out.trianglelist, nullptr)													<< "the first run's freed";
		wrapper.triang();
		wrapper.createDelVertices(vertices, 0);
	});
	EXPECT_EQ(wrapper.out.numberoftriangles, 6);
	EXPECT_EQ(vertices.numOccupiedSlots, 6u);
}
