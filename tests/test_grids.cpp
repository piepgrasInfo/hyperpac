// Characterization tests for the grids: src/grids (SphericalGrid), src/ellipticalGrid (EllipticalGrid and the
// elliptical conversions) and src/cuda_grids (both classes on the device), refactored as one unit. Written before
// the refactoring, against the code as it was (refactor/units/src/grids/plan.md). Where that behaviour was a bug,
// the test describes the correct behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until
// its own fix.
//
// The values are computed here, independently: the shells from the geometric series, the latitudes from their sine,
// the metric of spherical coordinates, a finite-difference stencil applied to functions whose Laplacian is known,
// a constant field interpolated.
//
// The test grid: 5 shells from the photosphere (r_sol) to 2.5 r_sol, 12 latitudes between sin(lat) = +-14.5/15,
// 25 longitudes - 1500 points. A grid is made without CUDA (GR9: its constructor checked CUDA's last error, which
// cannot start under the sanitizers). The device tests need a device, which the sanitizers do not get
// (tests/test_cuda_interface.cpp).

#include <gtest/gtest.h>

#include "src/grids.h"
#include "src/ellipticalGrid.h"
#include "src/laplaceSolver.h"
#include "engine/hcConstants.h"
#include "engine/hcImageFITS.h"

#include <cuda_runtime.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {

constexpr hcFloat maxSinLat	= 14.5 / 15.0;
constexpr hcFloat lowerR	= r_sol;
constexpr hcFloat upperR	= 2.5 * r_sol;
constexpr uint numR			= 5;
constexpr uint numTheta		= 12;			// 2.5 numR
constexpr uint numPhi		= 25;			// 5 numR
constexpr uint numPoints	= numR * numTheta * numPhi;

bool build(SphericalGrid &grid, uint shells = numR, hcFloat ellipticity = 1.0)
{
	return grid.init(false, maxSinLat, -maxSinLat, lowerR, upperR, shells, ellipticity);
}

bool gpuPresent()
{
#if defined(__SANITIZE_ADDRESS__)
	return false;
#else
	int count = 0;
	return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
#endif
}

// an error CUDA records and the next check finds: a copy from no memory
void makeACudaError()
{
	(void)cudaGetLastError();
	double host = 0.0;
	(void)cudaMemcpy(&host, nullptr, sizeof(double), cudaMemcpyDeviceToHost);
}

std::string tempFile(const std::string &name)
{
	return (std::filesystem::path(::testing::TempDir()) / ("test_grids_" + name)).string();
}

hcFloat radius(const SphericalGrid &grid, uint i)
{
	return grid.pos[grid.getIndex(i, 0, 0)][0];
}

hcFloat ra(hcFloat r)							// the metric's radius: solar radii (RSCALE)
{
#ifdef RSCALE
	return r / r_sol;
#else
	return r;
#endif
}

// the spherical components, at a point, of one constant cartesian field
const Vec3D constantField(1.0E-4, -2.0E-4, 3.0E-4);

Vec3D constantFieldAt(const Vec3D &posSpher)
{
	return constantField.convVecCart2Spher(posSpher.convCoordSpher2Cart());
}

void fillWithTheConstantField(SphericalGrid &grid)
{
	for (uint ind = 0; ind < grid.numGridPoints; ++ind)
		grid.B[ind] = constantFieldAt(grid.pos[ind]);
}

void expectNear(const Vec3D &actual, const Vec3D &expected, double relative, const std::string &what)
{
	const double scale = expected.length();
	for (uint c = 0; c < 3; ++c)
		EXPECT_NEAR(actual[c], expected[c], relative * scale)							<< what << ", component " << c;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// building a grid

TEST(grids, AGridIsBuiltWithTheOptimalDimensions)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	EXPECT_EQ(grid.numR, numR);
	EXPECT_EQ(grid.numTheta, numTheta);
	EXPECT_EQ(grid.numPhi, numPhi);
	EXPECT_EQ(grid.numGridPoints, numPoints);
	EXPECT_EQ(grid.sizeofFloat, sizeof(hcFloat));
	EXPECT_EQ(grid.lowerR, lowerR);
	EXPECT_EQ(grid.upperR, upperR);
	EXPECT_EQ(grid.maxSinLat, maxSinLat);
	EXPECT_EQ(grid.minSinLat, -maxSinLat);
	EXPECT_FALSE(grid.sinLatGrid);
	EXPECT_FALSE(grid.isElliptical());
}

TEST(grids, AnEmptyGridHasNoPoints)
{
	SphericalGrid grid;
	EXPECT_EQ(grid.numGridPoints, 0u);
	EXPECT_EQ(grid.numR, 0u);
	EXPECT_EQ(grid.pos, nullptr);
	EXPECT_EQ(grid.psi, nullptr);
	EXPECT_EQ(grid.geometricFactor, 1.0);
	EXPECT_EQ(grid.harmSolution, nullptr);
}

TEST(grids, TheGeometricFactorKeepsDrOverREqualAtBothBoundaries)
{
	// the factor q is the first step of 1e-6 above 1 at which q^(numR-2) reaches upperR / lowerR: the outermost
	// spacing is the innermost one times upperR / lowerR
	hcFloat q = 0.0;
	uint numT = 0, numP = 0;
	SphericalGrid::getOptimalGridParameters(numR, lowerR, upperR, q, numT, numP);
	EXPECT_EQ(numT, numTheta)																	<< "2.5 numR";
	EXPECT_EQ(numP, numPhi)																		<< "5 numR";
	EXPECT_GE(std::pow(q, numR - 2), upperR / lowerR * (1.0 - 1.0E-12));
	EXPECT_LT(std::pow(q - 1.0E-6, numR - 2), upperR / lowerR);
}

TEST(grids, TheHighResolutionParametersSpaceLatitudesLikeTheFirstShell)
{
	hcFloat q = 0.0;
	uint numT = 0, numP = 0;
	SphericalGrid::getOptimalGridParameters(numR, lowerR, upperR, q, numT, numP, true);
	const hcFloat dr0 = (upperR - lowerR) * (1.0 - q) / (1.0 - std::pow(q, numR - 1));		// the first spacing
	EXPECT_EQ(numT, static_cast<uint>(PI * lowerR / dr0 + 1.0))						<< "pi / (numT - 1) = dr0 / lowerR";
	EXPECT_EQ(numP, 2 * numT);
}

TEST(grids, ItsShellsGrowGeometricallyFromLowerToUpperR)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	EXPECT_EQ(radius(grid, 0), lowerR);
	EXPECT_NEAR(radius(grid, numR - 1), upperR, upperR * 1.0E-12);
	for (uint i = 1; i + 1 < numR; ++i)
		EXPECT_NEAR((radius(grid, i + 1) - radius(grid, i)) / (radius(grid, i) - radius(grid, i - 1)),
					grid.geometricFactor, 1.0E-12)												<< "shell " << i;
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		uint i = 0, j = 0, k = 0;
		grid.getIndicesFromIndex(ind, i, j, k);
		EXPECT_EQ(grid.pos[ind][0], radius(grid, i))											<< "a shell is one radius";
	}
}

TEST(grids, ItsLatitudesAreEvenInSineItsLongitudesEven)
{
	// sinLatGrid is stored, but the latitudes are spaced evenly in sin(latitude) whatever it says
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	const hcFloat dSin = 2.0 * maxSinLat / (numTheta - 1);
	for (uint j = 0; j < numTheta; ++j)
		EXPECT_NEAR(grid.pos[grid.getIndex(2, j, 3)][1], PI / 2.0 - std::asin(maxSinLat - j * dSin), 1.0E-12)
																								<< "latitude " << j;
	for (uint k = 0; k < numPhi; ++k)
		EXPECT_NEAR(grid.pos[grid.getIndex(2, 3, k)][2], k * 2.0 * PI / numPhi, 1.0E-12)		<< "longitude " << k;
}

TEST(grids, TheMetricIsTheSphericalOneInSolarRadii)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	for (uint ind : {grid.getIndex(0, 0, 0), grid.getIndex(2, 3, 4), grid.getIndex(4, 11, 24)})
	{
		const hcFloat r		= ra(grid.pos[ind][0]);
		const hcFloat sinT	= std::sin(grid.pos[ind][1]);
		const hcFloat sqrtG	= r * r * sinT;
		const Matrix3x3 &g = grid.g[ind], &h = grid.h[ind], &p = grid.p[ind];
		EXPECT_DOUBLE_EQ(g(0, 0), 1.0);
		EXPECT_DOUBLE_EQ(g(1, 1), r * r);
		EXPECT_DOUBLE_EQ(g(2, 2), r * r * sinT * sinT);
		EXPECT_DOUBLE_EQ(h(0, 0), 1.0);
		EXPECT_DOUBLE_EQ(h(1, 1), 1.0 / (r * r));
		EXPECT_DOUBLE_EQ(h(2, 2), 1.0 / (r * r * sinT * sinT));
		EXPECT_NEAR(p(0, 0), sqrtG, sqrtG * 1.0E-12)											<< "p = h sqrt(det g)";
		EXPECT_NEAR(p(1, 1), sinT, sinT * 1.0E-12);
		EXPECT_NEAR(p(2, 2), 1.0 / sinT, 1.0E-12 / sinT);
		for (uint a = 0; a < 3; ++a)
			for (uint b = 0; b < 3; ++b)
				if (a != b)
				{
					EXPECT_EQ(g(a, b), 0.0);
					EXPECT_EQ(h(a, b), 0.0);
					EXPECT_EQ(p(a, b), 0.0);
				}
	}
}

TEST(grids, TheMetricsDerivativesAreExactForAQuadraticInR)
{
	// p(0,0) = r^2 sin(theta): the three-point differences, one-sided at the boundary shells, are exact for it;
	// nothing depends on phi
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	for (uint i = 0; i < numR; ++i)
	{
		const uint ind		= grid.getIndex(i, 5, 7);
		const hcFloat dpdr	= 2.0 * ra(grid.pos[ind][0]) * std::sin(grid.pos[ind][1]);
		EXPECT_NEAR(grid.p_r[ind](0, 0), dpdr, std::fabs(dpdr) * 1.0E-9)						<< "shell " << i;
		EXPECT_NEAR(grid.p_r[ind](1, 1), 0.0, 1.0E-9)											<< "sin(theta)";
		for (uint a = 0; a < 3; ++a)
			for (uint b = 0; b < 3; ++b)
				EXPECT_NEAR(grid.p_p[ind](a, b), 0.0, 1.0E-9 * (1.0 + std::fabs(grid.p[ind](a, b))));
	}
}

namespace {

// the solver's stencil at an inner point: s_ijk psi_ijk plus each neighbour's factor times its psi
// (laplaceSolver.cpp, iterateElliptic_gridPoint, away from the poles)
hcFloat applyTheStencil(const SphericalGrid &g, uint i, uint j, uint k, const std::vector<hcFloat> &psi)
{
	const uint km = k == 0 ? numPhi - 1 : k - 1, kp = k == numPhi - 1 ? 0 : k + 1;
	const uint ind = g.getIndex(i, j, k);
	auto at = [&](uint ii, uint jj, uint kk) { return psi[g.getIndex(ii, jj, kk)]; };
	return g.s_ijk[ind]   * at(i, j, k)
		 + g.s_imjk[ind]  * at(i - 1, j, k)		+ g.s_ipjk[ind]  * at(i + 1, j, k)
		 + g.s_ijmk[ind]  * at(i, j - 1, k)		+ g.s_ijpk[ind]  * at(i, j + 1, k)
		 + g.s_ijkm[ind]  * at(i, j, km)		+ g.s_ijkp[ind]  * at(i, j, kp)
		 + g.s_imjmk[ind] * at(i - 1, j - 1, k)	+ g.s_imjpk[ind] * at(i - 1, j + 1, k)
		 + g.s_ipjmk[ind] * at(i + 1, j - 1, k)	+ g.s_ipjpk[ind] * at(i + 1, j + 1, k)
		 + g.s_imjkm[ind] * at(i - 1, j, km)	+ g.s_imjkp[ind] * at(i - 1, j, kp)
		 + g.s_ipjkm[ind] * at(i + 1, j, km)	+ g.s_ipjkp[ind] * at(i + 1, j, kp)
		 + g.s_ijmkm[ind] * at(i, j - 1, km)	+ g.s_ijmkp[ind] * at(i, j - 1, kp)
		 + g.s_ijpkm[ind] * at(i, j + 1, km)	+ g.s_ijpkp[ind] * at(i, j + 1, kp);
}

}	// namespace

TEST(grids, TheStencilAnnihilatesAConstant)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	const std::vector<hcFloat> one(numPoints, 1.0);
	for (uint i = 1; i + 1 < numR; ++i)
		for (uint j = 1; j + 1 < numTheta; ++j)
			EXPECT_NEAR(applyTheStencil(grid, i, j, 6, one), 0.0, 1.0E-9 * std::fabs(grid.s_ijk[grid.getIndex(i, j, 6)]))
																								<< i << "/" << j;
}

TEST(grids, TheStencilIsTheDivergenceOfPTimesTheGradient)
{
	// psi = r (solar radii): d/dr (p^rr d psi/dr) = d/dr (r^2 sin(theta)) = 2 r sin(theta), the differences exact
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	std::vector<hcFloat> r(numPoints);
	for (uint ind = 0; ind < numPoints; ++ind)
		r[ind] = ra(grid.pos[ind][0]);
	for (uint i = 1; i + 1 < numR; ++i)
		for (uint j = 1; j + 1 < numTheta; ++j)
		{
			const uint ind			= grid.getIndex(i, j, 6);
			const hcFloat expected	= 2.0 * r[ind] * std::sin(grid.pos[ind][1]);
			EXPECT_NEAR(applyTheStencil(grid, i, j, 6, r), expected, expected * 1.0E-6)			<< i << "/" << j;
		}
}

//------------------------------------------------------------------------------------------------------------
// indices and access

TEST(grids, AnIndexAndItsShellLatitudeAndLongitudeRoundTrip)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	EXPECT_EQ(grid.getIndex(1, 2, 3), 3 * numR * numTheta + 2 * numR + 1);
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		uint i = 0, j = 0, k = 0;
		grid.getIndicesFromIndex(ind, i, j, k);
		ASSERT_EQ(grid.getIndex(i, j, k), ind);
	}
}

TEST(grids, AnIndexOutOfRangeIsReportedAndReturnedAsComputed)
{
	// device-callable: it cannot refuse
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	testing::internal::CaptureStdout();
	const uint ind = grid.getIndex(numR, 0, 0);
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_EQ(ind, numR);
	EXPECT_NE(out.find("out of bounds"), std::string::npos)										<< out;
}

TEST(grids, AccessorsReadAndWriteThePointsArrays)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	const uint ind = grid.getIndex(2, 3, 4);
	grid.setPsi(ind, 1.5);
	grid.setTemp(ind, 2.5);
	grid.setRelError(ind, 0.25);
	grid.setB(ind, Vec3D(1.0, 2.0, 3.0));
	EXPECT_EQ(grid.getPsi(ind), 1.5);
	EXPECT_EQ(grid.getTemp(ind), 2.5);
	EXPECT_EQ(grid.getRelError(ind), 0.25);
	EXPECT_EQ(grid.getB(ind)[1], 2.0);
	EXPECT_EQ(grid.getPos(ind, false)[0], grid.pos[ind][0]);
	EXPECT_EQ(grid.getPsiArray(), grid.psi);
	EXPECT_EQ(grid.getPosArray(), grid.pos);
	EXPECT_EQ(grid.getBArray(), grid.B);
	EXPECT_EQ(grid.getTempArray(), grid.temp);
	EXPECT_EQ(grid.getRelErrorArray(), grid.relError);
	EXPECT_FLOAT_EQ(grid.getStepSize(), static_cast<float>((radius(grid, 1) - radius(grid, 0)) / 10))
																								<< "a tenth of the first spacing";
}

TEST(grids, APointOutOfRangeReadsZeroAndIsReported)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	testing::internal::CaptureStderr();
	const Vec3D pos	= grid.getPos(numPoints, false);
	const Vec3D B	= grid.getB(numPoints);
	grid.setB(numPoints, Vec3D(1.0, 1.0, 1.0));
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_EQ(pos.length(), 0.0);
	EXPECT_EQ(B.length(), 0.0);
	EXPECT_NE(err.find("out of bounds"), std::string::npos)										<< err;
	testing::internal::CaptureStdout();
	EXPECT_EQ(grid.getPsi(numPoints), 0.0);
	EXPECT_EQ(grid.getTemp(numPoints), 0.0);
	(void)testing::internal::GetCapturedStdout();
}

TEST(grids, ClearingTheValuesZeroesThePotentialNotThePositions)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		grid.psi[ind] = 1.0;
		grid.temp[ind] = 2.0;
		grid.relError[ind] = 3.0;
	}
	const Vec3D pos = grid.pos[17];
	grid.clearValues();
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		ASSERT_EQ(grid.psi[ind], 0.0);
		ASSERT_EQ(grid.temp[ind], 0.0);
		ASSERT_EQ(grid.relError[ind], 0.0);
	}
	EXPECT_EQ(grid.pos[17][0], pos[0]);
}

TEST(grids, DiffTakesTheAbsoluteDifferenceOfThePotentials)
{
	SphericalGrid a, b;
	ASSERT_TRUE(build(a));
	ASSERT_TRUE(build(b));
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		a.psi[ind] = ind;
		b.psi[ind] = 2.0 * ind;
	}
	a.diff(b);
	EXPECT_EQ(a.psi[10], 10.0);
	EXPECT_EQ(a.psi[1499], 1499.0);
	EXPECT_EQ(b.psi[10], 20.0)																	<< "the other unchanged";
}

TEST(grids, DiffOfGridsOfOtherSizesIsReportedAndChangesNothing)
{
	SphericalGrid a, b;
	ASSERT_TRUE(build(a));
	ASSERT_TRUE(build(b, 6));
	a.psi[10] = 1.0;
	testing::internal::CaptureStderr();
	a.diff(b);
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_EQ(a.psi[10], 1.0);
	EXPECT_NE(err.find("do not match"), std::string::npos)										<< err;
}

TEST(grids, DumpPrintsTheDimensions)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	testing::internal::CaptureStdout();
	grid.dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("numR:                 5"), std::string::npos)							<< out;
	EXPECT_NE(out.find("numGridPoints:        1500"), std::string::npos)						<< out;
	EXPECT_NE(out.find("double"), std::string::npos)											<< out;
}

TEST(grids, TheLargestSpacingsAreDistancesNotWholeMetres)
{
	// GR3: kept in a uint, a spacing below a metre was 0 and its index never set
	SphericalGrid grid;
	ASSERT_TRUE(grid.init(false, maxSinLat, -maxSinLat, 1.0, 2.5, numR, 1.0));	// metres: every spacing below 1
	uint index = numPoints;
	const hcFloat dr = grid.maxSpacingR(index);
	const hcFloat outermost = grid.pos[grid.getIndex(numR - 1, 0, 0)][0] - grid.pos[grid.getIndex(numR - 2, 0, 0)][0];
	EXPECT_NEAR(dr, outermost, outermost * 1.0E-9);
	EXPECT_LT(index, numPoints);
	EXPECT_GT(grid.maxSpacingTheta(index), 0.0);
	EXPECT_GT(grid.maxSpacingPhi(index), 0.0);
}

//------------------------------------------------------------------------------------------------------------
// neighbours and interpolation

TEST(grids, TheEightNeighboursSurroundAPositionInside)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	const auto mid = [&](uint i, uint j, uint k, uint c) {
		return (grid.pos[grid.getIndex(i, j, k)][c] + grid.pos[grid.getIndex(i + (c == 0), j + (c == 1), k + (c == 2))][c]) / 2;
	};
	Vec3D position(mid(1, 0, 0, 0), mid(0, 4, 0, 1), mid(0, 0, 6, 2));		// between shells 1, 2; rows 4, 5; columns 6, 7
	std::array<uint, 8> indices{};
	EXPECT_EQ(grid.getNearestNeighbors(position, indices), 0);
	const uint expected[8][3] = {{1, 4, 6}, {2, 4, 6}, {1, 5, 6}, {2, 5, 6}, {1, 4, 7}, {2, 4, 7}, {1, 5, 7}, {2, 5, 7}};
	for (uint n = 0; n < 8; ++n)
		EXPECT_EQ(indices[n], grid.getIndex(expected[n][0], expected[n][1], expected[n][2]))				<< n;
}

TEST(grids, APositionBelowOrAboveTheShellsOrBeyondAPoleIsFlagged)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	std::array<uint, 8> indices{};
	Vec3D below(0.9 * lowerR, PI / 2, 1.0), above(1.1 * upperR, PI / 2, 1.0), north(1.5 * r_sol, 0.01, 1.0),
		  south(1.5 * r_sol, PI - 0.01, 1.0), onTop(upperR * (1.0 + 1.0E-6), PI / 2, 1.0);
	EXPECT_EQ(grid.getNearestNeighbors(below, indices), 1);
	EXPECT_EQ(grid.getNearestNeighbors(above, indices), 2);
	EXPECT_EQ(grid.getNearestNeighbors(north, indices), 4);
	EXPECT_EQ(grid.getNearestNeighbors(south, indices), 8);
	EXPECT_EQ(grid.getNearestNeighbors(onTop, indices), 0)										<< "within 1e-4 of the top: in";
}

TEST(grids, ALongitudeIsTakenModuloTwoPi)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	std::array<uint, 8> a{}, b{};
	Vec3D position(1.5 * r_sol, 1.2, 1.0), turned(1.5 * r_sol, 1.2, 1.0 + 4.0 * PI);
	EXPECT_EQ(grid.getNearestNeighbors(position, a), 0);
	EXPECT_EQ(grid.getNearestNeighbors(turned, b), 0);
	EXPECT_NEAR(turned[2], 1.0, 1.0E-12)														<< "normalised in place";
	for (uint n = 0; n < 8; ++n)
		EXPECT_EQ(a[n], b[n]);
}

TEST(grids, AConstantFieldIsInterpolatedExactly)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	for (const Vec3D &at : {Vec3D(1.3 * r_sol, 1.1, 0.4), Vec3D(2.2 * r_sol, 2.0, 5.9), Vec3D(1.01 * r_sol, 0.9, 3.0)})
	{
		Vec3D position = at, B;
		unsigned char error = 255;
		EXPECT_TRUE(grid.getInterpolatedB(B, position, error));
		EXPECT_EQ(error, 0);
		expectNear(B, constantFieldAt(at), 1.0E-9, "inside");
	}
}

TEST(grids, NearAPoleTheFieldIsInterpolatedThroughThePole)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	for (const Vec3D &at : {Vec3D(1.5 * r_sol, 0.05, 1.0), Vec3D(1.5 * r_sol, PI - 0.05, 4.0)})
	{
		Vec3D position = at, B;
		unsigned char error = 255;
		EXPECT_TRUE(grid.getInterpolatedB(B, position, error));
		EXPECT_EQ(error, 0)																		<< "the pole's flags cleared";
		expectNear(B, constantFieldAt(at), 1.0E-9, "beyond the outermost latitude");
	}
}

TEST(grids, OutsideTheShellsNothingIsInterpolated)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	Vec3D B, below(0.9 * r_sol, 1.0, 1.0), above(3.0 * r_sol, 1.0, 1.0);
	unsigned char error = 0;
	EXPECT_FALSE(grid.getInterpolatedB(B, below, error));
	EXPECT_EQ(error, 1);
	EXPECT_FALSE(grid.getInterpolatedB(B, above, error));
	EXPECT_EQ(error, 2);
}

TEST(grids, AnInvalidPositionIsReported)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	Vec3D B, notANumber(std::nan(""), 1.0, 1.0), farOff(1.5 * r_sol, 30.0, 1.0);
	unsigned char error = 0;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.getInterpolatedB(B, notANumber, error));
	EXPECT_FALSE(grid.getInterpolatedB(B, farOff, error))										<< "an angle beyond 20";
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("invalid position"), std::string::npos)									<< err;
}

TEST(grids, InterpolationLeavesCoutsPrecisionAlone)
{
	// GR6: it set std::cout.precision(4), for the whole program
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	const std::streamsize before = std::cout.precision(11);
	Vec3D position(1.3 * r_sol, 1.1, 0.4), B;
	unsigned char error = 0;
	EXPECT_TRUE(grid.getInterpolatedB(B, position, error));
	EXPECT_EQ(std::cout.precision(before), 11);
}

TEST(grids, TheDebugLineNamesTheFieldsThreeComponents)
{
	// GR6: it printed the first component three times; the invalid position's report lacked its parenthesis
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	Vec3D position(1.3 * r_sol, 1.1, 0.4), B;
	unsigned char error = 0;
	testing::internal::CaptureStdout();
	EXPECT_TRUE(grid.getInterpolatedB(B, position, error, true));
	const std::string out = testing::internal::GetCapturedStdout();
	std::ostringstream components;
	components << B[0] << "/" << B[1] << "/" << B[2];
	EXPECT_NE(out.find(components.str()), std::string::npos)									<< out;
	Vec3D invalid(1.5 * r_sol, 30.0, 1.0);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.getInterpolatedB(B, invalid, error));
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find(std::to_string(1.0) + ")"), std::string::npos)							<< err;
}

//------------------------------------------------------------------------------------------------------------
// the grid file

TEST(grids, AGridIsWrittenAndReadBack)
{
	const std::string fn = tempFile("roundtrip.bin");
	SphericalGrid written, read;
	ASSERT_TRUE(build(written));
	ASSERT_TRUE(build(read));
	fillWithTheConstantField(written);
	ASSERT_TRUE(written.exportEntireGrid(fn));
	ASSERT_TRUE(read.importEntireGrid(fn));
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		ASSERT_EQ(read.pos[ind][1], written.pos[ind][1]);
		ASSERT_EQ(read.B[ind][2], written.B[ind][2]);
	}
	std::filesystem::remove(fn);
}

TEST(grids, TheFileIsThePrecisionThenThePositionsThenTheFields)
{
	const std::string fn = tempFile("format.bin");
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	ASSERT_TRUE(grid.exportEntireGrid(fn));
	EXPECT_EQ(std::filesystem::file_size(fn), sizeof(uint32_t) + 2 * numPoints * 3 * sizeof(hcFloat));
	std::ifstream in(fn, std::ios::binary);
	uint32_t precision = 0;
	in.read(reinterpret_cast<char *>(&precision), sizeof precision);
	EXPECT_EQ(precision, sizeof(hcFloat));
	std::vector<hcFloat> values(6 * numPoints);
	in.read(reinterpret_cast<char *>(values.data()), static_cast<std::streamsize>(values.size() * sizeof(hcFloat)));
	EXPECT_EQ(values[3 * 7 + 1], grid.pos[7][1]);
	EXPECT_EQ(values[3 * numPoints + 3 * 7 + 2], grid.B[7][2]);
	std::filesystem::remove(fn);
}

namespace {

// a file as a single-precision build would have written it
void writeSinglePrecision(const std::string &fn, uint points)
{
	std::ofstream out(fn, std::ios::binary);
	const uint32_t precision = 4;
	out.write(reinterpret_cast<const char *>(&precision), sizeof precision);
	for (uint array = 0; array < 2; ++array)
		for (uint ind = 0; ind < points; ++ind)
		{
			const float v[3] = {array + 1.0f, static_cast<float>(ind), 0.5f};
			out.write(reinterpret_cast<const char *>(v), sizeof v);
		}
}

}	// namespace

TEST(grids, AFileOfSinglePrecisionIsReadAndConverted)
{
	const std::string fn = tempFile("single.bin");
	writeSinglePrecision(fn, numPoints);
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(grid.importEntireGrid(fn));
	EXPECT_EQ(grid.sizeofFloat, 4u);
	EXPECT_EQ(grid.pos[42][0], 1.0);
	EXPECT_EQ(grid.pos[42][1], 42.0);
	EXPECT_EQ(grid.B[42][0], 2.0);
	EXPECT_EQ(grid.B[42][2], 0.5);
	std::filesystem::remove(fn);
}

TEST(grids, AGridReadInAnotherPrecisionIsNotWrittenAgain)
{
	const std::string fn = tempFile("single2.bin");
	writeSinglePrecision(fn, numPoints);
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(grid.importEntireGrid(fn));
	const std::string out = tempFile("again.bin");
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.exportEntireGrid(out))												<< "its accuracy is a single's";
	(void)testing::internal::GetCapturedStderr();
	std::filesystem::remove(fn);
	std::filesystem::remove(out);
}

TEST(grids, ARefusedWriteLeavesAnExistingFileAlone)
{
	// GR4: the file was opened, emptied, before the refusal
	const std::string fn = tempFile("single3.bin"), existing = tempFile("existing.bin");
	writeSinglePrecision(fn, numPoints);
	writeSinglePrecision(existing, 10);
	const auto size = std::filesystem::file_size(existing);
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(grid.importEntireGrid(fn));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.exportEntireGrid(existing));
	(void)testing::internal::GetCapturedStderr();
	EXPECT_EQ(std::filesystem::file_size(existing), size);
	std::filesystem::remove(fn);
	std::filesystem::remove(existing);
}

TEST(grids, AWriteThatFailsIsReported)
{
	// GR4: the write was not checked - a file that could not be made was reported written
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.exportEntireGrid(::testing::TempDir()))							<< "a directory";
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("could not be written"), std::string::npos)								<< err;
}

TEST(grids, AMissingFileIsNotRead)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	testing::internal::CaptureStdout();
	EXPECT_FALSE(grid.importEntireGrid(tempFile("missing.bin")));
	(void)testing::internal::GetCapturedStdout();
}

TEST(grids, AFileThatDoesNotFitTheGridIsRefused)
{
	// GR5: the stream was not checked - a short file was taken, half read; nor its size against the grid's; a refused
	// precision was kept
	const std::string shortFile = tempFile("short.bin"), longFile = tempFile("long.bin");
	{
		std::ofstream out(shortFile, std::ios::binary);
		const uint32_t precision = sizeof(hcFloat);
		const hcFloat one = 1.0;
		out.write(reinterpret_cast<const char *>(&precision), sizeof precision);
		out.write(reinterpret_cast<const char *>(&one), sizeof one);
	}
	SphericalGrid grid, larger;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(build(larger, 6));
	ASSERT_TRUE(larger.exportEntireGrid(longFile));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.importEntireGrid(shortFile));
	EXPECT_FALSE(grid.importEntireGrid(longFile))										<< "another grid's file";
	{
		std::ofstream out(shortFile, std::ios::binary);
		const uint32_t precision = 3;
		out.write(reinterpret_cast<const char *>(&precision), sizeof precision);
	}
	EXPECT_FALSE(grid.importEntireGrid(shortFile))										<< "3-byte floats";
	(void)testing::internal::GetCapturedStderr();
	EXPECT_EQ(grid.sizeofFloat, sizeof(hcFloat))												<< "the grid's own";
	std::filesystem::remove(shortFile);
	std::filesystem::remove(longFile);
}

TEST(grids, AGridOfFewerThanThreeShellsIsNotBuilt)
{
	// GR8: two shells looped forever (getOptimalGridParameters' condition never holds), one read past the metric,
	// none looped 4e9 times over nothing; the radial derivatives need three
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	for (uint shells : {2u, 1u, 0u})
	{
		testing::internal::CaptureStderr();
		EXPECT_FALSE(build(grid, shells));
		const std::string err = testing::internal::GetCapturedStderr();
		EXPECT_NE(err.find("three shells"), std::string::npos)									<< err;
		EXPECT_EQ(grid.numGridPoints, 0u)														<< "the grid before is gone";
		EXPECT_EQ(grid.pos, nullptr);
	}
}

//------------------------------------------------------------------------------------------------------------
// the elliptical grid

TEST(ellipticalGrid, AtEllipticityOneItIsTheSphericalGrid)
{
	SphericalGrid sph;
	EllipticalGrid ell;
	ASSERT_TRUE(build(sph));
	ASSERT_TRUE(build(ell, numR, 1.0));
	EXPECT_TRUE(ell.isElliptical());
	EXPECT_FALSE(ell.prolate);
	for (uint i = 0; i < numR; ++i)
		EXPECT_DOUBLE_EQ(ell.getEllA(i), 1.0);
	for (uint ind : {0u, 333u, 1499u})
	{
		EXPECT_EQ(ell.getPos(ind, true)[0], sph.pos[ind][0])									<< "its own coordinates";
		expectNear(ell.getPos(ind, false), sph.pos[ind], 1.0E-12, "in spherical coordinates");
		for (uint a = 0; a < 3; ++a)
			EXPECT_NEAR(ell.g[ind](a, a), sph.g[ind](a, a), 1.0E-9 * (1.0 + sph.g[ind](a, a)))	<< "the spherical metric";
	}
}

TEST(ellipticalGrid, BelowOneItIsProlateWithTheInverse)
{
	EllipticalGrid prolate, oblate;
	ASSERT_TRUE(build(prolate, numR, 0.8));
	ASSERT_TRUE(build(oblate, numR, 1.5));
	EXPECT_TRUE(prolate.prolate);
	EXPECT_DOUBLE_EQ(prolate.getEllA(numR - 1), 1.25);
	EXPECT_FALSE(oblate.prolate);
	EXPECT_DOUBLE_EQ(oblate.getEllA(numR - 1), 1.5);
}

TEST(ellipticalGrid, ItsParameterGrowsWithTheSquaredRadiusFromOne)
{
	// a(r) = 2 alpha + as r^2, as = (a_top - 1) / (ru^2 - rl^2), alpha = (1 - as rl^2) / 2: 1 at the bottom
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	const hcFloat rl = ra(lowerR), ru = ra(upperR);
	const hcFloat as = (1.5 - 1.0) / (ru * ru - rl * rl), alpha = (1.0 - as * rl * rl) / 2.0;
	EXPECT_DOUBLE_EQ(grid.getEllA(0), 1.0);
	for (uint i = 0; i < numR; ++i)
	{
		const hcFloat r = ra(grid.pos[grid.getIndex(i, 0, 0)][0]);
		EXPECT_NEAR(grid.getEllA(i), 2.0 * alpha + as * r * r, 1.0E-12)							<< "shell " << i;
	}
	EXPECT_EQ(grid.getEllAArray()[2], grid.getEllA(2));
	EXPECT_DOUBLE_EQ(grid.getEllParamsFromPos(Vec3D(0.5 * r_sol, 1.0, 1.0), true), 1.0)		<< "below: the bottom's";
	EXPECT_DOUBLE_EQ(grid.getEllParamsFromPos(Vec3D(3.0 * r_sol, 1.0, 1.0), true), 1.5)		<< "above: the top's";
}

TEST(ellipticalGrid, AParameterOutOfRangeReadsZeroAndIsReported)
{
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	testing::internal::CaptureStderr();
	EXPECT_EQ(grid.getEllA(numR), 0.0);
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("out of bounds"), std::string::npos)										<< err;
}

TEST(ellipticalGrid, ItsMetricIsSymmetricAndPIsHTimesTheVolume)
{
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	for (uint ind : {grid.getIndex(1, 3, 4), grid.getIndex(3, 8, 20)})
	{
		const Matrix3x3 &g = grid.g[ind], &h = grid.h[ind], &p = grid.p[ind];
		const hcFloat volume = std::sqrt(g.det());
		for (uint a = 0; a < 3; ++a)
			for (uint b = 0; b < 3; ++b)
			{
				EXPECT_EQ(g(a, b), g(b, a));
				EXPECT_EQ(h(a, b), h(b, a));
				EXPECT_NEAR(p(a, b), h(a, b) * volume, 1.0E-12 * (1.0 + std::fabs(p(a, b))));
			}
		EXPECT_GT(std::fabs(g(0, 1)) + std::fabs(g(0, 2)) + std::fabs(g(1, 2)), 0.0)			<< "not diagonal";
	}
}

TEST(ellipticalGrid, ElllipticalCoordinatesAndVectorsRoundTrip)
{
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	const Vec3D posE(grid.pos[grid.getIndex(2, 4, 5)]);
	const Vec3D cart = convCoordEll2Cart(posE, grid);
	expectNear(convCoordCart2Ell(cart, grid), posE, 1.0E-9, "the point");
	const Vec3D v(1.0, -0.5, 0.25);
	expectNear(convVecCart2Ell(convVecEll2Cart(v, cart, grid), cart, grid), v, 1.0E-9, "a vector");
	expectNear(convCoordSpher2Ell(convCoordEll2Spher(posE, grid), grid), posE, 1.0E-9, "through spherical");
	expectNear(convVecSpher2Ell(convVecEll2Spher(v, posE, grid), convCoordEll2Spher(posE, grid), grid), v, 1.0E-9,
			   "a vector through spherical");
}

TEST(ellipticalGrid, AConstantFieldIsInterpolatedExactly)
{
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	for (uint ind = 0; ind < grid.numGridPoints; ++ind)
		grid.setB(ind, constantFieldAt(grid.getPos(ind, false)));				// spherical components in, stored elliptical
	Vec3D position = grid.pos[grid.getIndex(2, 4, 5)];
	position(0) *= 1.05;
	position(1) += 0.05;
	position(2) += 0.05;
	const Vec3D at = position, cart = convCoordEll2Cart(at, grid);
	Vec3D B;
	unsigned char error = 255;
	EXPECT_TRUE(grid.getInterpolatedB(B, position, error));
	EXPECT_EQ(error, 0);
	expectNear(B, convVecCart2Ell(constantField, cart, grid), 1.0E-6, "elliptical components");
}

TEST(ellipticalGrid, AnEllipticityNotAboveZeroIsNotBuilt)
{
	// GR8: reported, but the grid was left built with the spherical metric
	EllipticalGrid grid;
	for (hcFloat ellipticity : {-1.0, 0.0})
	{
		testing::internal::CaptureStderr();
		EXPECT_FALSE(build(grid, numR, ellipticity));
		const std::string err = testing::internal::GetCapturedStderr();
		EXPECT_NE(err.find("ellipticity"), std::string::npos)									<< err;
		EXPECT_EQ(grid.numGridPoints, 0u);
	}
}

//------------------------------------------------------------------------------------------------------------
// on the device

TEST(gridsOnTheDevice, APulledGridHasThePushedValues)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	fillWithTheConstantField(grid);
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		grid.psi[ind]		= ind;
		grid.temp[ind]		= 2.0 * ind;
		grid.relError[ind]	= 3.0 * ind;
	}
	ASSERT_TRUE(grid.pushToGPU());
	EXPECT_TRUE(grid.onDevice);
	EXPECT_NE(grid.d_memStruct, nullptr);
	const Vec3D B = grid.B[99];
	for (uint ind = 0; ind < numPoints; ++ind)
	{
		grid.psi[ind] = grid.temp[ind] = grid.relError[ind] = -1.0;
		grid.B[ind] = Vec3D(0.0, 0.0, 0.0);
	}
	ASSERT_TRUE(grid.pullFromGPU());
	EXPECT_EQ(grid.numGridPoints, numPoints);
	EXPECT_EQ(grid.psi[99], 99.0);
	EXPECT_EQ(grid.temp[99], 198.0);
	EXPECT_EQ(grid.relError[99], 297.0);
	EXPECT_EQ(grid.B[99][1], B[1]);
	EXPECT_EQ(cudaGetLastError(), cudaSuccess);
}

TEST(gridsOnTheDevice, TheRelativeErrorIsExtracted)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	for (uint ind = 0; ind < numPoints; ++ind)
		grid.relError[ind] = 0.5 * ind;
	ASSERT_TRUE(grid.pushToGPU());
	for (uint ind = 0; ind < numPoints; ++ind)
		grid.relError[ind] = grid.psi[ind] = -1.0;
	grid.extract_relError();
	EXPECT_EQ(grid.relError[10], 5.0);
	EXPECT_EQ(grid.psi[10], -1.0)																<< "only the relative error";
}

TEST(gridsOnTheDevice, NothingIsPulledWithoutAPush)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	EXPECT_FALSE(grid.onDevice);
	EXPECT_FALSE(grid.pullFromGPU());
}

TEST(gridsOnTheDevice, AnEmptyGridIsNotPushed)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	SphericalGrid grid;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(grid.pushToGPU());
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("empty grid"), std::string::npos)										<< err;
	EXPECT_FALSE(grid.onDevice);
}

TEST(gridsOnTheDevice, AnEllipticalGridIsPulledWithItsParameter)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 1.5));
	grid.psi[7] = 7.0;
	ASSERT_TRUE(grid.pushToGPU());
	grid.psi[7] = 0.0;
	ASSERT_TRUE(grid.pullFromGPU());
	EXPECT_EQ(grid.psi[7], 7.0);
	EXPECT_DOUBLE_EQ(grid.getEllA(numR - 1), 1.5);
}

TEST(gridsOnTheDevice, AProlateGridStaysProlateWithItsMetric)
{
	// GR10: the pull rebuilt the grid at ellipticity 1 - oblate, the spherical metric
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 0.8));
	const uint ind = grid.getIndex(2, 3, 4);
	const Matrix3x3 g = grid.g[ind];
	const hcFloat s = grid.s_ijk[ind];
	ASSERT_TRUE(grid.pushToGPU());
	ASSERT_TRUE(grid.pullFromGPU());
	EXPECT_TRUE(grid.prolate);
	EXPECT_EQ(grid.g[ind](0, 1), g(0, 1));
	EXPECT_EQ(grid.s_ijk[ind], s);
}

TEST(gridsOnTheDevice, AGridIsMadeWhileACudaErrorIsPending)
{
	// GR9: the constructor took the pending error and threw it
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	makeACudaError();
	EXPECT_NO_THROW({ SphericalGrid grid; EllipticalGrid elliptical; });
	EXPECT_EQ(cudaGetLastError(), cudaErrorInvalidValue)										<< "not the grid's to take";
}

TEST(gridsOnTheDevice, APendingCudaErrorOutlivesAGrid)
{
	// GR9: the destructor took the pending error and threw it: std::terminate
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	{
		SphericalGrid grid;
		ASSERT_TRUE(build(grid));
		ASSERT_TRUE(grid.pushToGPU());
		makeACudaError();
	}
	EXPECT_EQ(cudaGetLastError(), cudaErrorInvalidValue);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_copy_constructible_v<SphericalGrid> && !std::is_copy_assignable_v<SphericalGrid>,
			  "a grid is not copied: hundreds of MB, and the copies were partial (GR1)");
static_assert(!std::is_move_constructible_v<SphericalGrid> && !std::is_move_assignable_v<SphericalGrid>,
			  "nor moved: the solver, its device copy and the field lines hold its address");
static_assert(!std::is_copy_constructible_v<EllipticalGrid> && !std::is_move_constructible_v<EllipticalGrid>);
static_assert(std::has_virtual_destructor_v<SphericalGrid> && std::is_base_of_v<SphericalGrid, EllipticalGrid>);
static_assert(std::is_trivially_copyable_v<Vec3D> && std::is_trivially_copyable_v<Matrix3x3>,
			  "the blocks are copied to the device and the file as bytes");

TEST(grids, AGridBuiltTwiceHasTheSecondsDimensions)
{
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(build(grid, 6));
	EXPECT_EQ(grid.numR, 6u);
	EXPECT_EQ(grid.numGridPoints, 6u * 15 * 30);
	EXPECT_NEAR(radius(grid, 5), upperR, upperR * 1.0E-12);
	grid.psi[grid.numGridPoints - 1] = 1.0;								// its views reach its own, larger storage
	EXPECT_EQ(grid.getPsi(grid.numGridPoints - 1), 1.0);
}

TEST(grids, AnEmptyGridsViewsAreNull)
{
	EllipticalGrid grid;
	EXPECT_EQ(grid.B, nullptr);
	EXPECT_EQ(grid.g, nullptr);
	EXPECT_EQ(grid.s_ijpkp, nullptr);
	EXPECT_EQ(grid.s_ijppkp, nullptr)															<< "GR2: never allocated, null";
	EXPECT_EQ(grid.getEllAArray(), nullptr);
	ASSERT_TRUE(build(grid, numR, 1.5));
	EXPECT_NE(grid.s_ijpkp, nullptr);
	EXPECT_EQ(grid.s_ijppkp, nullptr);
}

TEST(grids, AFileOfThisPrecisionWrittenByteByByteIsRead)
{
	// the format exportEntireGrid() documents, as the code before the refactoring wrote it
	const std::string fn = tempFile("bytes.bin");
	{
		std::ofstream out(fn, std::ios::binary);
		const uint32_t precision = sizeof(hcFloat);
		out.write(reinterpret_cast<const char *>(&precision), sizeof precision);
		for (uint array = 0; array < 2; ++array)
			for (uint ind = 0; ind < numPoints; ++ind)
			{
				const hcFloat v[3] = {array + 1.0, static_cast<hcFloat>(ind), -0.25};
				out.write(reinterpret_cast<const char *>(v), sizeof v);
			}
	}
	SphericalGrid grid;
	ASSERT_TRUE(build(grid));
	ASSERT_TRUE(grid.importEntireGrid(fn));
	EXPECT_EQ(grid.pos[1234][0], 1.0);
	EXPECT_EQ(grid.pos[1234][1], 1234.0);
	EXPECT_EQ(grid.B[1234][0], 2.0);
	EXPECT_EQ(grid.B[1234][2], -0.25);
	EXPECT_EQ(grid.sizeofFloat, sizeof(hcFloat));
	std::filesystem::remove(fn);
}

namespace {

// a view's value in the device copy: the object's member at its offset in the host object
template<class T>
T *deviceView(const SphericalGrid &grid, T *const SphericalGrid::*view)
{
	const auto offset = reinterpret_cast<const char *>(&(grid.*view)) - reinterpret_cast<const char *>(&grid);
	T *value = nullptr;
	EXPECT_EQ(cudaMemcpy(&value, reinterpret_cast<const char *>(grid.d_memStruct) + offset, sizeof value,
						 cudaMemcpyDeviceToHost), cudaSuccess);
	return value;
}

}	// namespace

TEST(gridsOnTheDevice, TheDeviceCopyIsTheObjectThenItsBlocks)
{
	// the layout src/cuda_grids.cu's DeviceBlocks describes: the kernels read the object's views; the pull and
	// extract_relError() rely on the blocks' places
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	EllipticalGrid grid;
	ASSERT_TRUE(build(grid, numR, 0.8));
	ASSERT_TRUE(grid.pushToGPU());
	const uint n		= grid.numGridPoints;
	char *const d_start	= reinterpret_cast<char *>(grid.d_memStruct);
	Vec3D *const d_vectors		= reinterpret_cast<Vec3D *>(d_start + sizeof(SphericalGrid));
	hcFloat *const d_scalars	= reinterpret_cast<hcFloat *>(d_vectors + 2 * n);
	Matrix3x3 *const d_matrices	= reinterpret_cast<Matrix3x3 *>(d_scalars + 22 * n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::pos), d_vectors);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::B), d_vectors + n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::psi), d_scalars);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::relError), d_scalars + n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::temp), d_scalars + 2 * n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::s_ijk), d_scalars + 3 * n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::s_ijpkp), d_scalars + 21 * n);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::g), d_matrices);
	EXPECT_EQ(deviceView(grid, &SphericalGrid::p_p), d_matrices + 5 * n);
	EXPECT_EQ(grid.pos, grid.getPosArray())														<< "the host's views back on the host";
	hcFloat psi = 0.0;
	ASSERT_EQ(cudaMemcpy(&psi, d_scalars + 17, sizeof psi, cudaMemcpyDeviceToHost), cudaSuccess);
	EXPECT_EQ(psi, grid.psi[17]);
	Matrix3x3 g;
	ASSERT_EQ(cudaMemcpy(&g, d_matrices + 17, sizeof g, cudaMemcpyDeviceToHost), cudaSuccess);
	EXPECT_EQ(g(0, 1), grid.g[17](0, 1))														<< "an elliptical grid's metric";
}

TEST(gridsOnTheDevice, TheSolversKernelsReadTheDeviceCopyAsBefore)
{
	// the GPU solver end to end on a small grid: its potential and field as the code before the refactoring computed
	// them (ca64c50) - spherical, oblate and prolate. The kernels read the grid's device copy through its views.
	// Re-pinned when the lower boundary's sine went from float to double (laplaceSolver's LS5): the values are now the
	// CPU solver's too (tests/test_laplaceSolver.cpp); the float sine's were 3e-7 off them.
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	struct Expected { hcFloat ellipticity, psi, B; };
	for (const Expected &e : {Expected{1.0, 18407.947371510108, -103653.0158349854},
							  Expected{1.5, 16588.047183992763, -85992.125078431927},
							  Expected{0.8, 18223.049232547844, -97475.623014540062}})
	{
		LaplaceSolver solver;
		ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, 8, e.ellipticity));
		SphericalGrid &g = *solver.grid;
		hcImageFITS boundary(g.numPhi, g.numTheta);
		for (uint x = 0; x < g.numPhi; ++x)
			for (uint y = 0; y < g.numTheta; ++y)
				boundary(x, y) = 10.0 * std::cos(PI * (y + 0.5) / g.numTheta) + 0.1 * x;
		testing::internal::CaptureStdout();
		solver.computeSolution_GPU(300, 1e-12f, boundary, false);
		(void)testing::internal::GetCapturedStdout();
		double psi = 0.0, B = 0.0;
		for (uint i = 0; i < g.numGridPoints; ++i)
		{
			psi	+= g.psi[i] * (i % 7 + 1);
			B	+= (g.B[i][0] + 2 * g.B[i][1] + 3 * g.B[i][2]) * (i % 5 + 1);
		}
		EXPECT_NEAR(psi, e.psi, std::fabs(e.psi) * 1.0E-9)										<< "ellipticity " << e.ellipticity;
		EXPECT_NEAR(B, e.B, std::fabs(e.B) * 1.0E-9)											<< "ellipticity " << e.ellipticity;
	}
}
