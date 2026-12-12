// Characterization tests for engine/math/hcCoordTransform — transformations between the celestial and
// heliospheric coordinate systems. They pin today's behaviour before the refactoring; the unit had no tests.
//
// Reference values are independent of the code: the ecliptic north pole lies at RA 18h, Dec 90° - ε; the
// summer solstice point at ecliptic (90°, 0) is equatorial (90°, ε); general precession in longitude is
// 5029.0966"/century; the solar rotation axis points to ecliptic longitude Ω - 90° and latitude 90° - 7.25°
// (Ω = 75.76° + 1.397° T, Fränz & Harper 2002); the Carrington period is 25.38 days. The galactic centre
// is at equatorial (266.405°, -28.936°) and ecliptic (266.84°, -5.54°).
//
// The functions that go through SPICE need the kernels under data/kernels (not in git); their tests are
// skipped when the kernels are missing.

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>

#include "engine/hcConstants.h"
#include "engine/hcTime.h"
#include "engine/math/hcCoordTransform.h"
#include "engine/math/hcVec.h"
#include "engine/spice.h"

namespace {

constexpr double deg = PI / 180.0;

const hcDate J2000(2000, 0, 0, 12, 0, 0);			// 2000-01-01 12:00 TT
const hcDate aDate(2010, 5, 14, 13, 45, 10);		// 2010-06-15 13:45:10 TT

Vec3D unitFromEcliptic(double lonDeg, double latDeg)
{
	return Vec3D(std::cos(latDeg * deg) * std::cos(lonDeg * deg), std::cos(latDeg * deg) * std::sin(lonDeg * deg),
				 std::sin(latDeg * deg));
}

double lonOf(const Vec3D &v) { const double l = std::atan2(v[1], v[0]); return l < 0 ? l + 2 * PI : l; }
double latOf(const Vec3D &v) { return std::asin(v[2] / v.length()); }

::testing::AssertionResult near3(const Vec3D &a, const Vec3D &b, double eps)
{
	for (uint i = 0; i < 3; ++i)
		if (!(std::fabs(a[i] - b[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i];
	return ::testing::AssertionSuccess();
}

bool kernelsPresent() { return std::filesystem::exists("../data/kernels/de430.bsp"); }

class WithSpice : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { if (kernelsPresent()) Spicer::initialize(); }
	void SetUp() override { if (!kernelsPresent()) GTEST_SKIP() << "no SPICE kernels under ../data/kernels"; }
};

}	// namespace

//____angles and 2D celestial coordinates (longitude, latitude)____________________________

TEST(hcCoordTransform, ObliquityAtJ2000)
{
	// Laskar's series at t = 0 is 84381.448"; the date goes in as UTC, 64 s before J2000 TT, which the
	// linear term turns into 4.7E-12 rad
	EXPECT_NEAR(eclipticObliquityOfDate(J2000), 84381.448 / 3600 * deg, 1E-11);
	EXPECT_NEAR(eclipticObliquityOfDate(hcDate(2100, 0, 0, 12, 0, 0)), (84381.448 - 46.81) / 3600 * deg, 1E-6)
		<< "about 46.8\" a century less";
}

TEST(hcCoordTransform, DegreesToHoursMinutesSeconds)
{
	hcFloat h = 0, m = 0, s = 0;
	convDeg2HMS(180.0, h, m, s);
	EXPECT_EQ(h, 12.0);
	EXPECT_EQ(m, 0.0);
	EXPECT_NEAR(s, 0.0, 1E-9);
	convDeg2HMS(15.5, h, m, s);
	EXPECT_EQ(h, 1.0);
	EXPECT_EQ(m, 2.0);
	EXPECT_NEAR(s, 0.0, 1E-9);
}

TEST(hcCoordTransform, EquatorialAndEcliptic)
{
	// the vernal equinox is the origin of both; the summer solstice is ecliptic (90°, 0), equatorial (90°, ε)
	const Vec2D solsticeEqu(PI / 2, eclipObliquity);
	EXPECT_NEAR(equ2Eclip_s(solsticeEqu)[0], PI / 2, 1E-12);
	EXPECT_NEAR(equ2Eclip_s(solsticeEqu)[1], 0.0, 1E-12);
	EXPECT_NEAR(eclip2Equ_s(Vec2D(PI / 2, 0.0))[1], eclipObliquity, 1E-12);
	EXPECT_NEAR(equ2Eclip_s(Vec2D(0.0, 0.0))[0], 0.0, 1E-12);

	const Vec2D p(1.1, 0.4);
	const Vec2D back = eclip2Equ_s(equ2Eclip_s(p));
	EXPECT_NEAR(back[0], p[0], 1E-12);
	EXPECT_NEAR(back[1], p[1], 1E-12);
}

TEST(hcCoordTransform, TheEclipticPoleInEquatorialCoordinates)
{
	const Vec2D pole = hcTFcelECL2EQU(Vec2D(0.0, PI / 2));
	EXPECT_NEAR(pole[0], 3 * PI / 2, 1E-9)	<< "RA 18h";
	EXPECT_NEAR(pole[1], PI / 2 - eclipObliquity, 1E-12);

	const Vec2D p(2.0, -0.3);
	const Vec2D equ = hcTFcelECL2EQU(p), back = hcTFcelEQU2ECL(equ);
	EXPECT_NEAR(back[0], p[0], 1E-12);
	EXPECT_NEAR(back[1], p[1], 1E-12);
	EXPECT_NEAR(equ[0], eclip2Equ_s(p)[0], 1E-12)	<< "the two routes agree";
	EXPECT_NEAR(equ[1], eclip2Equ_s(p)[1], 1E-12);
}

TEST(hcCoordTransform, GalacticFromEcliptic)
{
	// K4: the pair took the galactic pole's and centre's EQUATORIAL coordinates, rounded to 0.01°, for
	// ecliptic ones. The galactic north pole (192.85948°, 27.12825°) and centre (266.40499°, -28.93617°),
	// J2000 equatorial, go in as ecliptic coordinates here, through equ2Eclip_s
	const Vec2D gnp = hcTFcelECL2GAL(equ2Eclip_s(Vec2D(192.85948 * deg, 27.12825 * deg)));
	EXPECT_NEAR(gnp[1], PI / 2, 1E-6)			<< "was 78.4°";
	const Vec2D gc = hcTFcelECL2GAL(equ2Eclip_s(Vec2D(266.40499 * deg, -28.93617 * deg)));
	EXPECT_NEAR(std::remainder(gc[0], 2 * PI), 0.0, 1E-6);
	EXPECT_NEAR(gc[1], 0.0, 1E-6);

	const Vec2D p(1.0, 0.5);
	const Vec2D back = hcTFcelGAL2ECL(hcTFcelECL2GAL(p));
	EXPECT_NEAR(back[0], p[0], 1E-14)			<< "was 1E-5 off";
	EXPECT_NEAR(back[1], p[1], 1E-14);
}

TEST(hcCoordTransform, GalacticLongitudesNearTheCentre)
{
	// K6: through hcTFcelCoords' half-angle formula, with an origin the rounding put 1E-4 off the galactic
	// equator, longitudes near the centre were lost: 7° wrong at 0.1 rad from it, 158° at 0.001. A point at
	// angular distance d from the centre has |l| <= d
	const Vec2D centre = equ2Eclip_s(Vec2D(266.40499 * deg, -28.93617 * deg));
	for (const double d : {1E-1, 1E-3, 1E-5})
		for (int k = 0; k < 8; ++k)
		{
			const double a = k * PI / 4;
			const Vec2D p(centre[0] + d * std::cos(a) / std::cos(centre[1]), centre[1] + d * std::sin(a));
			EXPECT_LE(std::fabs(std::remainder(hcTFcelECL2GAL(p)[0], 2 * PI)), 1.01 * d + 1E-6)
				<< "d " << d << ", direction " << k;
		}
}

TEST(hcCoordTransform, HeliographicCelestial)
{
	// the solar rotation axis, ecliptic (75.76° - 90°, 90° - 7.25°) at J2000, is heliographic latitude 90°
	const Vec2D pole = hcTFcelECL2HGC(Vec2D((75.76 - 90 + 360) * deg, (90 - 7.25) * deg), J2000);
	EXPECT_NEAR(pole[1], PI / 2, 2E-3)		<< "the IAU pole the code uses and Carrington's elements differ slightly";

	const Vec2D p(3.0, -0.2);
	const Vec2D back = hcTFcelHGC2ECL(hcTFcelECL2HGC(p, aDate), aDate);
	EXPECT_NEAR(back[0], p[0], 1E-10);
	EXPECT_NEAR(back[1], p[1], 1E-10);

	// a fixed direction moves west in heliographic longitude by 360° per Carrington period, 25.38 days
	const hcDate later = aDate + static_cast<int128>(25.38 / 4 * 86400.0 * 1E9);
	double shift = hcTFcelECL2HGC(p, later)[0] - hcTFcelECL2HGC(p, aDate)[0];
	shift = std::remainder(shift, 2 * PI);
	EXPECT_NEAR(shift, -PI / 2, 2E-3)		<< "the code's rate is 14.1844°/day";
}

TEST(hcCoordTransform, HeliographicInertialCelestial)
{
	const Vec2D pole = hcTFcelECL2HGI(Vec2D((75.76 - 90 + 360) * deg, (90 - 7.25) * deg));
	EXPECT_NEAR(pole[1], PI / 2, 2E-3);
	const Vec2D node = hcTFcelECL2HGI(Vec2D(75.76 * deg, 0.0));
	EXPECT_NEAR(node[1], 0.0, 2E-3)		<< "the ascending node lies on the solar equator";
}

//____3D cartesian, analytic______________________________________________________________

TEST(hcCoordTransform, PrecessionIsTheIdentityAtJ2000)
{
	const Vec3D v(1.0, 2.0, 3.0);
	EXPECT_TRUE(near3(HAE2HAED(v, J2000), v, 1E-8));
	EXPECT_TRUE(near3(HAED2HAE(v, J2000), v, 1E-8));
}

TEST(hcCoordTransform, PrecessionMovesLongitudesForward)
{
	// a fixed star's ecliptic longitude of date grows by 5029.0966"/century
	const hcDate century(2100, 0, 0, 12, 0, 0);
	const Vec3D star = unitFromEcliptic(40.0, 10.0);
	const Vec3D ofDate = HAE2HAED(star, century);
	EXPECT_NEAR(lonOf(ofDate) - lonOf(star), 5029.0966 / 3600 * deg, 5E-5);
	EXPECT_NEAR(latOf(ofDate), latOf(star), 2E-4)	<< "the ecliptic itself moves by 47\"";
	EXPECT_TRUE(near3(HAED2HAE(ofDate, century), star, 1E-14));
}

TEST(hcCoordTransform, HeliographicCartesian)
{
	// the solar rotation axis in HAE (J2000)
	const Vec3D axis = HGC2HAE_c(Vec3D(0.0, 0.0, 1.0), J2000);
	EXPECT_NEAR(lonOf(axis), (75.76 - 90 + 360) * deg, 1E-9);
	EXPECT_NEAR(latOf(axis), (90 - 7.25) * deg, 1E-9);

	const Vec3D v(1.5E11, -2.0E10, 3.0E9);
	EXPECT_TRUE(near3(HGC2HAE_c(HAE2HGC_c(v, aDate), aDate), v, 1E-3));
	EXPECT_NEAR(HAE2HGC_c(v, aDate).length(), v.length(), 1E-3);

	// the prime meridian turns by 360° in 25.38 days; the node moving at 1.397°/century adds 4.3E-6 rad
	const hcDate later = aDate + static_cast<int128>(25.38 / 4 * 86400.0 * 1E9);
	const double shift = std::remainder(lonOf(HAE2HGC_c(v, later)) - lonOf(HAE2HGC_c(v, aDate)), 2 * PI);
	EXPECT_NEAR(shift, -PI / 2, 1E-5);
}

TEST(hcCoordTransform, HeliocentricOfDate)
{
	const Vec3D axis = HCD2HAED(Vec3D(0.0, 0.0, 1.0), aDate);
	EXPECT_NEAR(latOf(axis), (90 - 7.25) * deg, 1E-12);
	const Vec3D v(1.0, -2.0, 0.5);
	EXPECT_TRUE(near3(HAED2HCD(HCD2HAED(v, aDate), aDate), v, 1E-14));
}

TEST(hcCoordTransform, RadialTangentialNormal)
{
	const Vec3D sc(1.2E11, 5.0E10, 1.0E9);
	const Vec3D r = HGRTN2HAE(Vec3D(1.0, 0.0, 0.0), sc, aDate);
	EXPECT_TRUE(near3(r, sc / sc.length(), 1E-12))	<< "R points from the Sun to the spacecraft";
	const Vec3D v(0.3, -0.4, 0.5);
	EXPECT_TRUE(near3(HAE2HGRTN(HGRTN2HAE(v, sc, aDate), sc, aDate), v, 1E-12));
}

TEST(hcCoordTransform, HapgoodHEEQ)
{
	// HEEQ's z axis is the solar rotation axis; Hapgood's HAE is of date
	const Vec3D axis = HEEQ2HAE2(Vec3D(0.0, 0.0, 1.0), aDate);
	EXPECT_NEAR(latOf(axis), (90 - 7.25) * deg, 1E-12);
	const Vec3D v(1.0, 0.2, -0.1);
	EXPECT_NEAR(HEEQ2HAE2(v, aDate).length(), v.length(), 1E-14);
}

TEST(hcCoordTransform, HapgoodHEEQRoundTrip)
{
	// K1: HEEQ2HAE2 converted the date to UTC first, HAE2HEEQ2 did not — it took the day from the (UTC)
	// Modified Julian Date and the hour from the TT clock: 66 s off, and just after midnight TT, when UTC is
	// still the day before, a whole day, about a degree. Both read the clock in UTC now, seconds included
	const Vec3D v(1.0, 0.0, 0.0);
	for (const hcDate &date : {aDate, hcDate(2010, 5, 15, 0, 0, 30)})
		EXPECT_TRUE(near3(HEEQ2HAE2(HAE2HEEQ2(v, date), date), v, 1E-14))	<< "was 1 degree off after midnight";
}

TEST(hcCoordTransform, HapgoodHEEQCountsTheSeconds)
{
	// K1: the seconds were dropped from UT; the Earth moves 0.0007° in a minute
	const hcDate at0(2010, 5, 14, 13, 45, 0), at59(2010, 5, 14, 13, 45, 59);
	const Vec3D v(1.0, 0.0, 0.0);
	const double angle = std::acos(std::min(1.0, HEEQ2HAE2(v, at0).sp(HEEQ2HAE2(v, at59))));
	// the mean rate is 0.9856°/day; in June, near aphelion, the equation of centre makes it 3% slower
	EXPECT_NEAR(angle / (0.9856 * deg * 59 / 86400), 0.96, 0.02)	<< "was 0";
}

TEST(hcCoordTransform, SolarWindFrameIsARotation)
{
	const Vec3D pos(1.4E11, 3.0E10, 5.0E9), v(1.0, 2.0, 3.0);
	const Vec3D sw = v.convVecHAE2SW(pos, 4.0E5, 2.5 * 6.957E8, aDate);
	EXPECT_NEAR(sw.length(), v.length(), 1E-9);
}

//____3D cartesian, through SPICE_________________________________________________________

TEST_F(WithSpice, GeocentricSolarEcliptic)
{
	const Vec3D v(1.4E11, 2.0E10, -3.0E9);
	EXPECT_TRUE(near3(GSE2HAE(HAE2GSE(v, aDate), aDate), v, 1E-2));
	// the Sun is on GSE's x axis, one astronomical unit away
	const Vec3D sunHAE = GSE2HAE(Vec3D(0.0, 0.0, 0.0), aDate);
	EXPECT_NEAR(HAE2GSE(Vec3D(0.0, 0.0, 0.0), aDate)[1] / 1.5E11, 0.0, 1E-6);
	EXPECT_NEAR(sunHAE.length() / 1.496E11, 1.0, 0.02);
}

TEST_F(WithSpice, GeocentricEquatorial)
{
	const Vec3D v(1.4E11, 2.0E10, -3.0E9);
	EXPECT_TRUE(near3(GEI2HAE_c(HAE2GEI_c(v, aDate), aDate), v, 1E-2));
}

TEST_F(WithSpice, HeliographicViaGeocentric)
{
	// the SPICE route and the analytic one agree to within the models' difference
	const Vec3D v(1.4E11, 2.0E10, -3.0E9);
	const Vec3D viaGEI = HAE2HGC_c2(v, aDate), analytic = HAE2HGC_c(v, aDate);
	EXPECT_LT((viaGEI - analytic).length() / v.length(), 2E-3);
}

TEST_F(WithSpice, HeliographicAndGeocentricInvertEachOther)
{
	// K5: HGC2GEI_c rotated back with GEI2HGC_c's matrix (the IAU pole and prime meridian) but translated by
	// the Earth's heliographic position from the other model, HAE2HGC_c (Fränz & Harper): the round trip
	// missed by about 3E8 m
	const Vec3D g(1.0E9, 2.0E9, 3.0E9);
	EXPECT_TRUE(near3(HGC2GEI_c(GEI2HGC_c(g, aDate), aDate), g, 1E-4))	<< "was 3E8 m off";
	const Vec3D v(1.4E11, 2.0E10, -3.0E9);
	EXPECT_TRUE(near3(HGC2HAE_c2(HAE2HGC_c2(v, aDate), aDate), v, 1E-1));
}

TEST_F(WithSpice, HeliocentricInertial)
{
	const Vec3D v(1.0, 2.0, 3.0);
	EXPECT_TRUE(near3(HCI2HAE(HAE2HCI(v)), v, 1E-12));
	const Vec3D axis = HCI2HAE(Vec3D(0.0, 0.0, 1.0));
	EXPECT_NEAR(latOf(axis), (90 - 7.25) * deg, 1E-3);
}

TEST_F(WithSpice, HeliocentricEarthEquatorial)
{
	const Vec3D v(1.0, 0.2, -0.1);
	EXPECT_TRUE(near3(HEEQ2HAE(HAE2HEEQ(v, aDate), aDate), v, 1E-12));
	// SPICE's HEEQ against Hapgood's, which is of date: the difference is the precession since J2000
	const double angle = std::acos(std::min(1.0, HEEQ2HAE(v, aDate).sp(HEEQ2HAE2(v, aDate)) / v.length() / v.length()));
	EXPECT_LT(angle, 0.3 * deg);
}

//____the documented contract______________________________________________________________

TEST_F(WithSpice, HapgoodsHAEIsOfDate)
{
	// HEEQ2HAE2 gives the ecliptic of date, HEEQ2HAE (SPICE) J2000: taking Hapgood's result back to J2000
	// removes most of the difference, which is ten years of precession, 0.15°
	const Vec3D v(1.0, 0.2, -0.1);
	const Vec3D spice = HEEQ2HAE(v, aDate), hapgood = HEEQ2HAE2(v, aDate);
	const auto angle = [&](const Vec3D &a, const Vec3D &b) { return std::acos(std::min(1.0, a.sp(b) / a.length() / b.length())); };
	EXPECT_NEAR(angle(spice, hapgood), 0.146 * deg, 0.02 * deg);
	EXPECT_LT(angle(spice, HAED2HAE(hapgood, aDate)), 0.02 * deg);
}

TEST(hcCoordTransform, TheTwoHeliographicModels)
{
	// Fränz & Harper's elements (HAE2HGC_c) and the IAU pole and meridian (hcTFcelECL2HGC) put the solar
	// axis within 2E-3 rad of each other
	const Vec3D axisFH = HGC2HAE_c(Vec3D(0.0, 0.0, 1.0), aDate);
	const Vec2D axisIAU = hcTFcelHGC2ECL(Vec2D(0.0, PI / 2), aDate);
	const double angle = std::acos(std::min(1.0, axisFH.sp(unitFromEcliptic(axisIAU[0] / deg, axisIAU[1] / deg))));
	EXPECT_LT(angle, 2E-3);
}
