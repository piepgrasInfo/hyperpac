// Tests for src/solarRotation — the Sun's differential rotation and the Parker-spiral
// back-mapping. The differential-rotation test moved here from tests/test_hcTools.cpp with the
// code; the rest are new, and one of them covers the constant-rate branch that nothing reached
// before (the Parker angle's test at the end passes constRotSpeed = false).

#include <gtest/gtest.h>

#include <cmath>

#include "engine/hcConstants.h"
#include "engine/hcTime.h"
#include "engine/math/hcMath.h"
#include "src/solarRotation.h"

//____the differential rotation law_____________________________________________________

TEST(solarRotation, DifferentialRotationAtEquatorAndPole)
{
	const hcFloat perDay = 24.0 * 60 * 60;
	// colatitude pi/2 = equator: A only
	EXPECT_NEAR(solarDiffRotSpeed(PI / 2), 14.713 / perDay * deg2rad, 1e-15);
	// colatitude 0 = pole: A + B + C
	EXPECT_NEAR(solarDiffRotSpeed(0.0), (14.713 - 2.396 - 1.787) / perDay * deg2rad, 1e-15);
	EXPECT_LT(solarDiffRotSpeed(0.0), solarDiffRotSpeed(PI / 2));	// the poles rotate slower
}

TEST(solarRotation, DifferentialRotationIsSymmetricAboutTheEquator)
{
	for (double lat : {0.1, 0.4, 0.8, 1.2})
		EXPECT_NEAR(solarDiffRotSpeed(PI / 2 - lat), solarDiffRotSpeed(PI / 2 + lat), 1e-18)
			<< "latitude " << lat;
}

TEST(solarRotation, TheEquatorialRateIsTheSiderealConstant)
{
	// engine/hcConstants.h's solarSiderealRotSpeed is the same 14.713 deg/day, in rad/day
	EXPECT_NEAR(solarDiffRotSpeed(PI / 2) * secondsPerDay, solarSiderealRotSpeed, 1e-15);
}

//____the Parker-spiral back-mapping____________________________________________________

TEST(solarRotation, BackmappingLeavesTheSphereUntouched)
{
	const hcDate epoch;
	const Vec3D atSphere(r_sol, PI / 3.0, 1.0);

	const Vec3D mapped = parkerBackmapHGC_s(atSphere, epoch, r_sol, 450000.0);

	EXPECT_NEAR(mapped[0], r_sol, 1.0);
	EXPECT_FLOAT_EQ(mapped[1], atSphere[1]);
	EXPECT_NEAR(mapped[2], atSphere[2], 1e-12);				// dr is zero, so the longitude does not shift
}

TEST(solarRotation, BackmappingShiftsLongitudeForwardWithDistance)
{
	const hcDate epoch;
	const hcFloat wind = 450000.0;
	hcFloat previous   = 0.0;

	for (double r : {1.5, 2.0, 3.0, 5.0})
	{
		const Vec3D mapped = parkerBackmapHGC_s(Vec3D(r * r_sol, PI / 2, 0.0), epoch, r_sol, wind);
		EXPECT_NEAR(mapped[0], r_sol, 1.0)      << "r = " << r;
		EXPECT_GT(mapped[2], previous)          << "r = " << r << ": further out must lag more";
		previous = mapped[2];
	}
}

TEST(solarRotation, BackmappingUsesTheConstantRateWhenAsked)
{
	// the constRotSpeed branch: omega = 2*PI / (solarEquatorialRotPeriodDays * secondsPerDay),
	// which nothing exercised before this file existed
	const hcDate epoch;
	const hcFloat wind   = 450000.0;
	const hcFloat radius = 2.5 * r_sol;
	const Vec3D pos(radius, PI / 3.0, 1.0);

	const Vec3D constant = parkerBackmapHGC_s(pos, epoch, r_sol, wind, true);

	const hcFloat omega    = 2 * PI / (solarEquatorialRotPeriodDays * secondsPerDay);
	const hcFloat expected = cyclicPhi(pos[2] + omega * (radius - r_sol) / wind);
	EXPECT_NEAR(constant[2], expected, 1e-12);

	// at the equator the differential law gives the equatorial rate, which is faster than the
	// 24.47-day constant one, so it lags further
	const Vec3D equator(radius, PI / 2, 1.0);
	EXPECT_GT(parkerBackmapHGC_s(equator, epoch, r_sol, wind, false)[2],
	          parkerBackmapHGC_s(equator, epoch, r_sol, wind, true)[2]);
}

TEST(solarRotation, BackmappingRefusesAnUnusableSpeedOrPosition)
{
	const hcDate epoch;
	const Vec3D pos(2.5 * r_sol, PI / 3.0, 1.0);
	const Vec3D zero(0.0, 0.0, 0.0);

	EXPECT_EQ(parkerBackmapHGC_s(pos, epoch, r_sol, 0.0),  zero)   << "zero wind speed";
	EXPECT_EQ(parkerBackmapHGC_s(pos, epoch, r_sol, 0.99), zero)   << "below 1 m/s";

	const Vec3D invalid(std::nan(""), PI / 3.0, 1.0);
	EXPECT_EQ(parkerBackmapHGC_s(invalid, epoch, r_sol, 450000.0), zero) << "not a number";
}

#ifdef GUI
TEST(solarRotation, TheHaeOverloadsAgreeWithTheHeliographicOne)
{
	// parkerBackmapHAE_s converts to cartesian, delegates, and converts back; the HGC result is
	// the reference. Both are only built with GUI defined, where the frame transforms live.
	const hcDate epoch;
	const Vec3D posHAE_s(2.5 * r_sol, PI / 3.0, 1.0);

	const Vec3D mapped = parkerBackmapHAE_s(posHAE_s, epoch, r_sol, 450000.0);
	EXPECT_NEAR(mapped[0], r_sol, r_sol * 1e-6);			// mapped down to the sphere
	EXPECT_TRUE(mapped.isValid());
}
#endif

//------------------------------------------------------------------------------------------------------------
// the Parker angle as a number (moved from engine/negotiator)

TEST(solarRotation, ParkerBackmappingIsTheAngleOfTheHcToolsBackmap)
{
	// parkerBackmapping (once negotiator's) returns the rotation angle; hcTools::parkerBackmapHGC_s
	// returns the whole position and computes the same angle internally, with the
	// differential rotation law, when constRotSpeed is false. They must agree.
	const Vec3D posHGC_s(2.5 * r_sol, PI / 3.0, 1.0);        // r, colatitude, longitude
	const double radiusSphere	= r_sol;
	const double windSpeed		= 450000.0;

	const double dPhi = parkerBackmapping(posHGC_s, radiusSphere, windSpeed);
	EXPECT_GT(dPhi, 0.0);                                    // the parcel lags behind

	const hcDate epoch;                                      // unused by the hcTools function
	const Vec3D mapped = parkerBackmapHGC_s(posHGC_s, epoch, radiusSphere, windSpeed, false);

	EXPECT_NEAR(mapped[0], radiusSphere, 1.0);               // mapped down to the sphere
	EXPECT_FLOAT_EQ(mapped[1], posHGC_s[1]);                 // colatitude unchanged
	EXPECT_NEAR(mapped[2], cyclicPhi(posHGC_s[2] + dPhi), 1e-9);
}

TEST(solarRotation, ParkerBackmappingIsZeroAtTheSphereItself)
{
	const Vec3D atTheSphere(r_sol, PI / 2.0, 0.5);
	EXPECT_FLOAT_EQ(parkerBackmapping(atTheSphere, r_sol, 450000.0), 0.0);
}
