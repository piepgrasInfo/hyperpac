// Characterization tests for engine/hcOrbit — a body's place on its orbit from JPL's approximate Keplerian elements
// (hcOrbit) and its rotation (hcObliquity). Written before the refactoring, against the code as it was
// (refactor/units/engine/hcOrbit/plan.md). Where that behaviour was a bug, the test describes the correct behaviour
// and names the bug's id (the plan, refactor/BUGS.md). The findings deferred at the gate (OR1/OR2, OR3/OR6, OR5: the
// PDFs beside the plan) are pinned as they are, and say so.
//
// Positions are checked against Kepler's equation solved independently here, in long double.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcOrbit.h"
#include "engine/hcConstants.h"
#include "engine/spice.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>

namespace {

// the Earth's elements and rates, JPL 1800-2050, as hcStarSystem has them
hcOrbit earthOrbit()
{
	return hcOrbit(1.00000261 * AU, 0.01671123, -0.00001531 * deg2rad, 100.46457166 * deg2rad, 102.93768193 * deg2rad, 0,
				   0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981 * deg2rad, 0.32327364 * deg2rad, 0, 0);
}

// where JPL's recipe puts a body, T centuries after J2000: Kepler's equation by bisection-safe Newton in long double
Vec3D jplPosition(const hcOrbit &o, long double T)
{
	const long double a = o.sma0 + o.d_sma * T, e = o.ecc0 + o.d_ecc * T, I = o.inc0 + o.d_inc * T;
	const long double L = o.mlong0 + o.d_mlong * T, w = o.w0 + o.d_w * T, W = o.asc0 + o.d_asc * T;
	const long double omega = w - W;
	const long double M = std::remainder(L - w, 2 * PI);
	long double E = M + e * std::sin(M);
	for(int i=0; i<100; ++i)
		E -= (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
	const long double x = a * (std::cos(E) - e), y = a * std::sqrt(1 - e * e) * std::sin(E);
	return Vec3D(
		static_cast<double>((std::cos(omega) * std::cos(W) - std::sin(omega) * std::sin(W) * std::cos(I)) * x
							+ (-std::sin(omega) * std::cos(W) - std::cos(omega) * std::sin(W) * std::cos(I)) * y),
		static_cast<double>((std::cos(omega) * std::sin(W) + std::sin(omega) * std::cos(W) * std::cos(I)) * x
							+ (-std::sin(omega) * std::sin(W) + std::cos(omega) * std::cos(W) * std::cos(I)) * y),
		static_cast<double>(std::sin(omega) * std::sin(I) * x + std::cos(omega) * std::sin(I) * y));
}

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double tolerance)
{
	for(uint i=0; i<3; ++i)
		if(!(std::fabs(a[i] - b[i]) <= tolerance))									// NaN is never near
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i];
	return ::testing::AssertionSuccess();
}

std::string printedBy(const std::function<void()> &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

constexpr int128 day = 86400 * hcDate::facSec;

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the orbit

TEST(hcOrbit, ADefaultOrbitIsAtTheOrigin)
{
	hcOrbit orbit;
	EXPECT_EQ(orbit.epoch, 0);
	EXPECT_EQ(orbit.sma0, 0.0);
	EXPECT_EQ(orbit.d_asc, 0.0);
	EXPECT_TRUE(near(orbit.evaluateAt(int128(123) * day), Vec3D(0.0, 0.0, 0.0), 0.0));
}

TEST(hcOrbit, TheEarthIsWhereJPLsElementsPutItAtJ2000)
{
	hcOrbit orbit = earthOrbit();
	EXPECT_TRUE(near(orbit.evaluateAt(0), jplPosition(orbit, 0), 1.0))								<< "to the metre";
	EXPECT_NEAR(orbit.evaluateAt(0).length(), 0.98333 * AU, 0.0001 * AU)								<< "near perihelion";
}

TEST(hcOrbit, LaterTheCenturiesAreJuliansOf36525Days)
{
	// OR1 (julian-centuries.pdf): the time divided by 36525.24 days, not JPL's 36525, 160 000 km behind by 2026
	hcOrbit orbit = earthOrbit();
	const int128 t = 9496 * day;																	// 2026
	EXPECT_TRUE(near(orbit.evaluateAt(t), jplPosition(orbit, 9496.0L / 36525.0L), 1.0))			<< "to the metre";
}

TEST(hcOrbit, ACircularOrbitInTheEclipticGoesRoundAtItsMeanLongitude)
{
	hcOrbit orbit(2.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0, 0, 0, 0, 0, 0, 0);
	EXPECT_TRUE(near(orbit.evaluateAt(0), Vec3D(2.0 * std::cos(0.5), 2.0 * std::sin(0.5), 0.0), 1e-12));
}

TEST(hcOrbit, AnInclinedOrbitRisesAboveTheEcliptic)
{
	// node on the x axis, a quarter turn past it at 30 degrees' inclination: up by sin 30
	hcOrbit orbit(1.0, 0.0, 30 * deg2rad, PI / 2, 0.0, 0.0, 0, 0, 0, 0, 0, 0, 0);
	const Vec3D at = orbit.evaluateAt(0);
	EXPECT_NEAR(at[2], 0.5, 1e-12);
	EXPECT_NEAR(at[1], std::cos(30 * deg2rad), 1e-12);
}

TEST(hcOrbit, TheSemiMajorAxisCountsTheSameTimeAsThePlace)
{
	// OR2 (julian-centuries.pdf): the time was cut to whole days, unlike evaluateAt's seconds
	hcOrbit orbit(1.0, 0, 0, 0, 0, 0, 36525.0, 0, 0, 0, 0, 0, 0);									// one a day
	EXPECT_DOUBLE_EQ(orbit.getSemiMajorAxis(day * 3 / 2), 2.5)										<< "a day and a half";
	EXPECT_DOUBLE_EQ(orbit.getSemiMajorAxis(hcDate(2000, 0, 3, 12, 0, 0)), 4.0)					<< "J2000 + 3 days";
	EXPECT_DOUBLE_EQ(orbit.getSemiMajorAxis(day * 3 / 2), orbit.sma0 + orbit.d_sma * 1.5 / 36525)	<< "as evaluateAt counts";
}

TEST(hcOrbit, TheEarthsPeriodIsAYear)
{
	hcOrbit orbit = earthOrbit();
	const double days = static_cast<double>(orbit.getOrbitalPeriod() / hcDate::facSec) / 86400;
	// 2 pi over the mean longitude's rate, in JPL's centuries of 36525 days: the sidereal year (OR1: 365.25876 in
	// centuries of 36525.24)
	EXPECT_NEAR(days, 365.25636, 1e-4);
}

TEST(hcOrbit, AnOrbitWithoutMotionHasNoPeriod)
{
	// OR3 (no-motion-and-hyperbolic.pdf): 2 pi over a rate of 0, infinite, was converted to int128 - undefined, which
	// check-asan reports since float-cast-overflow is among its flags
	const hcOrbit still;
	EXPECT_EQ(still.getOrbitalPeriod(), 0)															<< "no period";
}

TEST(hcOrbit, AnOrbitThatIsNoEllipseIsAtTheFocusAndReported)
{
	// OR6 (no-motion-and-hyperbolic.pdf): an eccentricity of 1 or more gave a NaN place (e > 1) or a wrong one (e = 1)
	for(const double e : {1.0, 1.5, -0.1})
	{
		SCOPED_TRACE(e);
		testing::internal::CaptureStderr();
		const hcOrbit orbit(AU, e, 0.0, 0.5, 0.0, 0.0, 0, 0, 0, 0, 0, 0, 0);
		const std::string atConstruction = testing::internal::GetCapturedStderr();
		EXPECT_NE(atConstruction.find("eccentricity"), std::string::npos)								<< "reported";
		testing::internal::CaptureStderr();
		const Vec3D place = orbit.evaluateAt(int128(0));
		testing::internal::GetCapturedStderr();
		EXPECT_TRUE(near(place, Vec3D(0.0, 0.0, 0.0), 0.0))												<< "the focus";
	}

	// an ellipse that becomes a hyperbola: e 0.9 at J2000, 1.1 a century on
	testing::internal::CaptureStderr();
	const hcOrbit opening(AU, 0.9, 0.0, 0.5, 0.0, 0.0, 0, 0.2, 0, 0, 0, 0, 0);
	EXPECT_EQ(testing::internal::GetCapturedStderr(), "")												<< "an ellipse at its epoch";
	EXPECT_GT(opening.evaluateAt(int128(0)).length(), 0.0);
	testing::internal::CaptureStderr();
	EXPECT_TRUE(near(opening.evaluateAt(int128(36525) * day), Vec3D(0.0, 0.0, 0.0), 0.0));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("eccentricity"), std::string::npos);
}

TEST(hcOrbit, CopiesAreTheSameOrbit)
{
	const hcOrbit original = earthOrbit();
	hcOrbit copy(original), assigned;
	assigned = original;
	EXPECT_EQ(copy.d_mlong, original.d_mlong);
	EXPECT_EQ(assigned.sma0, original.sma0);
	EXPECT_EQ(assigned.epoch, original.epoch);
}

TEST(hcOrbit, DumpListsTheElementsAndRates)
{
	hcOrbit orbit = earthOrbit();
	const std::string printed = printedBy([&] { orbit.dump(); });
	EXPECT_NE(printed.find("Eccentricity\t\t(1 , 1 / century):\t1.671123E-02 , -4.392000E-05\n"), std::string::npos)
																									<< printed;
}

//------------------------------------------------------------------------------------------------------------
// the rotation

TEST(hcObliquity, ADefaultAxisTurnsOnceAnHour)
{
	const hcObliquity axis;
	EXPECT_EQ(axis.rotperiod, 3600 * hcDate::facSec);
	EXPECT_EQ(axis.phi0, 0.0);
}

TEST(hcObliquity, TheRotationAdvancesWithTime)
{
	const hcObliquity axis(0.0, 0.0, PI / 2, 0.25, 10.0);											// ten hours a turn
	const hcDate j2000(2000, 0, 0, 12, 0, 0);
	EXPECT_NEAR(axis.getRotState(j2000), 0.25, 1e-9);
	EXPECT_NEAR(axis.getRotState(j2000 + int128(5 * 3600) * hcDate::facSec), 0.25 + PI, 1e-6)		<< "half a turn";
	EXPECT_NEAR(axis.getRotState(j2000 + int128(20 * 3600) * hcDate::facSec), 0.25, 1e-6)			<< "two turns";
}

TEST(hcObliquity, ARotationPeriodKeepsItsFractionOfASecond)
{
	// OR4: the period was truncated to whole seconds - Uranus' 17.24 h, 62063.99999999999 s as a double, to 62063
	const hcObliquity uranus(97.77 * deg2rad, 77.43 * deg2rad, 15.10 * deg2rad, 0.0, 17.24);
	EXPECT_EQ(uranus.rotperiod, int128(62064) * hcDate::facSec);
	const hcDate j2000(2000, 0, 0, 12, 0, 0);
	const hcDate later = j2000 + int128(10000) * int128(62064) * hcDate::facSec;						// 10 000 true turns
	EXPECT_NEAR(std::remainder(uranus.getRotState(later), 2 * PI), 0.0, 1e-6)							<< "where it began";
}

TEST(hcObliquity, TheOrientationTurnsTheZAxisOntoTheRotationAxis)
{
	const hcObliquity mars(25.19 * deg2rad, 317.68 * deg2rad, 52.89 * deg2rad, 0.0, 24.62);
	const Matrix4x4 orientation = mars.getOrientation(hcDate(2000, 0, 0, 12, 0, 0));
	const Vec<4, hcFloat> z = orientation * Vec4D(0.0, 0.0, 1.0, 0.0);
	EXPECT_TRUE(near(Vec3D(z[0], z[1], z[2]), mars.getCartRotAxis(), 1e-9));
}

namespace {

// the IAU's body frame (Archinal et al. 2018) turned into the ecliptic, computed here in plain 3 x 3 matrices: the
// prime meridian turned by W about the pole, the pole put at (right ascension, declination) of the Earth's equatorial
// frame, and that frame turned by the obliquity of the ecliptic about the vernal equinox
using Matrix3 = std::array<std::array<double, 3>, 3>;

Matrix3 times(const Matrix3 &a, const Matrix3 &b)
{
	Matrix3 product{};
	for(uint i=0; i<3; ++i)
		for(uint j=0; j<3; ++j)
			for(uint k=0; k<3; ++k)
				product[i][j] += a[i][k] * b[k][j];
	return product;
}

Matrix3 turnZ(double angle) { return {{{std::cos(angle), -std::sin(angle), 0}, {std::sin(angle), std::cos(angle), 0}, {0, 0, 1}}}; }
Matrix3 turnX(double angle) { return {{{1, 0, 0}, {0, std::cos(angle), -std::sin(angle)}, {0, std::sin(angle), std::cos(angle)}}}; }

Matrix3 iauFrameInTheEcliptic(double rightAscension, double declination, double w)
{
	return times(times(times(turnX(-eclipObliquity), turnZ(PI / 2 + rightAscension)), turnX(PI / 2 - declination)), turnZ(w));
}

// the angle of the rotation that turns one orientation into the other, degrees: atan2 of its sine and cosine, which
// stays accurate near 0, where acos alone would not
double degreesBetween(const Matrix4x4 &m, const Matrix3 &r)
{
	Matrix3 relative{};																			// m transposed times r
	for(uint i=0; i<3; ++i)
		for(uint j=0; j<3; ++j)
			for(uint k=0; k<3; ++k)
				relative[i][j] += m(k, i) * r[k][j];
	const double cosine	= (relative[0][0] + relative[1][1] + relative[2][2] - 1) / 2;
	const double sine	= std::hypot(relative[2][1] - relative[1][2], relative[0][2] - relative[2][0],
									 relative[1][0] - relative[0][1]) / 2;
	return std::atan2(sine, cosine) * rad2deg;
}

}	// namespace

TEST(hcObliquity, TheOrientationIsTheIAUsBodyFrameInTheEcliptic)
{
	// OR5 (ecliptic-obliquity.pdf): the rotation was counted from the node on the ecliptic by an unsigned arc, with
	// 23.4 degrees for the obliquity. For half the poles the arc's sign was wrong: Jupiter 40.9, Pluto 35.0 degrees
	// off the IAU's frame
	const hcDate date(2010, 5, 1, 0, 0, 0);
	for(int ra=0; ra<360; ra+=15)
		for(int dec=-75; dec<=75; dec+=15)
		{
			SCOPED_TRACE(std::to_string(ra) + ", " + std::to_string(dec));
			const hcObliquity axis(0.0, ra * deg2rad, dec * deg2rad, 0.3, 10.0);
			EXPECT_LT(degreesBetween(axis.getOrientation(date),
									 iauFrameInTheEcliptic(axis.rasc, axis.decl, axis.getRotState(date))), 1e-6);
		}
}

TEST(hcObliquity, TheOrientationIsSPICEsIAUFrame)
{
	if(!std::filesystem::exists("../data/kernels/pck00010.tpc"))
		GTEST_SKIP() << "no SPICE kernels under ../data/kernels";
	Spicer::initialize();
	// the poles and prime meridians at J2000 as pck00010.tpc gives them; SPICE adds Jupiter's small nutation terms
	const struct { const char *frame; double ra, dec, w0, tolerance; } bodies[] = {
		{"IAU_SUN", 286.13, 63.87, 84.176, 1e-6}, {"IAU_VENUS", 272.76, 67.16, 160.20, 1e-6},
		{"IAU_MARS", 317.68143, 52.88650, 176.630, 1e-6}, {"IAU_JUPITER", 268.056595, 64.495303, 284.95, 2e-3},
		{"IAU_PLUTO", 132.993, -6.163, 302.695, 1e-6}};
	for(const auto &body : bodies)
	{
		SCOPED_TRACE(body.frame);
		SpiceDouble m[3][3];
		pxform_c(body.frame, "ECLIPJ2000", 0.0, m);
		Matrix3 spice{};
		for(uint i=0; i<3; ++i)
			for(uint j=0; j<3; ++j)
				spice[i][j] = m[i][j];
		const hcObliquity axis(0.0, body.ra * deg2rad, body.dec * deg2rad, body.w0 * deg2rad, 10.0);
		EXPECT_LT(degreesBetween(axis.getOrientation(hcDate(2000, 0, 0, 12, 0, 0)), spice), body.tolerance);
	}
}

TEST(hcObliquity, CopiesAreTheSameAxis)
{
	const hcObliquity original(0.1, 0.2, 0.3, 0.4, 5.0);
	hcObliquity copy(original), assigned;
	assigned = original;
	EXPECT_EQ(copy.rotperiod, original.rotperiod);
	EXPECT_EQ(assigned.decl, original.decl);
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST(hcOrbit, AnOrbitIsEvaluatedFromItsEpoch)
{
	const hcOrbit atJ2000(1.0, 0.1, 0.0, 1.0, 0.5, 0.0, 0, 0, 0, 1.0, 0, 0, 0);
	const int128 later = int128(1000) * day;
	const hcOrbit atLater(1.0, 0.1, 0.0, 1.0, 0.5, 0.0, 0, 0, 0, 1.0, 0, 0, later);
	EXPECT_TRUE(near(atLater.evaluateAt(later), atJ2000.evaluateAt(0), 1e-12))							<< "the elements hold at the epoch";
}

TEST(hcObliquity, TheRotationAngleIsInOneTurnBeforeJ2000Too)
{
	const hcObliquity axis(0.0, 0.0, PI / 2, 1.0, 10.0);
	for(int hours : {-1000, -7, -1, 3, 12345})
	{
		const double angle = axis.getRotState(hcDate(2000, 0, 0, 12, 0, 0) + int128(hours) * 3600 * hcDate::facSec);
		EXPECT_GE(angle, 0.0)																			<< hours << " h";
		EXPECT_LT(angle, 2 * PI)																		<< hours << " h";
		EXPECT_NEAR(std::remainder(angle - 1.0 - hours / 10.0 * 2 * PI, 2 * PI), 0.0, 1e-9)				<< hours << " h";
	}
}

TEST(hcObliquity, TheOrientationIsARotation)
{
	const hcObliquity venus(177.36 * deg2rad, 92.76 * deg2rad, -67.16 * deg2rad, 0.0, 5832.5);
	const Matrix4x4 m = venus.getOrientation(hcDate(2010, 5, 1, 0, 0, 0));
	for(uint i=0; i<3; ++i)
		for(uint j=0; j<3; ++j)
		{
			double dot = 0.0;
			for(uint k=0; k<3; ++k)
				dot += m(k, i) * m(k, j);
			EXPECT_NEAR(dot, i == j ? 1.0 : 0.0, 1e-12)													<< "columns " << i << ", " << j;
		}
	const double det = m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) - m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0))
					 + m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0));
	EXPECT_NEAR(det, 1.0, 1e-12)																		<< "not a reflection";
	EXPECT_NEAR(venus.getCartRotAxis().length(), 1.0, 1e-12);
}

// plain values: copied as their bytes
static_assert(std::is_trivially_copyable_v<hcOrbit> && std::is_trivially_copyable_v<hcObliquity>);
static_assert(!std::has_virtual_destructor_v<hcOrbit>);

//------------------------------------------------------------------------------------------------------------
// the orbit as a line, declared only before the refactoring and defined as decided

namespace {

class hcOrbitLine_ : public HeadlessGL {};

Vec3D vertex(const hcDFragmentND<3, 9> &strip, uint i)
{
	return Vec3D(strip.vbo_frag_data[i][0], strip.vbo_frag_data[i][1], strip.vbo_frag_data[i][2]);
}

}	// namespace

TEST_F(hcOrbitLine_, AnOrbitIsDrawnOverOnePeriodAndClosed)
{
	const hcOrbit orbit = earthOrbit();
	const hcDate j2000(2000, 0, 0, 12, 0, 0);
	const double scale = 1.0 / AU;
	const std::unique_ptr<hcDLineStrip3D> strip = orbit.createDrawableOrbit(j2000, scale, 12);
	ASSERT_NE(strip, nullptr);
	ASSERT_EQ(strip->numVertices, 13u)																<< "twelve places and the first again";
	Vec3D first = orbit.evaluateAt(j2000);
	first *= scale;
	EXPECT_TRUE(near(vertex(*strip, 0), first, 1e-6));
	EXPECT_TRUE(near(vertex(*strip, 12), vertex(*strip, 0), 0.0))									<< "closed";
	Vec3D quarter = orbit.evaluateAt(j2000.absoluteTime + orbit.getOrbitalPeriod() / 12 * 3);
	quarter *= scale;
	EXPECT_TRUE(near(vertex(*strip, 3), quarter, 1e-6))												<< "a quarter period on";
	EXPECT_EQ(strip->drawOptions.renderingMode, static_cast<GLenum>(GL_LINE_STRIP));
}

TEST_F(hcOrbitLine_, AnOrbitWithoutMotionHasNoLine)
{
	const hcOrbit still;
	EXPECT_EQ(still.createDrawableOrbit(hcDate(2000, 0, 0, 12, 0, 0)), nullptr)						<< "no period";
}
