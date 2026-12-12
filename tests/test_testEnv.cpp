// Characterization tests for engine/testEnv — manual demos of the engine's parts, a CUDA memory-layout prototype
// (ComplexCudaClass, with engine/cuda_testEnv.cu), both parked: main.cpp calls them only from commented-out lines. The
// loan schedule's tests left with it for hcMortgage. Written before the refactoring, against the code as
// it was (the unit's plan, in the development record). The demos print and check nothing: the tests read what they
// print. Where that was a bug, the test describes the correct behaviour, names the bug's id (refactor/BUGS.md) and
// skips until its fix.

#include <gtest/gtest.h>

#include "engine/testEnv.h"

#include <cuda_runtime.h>

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include <cstdio>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace {

std::string printedBy(const std::function<void()> &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

bool contains(const std::string &text, const std::string &part)
{
	return text.find(part) != std::string::npos;
}

// whether there is a device to run kernels on. Under the sanitizers there is none to them: NVIDIA's driver keeps
// allocations from its initialisation that LeakSanitizer reports, and nvcc's code is not instrumented anyway
bool gpuPresent()
{
#if defined(__SANITIZE_ADDRESS__)
	return false;
#else
	int count = 0;
	return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
#endif
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the demos

TEST(testEnv, TheCSPDemoColoursAustralia)
{
	// TE4: the demo leaked its six allowed combinations, which the relations share and do not own (LeakSanitizer)
	const std::string printed = printedBy(testCSP);
	EXPECT_TRUE(contains(printed, "Node 0 (WA) assigned value 0\n"
								  "Node 1 (SA) assigned value 1\n"
								  "Node 2 (NSW) assigned value 2\n"
								  "Node 3 (NT) assigned value 2\n"
								  "Node 4 (Q) assigned value 0\n"
								  "Node 5 (V) assigned value 0\n"
								  "Node 6 (T) assigned value 0\n"))											<< printed;
}

TEST(testEnv, TheStereographicDemoProjectsAPointOfTheSphere)
{
	const std::string printed = printedBy(testStereoProj);
	EXPECT_TRUE(contains(printed, "Dumping hcVec (2-dimensional):\n0: 2.000000E+00\n1: 0.000000E+00\n"))		<< printed;
}

TEST(testEnv, TheSphereDemoShowsALineJustMissing)
{
	const std::string printed = printedBy(testSphereIntersection);
	EXPECT_TRUE(contains(printed, "0: 0.000000E+00\n1: 0.000000E+00\n2: 0.000000E+00\n"))						<< "no intersection";
}

TEST(testEnv, TheCurvatureDemoWalksAQuarterCircle)
{
	const std::string printed = printedBy(testCurvature);
	EXPECT_TRUE(contains(printed, "i: 0\np:\n"));
	EXPECT_TRUE(contains(printed, "i: 99\np:\n"));
	EXPECT_TRUE(contains(printed, "length: 1.000000E+00"))														<< "unit velocities";
}

TEST(testEnv, TheTimeDemoDumpsDates)
{
	const std::string printed = printedBy(testTime);
	EXPECT_TRUE(contains(printed, "--- Dumping date:---"));
}

TEST(testEnv, TheAstarDemoSearchesAGraph)
{
	// TE5 (BUGS.md): the demo appended five stack nodes to an owning graph, which freed them - an abort
	const std::string printed = printedBy(testAstar);
	EXPECT_TRUE(contains(printed, "---------------- Tree search:"));
	EXPECT_TRUE(contains(printed, "Solution costs: 5.000000E+00"))												<< printed;
}

TEST(testEnv, TheOrbitDemoUsesTheEarthsRates)
{
	// TE1: the demo passed the Earth's rates one argument late - an extra 0 made the semi-major axis' rate the
	// eccentricity's, 8.4e5 per century
	const std::string printed = printedBy(testSSObjects);
	EXPECT_TRUE(contains(printed, "Eccentricity\t\t(1 , 1 / century):\t1.671123E-02 , -4.392000E-05"))		<< printed;
}

TEST(testEnv, TheSunDemoReadsTheCarringtonList)
{
	// TE2: the demo read the Carrington rotations' list without loading it, and computed from J2000 instead
	testing::internal::CaptureStderr();
	const std::string printed	= printedBy(solarSystemStuff);
	const std::string reported	= testing::internal::GetCapturedStderr();
	EXPECT_FALSE(contains(printed + reported, "not initialized"))												<< printed;
}

TEST(testEnv, ThePlanesDemoShowsAPlane)
{
	// TE3: "hcPlane3D plane0();" declared a function: the demo did nothing
	const std::string printed = printedBy(testPlanes);
	EXPECT_FALSE(printed.empty());
}

//------------------------------------------------------------------------------------------------------------
// the CUDA prototype

TEST(ComplexCudaClass, ItFillsOnTheHost)
{
	ComplexCudaClass object;
	ASSERT_TRUE(object.fillArray_CPU(5));
	ASSERT_EQ(object.numElements(), 5u);
	EXPECT_EQ(object.array[3][0], 3.0);
	EXPECT_FLOAT_EQ(object.fArray[3], 3.3f);
	object.clear();
}

TEST(ComplexCudaClass, ItFillsOnTheDevice)
{
	if(!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	ComplexCudaClass object;
	std::string printed = printedBy([&] { ASSERT_TRUE(object.fillArray_GPU(10)); });
	ASSERT_EQ(object.numElements(), 10u)																	<< printed;
	EXPECT_EQ(object.array[4][0], 8.0)																	<< "2i, by the kernel";
	EXPECT_FLOAT_EQ(object.fArray[4], 9.2f)																<< "2.3i";
	object.clear();
}

TEST(ComplexCudaClass, ACopyHasTheElements)
{
	// TC2: the copy went through an assignment that printed "not implemented" and copied nothing
	ComplexCudaClass original;
	original.fillArray_CPU(3);
	const ComplexCudaClass copy(original);
	ASSERT_EQ(copy.numElements(), 3u);
	EXPECT_EQ(copy.array[2][0], 2.0);
	EXPECT_NE(copy.array.data(), original.array.data())												<< "its own";
}

TEST(ComplexCudaClass, ItsMemoryIsFreedWithIt)
{
	// TC1: there was no destructor - the host arrays and the device memory stayed
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)														<< "nothing leaked before";
	{
		ComplexCudaClass object;
		object.fillArray_CPU(5);
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0);
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST(ComplexCudaClass, MoreElementsThanTheDeviceRoomAreRefused)
{
	// TC3: the device room is 500 elements; the kernel and pushToGPU wrote as many as asked - past the vectors'
	// room into the numbers', and past the allocation
	ComplexCudaClass object;
	object.fillArray_CPU(501);
	EXPECT_EQ(object.numElements(), 501u)																	<< "the host has room";
	if(!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	EXPECT_FALSE(object.pushToGPU());
	EXPECT_FALSE(object.fillArray_GPU(501));
	EXPECT_TRUE(object.fillArray_GPU(500));
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST(ComplexCudaClass, ItsElementsGoToTheDeviceAndBack)
{
	if(!gpuPresent())
		GTEST_SKIP() << "no CUDA device (none to the sanitizers)";
	ComplexCudaClass object;
	object.fillArray_CPU(7);
	ASSERT_TRUE(object.pushToGPU());
	object.array.clear();
	object.fArray.clear();
	ASSERT_TRUE(object.pullFromGPU());
	ASSERT_EQ(object.numElements(), 7u);
	EXPECT_EQ(object.array[6][0], 6.0);
	EXPECT_FLOAT_EQ(object.fArray[6], 6.6f);
}

TEST(ComplexCudaClass, AMoveTakesTheDeviceAllocation)
{
	ComplexCudaClass from;
	from.fillArray_CPU(3);
	ComplexCudaView *const allocation = from.d_memStruct;
	ComplexCudaClass to(std::move(from));
	EXPECT_EQ(to.numElements(), 3u);
	EXPECT_EQ(to.d_memStruct, allocation);
	EXPECT_EQ(from.d_memStruct, nullptr);															// NOLINT: moved from, on purpose
	EXPECT_FALSE(from.onDevice);																	// NOLINT

	ComplexCudaClass assigned;
	assigned.fillArray_CPU(9);
	assigned = to;
	EXPECT_EQ(assigned.numElements(), 3u)																<< "a copy assigned";
	EXPECT_FALSE(assigned.onDevice);
}

static_assert(std::is_trivially_copyable_v<ComplexCudaView>);										// copied to the device as bytes
static_assert(std::is_nothrow_move_constructible_v<ComplexCudaClass> && std::is_nothrow_move_assignable_v<ComplexCudaClass>);
