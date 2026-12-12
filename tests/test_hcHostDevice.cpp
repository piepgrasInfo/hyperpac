// Tests for engine/hcHostDevice - the CUDA execution-space annotations. Under the host compiler, which builds these
// tests, both macros must vanish: a declaration marked with them is an ordinary declaration. (Under nvcc they carry
// __host__ __device__ and __forceinline__; the CUDA objects, built with nvcc, are where that side is exercised.)

#include <gtest/gtest.h>

#include "engine/hcHostDevice.h"

#include <string_view>

namespace {

#define HC_STRINGIFIED(x) #x
#define HC_EXPANDED(x) HC_STRINGIFIED(x)

static_assert(std::string_view(HC_EXPANDED(HC_HOST_DEVICE)).empty(), "HC_HOST_DEVICE is nothing for the host compiler");
static_assert(std::string_view(HC_EXPANDED(HC_FORCEINLINE)).empty(), "HC_FORCEINLINE is nothing for the host compiler");

// marked as the math types mark their members: still an ordinary, constexpr-capable host function
[[nodiscard]] HC_HOST_DEVICE HC_FORCEINLINE constexpr int twice(int x) { return 2 * x; }

}	// namespace

TEST(hcHostDevice, AMarkedFunctionIsAnOrdinaryHostFunction)
{
	static_assert(twice(21) == 42);
	EXPECT_EQ(twice(-3), -6);
}

#ifdef __NVCC__
#error "the tests are built by the host compiler"
#endif
