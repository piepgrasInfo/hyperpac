// DelVert and its payloads: a triangle of a spherical Delaunay triangulation - its points in counter-clockwise order,
// its circumcentre's direction, area and flatness, its three neighbours - and, for field lines, the mean field and the
// flux through it. Characterization first, against the code as it was (refactor/units/src/delaunayVertex/plan.md).

#include <gtest/gtest.h>

#include "src/delaunayVertex.h"
#include "engine/hcConstants.h"
#include "engine/math/hcFunction.h"
#include "src/delaunayTriangulationUtils.h"
#include "engine/math/hcVec.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>

namespace {

Vec3D unit(double theta, double phi) { return Vec3D(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta)); }

Vec3D cross(const Vec3D &a, const Vec3D &b)
{
	return Vec3D(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
}

double dot(const Vec3D &a, const Vec3D &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

double angle(const Vec3D &a, const Vec3D &b)
{
	return acos(std::max(-1.0, std::min(1.0, dot(a, b) / sqrt(dot(a, a) * dot(b, b)))));
}

bool near(const Vec3D &a, const Vec3D &b, double eps = 1E-6)
{
	return fabs(a[0] - b[0]) < eps && fabs(a[1] - b[1]) < eps && fabs(a[2] - b[2]) < eps;
}

std::string printed(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

// L'Huilier: the spherical excess from the sides, times r^2
double lhuilier(double a, double b, double c, double r)
{
	const double s = (a + b + c) / 2.0;
	const double t = tan(s / 2) * tan((s - a) / 2) * tan((s - b) / 2) * tan((s - c) / 2);
	return 4 * atan(sqrt(t)) * r * r;
}

class DelaunayVertices : public ::testing::Test
{
protected:
	// a triangle near the equator: a and b on it, c north of them; d south of a-b
	DelPoint a{Vec3D(r_sol, 1.5, 0.0)}, b{Vec3D(r_sol, 1.5, 0.3)}, c{Vec3D(r_sol, 1.2, 0.15)}, d{Vec3D(r_sol, 1.8, 0.15)};

	void SetUp() override { DelVert::resetID(); }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the triangle

TEST_F(DelaunayVertices, ATrianglesPointsGoCounterClockwise)
{
	// the first point kept when it is left of the other two's arc - det(p0, p1, p2) > 0 - else the first two swapped
	const DelVert v(&a, &b, &c, 0);
	const bool aLeft = dot(a.coordsCart, cross(b.coordsCart, c.coordsCart)) > 1E-8;
	EXPECT_EQ(v.point0, aLeft ? &a : &b);
	EXPECT_EQ(v.point1, aLeft ? &b : &a);
	EXPECT_EQ(v.point2, &c);
	EXPECT_GT(dot(v.point0->coordsCart, cross(v.point1->coordsCart, v.point2->coordsCart)), 0.0)	<< "counter-clockwise";

	const DelVert w(&b, &a, &c, 0);
	EXPECT_EQ(w.point0, v.point0)																	<< "the same order either way";
	EXPECT_EQ(w.point1, v.point1);
}

TEST_F(DelaunayVertices, ItsVectorIsTheCircumcentresDirection)
{
	const DelVert v(&a, &b, &c, 0);
	const Vec3D &p0 = v.point0->coordsCart, &p1 = v.point1->coordsCart, &p2 = v.point2->coordsCart;
	Vec3D n = cross(Vec3D(p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]), Vec3D(p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]));
	const double len = sqrt(dot(n, n));
	n = Vec3D(n[0] / len, n[1] / len, n[2] / len);
	EXPECT_TRUE(near(v, n, 1E-6))																	<< "the normal of the triangle's plane";
	EXPECT_NEAR(v.circumRadius, angle(p0, n), 1E-6)												<< "the angle to its points";
	EXPECT_NEAR(angle(p1, n), angle(p0, n), 1E-6);
	EXPECT_NEAR(angle(p2, n), angle(p0, n), 1E-6);
}

TEST_F(DelaunayVertices, ItsAreaIsLHuiliersAndItsFlatnessTheLongestSideOverIt)
{
	DelVert v(&a, &b, &c, 0);
	const double ab = angle(a.coordsCart, b.coordsCart), bc = angle(b.coordsCart, c.coordsCart),
				 ca = angle(c.coordsCart, a.coordsCart);
	const double area = lhuilier(ab, bc, ca, r_sol);
	EXPECT_NEAR(v.computeArea_double(), area, area * 1E-5);
	EXPECT_NEAR(v.area, area, area * 1E-5);
	const double longest = std::max(ab, std::max(bc, ca));
	EXPECT_NEAR(v.flatness, longest * r_sol * r_sol / area, v.flatness * 1E-5);
	EXPECT_NEAR(v.getMaxSideLength(), longest, 1E-6);
	EXPECT_NEAR(v.getMinSideLength(), std::min(ab, std::min(bc, ca)), 1E-6);
}

TEST_F(DelaunayVertices, ANewTriangleHasItsIdItsRadiusAndNoNeighbours)
{
	const DelVert v(&a, &b, &c, 0);
	const DelVert w(&a, &b, &d, 0);
	EXPECT_EQ(v.id, 0u);
	EXPECT_EQ(w.id, 1u);
	EXPECT_FLOAT_EQ(v.radius, static_cast<float>(r_sol));
	EXPECT_EQ(v.vert0, nullptr);
	EXPECT_EQ(v.vert1, nullptr);
	EXPECT_EQ(v.vert2, nullptr);
	EXPECT_FALSE(v.marked);
	EXPECT_TRUE(v.isOnBoundary());
	EXPECT_EQ(v.payload, nullptr)																	<< "triangulation 0";
}

TEST_F(DelaunayVertices, TriangulationOneCarriesAFieldLinePayload)
{
	// DV1: the payload was deleted through its base, which had no virtual destructor (ASan: new-delete-type-mismatch)
	const DelVert v(&a, &b, &c, 1);
	auto *mag = dynamic_cast<DelVertPayloadMag *>(v.payload.get());
	ASSERT_NE(mag, nullptr);
	EXPECT_EQ(mag->parent, &v);
	EXPECT_FALSE(mag->isPartOfFluxube);
}

TEST_F(DelaunayVertices, MembershipIsByIdentity)
{
	DelVert v(&a, &b, &c, 0);
	DelPoint aCopy{Vec3D(r_sol, 1.5, 0.0)};
	EXPECT_TRUE(v.hasMember(a));
	EXPECT_TRUE(v.hasMember(c));
	EXPECT_FALSE(v.hasMember(d));
	EXPECT_FALSE(v.hasMember(aCopy))																<< "the same position, another point";
}

TEST_F(DelaunayVertices, APointInsideTheCircumcircleIsInIt)
{
	DelVert v(&a, &b, &c, 0);
	const DelPoint inside{Vec3D(r_sol, 1.4, 0.15)};
	const DelPoint outside{Vec3D(r_sol, 1.0, 1.0)};
	EXPECT_TRUE(v.isPointInCircumSphere(inside));
	EXPECT_FALSE(v.isPointInCircumSphere(outside));
	EXPECT_FALSE(v.isPointInCircumSphere(a))														<< "on it: not inside";
}

TEST_F(DelaunayVertices, TwoTrianglesShareAnEdgeByTheirPointsPositions)
{
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a, &b, &d, 0);
	DelPoint e{Vec3D(r_sol, 1.6, 0.6)};
	DelVert x(&b, &e, &d, 0);
	EXPECT_TRUE(v.shareEdge(w));
	EXPECT_FALSE(v.shareEdge(x))																	<< "one point only";
}

TEST_F(DelaunayVertices, NeighboursAreLinkedOppositeTheirOwnPoint)
{
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a, &b, &d, 0);
	ASSERT_TRUE(v.setNeighbor(&w));
	// the neighbour sits opposite the point it does not have: c in v, d in w
	DelVert *const *slotV[3] = {&v.vert0, &v.vert1, &v.vert2};
	DelPoint *pointsV[3] = {v.point0, v.point1, v.point2};
	for (int i = 0; i < 3; ++i)
		EXPECT_EQ(*slotV[i], pointsV[i] == &c ? &w : nullptr)										<< "slot " << i;
	DelVert *const *slotW[3] = {&w.vert0, &w.vert1, &w.vert2};
	DelPoint *pointsW[3] = {w.point0, w.point1, w.point2};
	for (int i = 0; i < 3; ++i)
		EXPECT_EQ(*slotW[i], pointsW[i] == &d ? &v : nullptr)										<< "slot " << i;
	EXPECT_TRUE(v.isNeighborOf(w));
	EXPECT_TRUE(w.isNeighborOf(v));
	EXPECT_TRUE(v.isOnBoundary())																	<< "two sides open";

	testing::internal::CaptureStderr();
	EXPECT_FALSE(v.setNeighbor(&w))																<< "the slot taken";
	DelPoint e{Vec3D(r_sol, 1.6, 0.6)};
	DelVert x(&b, &e, &d, 0);
	EXPECT_FALSE(v.setNeighbor(&x))																<< "no edge shared";
	const std::string out = testing::internal::GetCapturedStderr();
	EXPECT_NE(out.find("already occupied"), std::string::npos)										<< out;
	EXPECT_NE(out.find("do not share an edge"), std::string::npos)									<< out;
}

TEST_F(DelaunayVertices, TrianglesThatAreNotNeighboursAreNot)
{
	// DV3: isNeighborOf fell off its end when the other did not list this one - the program trapped (SIGILL)
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a, &b, &d, 0);
	EXPECT_FALSE(v.isNeighborOf(w));
	EXPECT_FALSE(w.isNeighborOf(v));
}

TEST_F(DelaunayVertices, AnEdgeSharedByPositionOnlyIsReportedNotTheEndOfTheProgram)
{
	// DV6: two points at one position - shareEdge compares positions, the slots identity - and setNeighbor ended the
	// program ("this function is corrupt", exit 1)
	DelPoint a2{Vec3D(r_sol, 1.5, 0.0)}, b2{Vec3D(r_sol, 1.5, 0.3)};
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a2, &b2, &d, 0);
	ASSERT_TRUE(v.shareEdge(w));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(v.setNeighbor(&w));
	const std::string out = testing::internal::GetCapturedStderr();
	EXPECT_NE(out.find("not by their points"), std::string::npos)									<< out;
	EXPECT_TRUE(v.isOnBoundary() && v.vert0 == nullptr && v.vert1 == nullptr && v.vert2 == nullptr);
}

TEST_F(DelaunayVertices, AOneSidedNeighbourIsReportedNotTheEndOfTheProgramWhenDebugging)
{
	// DV6: with debugTriang set, isNeighborOf ended the program for a neighbourship only the other side has
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a, &b, &d, 0);
	w.vert2 = &v;																					// w lists v, v not w
	const bool keep = debugTriang;
	debugTriang = true;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool neighbours = v.isNeighborOf(w);
	testing::internal::GetCapturedStdout();
	const std::string out = testing::internal::GetCapturedStderr();
	debugTriang = keep;
	EXPECT_FALSE(neighbours);
	EXPECT_NE(out.find("though not vice versa"), std::string::npos)									<< out;
}

TEST_F(DelaunayVertices, AnEdgeIsLeftOfAPointByItsReversedArc)
{
	// edge 0 is point1 -> point2's side: the point is asked whether it is left of point2 -> point1
	DelVert v(&a, &b, &c, 0);
	DelPoint far{Vec3D(r_sol, 1.6, 2.0)};
	for (uint edge = 0; edge < 3; ++edge)
	{
		DelPoint *from[3] = {v.point2, v.point0, v.point1}, *to[3] = {v.point1, v.point2, v.point0};
		EXPECT_EQ(v.isEdgeLeftOfPoint(edge, far), far.isLeftOf(*from[edge], *to[edge]))			<< "edge " << edge;
	}
	EXPECT_FALSE(v.isEdgeLeftOfPoint(0, *v.point1))												<< "its own end";
	testing::internal::CaptureStderr();
	EXPECT_FALSE(v.isEdgeLeftOfPoint(3, far));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("out of bounds"), std::string::npos);
}

TEST_F(DelaunayVertices, TheDeletionListHoldsTheTrianglesWhoseCircleHoldsThePoint)
{
	DelVert v(&a, &b, &c, 0);
	DelVert w(&a, &b, &d, 0);
	ASSERT_TRUE(v.setNeighbor(&w));
	const DelPoint inV{Vec3D(r_sol, 1.4, 0.15)};
	DelVert *list[4] = {};
	uint wp = 0;
	v.createDeletionList(wp, list, inV);
	ASSERT_GE(wp, 1u);
	EXPECT_EQ(list[0], &v);
	EXPECT_EQ(wp, w.isPointInCircumSphere(inV) ? 2u : 1u)											<< "the neighbour only if its circle holds it too";
	EXPECT_TRUE(v.isOnList(list, wp));
	EXPECT_FALSE(v.isOnList(list, 0));
}

TEST_F(DelaunayVertices, ItFindsTwoOfItsPointsInAList)
{
	DelVert v(&a, &b, &c, 0);
	DelPoint *list[3] = {&d, &c, &a};
	DelPoint *p1 = nullptr, *p2 = nullptr;
	EXPECT_TRUE(v.getPointsToTriangulate(list, 3, p1, p2));
	EXPECT_EQ(p1, &c);
	EXPECT_EQ(p2, &a);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(v.getPointsToTriangulate(list, 2, p1, p2))										<< "one only";
	EXPECT_NE(testing::internal::GetCapturedStderr().find("does not contain two points"), std::string::npos);
}

TEST_F(DelaunayVertices, TheBarycentreIsTheMeanDirectionAtTheFirstPointsRadius)
{
	DelVert v(&a, &b, &c, 0);
	Vec3D centre;
	v.getBarycenter(centre);
	const Vec3D mean(a.coordsCart[0] + b.coordsCart[0] + c.coordsCart[0], a.coordsCart[1] + b.coordsCart[1] + c.coordsCart[1],
					 a.coordsCart[2] + b.coordsCart[2] + c.coordsCart[2]);
	EXPECT_DOUBLE_EQ(centre[0], v.point0->coordsSpher[0]);
	EXPECT_NEAR(angle(unit(centre[1], centre[2]), mean), 0.0, 1E-6);
}

TEST_F(DelaunayVertices, ItsSidesComeWithTheirPoints)
{
	DelVert v(&a, &b, &c, 0);
	DelPoint *p0 = nullptr, *p1 = nullptr;
	const float longest = v.getMaxSideLength(&p0, &p1);
	EXPECT_FLOAT_EQ(longest, v.getMaxSideLength());
	EXPECT_FLOAT_EQ(p0->dist(*p1), longest);
	DelPoint *q0 = nullptr, *q1 = nullptr;
	v.getPointsOfLongestSide(&q0, &q1);
	EXPECT_EQ(q0, p0);
	EXPECT_EQ(q1, p1);
	const float shortest = v.getMinSideLength(&p0, &p1);
	EXPECT_FLOAT_EQ(shortest, v.getMinSideLength());
	EXPECT_FLOAT_EQ(p0->dist(*p1), shortest);
}

TEST_F(DelaunayVertices, ItsDumpsGiveItsPointsNeighboursAndFlatness)
{
	DelVert v(&a, &b, &c, 0);
	const std::string out = printed([&] { v.dump(); });
	EXPECT_NE(out.find("Dump Vertex 0:"), std::string::npos)										<< out;
	EXPECT_NE(out.find("v0: -1\nv1: -1\nv2: -1\n"), std::string::npos)								<< out;

	char buffer[512] = {};
	FILE *file = fmemopen(buffer, sizeof(buffer), "w");
	ASSERT_NE(file, nullptr);
	v.dumpToFile(file);
	fclose(file);
	const std::string text(buffer);
	EXPECT_EQ(text.find("---------------------- Vertex 0:\np0: "), 0u)								<< text;
	EXPECT_NE(text.find("Flatness: "), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// the field-line payload

TEST_F(DelaunayVertices, AFieldLinePayloadStartsWithoutFlux)
{
	// DV5: the flux was indeterminate until getFlux() - and the triangulation and fluxtube sum it
	const DelVert v(&a, &b, &c, 1);
	const auto &mag = *static_cast<const DelVertPayloadMag *>(v.payload.get());
	EXPECT_EQ(mag.flux, 0.0f);
	EXPECT_FALSE(mag.isPartOfFluxube);
}

TEST_F(DelaunayVertices, AClonedFieldLinePayloadNamesTheSameTriangleWithItsValues)
{
	// DV4: the copy passed its own uninitialised parent to the base (0x8000000000000006 in the probe) and dropped
	// isPartOfFluxube
	const DelVert v(&a, &b, &c, 1);
	auto &mag = *static_cast<DelVertPayloadMag *>(v.payload.get());
	mag.isPartOfFluxube = true;
	mag.flux = 2.5f;
	const std::unique_ptr<DelVertPayload> clone(mag.clone());
	const auto *copy = dynamic_cast<const DelVertPayloadMag *>(clone.get());
	ASSERT_NE(copy, nullptr);
	EXPECT_EQ(copy->parent, &v);
	EXPECT_TRUE(copy->isPartOfFluxube);
	EXPECT_EQ(copy->flux, 2.5f);
}

TEST_F(DelaunayVertices, TheMeanFieldAndTheFlux)
{
	DelPoint fa(Vec3D(r_sol, 1.5, 0.0), Vec3D(2.0, 0.0, 0.0)), fb(Vec3D(r_sol, 1.5, 0.3), Vec3D(4.0, 0.0, 0.0)),
			 fc(Vec3D(r_sol, 1.2, 0.15), Vec3D(6.0, 0.0, 0.0));
	DelVert v(&fa, &fb, &fc, 1);
	auto &mag = *static_cast<DelVertPayloadMag *>(v.payload.get());
	// the points' radial fields, cartesian, averaged and made spherical at the circumcentre
	Vec3D sum(0.0, 0.0, 0.0);
	for (const DelPoint *p : {&fa, &fb, &fc})
	{
		const double br = static_cast<DelPointPayloadMag *>(p->payload.get())->magVec[0];
		sum = Vec3D(sum[0] + br * p->coordsCart[0], sum[1] + br * p->coordsCart[1], sum[2] + br * p->coordsCart[2]);
	}
	const Vec3D mean(sum[0] / 3, sum[1] / 3, sum[2] / 3);
	const Vec3D *got = mag.getMeanVec();
	EXPECT_EQ(got, &mag.meanMagVec);
	// DV7: the conversions were made at the unit-sphere directions, which the RSCALE gradient basis read as positions
	// 1 m from the centre - below num_eps - with x and y for e_theta and e_phi: B_r came out as B_z / cos theta at the
	// circumcentre (4.74 here)
	EXPECT_NEAR((*got)[0], dot(mean, v), 1E-5)															<< "B_r: the mean along the circumcentre";
	EXPECT_NEAR((*got)[0], 3.93, 0.01);
	const double flux = v.computeArea_double() * dot(mean, v);
	EXPECT_NEAR(mag.getFlux(), flux, fabs(flux) * 1E-6)												<< "the area times B_r";
	EXPECT_FLOAT_EQ(mag.flux, mag.getFlux());
}

// DV2: the default constructor, the copy and the assignment printed "not implemented"; the default left the payload
// pointer for the destructor to free (exit 134), the assignment did nothing. Nothing used them.
static_assert(!std::is_default_constructible_v<DelVert> && !std::is_copy_constructible_v<DelVert>
			  && !std::is_copy_assignable_v<DelVert>, "a triangle is made from its points");

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_move_constructible_v<DelVert> && !std::is_move_assignable_v<DelVert>,
			  "nor moved: the payload and the neighbours refer to a triangle by address");
static_assert(std::is_base_of_v<Vec3D, DelVert>,											"a triangle is its circumcentre's direction");
static_assert(std::has_virtual_destructor_v<DelVertPayload>,								"deleted through the base (DV1)");
static_assert(!std::is_convertible_v<DelVert *, DelVertPayload> && !std::is_convertible_v<DelVert *, DelVertPayloadMag>,
			  "explicit");
static_assert(std::is_base_of_v<DelVertPayload, DelVertPayloadMag>);

TEST_F(DelaunayVertices, AFlatTriangleIsFlatterThanAnEvenOne)
{
	// the flatness grows as a triangle thins: three points nearly on one great circle against an even triangle
	DelPoint thin{Vec3D(r_sol, 1.5, 0.15)};
	DelVert even(&a, &b, &c, 0);
	DelVert sliver(&a, &b, &thin, 0);
	EXPECT_GT(sliver.flatness, 10 * even.flatness);
	EXPECT_LT(sliver.area, even.area);
}
