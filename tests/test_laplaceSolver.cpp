// Characterization tests for src/laplaceSolver and src/cuda_laplaceSolver: the PFSS model's finite-difference solver
// of Laplace's equation on a SphericalGrid or an EllipticalGrid, on the CPU and on the GPU. Written before the
// refactoring, against the code as it was (refactor/units/src/laplaceSolver/plan.md); the findings are pinned for
// their fixes, the deferred ones (LS2, LS3) where a test can see them.
//
// The test grid: 8 shells from the photosphere to 2.5 r_sol, 20 latitudes between sin(lat) = +-14.5/15, 40 longitudes
// (the grid's own 2.5 and 5 per shell); the boundary 10 cos(colatitude) + 0.1 x, as test_grids' solver test has it.
// The CPU solver and the GPU solver are two implementations of one scheme: each is checked against the other.
// The CPU solver stops under the sanitizers at LS3's downcast; the device tests need a device, which the sanitizers
// do not get (tests/test_cuda_interface.cpp).
#include <gtest/gtest.h>
#include "src/laplaceSolver.h"
#include "src/pfssSolution.h"
#include "src/ellipticalGrid.h"
#include "engine/hcConstants.h"
#include "engine/hcImageFITS.h"
#include "engine/hcProgress.h"
#include <cuda_runtime.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <type_traits>
#include <utility>

namespace {

constexpr hcFloat maxSinLat	= 14.5 / 15.0;
constexpr uint numR			= 8;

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

constexpr bool underSanitizers()
{
#if defined(__SANITIZE_ADDRESS__)
	return true;
#else
	return false;
#endif
}

// the boundary: B_l at the photosphere, the image's x the longitude, y the latitude from the south
hcImageFITS boundaryFor(const SphericalGrid &g)
{
	hcImageFITS boundary(g.numPhi, g.numTheta);
	for (uint x = 0; x < g.numPhi; ++x)
		for (uint y = 0; y < g.numTheta; ++y)
			boundary(x, y) = 10.0 * std::cos(PI * (y + 0.5) / g.numTheta) + 0.1 * x;
	return boundary;
}

// a weighted sum over the grid, so that a point out of place shows
struct Sums { double psi = 0.0; double B = 0.0; };
Sums sums(const SphericalGrid &g)
{
	Sums s;
	for (uint i = 0; i < g.numGridPoints; ++i)
	{
		s.psi	+= g.psi[i] * (i % 7 + 1);
		s.B		+= (g.B[i][0] + 2 * g.B[i][1] + 3 * g.B[i][2]) * (i % 5 + 1);
	}
	return s;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the solver's grid

TEST(laplaceSolver, ADefaultSolverHasNoGridAndNoSolution)
{
	const LaplaceSolver solver;
	EXPECT_EQ(solver.grid, nullptr);
	EXPECT_FALSE(solver.solutionComputed);
}

TEST(laplaceSolver, ItsGridIsSphericalForAnEllipticityOfOneAndEllipticalOtherwise)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	ASSERT_NE(solver.grid, nullptr);
	EXPECT_FALSE(solver.grid->isElliptical());
	EXPECT_EQ(solver.grid->numR, numR);
	EXPECT_EQ(solver.grid->numTheta, 20u);
	EXPECT_EQ(solver.grid->numPhi, 40u);
	EXPECT_DOUBLE_EQ(solver.grid->lowerR, r_sol);
	EXPECT_DOUBLE_EQ(solver.grid->upperR, 2.5 * r_sol);
	EXPECT_TRUE(solver.grid->sinLatGrid);
	ASSERT_TRUE(solver.init(false, maxSinLat, 2.5 * r_sol, numR, 1.5));		// a second init replaces the grid
	EXPECT_TRUE(solver.grid->isElliptical());
	EXPECT_NE(dynamic_cast<EllipticalGrid *>(solver.grid), nullptr);
	EXPECT_FALSE(solver.grid->sinLatGrid);
}

TEST(laplaceSolver, AnEllipticityOfZeroIsRefused)
{
	LaplaceSolver solver;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 0.0));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("ellipticity 0.0 not allowed"), std::string::npos);
	EXPECT_EQ(solver.grid, nullptr);
}

//------------------------------------------------------------------------------------------------------------
// the CPU solver

TEST(laplaceSolver, TheCPUSolverSolvesTheTestGrids)
{
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred): the lower boundary downcasts every grid to EllipticalGrid, UBSan stops there";
	for (const hcFloat ell : {1.0, 1.5, 0.8})
	{
		LaplaceSolver solver;
		ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, ell));
		hcImageFITS boundary = boundaryFor(*solver.grid);
		testing::internal::CaptureStdout();
		EXPECT_EQ(solver.computeSolution_CPU(300, 1e-12, boundary), 300);
		(void)testing::internal::GetCapturedStdout();
		EXPECT_TRUE(solver.solutionComputed);
		const Sums s = sums(*solver.grid);
		const Sums expected = ell == 1.0 ? Sums{18407.947371510108, -103653.0158349854}
							: ell == 1.5 ? Sums{16588.047183992763, -85992.125078431927}
										 : Sums{18223.049232547844, -97475.623014540062};
		EXPECT_NEAR(s.psi, expected.psi, std::fabs(expected.psi) * 1E-12)						<< "ellipticity " << ell;
		EXPECT_NEAR(s.B, expected.B, std::fabs(expected.B) * 1E-12)								<< "ellipticity " << ell;
	}
}

TEST(laplaceSolver, TheSweepOnThreadsIsTheSweepOnOne)
{
	// a Jacobi sweep reads psi and writes temp, so its threads' split cannot change a value
	LaplaceSolver threaded, single;
	ASSERT_TRUE(threaded.init(true, maxSinLat, 2.5 * r_sol, numR, 1.5));
	ASSERT_TRUE(single.init(true, maxSinLat, 2.5 * r_sol, numR, 1.5));
	for (uint ind = 0; ind < threaded.grid->numGridPoints; ++ind)
		threaded.grid->psi[ind] = single.grid->psi[ind] = std::sin(0.37 * ind) + 2.0;
	EXPECT_TRUE(threaded.iterateElliptic_MT());
	EXPECT_TRUE(single.iterateElliptic_ST());
	uint differing = 0;
	for (uint i = 1; i < numR; ++i)
		for (uint j = 0; j < threaded.grid->numTheta; ++j)
			for (uint k = 0; k < threaded.grid->numPhi; ++k)
			{
				const uint ind = threaded.grid->getIndex(i, j, k);
				differing += threaded.grid->getTemp(ind) != single.grid->getTemp(ind);
			}
	EXPECT_EQ(differing, 0u);
	EXPECT_NE(threaded.grid->getTemp(threaded.grid->getIndex(3, 9, 17)), 0.0)						<< "a sweep happened";
}

TEST(laplaceSolver, ANaNInASweepFailsTheSweep)
{
	// a NaN in a sweep called exit(1) from the grid point it was found at
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.5));
	solver.grid->psi[solver.grid->getIndex(2, 7, 11)] = std::nan("");
	EXPECT_FALSE(solver.iterate_CPU());
	solver.grid->psi[solver.grid->getIndex(2, 7, 11)] = 1.0;
	EXPECT_TRUE(solver.iterate_CPU());
}

TEST(laplaceSolver, ANaNFailsTheSolveAndIsReported)
{
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred): the lower boundary downcasts every grid to EllipticalGrid, UBSan stops there";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	boundary(17, 8) = std::nan("");
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(solver.computeSolution_CPU(300, 1e-12, boundary), -1)								<< "PFSSsolution's failure";
	const std::string err = testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	EXPECT_NE(err.find("NaN"), std::string::npos)												<< err;
	EXPECT_FALSE(solver.solutionComputed);
}

//------------------------------------------------------------------------------------------------------------
// the GPU solver

TEST(laplaceSolver, TheGPUSolverIsTheCPUSolver)
{
	// LS5 (refactor/BUGS.md): the GPU's lower boundary took the sine of the colatitude in float (__sinf) - the two
	// solutions were 3e-7 apart, the boundary's potential up to 3.7e-5
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	for (const hcFloat ell : {1.0, 1.5, 0.8})
	{
		LaplaceSolver cpu, gpu;
		ASSERT_TRUE(cpu.init(true, maxSinLat, 2.5 * r_sol, numR, ell));
		ASSERT_TRUE(gpu.init(true, maxSinLat, 2.5 * r_sol, numR, ell));
		hcImageFITS boundary = boundaryFor(*cpu.grid);
		testing::internal::CaptureStdout();
		cpu.computeSolution_CPU(300, 1e-12, boundary);
		EXPECT_EQ(gpu.computeSolution_GPU(300, 1e-12f, boundary, false), 300);
		(void)testing::internal::GetCapturedStdout();
		EXPECT_TRUE(gpu.solutionComputed);
		const Sums c = sums(*cpu.grid), g = sums(*gpu.grid);
		EXPECT_NEAR(g.psi, c.psi, std::fabs(c.psi) * 1E-12)										<< "ellipticity " << ell;
		EXPECT_NEAR(g.B, c.B, std::fabs(c.B) * 1E-12)											<< "ellipticity " << ell;
		double worst = 0.0;
		for (uint j = 0; j < cpu.grid->numTheta; ++j)
			for (uint k = 0; k < cpu.grid->numPhi; ++k)
			{
				const uint ind = cpu.grid->getIndex(0, j, k);
				worst = std::max(worst, std::fabs((gpu.grid->psi[ind] - cpu.grid->psi[ind]) / cpu.grid->psi[ind]));
			}
		EXPECT_LT(worst, 1E-12)																	<< "the lower boundary, ellipticity " << ell;
	}
}

TEST(laplaceSolver, ASolutionIsComputedOnTheGPU)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	testing::internal::CaptureStdout();
	const int steps = solver.computeSolution(boundary);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_GE(steps, 100)																		<< "the error checked every 100 steps";
	EXPECT_LT(steps, 1000000);
	EXPECT_TRUE(solver.solutionComputed);
	EXPECT_NE(solver.grid->B[solver.grid->getIndex(3, 10, 20)][0], 0.0);
}

TEST(laplaceSolver, TheSolversDeviceCopyOutlivesTheSolve)
{
	// LS2 (deferred, refactor/units/src/laplaceSolver/gpu-memory-and-downcast.pdf): pushToDevice's copy of the solver
	// on the device is never freed - nor the boundary's copy on the host, which only LeakSanitizer sees
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	testing::internal::CaptureStdout();
	solver.computeSolution_GPU(3, 1e-12f, boundary, false);
	(void)testing::internal::GetCapturedStdout();
	cudaPointerAttributes attributes{};
	ASSERT_EQ(cudaPointerGetAttributes(&attributes, solver.d_solver), cudaSuccess);
	EXPECT_EQ(attributes.type, cudaMemoryTypeDevice);
}

//------------------------------------------------------------------------------------------------------------
// the destructor

TEST(laplaceSolver, ASolverThatNeverUsedTheDeviceLeavesCUDAAlone)
{
	// LS4 (refactor/BUGS.md, LSV1): the destructor asked CUDA for a pending error whether the solver had used the
	// device or not, so a solver on the CPU initialised the CUDA driver on its way out - whose one-time allocations
	// LeakSanitizer reports at the end of the run (tests/sanitizer.supp no longer suppresses them)
	{
		LaplaceSolver solver;
		ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
		EXPECT_TRUE(solver.iterate_CPU());
	}
	SUCCEED();
}

TEST(laplaceSolver, ACUDAErrorOnTheWayOutIsNotThrownFromTheDestructor)
{
	// LS4: the destructor's check threw a pending CUDA error, and a throwing destructor ends the program
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	{
		LaplaceSolver solver;
		ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
		hcImageFITS boundary = boundaryFor(*solver.grid);
		ASSERT_TRUE(solver.pushToDevice(boundary));
		makeACudaError();
	}
	EXPECT_NE(cudaGetLastError(), cudaSuccess)													<< "not the solver's to take";
}

//------------------------------------------------------------------------------------------------------------
// the copies, the dump

// LS1 (refactor/BUGS.md): the copy constructor and the assignment printed that they were not implemented and exited -
// and PFSSsolution's assignment called the solver's. The grid is neither copied nor moved (grids' gate); the solver
// moves it.
static_assert(!std::is_copy_constructible_v<LaplaceSolver> && !std::is_copy_assignable_v<LaplaceSolver>);
static_assert(std::is_nothrow_move_constructible_v<LaplaceSolver> && std::is_nothrow_move_assignable_v<LaplaceSolver>);
static_assert(!std::is_copy_constructible_v<PFSSsolution> && !std::is_copy_assignable_v<PFSSsolution>);

TEST(laplaceSolver, AMovedSolverHasTheGridAndTheSolution)
{
	LaplaceSolver a;
	ASSERT_TRUE(a.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	a.solutionComputed = true;
	SphericalGrid *const grid = a.grid;
	LaplaceSolver b(std::move(a));
	EXPECT_EQ(b.grid, grid);
	EXPECT_TRUE(b.solutionComputed);
	EXPECT_EQ(a.grid, nullptr);																	// NOLINT: moved from
	EXPECT_FALSE(a.solutionComputed);															// NOLINT
	LaplaceSolver c;
	ASSERT_TRUE(c.init(false, maxSinLat, 2.5 * r_sol, numR, 1.5));							// replaced, freed
	c = std::move(b);
	EXPECT_EQ(c.grid, grid);
	EXPECT_TRUE(c.solutionComputed);
	EXPECT_EQ(b.grid, nullptr);																	// NOLINT
	a = std::move(c);																			// a moved-from one takes one
	EXPECT_EQ(a.grid, grid);
}

TEST(laplaceSolver, ItsDumpTellsWhetherItIsSolvedAndItsGrid)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	testing::internal::CaptureStdout();
	solver.dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_EQ(out.rfind("Dumping LaplaceSolver:\nSolution computed: 0\nDumping SphericalGrid:\n", 0), 0u)	<< out.substr(0, 200);
}

TEST(laplaceSolver, ADefaultSolversDumpSaysItHasNoGrid)
{
	// LS6 (refactor/BUGS.md): the dump dumped the grid through its null pointer - a default solver's dump crashed
	const LaplaceSolver solver;
	testing::internal::CaptureStdout();
	solver.dump();
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "Dumping LaplaceSolver:\nSolution computed: 0\nno grid\n");
}

//------------------------------------------------------------------------------------------------------------
// the contract (pass F)

static_assert(std::is_nothrow_default_constructible_v<LaplaceSolver>);

TEST(laplaceSolver, TheBoundarysFirstRowIsTheSouthernmostLatitude)
{
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred): the lower boundary downcasts every grid to EllipticalGrid, UBSan stops there";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	const SphericalGrid &g = *solver.grid;
	hcImageFITS boundary(g.numPhi, g.numTheta);
	for (uint x = 0; x < g.numPhi; ++x)
		for (uint y = 0; y < g.numTheta; ++y)
			boundary(x, y) = y == 0 ? 5.0 : 0.0;
	testing::internal::CaptureStdout();
	EXPECT_EQ(solver.computeSolution_CPU(0, 1e-2, boundary), 0)									<< "the boundary only";
	(void)testing::internal::GetCapturedStdout();
	for (uint j = 0; j < g.numTheta; ++j)
		EXPECT_EQ(g.psi[g.getIndex(0, j, 13)] != 0.0, j == g.numTheta - 1)						<< "latitude " << j;
	EXPECT_GT(g.pos[g.getIndex(0, g.numTheta - 1, 13)][1], PI / 2)								<< "south of the equator";
}

TEST(laplaceSolver, TheCPUAndTheGPUConvergeInTheSameSweeps)
{
	// the error is checked every 100 sweeps: a converged solve stops after a hundred's last
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred), and no CUDA device under the sanitizers";
	LaplaceSolver cpu;
	ASSERT_TRUE(cpu.init(true, maxSinLat, 2.5 * r_sol, numR, 1.5));
	hcImageFITS boundary = boundaryFor(*cpu.grid);
	testing::internal::CaptureStdout();
	const int cpuSweeps = cpu.computeSolution_CPU(1000000, 1e-2, boundary);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_EQ((cpuSweeps + 1) % 100, 0)															<< cpuSweeps;
	EXPECT_LT(cpuSweeps, 1000000);
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device";
	LaplaceSolver gpu;
	ASSERT_TRUE(gpu.init(true, maxSinLat, 2.5 * r_sol, numR, 1.5));
	testing::internal::CaptureStdout();
	EXPECT_EQ(gpu.computeSolution_GPU(1000000, 1e-2f, boundary, false), cpuSweeps);
	(void)testing::internal::GetCapturedStdout();
}

TEST(laplaceSolver, PushToDeviceSetsUpTheDeviceAndClearGPUFreesIt)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	ASSERT_TRUE(solver.pushToDevice(boundary));
	EXPECT_TRUE(solver.onDevice);
	EXPECT_NE(solver.d_image, nullptr);
	EXPECT_TRUE(solver.grid->onDevice);
	hcFloat corner = 0.0;
	ASSERT_EQ(cudaMemcpy(&corner, solver.d_image + solver.grid->numPhi + 3, sizeof corner, cudaMemcpyDeviceToHost),
			  cudaSuccess);
	EXPECT_EQ(corner, boundary(3, 1))																<< "row by row from the south";
	LaplaceSolver *const copy = solver.d_solver;
	solver.clear_GPU();
	EXPECT_FALSE(solver.onDevice);
	EXPECT_EQ(solver.d_image, nullptr);
	EXPECT_FALSE(solver.grid->onDevice);
	EXPECT_EQ(solver.d_solver, copy)																<< "LS2: the copy stays";
}

//------------------------------------------------------------------------------------------------------------
// progress and stopping: what a solve tells an hcProgress, and how it is stopped through one

TEST(ConvergenceEstimate_, NothingIsToldBeforeNineChecksAreIn)
{
	ConvergenceEstimate estimate(1e-2);
	for (std::size_t check = 0; check < ConvergenceEstimate::window; ++check)
		EXPECT_EQ(estimate.add(1000.0), 0.0)														<< "check " << check;
}

TEST(ConvergenceEstimate_, TheShareIsTheMediansWayOnALogarithmicScale)
{
	// from a first median of 1000 to the expected end, 2.5 times the threshold (10^-1.6): 4.6 decades
	ConvergenceEstimate estimate(1e-2);
	for (std::size_t check = 0; check < ConvergenceEstimate::window; ++check)
		(void)estimate.add(1000.0);
	double share = 0.0;
	for (int check = 0; check < 4; ++check)
		share = estimate.add(10.0);
	EXPECT_EQ(share, 0.0)																			<< "four of nine: the median is still 1000";
	share = estimate.add(10.0);
	EXPECT_NEAR(share, 2.0 / 4.6, 1e-12)															<< "five of nine: the median is 10, two decades on";
}

TEST(ConvergenceEstimate_, AScatteredCheckDoesNotMoveIt)
{
	ConvergenceEstimate estimate(1e-2);
	for (std::size_t check = 0; check < ConvergenceEstimate::window; ++check)
		(void)estimate.add(100.0);
	EXPECT_EQ(estimate.add(1.0e6), 0.0)																<< "a spike";
	EXPECT_EQ(estimate.add(0.05), 0.0)																<< "a dip";
}

TEST(ConvergenceEstimate_, ACheckBelowTheThresholdIsTheEnd)
{
	ConvergenceEstimate estimate(1e-2);
	EXPECT_EQ(estimate.add(0.009), 1.0)																<< "the solve stops with it, whatever came before";
}

TEST(ConvergenceEstimate_, AChangeThatIsNoPositiveNumberIsLeftOut)
{
	ConvergenceEstimate estimate(1e-2);
	EXPECT_EQ(estimate.add(std::nan("")), 0.0);
	EXPECT_EQ(estimate.add(0.0), 0.0);
	EXPECT_EQ(estimate.add(-1.0), 0.0);
	for (std::size_t check = 0; check + 1 < ConvergenceEstimate::window; ++check)
		(void)estimate.add(1000.0);
	EXPECT_EQ(estimate.add(10.0), 0.0)																<< "the ninth number sets the start: the three were not counted";
}

TEST(ConvergenceEstimate_, ASolveThatBeginsAtItsEndTellsNothing)
{
	ConvergenceEstimate estimate(1e-2);
	for (std::size_t check = 0; check < 2 * ConvergenceEstimate::window; ++check)
		EXPECT_EQ(estimate.add(0.02), 0.0)															<< "above the threshold, below 2.5 times it";
}

TEST(laplaceSolver, ASolveTellsItsProgressEveryHundredSweeps)
{
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred): the lower boundary downcasts every grid to EllipticalGrid, UBSan stops there";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	hcProgress progress;
	progress.start(1);
	progress.begin("solving");
	testing::internal::CaptureStdout();
	EXPECT_EQ(solver.computeSolution_CPU(300, 1e-12, boundary, &progress), 300);
	(void)testing::internal::GetCapturedStdout();
	const hcProgress::Snapshot now = progress.snapshot();
	EXPECT_EQ(now.detail.rfind("sweep 300: largest change ", 0), 0u)								<< now.detail;
	EXPECT_NE(now.detail.find("done below"), std::string::npos)									<< now.detail;
	EXPECT_EQ(now.label, "solving")																	<< "the step is its caller's";
}

TEST(laplaceSolver, AStoppedSolveLeavesNoSolution)
{
	if (underSanitizers())
		GTEST_SKIP() << "LS3 (deferred): the lower boundary downcasts every grid to EllipticalGrid, UBSan stops there";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	hcProgress progress;
	progress.start(1);
	progress.requestStop();
	testing::internal::CaptureStdout();
	EXPECT_EQ(solver.computeSolution_CPU(300, 1e-12, boundary, &progress), -1);
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_FALSE(solver.solutionComputed);
	EXPECT_NE(out.find("stopped after 0 sweeps"), std::string::npos)								<< out;
}

TEST(laplaceSolver, AStoppedSolveOnTheGPUFreesTheDeviceAndLeavesNoSolution)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, maxSinLat, 2.5 * r_sol, numR, 1.0));
	hcImageFITS boundary = boundaryFor(*solver.grid);
	hcProgress progress;
	progress.start(1);
	progress.requestStop();
	testing::internal::CaptureStdout();
	EXPECT_EQ(solver.computeSolution_GPU(300, 1e-12f, boundary, false, &progress), -1);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_FALSE(solver.solutionComputed);
	EXPECT_EQ(solver.d_image, nullptr)																<< "clear_GPU() freed the boundary";
	// and the solver solves afterwards as if nothing had been
	progress.clearStopRequest();
	progress.start(1);
	testing::internal::CaptureStdout();
	EXPECT_EQ(solver.computeSolution_GPU(300, 1e-12f, boundary, false, &progress), 300);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_TRUE(solver.solutionComputed);
	EXPECT_EQ(progress.snapshot().detail.rfind("sweep 300", 0), 0u)								<< progress.snapshot().detail;
}
