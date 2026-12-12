// Characterization tests for engine/math/hcSphere — a centre and a radius in any dimension, an
// hcCircle by another name, which hcLine3D's sphere intersections take.

#include <gtest/gtest.h>

#include <string>
#include <type_traits>

#include "engine/math/hcSphere.h"
#include "engine/math/hcVec.h"

TEST(hcSphere, CentreAndRadius)
{
	const hcSphere<3> none;
	EXPECT_EQ(none.radius, 0.0f);
	EXPECT_EQ(none.pos[0], 0.0);

	const hcSphere<3> s(Vec3D(1.0, 2.0, 3.0), 4.5f);
	EXPECT_EQ(s.pos[1], 2.0);
	EXPECT_EQ(s.radius, 4.5f);
}

TEST(hcSphere, CopyAssignAndInit)
{
	const hcSphere<3> s(Vec3D(1.0, 2.0, 3.0), 4.5f);
	hcSphere<3> copy(s);
	hcSphere<3> assigned;
	assigned = s;
	EXPECT_EQ(copy.radius, 4.5f);
	EXPECT_EQ(assigned.pos[2], 3.0);

	assigned.init(Vec3D(), 1.0f);
	EXPECT_EQ(assigned.radius, 1.0f);
	EXPECT_EQ(s.radius, 4.5f)	<< "a copy";
}

TEST(hcSphere, IsACircle)
{
	const hcSphere<2> s(Vec2D(1.0, 1.0), 2.0f);
	const hcCircle<2> &c = s;
	EXPECT_EQ(c.radius, 2.0f);
}

TEST(hcSphere, DumpNamesItselfThenTheCircle)
{
	testing::internal::CaptureStdout();
	hcSphere<3>(Vec3D(), 3.0f).dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_EQ(out.find("Dumping hcSphere"), 0u);
	EXPECT_NE(out.find("Radius: 3.000000E+00"), std::string::npos);
}

static_assert(std::is_trivially_copyable_v<hcSphere<3>>, "rule of zero");
