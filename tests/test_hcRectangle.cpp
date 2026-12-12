// Characterization tests for engine/math/hcRectangle — a width and a height, the extent of the drawable
// rectangles and frames in engine/hcDFragment2D. They pin today's behaviour before the refactoring; the
// class had no tests.

#include <gtest/gtest.h>

#include <new>
#include <string>
#include <type_traits>

#include "engine/math/hcRectangle.h"

TEST(hcRectangle, Construction)
{
	const hcRectangleFlat unit;
	EXPECT_EQ(unit.width, 1.0f);
	EXPECT_EQ(unit.height, 1.0f);

	const hcRectangleFlat r(2.0f, 3.0f);
	EXPECT_EQ(r.width, 2.0f);
	EXPECT_EQ(r.height, 3.0f);

	const hcRectangleFlat wide(4.0f);
	EXPECT_EQ(wide.width, 4.0f);
	EXPECT_EQ(wide.height, 1.0f)	<< "the height defaults to 1";
}

TEST(hcRectangle, CopyAssignInit)
{
	const hcRectangleFlat r(2.0f, 3.0f);
	const hcRectangleFlat copy(r);
	hcRectangleFlat assigned;
	assigned = r;
	EXPECT_EQ(copy.width, 2.0f);
	EXPECT_EQ(assigned.height, 3.0f);

	assigned.init(5.0f, 6.0f);
	EXPECT_EQ(assigned.width, 5.0f);
	EXPECT_EQ(assigned.height, 6.0f);
	EXPECT_EQ(r.width, 2.0f)	<< "a copy";
}

TEST(hcRectangle, NothingIsChecked)
{
	// negative and zero extents are stored as given
	const hcRectangleFlat r(-1.0f, 0.0f);
	EXPECT_EQ(r.width, -1.0f);
	EXPECT_EQ(r.height, 0.0f);
}

TEST(hcRectangle, Dump)
{
	testing::internal::CaptureStdout();
	hcRectangleFlat(2.0f, 3.0f).dump();
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
			  "Dumping hcRectangleFlat:\nWidth: 2.000000E+00\nHeight: 3.000000E+00\n");
}

//____the contract after the structural pass______________________________________________

static_assert(std::is_trivially_copyable_v<hcRectangleFlat>, "rule of zero");
static_assert(!std::is_convertible_v<float, hcRectangleFlat>, "explicit: a number is not a rectangle");

TEST(hcRectangle, TheDefaultIsTheUnitSquareEvenInDirtyStorage)
{
	// the initialisers, not a constructor body, set it: value- and default-initialisation agree
	alignas(hcRectangleFlat) unsigned char storage[sizeof(hcRectangleFlat)];
	for (unsigned char &c : storage)
		c = 0xA5;
	const hcRectangleFlat *r = new (static_cast<void *>(storage)) hcRectangleFlat;
	EXPECT_EQ(r->width, 1.0f);
	EXPECT_EQ(r->height, 1.0f);
	r->~hcRectangleFlat();

	const hcRectangleFlat braced = {};
	EXPECT_EQ(braced.width, 1.0f)	<< "= {} works: the default constructor is not explicit";
}
