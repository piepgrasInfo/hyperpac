// DelPoint, DelPointPr and the payloads: the points a spherical Delaunay triangulation is made of, their projection
// onto a tangent plane, and what a point carries besides its position - a field line and the solar wind it gives.
// Characterization first, against the code as it was (refactor/units/src/delaunayTriangulationUtils/plan.md).

#include <gtest/gtest.h>

#include "src/delaunayTriangulationUtils.h"
#include "src/DMagline.h"
#include "engine/hcConstants.h"
#include "engine/hcProjection.h"
#include "engine/math/hcFunction.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <type_traits>

namespace {

// a position in spherical coordinates (r, theta, phi)
Vec3D spher(double r, double theta, double phi) { return Vec3D(r, theta, phi); }

// the direction on the unit sphere
Vec3D unit(double theta, double phi) { return Vec3D(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta)); }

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

class DelaunayPoints : public ::testing::Test
{
protected:
	void SetUp() override { DelPoint::resetID(); }
};


}	// namespace

//------------------------------------------------------------------------------------------------------------
// DelPoint

TEST_F(DelaunayPoints, APointFromAPositionLiesOnTheUnitSphereWithoutPayload)
{
	Vec3D pos = spher(2.0 * r_sol, PI / 3, PI / 4);
	const DelPoint point(pos);
	EXPECT_EQ(point.id, 0u);
	EXPECT_FLOAT_EQ(point.radius, static_cast<float>(2.0 * r_sol));
	EXPECT_TRUE(near(point.coordsSpher, pos, 1E-3));
	EXPECT_TRUE(near(point.coordsCart, unit(PI / 3, PI / 4)));
	EXPECT_EQ(point.payload, nullptr);
}

TEST_F(DelaunayPoints, EveryPointGetsTheNextIdUntilReset)
{
	Vec3D pos = spher(r_sol, 1.0, 1.0);
	const DelPoint a(pos);
	const DelPoint b(pos);
	const DelPoint c;
	EXPECT_EQ(a.id, 0u);
	EXPECT_EQ(b.id, 1u);
	EXPECT_EQ(c.id, 2u);
	DelPoint::resetID();
	const DelPoint d(pos);
	EXPECT_EQ(d.id, 0u);
}

TEST_F(DelaunayPoints, ClassZeroCarriesAPlainPayload)
{
	const DelPoint point(spher(r_sol, 1.0, 2.0), 0u);
	ASSERT_NE(point.payload, nullptr);
	EXPECT_EQ(point.payload->parent, &point);
	EXPECT_EQ(dynamic_cast<DelPointPayloadMag *>(point.payload.get()), nullptr);
}

TEST_F(DelaunayPoints, ClassOneAndAFieldVectorCarryAFieldLinePayload)
{
	// DU1: the payload was deleted through its base, which had no virtual destructor (ASan: new-delete-type-mismatch)
	const DelPoint one(spher(r_sol, 1.0, 2.0), 1u);
	auto *mag = dynamic_cast<DelPointPayloadMag *>(one.payload.get());
	ASSERT_NE(mag, nullptr);
	EXPECT_EQ(mag->parent, &one);
	EXPECT_TRUE(near(mag->magVec, Vec3D(0.0, 0.0, 0.0)));
	EXPECT_EQ(mag->magline, nullptr);

	const DelPoint field(spher(r_sol, 1.0, 2.0), Vec3D(3.0, -1.0, 0.5));
	auto *magField = dynamic_cast<DelPointPayloadMag *>(field.payload.get());
	ASSERT_NE(magField, nullptr);
	EXPECT_EQ(magField->parent, &field);
	EXPECT_TRUE(near(magField->magVec, Vec3D(3.0, -1.0, 0.5)));
}

TEST_F(DelaunayPoints, AnotherClassIsReportedAndGetsNoPayload)
{
	// DU2: the payload pointer was left uninitialised and the destructor freed it (ASan: bad-free)
	testing::internal::CaptureStderr();
	{
		const DelPoint point(spher(r_sol, 1.0, 2.0), 2u);
		EXPECT_EQ(point.payload, nullptr);
		EXPECT_TRUE(near(point.coordsCart, unit(1.0, 2.0)))										<< "a point all the same";
	}
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("class 2"), std::string::npos)											<< err;
}

TEST_F(DelaunayPoints, APointIsEqualOnlyToItself)
{
	Vec3D pos = spher(r_sol, 1.0, 2.0);
	const DelPoint a(pos);
	const DelPoint b(pos);
	EXPECT_TRUE(a == a);
	EXPECT_FALSE(a == b)																		<< "the same position, another point";
}

TEST_F(DelaunayPoints, TheDistanceIsTheAngleOnTheUnitSphere)
{
	Vec3D p0 = spher(r_sol, PI / 2, 0.0);
	Vec3D p1 = spher(3.0 * r_sol, PI / 2, PI / 2);
	Vec3D p2 = spher(r_sol, PI / 6, 0.0);
	const DelPoint a(p0), b(p1), c(p2);
	EXPECT_NEAR(a.dist(b), PI / 2, 1E-6)														<< "the radius ignored";
	EXPECT_NEAR(a.dist(c), PI / 3, 1E-6);
	EXPECT_NEAR(a.dist(a), 0.0, 1E-6);
}

TEST_F(DelaunayPoints, LeftOfAnArcIsTheSideOfItsPlaneTheArcTurnsTo)
{
	// p1 -> p2 along the equator eastwards: north of it is left, i.e. det(point, p1, p2) = point . (p1 x p2) > 0
	Vec3D e0 = spher(r_sol, PI / 2, 0.0), e1 = spher(r_sol, PI / 2, PI / 2);
	Vec3D n = spher(r_sol, PI / 4, PI / 4), s = spher(r_sol, 3 * PI / 4, PI / 4), on = spher(r_sol, PI / 2, PI / 4);
	const DelPoint p1(e0), p2(e1), north(n), south(s), onArc(on);
	EXPECT_TRUE(north.isLeftOf(p1, p2));
	EXPECT_FALSE(south.isLeftOf(p1, p2));
	EXPECT_FALSE(onArc.isLeftOf(p1, p2))														<< "on the great circle: not left";
	EXPECT_TRUE(south.isLeftOf(p2, p1))															<< "the other way round";
}

TEST_F(DelaunayPoints, IsOnListIsByIdentity)
{
	Vec3D pos = spher(r_sol, 1.0, 2.0);
	DelPoint a(pos), b(pos), c(pos);
	DelPoint *list[2] = {&a, &b};
	EXPECT_TRUE(a.isOnList(list, 2));
	EXPECT_TRUE(b.isOnList(list, 2));
	EXPECT_FALSE(c.isOnList(list, 2))															<< "the same position, not on it";
	EXPECT_FALSE(b.isOnList(list, 1));
	EXPECT_FALSE(a.isOnList(list, 0));
}

TEST_F(DelaunayPoints, PointsAreSortedByTheirAzimuthAroundTheCentre)
{
	// around a centre on the equator: points a little north, east, south and west of it
	const double d = 0.05;
	Vec3D c = spher(r_sol, PI / 2, 0.0);
	Vec3D n = spher(r_sol, PI / 2 - d, 0.0), e = spher(r_sol, PI / 2, d), s = spher(r_sol, PI / 2 + d, 0.0),
		  w = spher(r_sol, PI / 2, 2 * PI - d);
	DelPoint centre(c), north(n), east(e), south(s), west(w);
	DelPoint *list[4] = {&north, &east, &south, &west};
	centre.sortPointsAround(list, 4);
	EXPECT_EQ(list[0], &south);
	EXPECT_EQ(list[1], &east);
	EXPECT_EQ(list[2], &north);
	EXPECT_EQ(list[3], &west);
	for (DelPoint *p : list)
		EXPECT_TRUE(near(p->coordsCart, unit(p->coordsSpher[1], p->coordsSpher[2])))			<< "the cartesian coordinates restored";
}

TEST_F(DelaunayPoints, FewerThanTwoPointsAreLeftAsTheyAre)
{
	// DU4: for none, numElem - 1 wrapped and the sort read past the list (ASan: stack-buffer-overflow)
	Vec3D c = spher(r_sol, PI / 2, 0.0), o = spher(r_sol, PI / 2, 0.1);
	DelPoint centre(c), one(o);
	DelPoint *list[1] = {&one};
	centre.sortPointsAround(list, 0);
	EXPECT_EQ(list[0], &one);
	centre.sortPointsAround(list, 1);
	EXPECT_EQ(list[0], &one);
	EXPECT_TRUE(near(one.coordsCart, unit(PI / 2, 0.1)));
}

TEST_F(DelaunayPoints, ItsDumpsGiveTheIdAndThePositionInSolarRadiiAndPi)
{
	Vec3D pos = spher(2.0 * r_sol, PI / 4, PI / 2);
	const DelPoint point(pos);
	const std::string out = printed([&] { point.dump(); });
	EXPECT_NE(out.find("Dumping Delaunay Point 0"), std::string::npos)						<< out;
	EXPECT_NE(out.find("2.000000E+00 r_sol\n2.500000E-01 PI\n5.000000E-01 PI\n"), std::string::npos) << out;

	char buffer[256] = {};
	FILE *file = fmemopen(buffer, sizeof(buffer), "w");
	ASSERT_NE(file, nullptr);
	DelPoint copyable(pos);
	copyable.dumpToFile(file);
	fclose(file);
	EXPECT_STREQ(buffer, "1\t2.500000E-01\t5.000000E-01\n");
}

// DU3: a copy's payload was the original's clone, still naming the original as its point, its characteristics left
// behind; the implicit assignment shared the payload and both points freed it. Nothing copies or assigns a point.
static_assert(!std::is_copy_constructible_v<DelPoint> && !std::is_copy_assignable_v<DelPoint>, "a point is not copied");

//------------------------------------------------------------------------------------------------------------
// DelPointPr

TEST_F(DelaunayPoints, AProjectedPointIsItsPointOnTheTangentPlane)
{
	Vec3D pos = spher(r_sol, PI / 2 + 0.1, 0.2);
	DelPoint point(pos);
	hcProjectionStereo projection(Vec2D(PI / 2, 0.0), Vec3D(0.0, 0.0, 0.0), 1.0);
	const DelPointPr projected(&point, &projection);
	EXPECT_EQ(projected.parent, &point);
	EXPECT_EQ(projected.projection, &projection);
	Vec2D expected;
	projection.project(point.coordsCart, expected);
	EXPECT_DOUBLE_EQ(projected.planarPos[0], expected[0]);
	EXPECT_DOUBLE_EQ(projected.planarPos[1], expected[1]);
}

// DU5: the default constructor, the copy and the assignment printed that they were not implemented - the default
// left the pointers and the position indeterminate, the assignment did nothing. Nothing used them.
static_assert(!std::is_default_constructible_v<DelPointPr> && !std::is_copy_constructible_v<DelPointPr>
			  && !std::is_copy_assignable_v<DelPointPr>, "a projected point is made from its point");

//------------------------------------------------------------------------------------------------------------
// DelPointPayloadMag: the field line's characteristics at the point's height

namespace {

// a field line of two samples, radially out from the photosphere to the point at 2.5 r_sol
void twoSamples(Magline3D &line, double bLow, double bHigh)
{
	line.Magline::init();
	line.numSamples	= 2;
	line.posdata[0]	= Vec3D(r_sol, 1.0, 2.0);
	line.posdata[1]	= Vec3D(2.5 * r_sol, 1.0, 2.0);
	line.magdata[0]	= Vec3D(bLow, 0.0, 0.0);
	line.magdata[1]	= Vec3D(bHigh, 0.0, 0.0);
	line.valid		= true;
}

}	// namespace

TEST_F(DelaunayPoints, AFieldLinePayloadStartsWithoutCharacteristics)
{
	// DU6: fte, the wind speed and the field strength were indeterminate until determineCharacteristics()
	const DelPoint point(spher(2.5 * r_sol, 1.0, 2.0), Vec3D(3.0, 1.0, 1.0));
	const auto &mag = *static_cast<const DelPointPayloadMag *>(point.payload.get());
	EXPECT_EQ(mag.fte, 0.0f);
	EXPECT_EQ(mag.swspeed, 0.0f);
	EXPECT_EQ(mag.magFieldStrength, 0.0f);
}

TEST_F(DelaunayPoints, WithoutAFieldLineTheCharacteristicsAreZero)
{
	DelPoint point(spher(2.5 * r_sol, 1.0, 2.0), Vec3D(3.0, 1.0, 1.0));
	auto &mag = *static_cast<DelPointPayloadMag *>(point.payload.get());
	mag.determineCharacteristics();
	EXPECT_TRUE(near(mag.magVec, Vec3D(0.0, 0.0, 0.0)));
	EXPECT_EQ(mag.magFieldStrength, 0.0f);
	EXPECT_EQ(mag.fte, 0.0f);
	EXPECT_EQ(mag.swspeed, 0.0f);
}

TEST_F(DelaunayPoints, TheExpansionFactorAndTheWindSpeedFollowFromTheLinesEnds)
{
	Magline3D line;
	twoSamples(line, 2.0, 0.04);
	DelPoint point(spher(2.5 * r_sol, 1.0, 2.0), Vec3D(0.0, 0.0, 0.0));
	auto &mag = *static_cast<DelPointPayloadMag *>(point.payload.get());
	mag.magline = &line;
	mag.determineCharacteristics();
	EXPECT_TRUE(near(mag.magVec, Vec3D(0.04, 0.0, 0.0)))										<< "the line's field at the point's height";
	EXPECT_FLOAT_EQ(mag.magFieldStrength, 0.04f);
	// fte = (r_sol / r)^2 (B_sol / B)^2, the field in G -> T (1E-4); v = 267.5 + 410 / fte^(2/5) km/s
	const double fte = 1.0 / (2.5 * 2.5) * (2.0 / 0.04) * (2.0 / 0.04);
	EXPECT_NEAR(mag.fte, fte, fte * 1E-5);
	EXPECT_NEAR(mag.swspeed, 267.5 + 410.0 / pow(fte, 0.4), 1E-3);
}

TEST_F(DelaunayPoints, ALineEndingBelowThePointGivesNoCharacteristics)
{
	// DU7: getValuesAtHeight's false was not looked at - the characteristics came from the vector the payload had
	Magline3D line;
	twoSamples(line, 2.0, 0.04);
	DelPoint point(spher(3.0 * r_sol, 1.0, 2.0), Vec3D(0.5, 0.0, 0.0));
	auto &mag = *static_cast<DelPointPayloadMag *>(point.payload.get());
	mag.magline = &line;
	mag.determineCharacteristics();
	EXPECT_TRUE(near(mag.magVec, Vec3D(0.0, 0.0, 0.0)))										<< "as without a line";
	EXPECT_EQ(mag.magFieldStrength, 0.0f);
	EXPECT_EQ(mag.fte, 0.0f);
	EXPECT_EQ(mag.swspeed, 0.0f);
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_move_constructible_v<DelPoint> && !std::is_move_assignable_v<DelPoint>,
			  "nor moved: the payload names its point by address");
static_assert(!std::is_convertible_v<Vec3D, DelPoint>,										"explicit");
static_assert(std::has_virtual_destructor_v<DelPointPayload>,								"deleted through the base (DU1)");
static_assert(!std::is_convertible_v<DelPoint *, DelPointPayload>,							"explicit");
static_assert(std::is_base_of_v<DelPointPayload, DelPointPayloadMag>);

TEST_F(DelaunayPoints, AClonedFieldLinePayloadIsOfItsKindWithItsValues)
{
	Magline3D line;
	twoSamples(line, 2.0, 0.04);
	DelPoint point(spher(2.5 * r_sol, 1.0, 2.0), Vec3D(0.0, 0.0, 0.0));
	auto &mag = *static_cast<DelPointPayloadMag *>(point.payload.get());
	mag.magline = &line;
	mag.determineCharacteristics();

	const std::unique_ptr<DelPointPayload> clone = point.payload->clone();
	const auto *copy = dynamic_cast<const DelPointPayloadMag *>(clone.get());
	ASSERT_NE(copy, nullptr)																	<< "of its kind";
	EXPECT_EQ(copy->parent, &point)																<< "the same point";
	EXPECT_EQ(copy->magline, &line);
	EXPECT_TRUE(near(copy->magVec, mag.magVec));
	EXPECT_EQ(copy->fte, mag.fte)																<< "the characteristics too";
	EXPECT_EQ(copy->swspeed, mag.swspeed);
	EXPECT_EQ(copy->magFieldStrength, mag.magFieldStrength);

	const DelPoint plain(spher(r_sol, 1.0, 2.0), 0u);
	const std::unique_ptr<DelPointPayload> plainClone = plain.payload->clone();
	EXPECT_EQ(dynamic_cast<const DelPointPayloadMag *>(plainClone.get()), nullptr);
	EXPECT_EQ(plainClone->parent, &plain);
}
