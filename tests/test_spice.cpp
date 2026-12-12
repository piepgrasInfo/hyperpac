// Characterization tests for src/spice - the SPICE wrapper: the kernels, positions of bodies, frame transforms.
// Written before the refactoring, against the code as it was (refactor/units/engine/spice/plan.md).
//
// The values are physics, checked against what they must be: the Earth about an astronomical unit from the Sun in
// the ecliptic on 2000-01-01 (perihelion was two days later), rotations that keep lengths and undo themselves.
// SPICE reads its kernels from ../data/kernels, relative to bin/ where the tests run; without them the tests skip.

#include <gtest/gtest.h>

#include "engine/spice.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"

#include <cmath>
#include <filesystem>
#include <string>
#include <type_traits>

namespace {

const hcDate J2000(2000, 0, 0, 12, 0, 0);			// 2000-01-01 12:00 TT
const hcDate aDate(2010, 5, 14, 13, 45, 10);		// 2010-06-15 13:45:10 TT

bool kernelsPresent() { return std::filesystem::exists("../data/kernels/de430.bsp"); }

class spice : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { if (kernelsPresent()) Spicer::initialize(); }
	void SetUp() override { if (!kernelsPresent()) GTEST_SKIP() << "no SPICE kernels under ../data/kernels"; }
};

::testing::AssertionResult near3(const Vec3D &a, const Vec3D &b, double eps)
{
	for (uint i = 0; i < 3; ++i)
		if (!(std::fabs(a[i] - b[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i];
	return ::testing::AssertionSuccess();
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// positions

TEST_F(spice, TheEarthIsAnAstronomicalUnitFromTheSunInTheEcliptic)
{
	const Vec3D earth = Spicer::getPos(J2000, "SUN", "EARTH", "ECLIPJ2000");
	EXPECT_GT(earth.length(), 1.4705E11)															<< "metres";
	EXPECT_LT(earth.length(), 1.4720E11)															<< "near perihelion";
	EXPECT_LT(std::fabs(earth[2]), 1.0E7)															<< "in the ecliptic";
	EXPECT_FALSE(Spicer::checkError());
}

TEST_F(spice, TheHeliocentricEclipticPositionIsTheSunsView)
{
	std::string earth = "EARTH";
	EXPECT_TRUE(near3(Spicer::getPosHAE_J2000(aDate, earth), Spicer::getPos(aDate, "SUN", "EARTH", "ECLIPJ2000"), 1.0));
	const Vec3D ofDate = Spicer::getPosHAE_ofDate(aDate, earth);
	EXPECT_NEAR(ofDate.length(), Spicer::getPosHAE_J2000(aDate, earth).length(), 1.0)			<< "another ecliptic, the same distance";
}

TEST_F(spice, TheHeliographicPositionIsTheSameDistance)
{
	std::string earth = "EARTH";
	const Vec3D hae = Spicer::getPosHAE_J2000(aDate, earth);
	const Vec3D hgc = Spicer::getHGCpos(aDate, earth);
	EXPECT_NEAR(hgc.length(), hae.length(), 1.0);
	EXPECT_TRUE(near3(Spicer::HAE2HGC(aDate, hae), hgc, 1.0E3))										<< "a rotation of the same point";
}

TEST_F(spice, AnUnknownBodyIsReportedAndReadsZero)
{
	testing::internal::CaptureStderr();
	const Vec3D nobody = Spicer::getPos(aDate, "SUN", "NOBODY", "ECLIPJ2000");
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_EQ(nobody.length(), 0.0);
	EXPECT_NE(err.find("NOBODY"), std::string::npos)												<< err;
	EXPECT_FALSE(Spicer::checkError())																<< "the error was taken";
}

TEST_F(spice, AMissingKernelIsNotLoaded)
{
	testing::internal::CaptureStderr();
	EXPECT_FALSE(Spicer::loadKernel("../data/kernels/no_such_kernel.bsp"));
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_FALSE(err.empty());
}

//------------------------------------------------------------------------------------------------------------
// frames

TEST_F(spice, AFrameTransformKeepsTheLengthAndIsUndone)
{
	const Vec3D v(1.0E11, 2.0E10, 3.0E9);
	const Vec3D gse = Spicer::transformFrame(v, aDate, "ECLIPJ2000", "GSE");
	EXPECT_NEAR(gse.length(), v.length(), v.length() * 1.0E-12);
	EXPECT_TRUE(near3(Spicer::transformFrame(gse, aDate, "GSE", "ECLIPJ2000"), v, v.length() * 1.0E-12));
	EXPECT_FALSE(near3(gse, v, 1.0))																<< "another frame";
}

TEST_F(spice, AStateIsTransformedWithItsVelocity)
{
	Vec<6, hcFloat> state;
	state(0) = 1.0E11; state(1) = 2.0E10; state(2) = 3.0E9;
	state(3) = 3.0E4;  state(4) = -1.0E3; state(5) = 10.0;
	const Vec<6, hcFloat> back = Spicer::transformFrame(Spicer::transformFrame(state, aDate, "ECLIPJ2000", "HEEQ"), aDate,
													   "HEEQ", "ECLIPJ2000");
	for (uint i = 0; i < 6; ++i)
		EXPECT_NEAR(back[i], state[i], 1.0E-9 * (1.0E11 + std::fabs(state[i])))					<< i;
}

TEST_F(spice, AnUnknownFrameIsReportedAndReadsZero)
{
	testing::internal::CaptureStderr();
	const Vec3D v = Spicer::transformFrame(Vec3D(1.0, 2.0, 3.0), aDate, "ECLIPJ2000", "NO_FRAME");
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_EQ(v.length(), 0.0);
	EXPECT_NE(err.find("NO_FRAME"), std::string::npos)												<< err;
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_default_constructible_v<Spicer>, "static only: SPICE keeps its state itself");

TEST_F(spice, AnErrorIsTakenOnce)
{
	testing::internal::CaptureStderr();
	(void)Spicer::getPos(aDate, "SUN", "NOBODY", "ECLIPJ2000");
	EXPECT_FALSE(Spicer::checkError())																<< "taken by the failed call";
	(void)Spicer::getHGCpos(aDate, "NOBODY");
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("NOBODY"), std::string::npos)												<< "getHGCpos reports SPICE's message (SP2 withdrawn)";
	EXPECT_FALSE(Spicer::checkError());
}
