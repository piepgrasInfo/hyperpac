// Characterization tests for engine/math/hcCylinder — a radius and a height, the extent of the drawable
// cylinder in engine/hcDFragment3D. They pin today's behaviour before the refactoring; the class had no
// tests.

#include <gtest/gtest.h>

#include <new>
#include <string>
#include <type_traits>

#include "engine/math/hcCylinder.h"

TEST(hcCylinder, Construction)
{
	const hcCylinder unit;
	EXPECT_EQ(unit.radius, 1.0);
	EXPECT_EQ(unit.height, 1.0);

	const hcCylinder c(2.0, 3.0);
	EXPECT_EQ(c.radius, 2.0);
	EXPECT_EQ(c.height, 3.0);

	const hcCylinder wide(4.0);
	EXPECT_EQ(wide.height, 1.0)	<< "the height defaults to 1";
}

TEST(hcCylinder, Init)
{
	hcCylinder c;
	c.init(5.0, 6.0);
	EXPECT_EQ(c.radius, 5.0);
	EXPECT_EQ(c.height, 6.0);
}

TEST(hcCylinder, AssignmentAndCopiesCarryTheValues)
{
	// Z1: operator= called init(radius, height) with its own members, not other's, so assignment assigned
	// nothing; the copy constructor was *this = other, so a copy's members were never written at all
	hcCylinder c(2.0, 3.0);
	c = hcCylinder(7.0, 8.0);
	EXPECT_EQ(c.radius, 7.0)	<< "was 2";
	EXPECT_EQ(c.height, 8.0)	<< "was 3";

	// a copy into dirtied storage: the members come from the original, not the pattern
	alignas(hcCylinder) unsigned char storage[sizeof(hcCylinder)];
	for (unsigned char &b : storage)
		b = 0xA5;
	const hcCylinder *copy = new (static_cast<void *>(storage)) hcCylinder(c);
	EXPECT_EQ(copy->radius, 7.0);
	EXPECT_EQ(copy->height, 8.0);
	copy->~hcCylinder();
}

TEST(hcCylinder, Dump)
{
	testing::internal::CaptureStdout();
	const hcCylinder c(2.0, 3.0);
	c.dump();		// const since pass C
	EXPECT_EQ(testing::internal::GetCapturedStdout(), "Dumping hcCylinder:\nRadius: 2.000000E+00\nHeight: 3.000000E+00\n");
}

//____the contract after the structural pass______________________________________________

static_assert(std::is_trivially_copyable_v<hcCylinder>, "rule of zero");
static_assert(!std::is_convertible_v<hcFloat, hcCylinder>, "explicit: a number is not a cylinder");
