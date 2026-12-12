// Characterization tests for engine/hcLightSource — the directional light every lit scene points at: its
// position, colour and the camera its shadow map is rendered from. Written before the refactoring, against the
// code as it was (refactor/units/engine/hcLightSource/plan.md). Where that behaviour was a bug, the test
// describes the correct behaviour and names the bug's id (LS1, LS2; the plan and refactor/BUGS.md): both
// fixed. No GL: the shadow camera is matrix arithmetic.

#include <gtest/gtest.h>

#include "engine/hcLightSource.h"

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <new>
#include <type_traits>

// the contract: a light is a value — copied whole, by the compiler (LS1)
static_assert(std::is_trivially_copyable_v<hcDirectionalLS>);
static_assert(std::is_trivially_copyable_v<hcLS>);

namespace {

constexpr double tolerance = 1e-6;

void expectVec(const Vec3D &v, double x, double y, double z, const char *what)
{
	EXPECT_NEAR(v[0], x, tolerance) << what;
	EXPECT_NEAR(v[1], y, tolerance) << what;
	EXPECT_NEAR(v[2], z, tolerance) << what;
}

}	// namespace

TEST(hcLS, SetPosPlacesTheLight)
{
	hcLS light;
	light.setPos(1.0f, -2.0f, 3.5f);
	expectVec(light.pos, 1, -2, 3.5, "pos");
}

TEST(hcDirectionalLS, ADefaultLightIsBlackAtTheOrigin)
{
	const hcDirectionalLS light;
	expectVec(light.pos, 0, 0, 0, "pos");
	expectVec(light.color, 0, 0, 0, "color");
	const hcPerspectiveProjection3D &shadow = light.shadowCam.projection;
	EXPECT_NEAR(shadow.near, 0.1f, 1e-7f)						<< "the shadow camera's frustum";
	EXPECT_NEAR(shadow.far, 50.0f, 1e-5f);
	EXPECT_NEAR(shadow.left, -0.1f, 1e-7f);
	EXPECT_NEAR(shadow.top, 0.1f, 1e-7f);
	EXPECT_NEAR(shadow.fov, M_PI / 2, 1e-6)					<< "90 degrees";
}

TEST(hcDirectionalLS, SetPosMovesTheLightAndItsShadowCamera)
{
	hcDirectionalLS light;
	light.setPos(Vec3D(3.5, 2.9, 7.0));
	expectVec(light.pos, 3.5, 2.9, 7.0, "pos");
	expectVec(Vec3D(light.shadowCam.pos[0], light.shadowCam.pos[1], light.shadowCam.pos[2]), 3.5, 2.9, 7.0, "shadow camera");
}

TEST(hcDirectionalLS, TheShadowCameraLooksWhereItIsTurned)
{
	// as the applications do: place the light, then turn its shadow camera to the origin
	hcDirectionalLS light;
	light.setPos(Vec3D(3.5, 2.9, 7.0));
	light.shadowCam.lookat(Vec3D(0.0, 0.0, 0.0));
	const MatrixNxN<4, float> &view = light.shadowCam;
	const double distance = std::sqrt(3.5 * 3.5 + 2.9 * 2.9 + 7.0 * 7.0);
	EXPECT_NEAR(view(0, 3), 0.0, 1e-5)							<< "the origin straight ahead";
	EXPECT_NEAR(view(1, 3), 0.0, 1e-5);
	EXPECT_NEAR(view(2, 3), -distance, 1e-5);
}

TEST(hcDirectionalLS, SetColorSetsTheColour)
{
	hcDirectionalLS light;
	light.setColor(0.5f, 0.25f, 0.005f);
	expectVec(light.color, 0.5, 0.25, 0.005, "color");
}

TEST(hcDirectionalLS, ANewLightsIntensitiesAreZero)
{
	// LS2: ambientIntensity and diffuseIntensity were never initialised
	// built in memory filled with 0xFF: an uninitialised float reads as NaN, not as a lucky 0
	alignas(hcDirectionalLS) unsigned char memory[sizeof(hcDirectionalLS)];
	std::memset(memory, 0xFF, sizeof memory);
	const hcDirectionalLS *light = new (memory) hcDirectionalLS;
	EXPECT_EQ(light->ambientIntensity, 0.0f);
	EXPECT_EQ(light->diffuseIntensity, 0.0f);
	light->~hcDirectionalLS();
}

TEST(hcDirectionalLS, ACopyIsTheSameLight)
{
	// LS1: the copy constructor and the assignment printed "not implemented" and copied nothing
	hcDirectionalLS light;
	light.setPos(Vec3D(3.5, 2.9, 7.0));
	light.setColor(0.5f, 0.5f, 0.5f);
	light.ambientIntensity = 0.2f;
	light.diffuseIntensity = 0.8f;
	light.shadowCam.lookat(Vec3D(0.0, 0.0, 0.0));

	const hcDirectionalLS copy(light);
	hcDirectionalLS assigned;
	assigned = light;
	for (const hcDirectionalLS *l : std::initializer_list<const hcDirectionalLS *>{&copy, &assigned})
	{
		expectVec(l->pos, 3.5, 2.9, 7.0, "pos");
		expectVec(l->color, 0.5, 0.5, 0.5, "color");
		EXPECT_EQ(l->ambientIntensity, 0.2f);
		EXPECT_EQ(l->diffuseIntensity, 0.8f);
		for (uint i = 0; i < 16; ++i)
			EXPECT_EQ(l->shadowCam.content[i], light.shadowCam.content[i]);
	}
}
