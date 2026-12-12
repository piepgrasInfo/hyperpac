// Characterization tests for src/cuda_interface — the CUDA error check, the launch sizes and the host/device
// ellipsoid test. Written before the refactoring, against the code as it was
// (refactor/units/src/cuda_interface/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own fix.
//
// An error is made on the device by a copy CUDA refuses: there must be a device. Under the sanitizers there is none
// to them (NVIDIA's driver keeps allocations from its initialisation that LeakSanitizer reports), as in
// tests/test_testEnv.cpp.

#include <gtest/gtest.h>

#include "src/cuda_interface.h"

#include <cuda_runtime.h>

#include <stdexcept>
#include <string>

namespace {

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
	(void)cudaGetLastError();																// none pending before
	double host = 0.0;
	(void)cudaMemcpy(&host, nullptr, sizeof(double), cudaMemcpyDeviceToHost);
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the error check

TEST(cudaInterface, WithoutAnErrorTheCheckDoesNothing)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	(void)cudaGetLastError();
	checkCUDAerror("nothing wrong");
	checkCUDAerror(std::string(__FILE__), __LINE__);
	SUCCEED();
}

TEST(cudaInterface, AnErrorIsThrownNamingWhereAndWhat)
{
	// CI1: the check printed and called exit(EXIT_FAILURE)
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	makeACudaError();
	try
	{
		checkCUDAerror("the copy");
		FAIL() << "nothing thrown";
	}
	catch (const std::runtime_error &e)
	{
		EXPECT_NE(std::string(e.what()).find("the copy"), std::string::npos)						<< e.what();
		EXPECT_NE(std::string(e.what()).find(cudaGetErrorString(cudaErrorInvalidValue)), std::string::npos)
																									<< e.what();
	}
	EXPECT_EQ(cudaGetLastError(), cudaSuccess)													<< "the error is taken";
}

TEST(cudaInterface, AnErrorNamesItsFileAndLineApart)
{
	// CI1: the file and the line ran together, "file123"
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	makeACudaError();
	try
	{
		checkCUDAerror(std::string("grid.cu"), 42);
		FAIL() << "nothing thrown";
	}
	catch (const std::runtime_error &e)
	{
		EXPECT_NE(std::string(e.what()).find("grid.cu:42"), std::string::npos)					<< e.what();
	}
}

//------------------------------------------------------------------------------------------------------------
// the launch sizes and the ellipsoid

TEST(cudaInterface, TheLaunchSizesAreThoseOfAnUnnamedComputeCapability)
{
	// CUDACC is never defined: the figures of the #else branch
	EXPECT_EQ(maxThreadsPerBlock, 256u);
	EXPECT_EQ(maxBlocksPerSM, 1u);
	EXPECT_EQ(blocksWithMaxThreads, 1u);
	EXPECT_EQ(maxBlocks, 10000u);
}

TEST(cudaInterface, APointIsInsideAnEllipsoidUpToItsSurface)
{
	// the ellipsoid of semi-axes 2, 1, 1 about the origin; the spherical coordinates are not read
	double r[3] = {}, theta[3] = {}, phi[3] = {};
	double x[3] = {1.9, 2.0, 2.1}, y[3] = {0.0, 0.0, 0.0}, z[3] = {0.0, 0.0, 0.0};
	EXPECT_TRUE(isInside_elliptic(0, 4.0, 1.0, 1.0, r, theta, phi, x, y, z));
	EXPECT_TRUE(isInside_elliptic(1, 4.0, 1.0, 1.0, r, theta, phi, x, y, z))					<< "on the surface";
	EXPECT_FALSE(isInside_elliptic(2, 4.0, 1.0, 1.0, r, theta, phi, x, y, z));
	double x2[2] = {1.0, 1.0}, y2[2] = {0.6, 0.7}, z2[2] = {0.6, 0.7};
	EXPECT_TRUE(isInside_elliptic(0, 4.0, 1.0, 1.0, r, theta, phi, x2, y2, z2))				<< "0.25 + 0.36 + 0.36";
	EXPECT_FALSE(isInside_elliptic(1, 4.0, 1.0, 1.0, r, theta, phi, x2, y2, z2))				<< "0.25 + 0.49 + 0.49";
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(maxThreadsPerBlock == 256 && maxBlocks == 10000,		"typed, the values of the macros they replace");

TEST(cudaInterface, AfterAThrowTheNextCheckIsSilent)
{
	if (!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	makeACudaError();
	EXPECT_THROW(checkCUDAerror(std::string(__FILE__), __LINE__), std::runtime_error);
	EXPECT_NO_THROW(checkCUDAerror("again"))													<< "the error was taken";
}
