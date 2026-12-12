// Tests for src/pfss - the PFSS model's spherical-harmonic solutions (Xudong Sun's _sun, used by PFSSsolution; the
// parked _hoek), the CSSS model's coefficients (SphericalGrid::evaluateCSSS), and the dipole fields (parked).
// Characterization first, against the code as it was (refactor/units/src/pfss/plan.md); the findings are pinned for
// their fixes. PFSS_visualization (GUI, parked) is drawn in a GL context without a display (tests/support/headlessGL.h).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include "src/pfss.h"
#include "engine/hcConstants.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <type_traits>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

struct File
{
	fs::path path = fs::temp_directory_path() / ("pfss_" + std::to_string(getpid()) + "_"
					+ ::testing::UnitTest::GetInstance()->current_test_info()->name());
	~File() { fs::remove(path); }
	std::string text() const { std::ifstream in(path); std::stringstream s; s << in.rdbuf(); return s.str(); }
};

void fill(PFSSsolution_SHC &s)
{
	for(uint l=0; l<=s.coeffOrder; ++l)
		for(uint m=0; m<=l; ++m)
		{
			s.g[l][m] = 0.123456 * (l + 1) - 0.0111 * m;
			s.h[l][m] = -0.654321 * (l + 1) + 0.0222 * m;
		}
}

void zero(PFSSsolution_SHC &s)
{
	for(uint l=0; l<=s.coeffOrder; ++l)
		for(uint m=0; m<=l; ++m)
			s.g[l][m] = s.h[l][m] = 0.0;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the dipole fields (parked)

TEST(pfss, ADipolesFieldIsTwoCosThetaAndSinThetaOverRCubed)
{
	const Vec3D pos(2.0 * r_sol, 0.6, 1.0);
	const Vec3D B = getDipoleField(pos, 3.0);
	EXPECT_NEAR(B[0], 3.0 / 8.0 * 2.0 * std::cos(0.6), 1E-12);
	EXPECT_NEAR(B[1], 3.0 / 8.0 * std::sin(0.6), 1E-12);
	EXPECT_EQ(B[2], 0.0);
}

TEST(pfss, TheCurrentSheetDipoleFollowsVeselovskyAndPanasenco)
{
	const double dipole = 1E-5;
	const Vec3D pos(2.0 * r_sol, 0.6, 1.0);
	const double mu = 4 * PI * 1E-7 * dipole;
	const double B0 = -1E-8, r0 = 2.5;
	const double Ba = std::pow(B0 * r0 * r0, 3) / (4 * mu * mu);
	const double rho = 2.0 / (2 * mu / (B0 * r0 * r0));
	const Vec3D B = getDipoleCurrentField(pos, dipole);
	EXPECT_NEAR(B[0], Ba / (rho * rho) * (std::cos(0.6) / rho - 1.0), std::fabs(B[0]) * 1E-12);
	EXPECT_NEAR(B[1], 1 / (2 * rho * rho * rho) * Ba * std::sin(0.6), std::fabs(B[1]) * 1E-12);
}

//------------------------------------------------------------------------------------------------------------
// PFSSsolution_SHC_sun

TEST(pfss, ASolutionOfAnOrderHasItsCoefficientsAndPolynomials)
{
	PFSSsolution_SHC_sun s;
	s.init(3, 2.5 * r_sol);
	EXPECT_EQ(s.coeffOrder, 3u);
	EXPECT_DOUBLE_EQ(s.sourceSurfaceFactor, 2.5);
	EXPECT_NEAR(s.assLegPoly[1][0](0.5), 0.5, 1E-12)								<< "Schmidt: P_1^0 = x";
	EXPECT_NEAR(s.assLegPoly[1][1](0.5), std::sqrt(0.75), 1E-12)					<< "Schmidt: P_1^1 = sqrt(1 - x^2)";
	EXPECT_NEAR(s.assLegPoly[2][0](0.5), 0.5 * (3 * 0.25 - 1), 1E-12);
}

TEST(pfss, ADipolesCoefficientGivesItsFieldBelowTheSourceSurface)
{
	// Sun's equations 16 and 17 for g_1^0 alone: B_r = g cos(theta) (r_sol/r)^3 (2 + (r/r_ss)^3) / (2 + (r_sol/r_ss)^3),
	// B_theta = g sin(theta) (r_sol/r)^3 (1 - (r/r_ss)^3) / (2 + (r_sol/r_ss)^3)
	PFSSsolution_SHC_sun s;
	s.init(2, 2.5 * r_sol);
	zero(s);
	s.g[1][0] = 1.7;
	const double r = 1.4 * r_sol, theta = 0.7;
	Vec3D B;
	s.eval(Vec3D(r, theta, 0.3), B);
	const double q = std::pow(1.0 / 1.4, 3), d = 2 + std::pow(1.0 / 2.5, 3);
	EXPECT_NEAR(B[0], 1.7 * std::cos(theta) * q * (2 + std::pow(1.4 / 2.5, 3)) / d, 1E-12);
	EXPECT_NEAR(B[1], 1.7 * std::sin(theta) * q * (1 - std::pow(1.4 / 2.5, 3)) / d, 1E-12);
	EXPECT_NEAR(B[2], 0.0, 1E-15);
	s.eval(Vec3D(2.5 * r_sol, theta, 0.3), B);
	EXPECT_NEAR(B[1], 0.0, 1E-15)															<< "radial at the source surface";
}

TEST(pfss, AUniformMagnetogramGivesItsMeanOverSinTheta)
{
	// g_0^0 = (2 l + 1) / (w h) sum over the pixels of B / sin(theta) P_0^0 - here B = 1
	SynPhotMagfield photo;
	static_cast<hcImageFloat &>(photo).init(8, 5);
	for(uint x=0; x<8; ++x)
		for(uint y=0; y<5; ++y)
			photo(x, y) = 1.0;
	photo.synInfo.maxSinLat = 0.9;
	PFSSsolution_SHC_sun s;
	s.determineCoefficientsFromPhotMagfield(1, 2.5 * r_sol, photo);
	double sum = 0.0;
	for(uint y=0; y<5; ++y)
		sum += 1.0 / std::sin(PI / 2.0 - std::asin(0.9 - (4 - y) * 1.8 / 4.0));
	EXPECT_NEAR(s.g[0][0], sum / 5.0, 1E-12);
	EXPECT_NEAR(s.h[0][0], 0.0, 1E-12);
	EXPECT_NEAR(s.g[1][1], 0.0, 1E-12)													<< "no longitude dependence";
}

TEST(pfss, ItsCoefficientsAreWrittenAsTwoBlocks)
{
	const File file;
	PFSSsolution_SHC_sun s;
	s.init(1, 2.5 * r_sol);
	fill(s);
	s.exportCoefficients(file.path.c_str());
	EXPECT_EQ(file.text(), "0 0.123456 \t\t g's\n1 0.246912 0.235812 \n\n0 -0.654321 \t\t h's\n1 -1.308642 -1.286442 \n");
}

TEST(pfss, ACoefficientFileIsReadBackAsWritten)
{
	// PF2 (refactor/BUGS.md): every h lost its last digit - a token's end was cut one short in the h block - and the
	// values were read as floats
	const File file;
	PFSSsolution_SHC_sun s;
	s.init(2, 2.5 * r_sol);
	fill(s);
	s.exportCoefficients(file.path.c_str());
	PFSSsolution_SHC_sun read;
	ASSERT_TRUE(read.importCoefficients(file.path.string(), false, 2.0 * r_sol));
	EXPECT_EQ(read.coeffOrder, 2u);
	EXPECT_DOUBLE_EQ(read.sourceSurfaceFactor, 2.0);
	EXPECT_EQ(read.g[2][1], 0.359268);
	EXPECT_EQ(read.h[2][0], -1.962963);
	EXPECT_EQ(read.h[2][2], -1.918563);
	PFSSsolution_SHC_sun wso;
	ASSERT_TRUE(wso.importCoefficients(file.path.string(), true, 2.5 * r_sol));
	EXPECT_DOUBLE_EQ(wso.g[2][1], 0.00359268)												<< "WSO's are divided by 100";
}

TEST(pfss, ALongCoefficientFileIsRead)
{
	// PF2: a line of 101 characters or more overflowed a 100-byte buffer (order 12: 109 bytes written)
	const File file;
	PFSSsolution_SHC_sun s;
	s.init(12, 2.5 * r_sol);
	fill(s);
	s.exportCoefficients(file.path.c_str());
	PFSSsolution_SHC_sun read;
	ASSERT_TRUE(read.importCoefficients(file.path.string(), false, 2.5 * r_sol));
	EXPECT_EQ(read.coeffOrder, 12u);
	EXPECT_EQ(read.g[12][12], 1.471728);
	EXPECT_EQ(read.h[12][7], -8.350773);
}

TEST(pfss, AFileWithoutTheHBlockHasNoHs)
{
	// PF2: the first pass read to the blank line, and strcmp'd the null at the end: it died
	const File file;
	std::ofstream(file.path) << "0 1.0 \n1 2.0 3.0 \n";
	PFSSsolution_SHC_sun s;
	ASSERT_TRUE(s.importCoefficients(file.path.string(), false, 2.5 * r_sol));
	EXPECT_EQ(s.coeffOrder, 1u);
	EXPECT_EQ(s.g[1][1], 3.0);
	EXPECT_EQ(s.h[1][1], 0.0);
}

TEST(pfss, AMissingCoefficientFileIsAnEmptySolution)
{
	PFSSsolution_SHC_sun s;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(s.importCoefficients("/nonexistent/coeff", false, 2.0 * r_sol));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(s.coeffOrder, 0u);
	EXPECT_DOUBLE_EQ(s.sourceSurfaceFactor, 2.5);
}

TEST(pfss, ADifferenceIsTheSmallerRelativeDifference)
{
	// PF3 (refactor/BUGS.md): the factor was passed where init takes a radius in m - the difference's was 3.6e-9
	PFSSsolution_SHC_sun a, b;
	a.init(1, 2.5 * r_sol);
	b.init(1, 2.5 * r_sol);
	fill(a);
	fill(b);
	b.g[1][1] *= 1.1;
	const PFSSsolution_SHC_sun d = a - b;
	EXPECT_NEAR(d.g[1][1], 0.1 / 1.1, 1E-12)												<< "|a - b| / max(|a|, |b|)";
	EXPECT_EQ(d.g[1][0], 0.0);
	EXPECT_DOUBLE_EQ(d.sourceSurfaceFactor, 2.5);
	PFSSsolution_SHC_sun c;
	c.init(2, 2.5 * r_sol);
	testing::internal::CaptureStderr();
	const PFSSsolution_SHC_sun mismatch = a - c;
	EXPECT_NE(testing::internal::GetCapturedStderr().find("do not match"), std::string::npos);
	EXPECT_EQ(mismatch.coeffOrder, 0u);
}

TEST(pfss, ACopyHasTheCoefficients)
{
	PFSSsolution_SHC_sun a;
	a.init(2, 2.5 * r_sol);
	fill(a);
	const PFSSsolution_SHC_sun b(a);
	EXPECT_EQ(b.coeffOrder, 2u);
	EXPECT_DOUBLE_EQ(b.sourceSurfaceFactor, 2.5);
	EXPECT_EQ(b.g[2][1], a.g[2][1]);
	EXPECT_NE(b.g.data(), a.g.data());
}

TEST(pfss, ACopyOfADefaultSolutionIsEmpty)
{
	// PF4: it copied the other's null coefficients, and died; a default's source surface was unset
	const PFSSsolution_SHC_sun a;
	EXPECT_DOUBLE_EQ(a.sourceSurfaceFactor, 2.5)											<< "an empty solution's, as a missing file's";
	const PFSSsolution_SHC_sun b(a);
	EXPECT_EQ(b.coeffOrder, 0u);
	EXPECT_TRUE(b.g.empty());
	EXPECT_DOUBLE_EQ(b.sourceSurfaceFactor, 2.5);
}

//------------------------------------------------------------------------------------------------------------
// PFSSsolution_SHC_hoek (parked)

TEST(pfss, HoeksCopyHasTheCoefficients)
{
	// PF4: its assignment said it was not implemented, and the copy had nothing
	PFSSsolution_SHC_hoek a;
	a.init(2, 2.5 * r_sol);
	fill(a);
	testing::internal::CaptureStdout();
	const PFSSsolution_SHC_hoek b(a);
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "");
	EXPECT_EQ(b.coeffOrder, 2u);
	EXPECT_EQ(b.h[2][1], a.h[2][1]);
	PFSSsolution_SHC_hoek c;
	c = a;
	EXPECT_EQ(c.g[1][0], a.g[1][0]);
	const PFSSsolution_SHC_hoek d = a - b;
	EXPECT_DOUBLE_EQ(d.sourceSurfaceFactor, 2.5)											<< "PF3 here too";
}

TEST(pfss, HoeksDipoleIsItsRadialTerm)
{
	// g_1^0 alone at theta = 0: B_r = g (2 (r_sol/r)^3 - c (r/r_ss)^0), c = -(r_sol/r_ss)^3
	PFSSsolution_SHC_hoek s;
	s.init(1, 2.5 * r_sol);
	zero(s);
	s.g[1][0] = 2.0;
	Vec3D B;
	s.eval(Vec3D(1.5 * r_sol, 0.0, 0.0), B);
	const double c = -std::pow(1.0 / 2.5, 3);
	EXPECT_NEAR(B[0], 2.0 * (2 * std::pow(1.0 / 1.5, 3) - c), 1E-12);
}

//------------------------------------------------------------------------------------------------------------
// CSSS_magfield

TEST(pfss, ACSSSFileGivesItsOrderAndCoefficients)
{
	const File file;
	std::ofstream(file.path) << "# CSSS coefficients\n2\n0 0 1.5 0.0\n1 0 0.25 0.0\n1 1 -0.5 0.75\n2 2 0.125 -0.25\n";
	CSSS_magfield c(file.path.c_str());
	EXPECT_EQ(c.order, 2u);
	EXPECT_EQ(c.g[1][1], -0.5);
	EXPECT_EQ(c.h[1][1], 0.75);
	EXPECT_EQ(c.h[2][2], -0.25);
	EXPECT_EQ(c.g[2][0], 0.0)																<< "not in the file";
	EXPECT_DOUBLE_EQ(c.sourceSurfaceFactor, 2.5);
	Vec3D B;
	c.eval(Vec3D(1.4 * r_sol, 0.7, 0.3), B);
	PFSSsolution_SHC_sun s;
	s.init(2, 2.5 * r_sol);
	for(uint l=0; l<=2; ++l)
		for(uint m=0; m<=l; ++m)
		{
			s.g[l][m] = c.g[l][m];
			s.h[l][m] = c.h[l][m];
		}
	Vec3D same;
	s.eval(Vec3D(1.4 * r_sol, 0.7, 0.3), same);
	for(uint k=0; k<3; ++k)
		EXPECT_NEAR(B[k], same[k], 1E-12)													<< "the _sun formula, in double";
}

TEST(pfss, ACSSSDumpTellsEveryCoefficient)
{
	// PF6 (refactor/BUGS.md): it printed m under "l:" and l under "m:", and began at l = 1
	CSSS_magfield c;
	c.init(1);
	c.g[1][0] = 1.0;
	testing::internal::CaptureStdout();
	c.dump();
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
			  "CSSS harmonic coefficients (up to order 1):\n----------------------------------------------------------\n"
			  "l:\t0, m:\t0, g_lm:\t0.000000E+00, h_lm:\t0.000000E+00\n"
			  "l:\t1, m:\t0, g_lm:\t1.000000E+00, h_lm:\t0.000000E+00\n"
			  "l:\t1, m:\t1, g_lm:\t0.000000E+00, h_lm:\t0.000000E+00\n");
}

TEST(pfss, ACSSSCopyHasTheCoefficients)
{
	// PF4: the default constructor printed "ERROR! ... not implemented", the copy too, and copied nothing
	testing::internal::CaptureStdout();
	CSSS_magfield a;
	a.init(2);
	a.g[2][1] = 0.5;
	a.h[1][1] = -0.25;
	const CSSS_magfield b(a);
	CSSS_magfield c;
	c = a;
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "");
	EXPECT_EQ(b.order, 2u);
	EXPECT_EQ(b.g[2][1], 0.5);
	EXPECT_EQ(c.h[1][1], -0.25);
	EXPECT_NE(c.g.data(), a.g.data());
}

//------------------------------------------------------------------------------------------------------------
// the contract (pass F)

static_assert(std::is_abstract_v<PFSSsolution_SHC> && std::has_virtual_destructor_v<PFSSsolution_SHC>,
			  "the base of the two formulations");
static_assert(std::is_copy_constructible_v<PFSSsolution_SHC_sun> && std::is_copy_assignable_v<PFSSsolution_SHC_sun>);
static_assert(std::is_nothrow_move_constructible_v<PFSSsolution_SHC_sun>
			  && std::is_nothrow_move_assignable_v<PFSSsolution_SHC_sun>);
static_assert(std::is_nothrow_move_constructible_v<PFSSsolution_SHC_hoek>
			  && std::is_nothrow_move_assignable_v<PFSSsolution_SHC_hoek>);
static_assert(std::is_nothrow_move_constructible_v<CSSS_magfield> && std::is_nothrow_move_assignable_v<CSSS_magfield>);
static_assert(!std::is_convertible_v<const char *, CSSS_magfield>,			"a file name is no implicit CSSS solution");
static_assert(!std::is_convertible_v<const char *, PFSS_visualization>,	"nor an implicit scene");
static_assert(!std::is_copy_constructible_v<PFSS_visualization>,			"it owns its field lines");

TEST(pfss, AMovedSolutionHasTheCoefficients)
{
	PFSSsolution_SHC_sun a;
	a.init(2, 2.0 * r_sol);
	fill(a);
	const double g21 = a.g[2][1];
	PFSSsolution_SHC_sun b(std::move(a));
	EXPECT_EQ(b.coeffOrder, 2u);
	EXPECT_EQ(b.g[2][1], g21);
	EXPECT_EQ(b.assLegPoly.size(), 3u);
	EXPECT_DOUBLE_EQ(b.sourceSurfaceFactor, 2.0);
	a = b;																					// a moved-from one takes a copy
	EXPECT_EQ(a.g[2][1], g21);
	PFSSsolution_SHC_sun c;
	c = std::move(b);
	EXPECT_EQ(c.h[1][1], a.h[1][1]);
}

TEST(pfss, ASolutionIsEvaluatedThroughItsConstBase)
{
	PFSSsolution_SHC_sun s;
	s.init(2, 2.5 * r_sol);
	fill(s);
	const PFSSsolution_SHC &base = s;
	const Vec3D pos(1.7 * r_sol, 1.1, 2.3);
	Vec3D viaBase, direct;
	base.eval(pos, viaBase);
	s.eval(pos, direct);
	for(uint k=0; k<3; ++k)
		EXPECT_EQ(viaBase[k], direct[k]);
}

TEST(pfss, ACSSSFilesOrderIsItsFirstLinesLastDigits)
{
	// the first line that is not a comment; its last three digits in a row, or two, or one
	const File file;
	std::ofstream(file.path) << "# CSSS coefficients, 999 in a comment\nthe solution of order 12\n12 3 0.5 -0.5\n";
	CSSS_magfield c;
	ASSERT_TRUE(c.load(file.path.c_str()));
	EXPECT_EQ(c.order, 12u);
	EXPECT_EQ(c.g[12][3], 0.5);
	EXPECT_EQ(c.h[12][3], -0.5);
}

TEST(pfss, ACSSSFileWithoutAnOrderIsReported)
{
	const File file;
	std::ofstream(file.path) << "# CSSS coefficients\nno order here\n0 0 1.0 0.0\n";
	CSSS_magfield c;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(c.load(file.path.c_str()));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("gives no order"), std::string::npos);
	EXPECT_TRUE(c.g.empty());
}

TEST(pfss, ACSSSCoefficientBeyondTheOrderIsReported)
{
	const File file;
	std::ofstream(file.path) << "1\n1 1 0.25 0.5\n2 0 1.0 0.0\n";
	CSSS_magfield c;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(c.load(file.path.c_str()));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("beyond its order 1"), std::string::npos);
	EXPECT_EQ(c.g[1][1], 0.25)																<< "the lines before it read";
}

TEST(pfss, ACSSSExportIsACoefficientFile)
{
	// the format of the code before the refactoring (its sprintf'd "%f " per value), read back by importCoefficients
	const File file;
	CSSS_magfield c;
	c.init(1);
	c.g[1][1] = 0.25;
	c.h[1][1] = -0.5;
	c.exportCoefficients(file.path.c_str());
	EXPECT_EQ(file.text(), "0 0.000000 \t\t g's\n1 0.000000 0.250000 \n\n0 0.000000 \t\t h's\n1 0.000000 -0.500000 \n");
	PFSSsolution_SHC_sun s;
	ASSERT_TRUE(s.importCoefficients(file.path.string(), false, 2.5 * r_sol));
	EXPECT_EQ(s.g[1][1], 0.25);
	EXPECT_EQ(s.h[1][1], -0.5);
}

TEST(pfss, AComparisonOfAMissingFileIsReportedAndNotWritten)
{
	const File one, out{one.path.string() + "_out"};
	PFSSsolution_SHC_sun s;
	s.init(1, 2.5 * r_sol);
	s.exportCoefficients(one.path.c_str());
	testing::internal::CaptureStderr();
	PFSS_visualization::compareCoeffFiles(one.path.c_str(), "no_such_coefficients", out.path.c_str());
	EXPECT_NE(testing::internal::GetCapturedStderr().find("'no_such_coefficients' could not be read"), std::string::npos);
	EXPECT_FALSE(fs::exists(out.path));
}

//------------------------------------------------------------------------------------------------------------
// PFSS_visualization (parked) - in a GL context

class PFSSvisualization : public HeadlessGL {};

TEST_F(PFSSvisualization, ItsFieldLinesAreFragmentsOfTheirOwn)
{
	// PF7 (refactor/BUGS.md): initScene handed one line strip on its stack to the object for every line - the object
	// takes what it is given over, so every slot was that object, and destroying the scene freed it, long gone
	const File file;
	PFSSsolution_SHC_sun s;
	s.init(1, 2.5 * r_sol);
	zero(s);
	s.g[1][0] = 100.0;
	s.exportCoefficients(file.path.c_str());
	{
		testing::internal::CaptureStderr();
		PFSS_visualization v;
		v.initFromCoeffFile(file.path.c_str());
		testing::internal::GetCapturedStderr();
		const hcDObject3D &lines = v.magLines[0];
		ASSERT_GT(lines.numOccupiedSlots, 1u);
		EXPECT_NE(lines.elements[0], lines.elements[1]);
	}
}

TEST(pfss, TwoCoefficientFilesAreComparedByTheirRelativeDifferences)
{
	const File one, two{one.path.string() + "_2"}, out{one.path.string() + "_out"};
	PFSSsolution_SHC_sun s;
	s.init(1, 2.5 * r_sol);
	fill(s);
	s.exportCoefficients(one.path.c_str());
	s.g[1][1] = 0.471624;
	s.h[1][0] = -2.617284;
	s.exportCoefficients(two.path.c_str());
	PFSS_visualization::compareCoeffFiles(one.path.c_str(), two.path.c_str(), out.path.c_str());	// static: no scene
	EXPECT_EQ(out.text(), "0 0.000000\t\n1 0.000000\t1.000000\t\n\n0 0.000000\t\n1 1.000000\t0.000000\t\n\n"
						  "Accumulated error in g: 1.000000\nAccumulated error in h: 1.000000\n");
}

namespace {

// a WSO synoptic file: two header lines, then per longitude a row - its label and the 30 latitudes' values
void writeWSO(const fs::path &path, uint rows, const std::string &label = "CT1234:360")
{
	std::ofstream out(path);
	out << "Carrington rotation 1234\nheader\n";
	for(uint j=0; j<rows; ++j)
	{
		out << label;
		for(uint i=0; i<30; ++i)
			out << " " << i;
		out << "\n";
	}
}

}	// namespace

TEST_F(PFSSvisualization, AMisalignedWSOFileIsReportedNotTheEndOfTheProgram)
{
	// PF9 (refactor/BUGS.md): a row that did not begin with "CT" called exit(1)
	const File file;
	writeWSO(file.path, 3, "XX1234:360");
	testing::internal::CaptureStderr();
	PFSS_visualization v;
	v.initFromSynopticWSO(2, file.path.c_str());
	EXPECT_NE(testing::internal::GetCapturedStderr().find("alignment"), std::string::npos);
	EXPECT_FALSE(fs::exists(file.path.string() + ".FITS"));
}

TEST_F(PFSSvisualization, AWSOFileOfMoreThanOneRotationIsReported)
{
	// PF9: the 74th row was written left of the image's first column - hcImage threw std::out_of_range
	const File file;
	writeWSO(file.path, 74);
	testing::internal::CaptureStderr();
	PFSS_visualization v;
	EXPECT_NO_THROW(v.initFromSynopticWSO(2, file.path.c_str()));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("73"), std::string::npos);
	EXPECT_FALSE(fs::exists(file.path.string() + ".FITS"));
}

TEST_F(PFSSvisualization, AMagnetogramThatDoesNotLoadIsReported)
{
	// PF10 (refactor/BUGS.md): the load's result was not looked at - an empty magnetogram's coefficients were 0 times
	// 1/(0 * 0), NaN, and the scene was drawn from them
	testing::internal::CaptureStderr();
	PFSS_visualization v;
	v.initFromSynopticFITSsineLat(2, "no_such_magnetogram.fits");
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no_such_magnetogram.fits"), std::string::npos);
	EXPECT_EQ(v.magfield.coeffOrder, 0u);
	EXPECT_TRUE(v.magfield.g.empty());
}

TEST_F(PFSSvisualization, ASecondSceneHasOneSunAndOneSourceSurface)
{
	// PF11 (refactor/BUGS.md): init appended another sphere to the sun and to the source surface every time it ran
	const File file;
	PFSSsolution_SHC_sun s;
	s.init(1, 2.5 * r_sol);
	zero(s);
	s.g[1][0] = 100.0;
	s.exportCoefficients(file.path.c_str());
	testing::internal::CaptureStderr();
	PFSS_visualization v;
	v.initFromCoeffFile(file.path.c_str());
	v.initFromCoeffFile(file.path.c_str());
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(v.sun.numOccupiedSlots, 1u);
	EXPECT_EQ(v.sources.numOccupiedSlots, 1u);
}

TEST_F(PFSSvisualization, TheRadialFieldsImageHasTheSouthPoleInItsFirstRow)
{
	// a dipole's g_10 of 100: B_r = 100 cos(theta) on the sun
	const File file{fs::temp_directory_path() / ("pfss_" + std::to_string(getpid()) + "_radial.fits")};
	testing::internal::CaptureStderr();
	PFSS_visualization v;
	testing::internal::GetCapturedStderr();
	v.magfield.init(1, 2.5 * r_sol);
	v.magfield.g[1][0] = 100.0;
	const PFSS_visualization &scene = v;
	scene.exportRadialMagfieldAtHeight(r_sol, file.path.c_str());
	hcImageFITS img(file.path.string());
	ASSERT_EQ(img.width, 800u);
	ASSERT_EQ(img.height, 200u);
	EXPECT_NEAR(img(0, 0), -100.0, 1E-3)													<< "the south pole";
	EXPECT_NEAR(img(400, 199), 100.0, 1E-3)													<< "the north pole";
	EXPECT_NEAR(img(123, 100), 100.0 * std::cos(PI - PI / 199 * 100), 1E-3);
}
