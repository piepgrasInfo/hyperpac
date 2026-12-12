// delaunayStereographic.h: an umbrella header for the spherical Delaunay triangulation - its three units in one
// include, nothing of its own. Nothing includes it, and its .cpp is not built (refactor/README.md): this test is where
// it compiles. Included first and alone, so it must be self-contained (refactor/units/src/delaunayStereographic/plan.md).

#include "src/delaunayStereographic.h"

#include <gtest/gtest.h>

#include <type_traits>

// the three units' types, through the one include
static_assert(std::is_class_v<SphericalDelaunyTriangulation> && std::is_class_v<MaglineTriangulation>,
			  "delaunayTriangulationSpherical.h");
static_assert(std::is_class_v<DelPoint> && std::is_class_v<DelPointPayloadMag>, "delaunayTriangulationUtils.h");
static_assert(std::is_class_v<DelVert> && std::is_class_v<DelVertPayloadMag>, "delaunayVertex.h");

TEST(DelaunayStereographic, OneIncludeGivesTheTriangulationItsPointsAndTriangles)
{
	DelPoint::resetID();
	DelVert::resetID();
	DelPoint p0(Vec3D(1.0, 1.5, 0.0)), p1(Vec3D(1.0, 1.5, 0.1)), p2(Vec3D(1.0, 1.4, 0.05));
	hcSet<DelPoint> points(4);
	points.appendElement(p0);
	points.appendElement(p1);
	points.appendElement(p2);
	SphericalDelaunyTriangulation triang(4, 0);
	testing::internal::CaptureStdout();
	const bool made = triang.createTriangulation(points);
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(made);
	EXPECT_EQ(triang.vertices.numOccupiedSlots, 1u)													<< "three points, one triangle";
}
