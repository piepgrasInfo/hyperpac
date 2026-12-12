// Characterization tests for engine/hcVecVertexData — the vertices of the 2D, 3D and 4D fragments: which float slot
// each setter writes (the layouts hcDFragmentND uploads and its attribute pointers read), and the colour's bits in
// its float slot. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcVecVertexData/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (VV1, VV2; the plan and refactor/BUGS.md): both fixed. The static_asserts at
// the end pin the contract the refactoring gave the types.

#include <gtest/gtest.h>

#include "engine/hcVecVertexData.h"
#include "engine/hcTools.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

namespace {

// the bits a float slot holds, as the colour packs them
uint bitsOf(float slot)
{
	uint bits = 0;
	std::memcpy(&bits, &slot, sizeof bits);
	return bits;
}

const uint orange = char2RGBA8(255, 128, 0, 255);

}	// namespace

//------------------------------------------------------------------------------------------------------------
// 2D: x, y, u, v, colour

TEST(VecVertexData2D, TheSettersFillTheirSlots)
{
	VecVertexData2D v;
	v.setPos(1.0f, 2.0f);
	v.setTex(0.25f, 0.75f);
	v.setColor(orange);
	EXPECT_EQ(v[0], 1.0f);
	EXPECT_EQ(v[1], 2.0f);
	EXPECT_EQ(v[2], 0.25f);
	EXPECT_EQ(v[3], 0.75f);
	EXPECT_EQ(bitsOf(v[4]), orange)												<< "the colour's bits, not its value";

	v.setPos(Vec<2, float>(Vec2D(3.0, 4.0)));
	v.setTex(aiVector3D(0.5f, 0.125f, 9.0f));
	v.setColor(1, 2, 3, 4);
	EXPECT_EQ(v[0], 3.0f);
	EXPECT_EQ(v[1], 4.0f);
	EXPECT_EQ(v[2], 0.5f);
	EXPECT_EQ(v[3], 0.125f);
	EXPECT_EQ(bitsOf(v[4]), char2RGBA8(1, 2, 3, 4));
}

TEST(VecVertexData2D, TheTexCoordsOfAVectorGoWhereTheOthersDo)
{
	// VV1: setTex(const Vec3D &) wrote slots 3 and 4, over v and the colour
	VecVertexData2D v;
	v.setColor(orange);
	v.setTex(Vec3D(0.5, 0.125, 9.0));
	EXPECT_EQ(v[2], 0.5f);
	EXPECT_EQ(v[3], 0.125f);
	EXPECT_EQ(bitsOf(v[4]), orange)												<< "the colour untouched";
}

TEST(VecVertexData2D, ThePositionAndTexCoordConstructorPaintsItLightGrey)
{
	const VecVertexData2D v(1.0f, 2.0f, 0.25f, 0.75f);
	EXPECT_EQ(v[0], 1.0f);
	EXPECT_EQ(v[1], 2.0f);
	EXPECT_EQ(v[2], 0.25f);
	EXPECT_EQ(v[3], 0.75f);
	EXPECT_EQ(bitsOf(v[4]), char2RGBA8(200, 200, 200, 255));
}

//------------------------------------------------------------------------------------------------------------
// 3D: x, y, z, u, v, nx, ny, nz, colour

TEST(VecVertexData3D, TheSettersFillTheirSlots)
{
	VecVertexData3D v;
	v.setPos(1.0f, 2.0f, 3.0f);
	v.setTex(0.25f, 0.75f);
	v.setNorm(0.0f, 0.6f, 0.8f);
	v.setColor(orange);
	const float expected[] = {1.0f, 2.0f, 3.0f, 0.25f, 0.75f, 0.0f, 0.6f, 0.8f};
	for (uint i = 0; i < 8; ++i)
		EXPECT_EQ(v[i], expected[i])													<< "slot " << i;
	EXPECT_EQ(bitsOf(v[8]), orange);

	v.setPos(Vec<3, float>(Vec3D(4.0, 5.0, 6.0)));
	v.setTex(Vec3D(0.5, 0.125, 9.0));
	v.setNorm(Vec3D(1.0, 0.0, 0.0));
	v.setColor(1, 2, 3, 4);
	const float expected2[] = {4.0f, 5.0f, 6.0f, 0.5f, 0.125f, 1.0f, 0.0f, 0.0f};
	for (uint i = 0; i < 8; ++i)
		EXPECT_EQ(v[i], expected2[i])													<< "slot " << i;
	EXPECT_EQ(bitsOf(v[8]), char2RGBA8(1, 2, 3, 4));

	v.setTex(aiVector3D(0.375f, 0.625f, 9.0f));
	v.setNorm(aiVector3D(0.0f, 0.0f, 1.0f));
	EXPECT_EQ(v[3], 0.375f);
	EXPECT_EQ(v[4], 0.625f);
	EXPECT_EQ(v[7], 1.0f);
}

TEST(VecVertexData3D, DumpPrintsTheSlotsByMeaning)
{
	VecVertexData3D v;
	v.setPos(1.0f, 2.0f, 3.0f);
	v.setTex(0.5f, 0.25f);
	v.setNorm(0.0f, 0.0f, 1.0f);
	v.setColor(char2RGBA8(1, 2, 3, 4));
	testing::internal::CaptureStdout();
	v.dump();
	std::fflush(stdout);
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
			  "Pos:\tx: 1.000000E+00, y: 2.000000E+00, z: 3.000000E+00\n"
			  "Tex:\tu: 5.000000E-01, v: 2.500000E-01\n"
			  "Norm:\tnx: 0.000000E+00, ny: 0.000000E+00, nz: 1.000000E+00\n"
			  "Color:\t04030201\n");
}

//------------------------------------------------------------------------------------------------------------
// 4D: x, y, z, w, u, v, colour

TEST(VecVertexData4D, TheSettersFillTheirSlots)
{
	VecVertexData4D v;
	v.setPos(1.0f, 2.0f, 3.0f, 4.0f);
	v.setTex(0.25f, 0.75f);
	v.setColor(orange);
	const float expected[] = {1.0f, 2.0f, 3.0f, 4.0f, 0.25f, 0.75f};
	for (uint i = 0; i < 6; ++i)
		EXPECT_EQ(v[i], expected[i])													<< "slot " << i;
	EXPECT_EQ(bitsOf(v[6]), orange);

	v.setPos(Vec<4, float>(Vec4D(5.0, 6.0, 7.0, 8.0)));
	v.setTex(aiVector3D(0.5f, 0.125f, 9.0f));
	v.setColor(1, 2, 3, 4);
	const float expected2[] = {5.0f, 6.0f, 7.0f, 8.0f, 0.5f, 0.125f};
	for (uint i = 0; i < 6; ++i)
		EXPECT_EQ(v[i], expected2[i])													<< "slot " << i;
	EXPECT_EQ(bitsOf(v[6]), char2RGBA8(1, 2, 3, 4));
}

TEST(VecVertexData4D, TheTexCoordsOfAVectorGoWhereTheOthersDo)
{
	// VV2: setTex(const Vec3D &) wrote slots 3 and 4, over w and u
	VecVertexData4D v;
	v.setPos(1.0f, 2.0f, 3.0f, 4.0f);
	v.setTex(Vec3D(0.5, 0.125, 9.0));
	EXPECT_EQ(v[3], 4.0f)																<< "w untouched";
	EXPECT_EQ(v[4], 0.5f);
	EXPECT_EQ(v[5], 0.125f);
}

//------------------------------------------------------------------------------------------------------------
// 5D: x, y, z, w, q, u, v, colour

TEST(VecVertexData5D, TheSettersFillTheirSlots)
{
	VecVertexData5D v;
	v.setPos(1.0f, 2.0f, 3.0f, 4.0f, 5.0f);
	v.setTex(0.25f, 0.75f);
	v.setColor(orange);
	const float expected[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 0.25f, 0.75f};
	for (uint i = 0; i < 7; ++i)
		EXPECT_EQ(v[i], expected[i])													<< "slot " << i;
	EXPECT_EQ(bitsOf(v[7]), orange);

	Vec<5, float> pos;
	for (uint i = 0; i < 5; ++i)
		pos(i) = static_cast<float>(i) - 2.0f;
	v.setPos(pos);
	v.setColor(1, 2, 3, 4);
	for (uint i = 0; i < 5; ++i)
		EXPECT_EQ(v[i], static_cast<float>(i) - 2.0f)										<< "slot " << i;
	EXPECT_EQ(v[5], 0.25f)																<< "the texture coordinates untouched";
	EXPECT_EQ(bitsOf(v[7]), char2RGBA8(1, 2, 3, 4));
}

//------------------------------------------------------------------------------------------------------------
// copies

TEST(VecVertexData, ACopyHasEverySlot)
{
	VecVertexData3D v;
	v.setPos(1.0f, 2.0f, 3.0f);
	v.setTex(0.25f, 0.75f);
	v.setNorm(0.0f, 0.6f, 0.8f);
	v.setColor(orange);

	const VecVertexData3D copy(v);
	VecVertexData3D assigned;
	assigned = v;
	for (uint i = 0; i < 9; ++i)
	{
		EXPECT_EQ(bitsOf(copy[i]), bitsOf(v[i]))										<< "slot " << i;
		EXPECT_EQ(bitsOf(assigned[i]), bitsOf(v[i]))									<< "slot " << i;
	}

	const VecVertexData2D v2(1.0f, 2.0f, 0.25f, 0.75f);
	VecVertexData2D a2;
	a2 = v2;
	for (uint i = 0; i < 5; ++i)
		EXPECT_EQ(bitsOf(a2[i]), bitsOf(v2[i]))											<< "2D slot " << i;

	VecVertexData4D v4;
	v4.setPos(1.0f, 2.0f, 3.0f, 4.0f);
	const VecVertexData4D c4(v4);
	for (uint i = 0; i < 7; ++i)
		EXPECT_EQ(bitsOf(c4[i]), bitsOf(v4[i]))											<< "4D slot " << i;
}

// the contract: plain vertices — no vtable pointer, trivially copyable, their floats and nothing else, so that
// an array of a dimension's type copies into one of the base type hcDFragmentND keeps
static_assert(std::is_trivially_copyable_v<VecVertexData2D> && std::is_trivially_copyable_v<VecVertexData3D>
			  && std::is_trivially_copyable_v<VecVertexData4D>);
static_assert(!std::is_polymorphic_v<VecVertexData<3, 9>> && !std::is_polymorphic_v<VecVertexData3D>);
static_assert(sizeof(VecVertexData2D) == 5 * sizeof(float) && sizeof(VecVertexData2D) == sizeof(VecVertexData<2, 5>));
static_assert(sizeof(VecVertexData3D) == 9 * sizeof(float) && sizeof(VecVertexData3D) == sizeof(VecVertexData<3, 9>));
static_assert(sizeof(VecVertexData4D) == 7 * sizeof(float) && sizeof(VecVertexData4D) == sizeof(VecVertexData<4, 7>));
static_assert(std::is_trivially_copyable_v<VecVertexData5D> && !std::is_polymorphic_v<VecVertexData5D>);
static_assert(sizeof(VecVertexData5D) == 8 * sizeof(float) && sizeof(VecVertexData5D) == sizeof(VecVertexData<5, 8>));
