// Magline: a magnetic field line traced through a grid's field from a point, down and up to the grid's boundaries,
// sampled into positions and fields; interpolated at heights, compared with another line, stored in binary.
// Characterization first, against the code as it was (refactor/units/src/magline/plan.md).

#include <gtest/gtest.h>

#include "src/magline.h"
#include "src/grids.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

// a 5-shell grid from the photosphere to 2.5 solar radii, filled with a radial field B_r = sign / r^2: its field lines
// are straight and open, from the lower boundary to the upper one
SphericalGrid &radialGrid(double sign = 1.0)
{
	static SphericalGrid grid;
	static bool made = false;
	if (!made)
	{
		EXPECT_TRUE(grid.init(false, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 5, 1.0));
		made = true;
	}
	for (uint ind = 0; ind < grid.numGridPoints; ++ind)
	{
		const double r = grid.pos[ind][0];
		grid.B[ind]    = Vec3D(sign / (r * r), 0.0, 0.0);
	}
	return grid;
}

std::string tempFile(const std::string &name)
{
	return (std::filesystem::path(::testing::TempDir()) / ("test_magline_" + name)).string();
}

// a line of three samples, made by hand: no tracing
void handMade(Magline &line)
{
	line.init();
	line.numSamples = 3;
	line.valid      = true;
	line.closed     = false;
	line.polarity   = true;
	for (uint i = 0; i < 3; ++i)
	{
		line.posdata[i] = Vec3D(r_sol * (1.0 + 0.5 * i), 1.5, 0.25);
		line.magdata[i] = Vec3D(1.0 / (1.0 + i), 0.1 * i, -0.2 * i);
	}
}

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// tracing

TEST(Magline, ANewLineHasNoSamples)
{
	const Magline line;
	EXPECT_EQ(line.numSamples, 0u);
	EXPECT_FALSE(line.valid);
	EXPECT_FALSE(line.closed);
	EXPECT_FALSE(line.polarity);
}

TEST(Magline, ARadialFieldGivesAStraightOpenLineFromBoundaryToBoundary)
{
	// ML1: the tracing cast every grid to EllipticalGrid, a plain one too - UBSan halted here; it runs under it now
	SphericalGrid &grid = radialGrid();
	Magline line;
	const Vec3D start(0.5 * (grid.lowerR + grid.upperR), PI / 2, 1.0);
	unsigned char code = 255;
	quietly([&] { code = line.createMaglineThroughPos(grid, start, false); });
	EXPECT_EQ(code, 0u);
	EXPECT_TRUE(line.valid);
	EXPECT_FALSE(line.closed)																		<< "open: one end on the source surface";
	EXPECT_TRUE(line.polarity)																		<< "outward at the photosphere";
	ASSERT_EQ(line.numSamples, 29u)																<< "26 before ML9: halving the step at the top";
	EXPECT_NEAR(line.posdata[0][0] / grid.lowerR, 1.0, 1E-5)										<< "from the lower boundary";
	EXPECT_NEAR(line.posdata[line.numSamples - 1][0] / grid.upperR, 1.0, 1E-5)						<< "to the upper one";
	for (uint i = 0; i < line.numSamples; ++i)
	{
		EXPECT_NEAR(line.posdata[i][1], PI / 2, 1E-9)												<< "straight: sample " << i;
		EXPECT_NEAR(line.posdata[i][2], 1.0, 1E-4)													<< "straight: sample " << i;
		if (i > 0)
		{
			EXPECT_GT(line.posdata[i][0], line.posdata[i - 1][0])									<< "lowest first: " << i;
		}
		EXPECT_LE(line.posdata[i][0], grid.upperR * (1.0 + 1E-12))									<< "inside: " << i;
		EXPECT_GT(line.magdata[i][0], 0.0);
	}
	// ML9: a step landing within the grid's tolerance above its top shell (1e-4) was kept - 3.6e-5 above it - and the
	// boundary point appended after it, lower: the line's top was not monotonic
}

TEST(Magline, ALineFromEitherBoundaryReachesTheOther)
{
	SphericalGrid &grid = radialGrid();
	Magline fromLower, fromUpper;
	unsigned char lowerCode = 255, upperCode = 255;
	quietly([&] {
		lowerCode = fromLower.createMaglineThroughPos(grid, Vec3D(grid.lowerR, PI / 2, 1.0), false);
		upperCode = fromUpper.createMaglineThroughPos(grid, Vec3D(grid.upperR, PI / 2, 1.0), false);
	});
	EXPECT_EQ(lowerCode, 0u);
	EXPECT_EQ(upperCode, 0u);
	EXPECT_TRUE(fromLower.valid);
	EXPECT_TRUE(fromUpper.valid);
	EXPECT_EQ(fromLower.numSamples, 16u)															<< "17 before ML9";
	EXPECT_EQ(fromUpper.numSamples, 16u);
	EXPECT_NEAR(fromLower.posdata[fromLower.numSamples - 1][0] / grid.upperR, 1.0, 1E-5);
	EXPECT_NEAR(fromUpper.posdata[0][0] / grid.lowerR, 1.0, 1E-5);
}

TEST(Magline, AnInwardFieldGivesANegativeLineStillLowestFirst)
{
	SphericalGrid &grid = radialGrid(-1.0);
	Magline line;
	quietly([&] { line.createMaglineThroughPos(grid, Vec3D(0.5 * (grid.lowerR + grid.upperR), PI / 2, 1.0), false); });
	radialGrid(1.0);
	EXPECT_TRUE(line.valid);
	EXPECT_FALSE(line.polarity)																		<< "into the photosphere";
	ASSERT_GT(line.numSamples, 1u);
	EXPECT_LT(line.posdata[0][0], line.posdata[line.numSamples - 1][0]);
}

TEST(Magline, ALineOfMoreSamplesThanItHoldsIsInvalidAndEmpty)
{
	// ML2: both halves valid, together over maxNumPointsPerMagline - the code 32 was set and the data not copied, but
	// numSamples kept the sum (1060), the sort read past the arrays (ASan), the line came out valid, the code 64
	static SphericalGrid wound;
	ASSERT_TRUE(wound.init(false, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 5, 1.0));
	for (uint ind = 0; ind < wound.numGridPoints; ++ind)
		wound.B[ind] = Vec3D(0.007, 0.0, 1.0);						// nearly azimuthal: a long helix
	Magline line;
	unsigned char code = 0;
	quietly([&] { code = line.createMaglineThroughPos(wound, Vec3D(0.5 * (wound.lowerR + wound.upperR), PI / 2, 1.0), false); });
	EXPECT_EQ(code & (1u << 5), 1u << 5)															<< "too many samples combined";
	EXPECT_FALSE(line.valid);
	EXPECT_EQ(line.numSamples, 0u);
}

TEST(Magline, AStartTheGridCannotEvaluateIsRefusedWithoutEndingTheProgram)
{
	// ML3: theta beyond 2 pi - both halves fail at their first point, and the program ended (exit(1))
	SphericalGrid &grid = radialGrid();
	Magline line;
	unsigned char code = 0;
	quietly([&] { code = line.createMaglineThroughPos(grid, Vec3D(0.5 * (grid.lowerR + grid.upperR), 7.0, 1.0), false); });
	EXPECT_EQ(code, (1u << 4) | (1u << 7))															<< "no samples, the start not valid";
	EXPECT_FALSE(line.valid);
	EXPECT_EQ(line.numSamples, 0u);
}

TEST(Magline, AStartOutsideTheShellsIsRefused)
{
	SphericalGrid &grid = radialGrid();
	Magline line;
	unsigned char code = 0;
	const std::string out = quietly([&] { code = line.createMaglineThroughPos(grid, Vec3D(3.0 * r_sol, PI / 2, 1.0), false); });
	EXPECT_EQ(code, 1u << 7);
	EXPECT_NE(out.find("above upper boundary"), std::string::npos)								<< out;
}

//------------------------------------------------------------------------------------------------------------
// reading it

TEST(Magline, AHeightBetweenSamplesIsInterpolated)
{
	Magline line;
	handMade(line);
	Vec3D pos, mag;
	ASSERT_TRUE(line.getValuesAtHeight(1.25 * r_sol, pos, mag));
	EXPECT_NEAR(pos[0] / r_sol, 1.25, 1E-12);
	EXPECT_NEAR(pos[1], 1.5, 1E-12);
	EXPECT_NEAR(pos[2], 0.25, 1E-12);
	EXPECT_NEAR(mag[0], 0.75, 1E-12)																<< "halfway between 1 and 1/2";
	EXPECT_NEAR(mag[1], 0.05, 1E-12);
	EXPECT_NEAR(mag[2], -0.1, 1E-12);

	ASSERT_TRUE(line.getValuesAtHeight(1.5 * r_sol, pos, mag))										<< "a sample's own height";
	EXPECT_DOUBLE_EQ(mag[0], 0.5);
	EXPECT_TRUE(line.getValuesAtHeight(r_sol * (1.0 - 1E-3), pos, mag))								<< "just below: the first sample";
	EXPECT_DOUBLE_EQ(pos[0], r_sol);
	EXPECT_FALSE(quietly([&] { EXPECT_FALSE(line.getValuesAtHeight(0.9 * r_sol, pos, mag)); }).empty())	<< "far below: reported";
	EXPECT_FALSE(line.getValuesAtHeight(3.0 * r_sol, pos, mag))										<< "above the line";
}

TEST(Magline, AHeightJustAboveTheLastSampleReadsIt)
{
	// ML10: a height 1% below the first sample read it, none above the last: a traced line ends a hair inside the
	// grid's top shell (2.499997 r_sol for 2.5), so it never crossed the top shell (fluxtube's FT9)
	Magline line;
	handMade(line);
	Vec3D pos, mag;
	ASSERT_TRUE(line.getValuesAtHeight(2.0 * r_sol * (1.0 + 1E-3), pos, mag));
	EXPECT_DOUBLE_EQ(pos[0], 2.0 * r_sol);
	EXPECT_DOUBLE_EQ(mag[0], 1.0 / 3.0);
	EXPECT_FALSE(line.getValuesAtHeight(2.0 * r_sol * 1.02, pos, mag))								<< "beyond the tolerance";
}

TEST(Magline, EveryCrossingOfAHeightIsFound)
{
	Magline line;
	handMade(line);
	line.numSamples = 5;							// down again: 1, 1.5, 2, 1.5, 1 r_sol
	line.posdata[3] = Vec3D(1.5 * r_sol, 1.6, 0.25);
	line.posdata[4] = Vec3D(r_sol, 1.7, 0.25);
	line.magdata[3] = line.magdata[4] = Vec3D(0.0, 0.0, 0.0);
	Vec3D pos[MAGLINE_NUM_POSITIONS], mag[MAGLINE_NUM_POSITIONS];
	EXPECT_EQ(line.getAllValuesAtHeight(1.25 * r_sol, pos, mag), 2);
	EXPECT_NEAR(pos[0][1], 1.5, 1E-12);
	EXPECT_NEAR(pos[1][1], 1.65, 1E-12)																<< "on the way down";
	EXPECT_EQ(line.getAllValuesAtHeight(r_sol, pos, mag), 2)										<< "both feet";
}

TEST(Magline, ALineWithoutSamplesHasNoValuesAtAnyHeight)
{
	// ML7: both read the first sample first - a line never traced segfaulted
	Magline line;
	Vec3D pos, mag, positions[MAGLINE_NUM_POSITIONS], fields[MAGLINE_NUM_POSITIONS];
	EXPECT_FALSE(line.getValuesAtHeight(r_sol, pos, mag));
	EXPECT_EQ(line.getAllValuesAtHeight(r_sol, positions, fields), 0);
}

TEST(Magline, ASampleOutOfRangeIsZeroAndReported)
{
	Magline line;
	handMade(line);
	EXPECT_DOUBLE_EQ(line.getPosVec(2)[0], 2.0 * r_sol);
	EXPECT_DOUBLE_EQ(line.getMagVec(1)[0], 0.5);
	Vec3D outside(1.0, 1.0, 1.0);
	const std::string out = quietly([&] { outside = line.getPosVec(3); });
	EXPECT_DOUBLE_EQ(outside.length(), 0.0);
	EXPECT_NE(out.find("out of bounds"), std::string::npos)										<< out;
}

TEST(Magline, TwoOpenLinesCompareTheirDistancesAtBothEnds)
{
	Magline a, b;
	handMade(a);
	handMade(b);
	for (uint i = 0; i < 3; ++i)					// b spreads away from a with height
		b.posdata[i] = Vec3D(b.posdata[i][0], 1.5, 0.25 + 0.01 * (i + 1));
	EXPECT_TRUE(a.lowerDistLTupperDist(b))														<< "closer at the foot";
	EXPECT_TRUE(a.isInSameFluxtubeAs(b));
	b.closed = true;
	EXPECT_FALSE(quietly([&] { EXPECT_FALSE(a.lowerDistLTupperDist(b)); }).empty())				<< "a closed line: reported";
}

//------------------------------------------------------------------------------------------------------------
// copies and storage

TEST(Magline, CopiesCarryTheSamplesAndAreTheirOwn)
{
	Magline line;
	handMade(line);
	Magline copy(line);
	Magline assigned;
	assigned = line;
	for (const Magline *other : {&copy, &assigned})
	{
		EXPECT_EQ(other->numSamples, 3u);
		EXPECT_TRUE(other->valid);
		EXPECT_TRUE(other->polarity);
		for (uint i = 0; i < 3; ++i)
		{
			EXPECT_DOUBLE_EQ(other->posdata[i][0], line.posdata[i][0]);
			EXPECT_DOUBLE_EQ(other->magdata[i][1], line.magdata[i][1]);
		}
	}
	copy.posdata[0] = Vec3D(0.0, 0.0, 0.0);
	EXPECT_DOUBLE_EQ(line.posdata[0][0], r_sol)													<< "the copy's own arrays";
}

TEST(Magline, ItsBinaryFormIsTheHeaderThenEachSamplesComponentsInterleaved)
{
	// stored magnetic maps hold their lines in this form (MagMapping::exportBinary): it must not change
	Magline line;
	handMade(line);
	const std::string file = tempFile("layout");
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(line.exportBinary(out));
	}
	std::ifstream in(file, std::ios::binary);
	const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	ASSERT_EQ(bytes.size(), 4u + 4u + 3u + 3u * 3u * 2u * sizeof(hcFloat));
	uint32_t precision = 0, samples = 0;
	std::memcpy(&precision, bytes.data(), 4);
	std::memcpy(&samples, bytes.data() + 4, 4);
	EXPECT_EQ(precision, sizeof(hcFloat));
	EXPECT_EQ(samples, 3u);
	EXPECT_EQ(bytes[8], 1)																			<< "valid";
	EXPECT_EQ(bytes[9], 0)																			<< "closed";
	EXPECT_EQ(bytes[10], 1)																			<< "polarity";
	hcFloat value = 0.0;
	std::memcpy(&value, bytes.data() + 11, sizeof(hcFloat));
	EXPECT_DOUBLE_EQ(value, line.posdata[0][0])														<< "pos 0, r";
	std::memcpy(&value, bytes.data() + 11 + sizeof(hcFloat), sizeof(hcFloat));
	EXPECT_DOUBLE_EQ(value, line.magdata[0][0])														<< "then mag 0, r";
	std::memcpy(&value, bytes.data() + 11 + 2 * sizeof(hcFloat), sizeof(hcFloat));
	EXPECT_DOUBLE_EQ(value, line.posdata[0][1])														<< "then pos 0, theta";
	std::filesystem::remove(file);
}

TEST(Magline, ItsBinaryFormReadsBack)
{
	// ML5: importBinary deleted its value buffer through a char * - ASan: new-delete-type-mismatch; it runs under it now
	Magline line;
	handMade(line);
	const std::string file = tempFile("roundtrip");
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(line.exportBinary(out));
	}
	Magline back;
	std::ifstream in(file, std::ios::binary);
	EXPECT_TRUE(back.importBinary(in));
	EXPECT_EQ(back.numSamples, 3u);
	EXPECT_TRUE(back.valid);
	EXPECT_FALSE(back.closed);
	EXPECT_TRUE(back.polarity);
	for (uint i = 0; i < 3; ++i)
		for (uint k = 0; k < 3; ++k)
		{
			EXPECT_DOUBLE_EQ(back.posdata[i][k], line.posdata[i][k]);
			EXPECT_DOUBLE_EQ(back.magdata[i][k], line.magdata[i][k]);
		}
	std::filesystem::remove(file);
}

// a stored line's header, as exportBinary writes it, with the precision given
void writeHeader(std::ofstream &out, uint32_t precision, uint32_t samples)
{
	const char flags[3] = {1, 0, 1};
	out.write(reinterpret_cast<const char *>(&precision), 4);
	out.write(reinterpret_cast<const char *>(&samples), 4);
	out.write(flags, 3);
}

TEST(Magline, AFileOfFloatsReadsAsFloats)
{
	// ML5: a 4-byte precision was accepted, then read through an hcFloat pointer - garbage (1.1e-313) and a heap
	// overread (ASan)
	const std::string file = tempFile("floats");
	{
		std::ofstream out(file, std::ios::binary);
		writeHeader(out, 4, 1);
		for (int k = 0; k < 3; ++k)
		{
			const float pos = 1.5f + static_cast<float>(k), mag = 2.5f + static_cast<float>(k);
			out.write(reinterpret_cast<const char *>(&pos), 4);
			out.write(reinterpret_cast<const char *>(&mag), 4);
		}
	}
	Magline line;
	std::ifstream in(file, std::ios::binary);
	EXPECT_TRUE(line.importBinary(in));
	ASSERT_EQ(line.numSamples, 1u);
	for (uint k = 0; k < 3; ++k)
	{
		EXPECT_DOUBLE_EQ(line.posdata[0][k], 1.5 + k);
		EXPECT_DOUBLE_EQ(line.magdata[0][k], 2.5 + k);
	}
	std::filesystem::remove(file);
}

TEST(Magline, AFileOfMoreSamplesThanALineHoldsIsRefused)
{
	// ML6: the count was taken from the file unchecked - 5000 samples written into 1000-entry arrays
	const std::string file = tempFile("toomany");
	{
		std::ofstream out(file, std::ios::binary);
		writeHeader(out, sizeof(hcFloat), 5000);
	}
	Magline line;
	std::ifstream in(file, std::ios::binary);
	EXPECT_FALSE(quietly([&] { EXPECT_FALSE(line.importBinary(in)); }).empty())					<< "reported";
	EXPECT_EQ(line.numSamples, 0u);
	EXPECT_FALSE(line.valid);
	std::filesystem::remove(file);
}

TEST(Magline, ATruncatedFileIsRefused)
{
	// ML6: the stream was never asked - three samples announced, one there, and the import reported success
	const std::string file = tempFile("truncated");
	{
		std::ofstream out(file, std::ios::binary);
		writeHeader(out, sizeof(hcFloat), 3);
		const hcFloat one = 1.0;
		for (int k = 0; k < 6; ++k)
			out.write(reinterpret_cast<const char *>(&one), sizeof(hcFloat));
	}
	Magline line;
	std::ifstream in(file, std::ios::binary);
	EXPECT_FALSE(quietly([&] { EXPECT_FALSE(line.importBinary(in)); }).empty())					<< "reported";
	EXPECT_EQ(line.numSamples, 0u);
	EXPECT_FALSE(line.valid);
	std::filesystem::remove(file);
}

TEST(Magline, TheColoursAreSetOnce)
{
	Magline::initStaticMembers();
	EXPECT_EQ(Magline::colorClosed, char2RGBA8(0, 255, 255, 255));
	EXPECT_EQ(Magline::colorPositive, char2RGBA8(0, 0, 255, 255));
	EXPECT_EQ(Magline::colorNegative, char2RGBA8(255, 0, 0, 255));
	EXPECT_EQ(Magline::colorInvalid, char2RGBA8(255, 255, 255, 255));
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(std::is_copy_constructible_v<Magline> && std::is_copy_assignable_v<Magline>, "a value: copied");
static_assert(std::is_nothrow_move_constructible_v<Magline> && std::is_nothrow_move_assignable_v<Magline>,
			  "moved without throwing - the mappings hold many");
static_assert(std::has_virtual_destructor_v<Magline>, "Magline3D derives");

TEST(Magline, AMovedFromLineHasNoSamples)
{
	// the defaulted moves (pass B) emptied the vectors but copied numSamples: a moved-from line claimed samples it
	// no longer had, and reading it read an empty vector
	Magline line;
	handMade(line);
	Magline moved(std::move(line));
	EXPECT_EQ(moved.numSamples, 3u);
	EXPECT_TRUE(moved.valid);
	EXPECT_EQ(line.numSamples, 0u);
	EXPECT_FALSE(line.valid);
	Vec3D pos, mag;
	EXPECT_FALSE(line.getValuesAtHeight(1.25 * r_sol, pos, mag));

	Magline assigned;
	assigned = std::move(moved);
	EXPECT_EQ(assigned.numSamples, 3u);
	EXPECT_EQ(moved.numSamples, 0u);
	EXPECT_DOUBLE_EQ(assigned.posdata[2][0], 2.0 * r_sol);
}
