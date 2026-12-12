// Tests for engine/math/hcMath.h — the shared scalar maths. Moved here from
// tests/test_hcTools.cpp when cyclicPhi left engine/hcTools.h with the solar-physics split.

#include <gtest/gtest.h>

#include <cmath>
#include <type_traits>

#include "engine/hcConstants.h"
#include "engine/math/hcMath.h"

TEST(hcMath, CyclicPhiWrapsInto2Pi)
{
	EXPECT_NEAR(cyclicPhi(0.0), 0.0, 1e-12);
	EXPECT_NEAR(cyclicPhi(-0.5), 2 * PI - 0.5, 1e-12);
	EXPECT_NEAR(cyclicPhi(2 * PI), 0.0, 1e-12);
	EXPECT_NEAR(cyclicPhi(7 * PI), PI, 1e-9);
	EXPECT_NEAR(cyclicPhi(1.0), 1.0, 1e-12);
}

TEST(hcMath, CyclicPhiIsIdempotentAndStaysInRange)
{
	for (double phi : {-100.0, -7.1, -0.001, 0.0, 0.001, 3.0, 6.28, 6.2832, 100.0, 1e6})
	{
		const hcFloat once = cyclicPhi(phi);
		EXPECT_GE(once, 0.0)     << "phi = " << phi;
		EXPECT_LT(once, 2 * PI)  << "phi = " << phi;
		EXPECT_NEAR(cyclicPhi(once), once, 1e-12) << "phi = " << phi << ": not idempotent";
	}
}

TEST(hcMath, CyclicPhiPreservesTheAngleModuloTwoPi)
{
	for (int k = -3; k <= 3; ++k)
		EXPECT_NEAR(cyclicPhi(1.234 + k * 2 * PI), 1.234, 1e-9) << "k = " << k;
}

TEST(hcMath, CyclicPhiNeverReturnsTwoPi)
{
	// HM1: exact negative multiples of 2 pi, and negative angles too small to move 2 pi, came back as exactly 2 pi
	for (double phi : {-2 * PI, -4 * PI, -6 * PI, -1e-17, -1e-300})
	{
		const hcFloat wrapped = cyclicPhi(phi);
		EXPECT_LT(wrapped, 2 * PI)	<< "phi = " << phi;
		EXPECT_EQ(wrapped, 0.0)		<< "phi = " << phi << ": the start of the circle";
	}
	EXPECT_EQ(cyclicPhi(-1e-12), 2 * PI - 1e-12)	<< "an angle that does move 2 pi is kept, bit for bit";
}

static_assert(std::is_same_v<decltype(cyclicPhi(hcFloat(0))), hcFloat>);
