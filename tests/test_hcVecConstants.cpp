// Tests for engine/math/hcVecConstants — the cartesian axes and the origins, once engine/hcConstants.h's, moved
// with their tests from tests/test_hcConstants.cpp so that the scalar constants need no vector type.

#include <gtest/gtest.h>

#include <type_traits>

#include "engine/math/hcVecConstants.h"

TEST(hcVecConstants, UnitVectorsAreOrthonormal)
{
	static_assert(std::is_same_v<decltype(e3x), const Vec3D>, "hcConstants' pass C made the axes const");

	EXPECT_DOUBLE_EQ(e3x[0], 1.0); EXPECT_DOUBLE_EQ(e3x[1], 0.0); EXPECT_DOUBLE_EQ(e3x[2], 0.0);
	EXPECT_DOUBLE_EQ(e3y[0], 0.0); EXPECT_DOUBLE_EQ(e3y[1], 1.0); EXPECT_DOUBLE_EQ(e3y[2], 0.0);
	EXPECT_DOUBLE_EQ(e3z[0], 0.0); EXPECT_DOUBLE_EQ(e3z[1], 0.0); EXPECT_DOUBLE_EQ(e3z[2], 1.0);
}

TEST(hcVecConstants, UnitVectorsAreRightHanded)
{
	const Vec3D cross = e3x.cp(e3y);

	EXPECT_DOUBLE_EQ(cross[0], 0.0);
	EXPECT_DOUBLE_EQ(cross[1], 0.0);
	EXPECT_DOUBLE_EQ(cross[2], 1.0);
}

TEST(hcVecConstants, TheOriginsAreZero)
{
	EXPECT_EQ(origin3D, Vec3D(0.0, 0.0, 0.0));
	EXPECT_EQ(origin4D, Vec4D(0.0, 0.0, 0.0, 0.0));
}
