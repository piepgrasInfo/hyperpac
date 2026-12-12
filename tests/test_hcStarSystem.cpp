// Tests for engine/hcStarSystem — so far its keys: P plays or pauses the animation, Insert and Delete speed it
// up and slow it down (Shift more, Caps Lock less), seen through the animation clock control() advances. And
// the keys src/interpMagField binds on top of them, where its data is present.
//
// A star system is a 3D scene and makes GL objects: the tests run in a context without a display
// (tests/support/headlessGL.h). Shift and Caps Lock are polled: this binary defines glfwGetKey(), which takes
// the place of libglfw's for every call in it — the seam tests/test_drawfunc.cpp uses.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcStarSystem.h"
#include "src/interpMagField.h"
#include "engine/spice.h"

#include <cmath>
#include <filesystem>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unistd.h>

namespace {

std::set<int> keysDown;			// what the fake keyboard reports as held

}	// namespace

// the seam: this replaces libglfw's for this binary
int glfwGetKey(GLFWwindow * /*window*/, int key)
{
	return keysDown.count(key) ? GLFW_PRESS : GLFW_RELEASE;
}

namespace {

InputEvent press(int key)
{
	return InputEvent{.kind = InputEvent::Kind::key, .code = key, .action = GLFW_PRESS, .window = HeadlessGL::window()};
}

class hcStarSystem_ : public HeadlessGL
{
protected:

	std::filesystem::path dir = std::filesystem::temp_directory_path()
								/ ("hyperpac_test_starSystem_" + std::to_string(getpid()));

	void TearDown() override
	{
		keysDown.clear();
		std::filesystem::remove_all(dir);
	}

	// how far one second of control() moves the system's date, in seconds
	static double oneSecond(hcStarSystem &system)
	{
		const hcDate before = system.date;
		system.control(HeadlessGL::window(), hcDate::facSec, 0.0, 0.0, false);		// false: the camera stays
		return static_cast<double>(system.date - before) / static_cast<double>(hcDate::facSec);
	}
};

}	// namespace

TEST_F(hcStarSystem_, PPlaysAndPausesTheAnimation)
{
	hcStarSystem system(dir.c_str());

	EXPECT_DOUBLE_EQ(oneSecond(system), 0.0)							<< "paused at the start";
	EXPECT_TRUE(system.handle(press(GLFW_KEY_P)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 3E4)							<< "the default speed: 30000 seconds a second";
	EXPECT_TRUE(system.handle(press(GLFW_KEY_P)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 0.0);
}

TEST_F(hcStarSystem_, InsertAndDeleteChangeTheSpeed)
{
	hcStarSystem system(dir.c_str());
	ASSERT_TRUE(system.handle(press(GLFW_KEY_P)));

	EXPECT_TRUE(system.handle(press(GLFW_KEY_INSERT)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 3E4 + 1E5);

	keysDown = {GLFW_KEY_LEFT_SHIFT};
	EXPECT_TRUE(system.handle(press(GLFW_KEY_INSERT)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 3E4 + 1E5 + 1E6)				<< "with Shift: ten times the step";

	keysDown = {GLFW_KEY_CAPS_LOCK};
	EXPECT_TRUE(system.handle(press(GLFW_KEY_DELETE)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 3E4 + 1E5 + 1E6 - 1E4)			<< "with Caps Lock held: a tenth";

	keysDown = {};
	EXPECT_TRUE(system.handle(press(GLFW_KEY_DELETE)));
	EXPECT_DOUBLE_EQ(oneSecond(system), 3E4 + 1E6 - 1E4);
}

TEST_F(hcStarSystem_, OtherKeysAndRepeatsAreNotTaken)
{
	hcStarSystem system(dir.c_str());

	EXPECT_FALSE(system.handle(press(GLFW_KEY_O)));
	InputEvent held = press(GLFW_KEY_P);
	held.action = GLFW_REPEAT;
	EXPECT_FALSE(system.handle(held))									<< "a held P toggles once";
	EXPECT_DOUBLE_EQ(oneSecond(system), 0.0);
}

// the solar system with its magnetic field, as the program shows it: the data lives in ../data (not in git).
// Slow — about 20 seconds: the constructor loads Ulysses' trajectory, 86546 positions.
TEST_F(hcStarSystem_, TheInterplanetaryFieldBindsItsKeysNextToTheSystems)
{
	if (!std::filesystem::exists("../data/PFSS") || !std::filesystem::exists("../data/starSystem0"))
		GTEST_SKIP() << "no ../data/PFSS or ../data/starSystem0";

	// static, as the program's (starSystemApp::exemplar()); made anywhere since IM1 (test_interpMagField)
	static InterplanetaryMagField field("../data/PFSS/", "../data/starSystem0", HeadlessGL::window());

	for (int key : {GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_F5, GLFW_KEY_F6, GLFW_KEY_F8, GLFW_KEY_F9, GLFW_KEY_F10,
					GLFW_KEY_F11, GLFW_KEY_F12, GLFW_KEY_I, GLFW_KEY_G, GLFW_KEY_X, GLFW_KEY_Y, GLFW_KEY_T, GLFW_KEY_C,
					GLFW_KEY_U, GLFW_KEY_V, GLFW_KEY_PAGE_UP, GLFW_KEY_PAGE_DOWN, GLFW_KEY_P, GLFW_KEY_INSERT,
					GLFW_KEY_DELETE, GLFW_KEY_HOME})
	{
		SCOPED_TRACE(key);
		EXPECT_TRUE(field.keyBindings().binds(key, GLFW_PRESS, 0));
		EXPECT_TRUE(field.keyBindings().binds(key, GLFW_PRESS, GLFW_MOD_SHIFT))	<< "whatever modifiers are held";
		EXPECT_FALSE(field.keyBindings().binds(key, GLFW_RELEASE))				<< "they act on the press";
	}
	EXPECT_EQ(field.keyBindings().list().size(), 23u)								<< "no more than these";

	// the toggles, pressed twice; X starts a computation, Y ends the program, and the rest need solutions or spacecraft
	const bool overlay = field.overlay.visible;
	EXPECT_TRUE(field.handle(press(GLFW_KEY_F2)));
	EXPECT_NE(field.overlay.visible, overlay);
	EXPECT_TRUE(field.handle(press(GLFW_KEY_F2)));
	EXPECT_EQ(field.overlay.visible, overlay);

	EXPECT_TRUE(field.handle(press(GLFW_KEY_F3)));
	EXPECT_TRUE(field.flaresVisible);
	EXPECT_TRUE(field.handle(press(GLFW_KEY_T)));
	EXPECT_TRUE(field.pinCamToEarth);

	for (unsigned expected : {1u, 2u, 3u, 0u})
	{
		EXPECT_TRUE(field.handle(press(GLFW_KEY_F6)));
		EXPECT_EQ(field.euvID, expected)								<< "F6 cycles through four EUV images";
	}

	EXPECT_TRUE(field.handle(press(GLFW_KEY_P)))						<< "the star system's keys still work";
	EXPECT_FALSE(field.handle(press(GLFW_KEY_F7)))						<< "F7 did nothing and is no longer bound";
}

//------------------------------------------------------------------------------------------------------------
// the system and its bodies

namespace {

hcOrbit earthOrbit()
{
	return hcOrbit(1.00000261 * AU, 0.01671123, -0.00001531 * deg2rad, 100.46457166 * deg2rad, 102.93768193 * deg2rad, 0,
				   0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981 * deg2rad, 0.32327364 * deg2rad, 0, 0);
}

Vec3D translation(const Matrix4x4 &m) { return Vec3D(m(0, 3), m(1, 3), m(2, 3)); }

bool solarData() { return std::filesystem::exists("../data/starSystem0/textures/sun.jpg"); }

}	// namespace

TEST_F(hcStarSystem_, ANewSystemStartsAtJ2000TheCameraOnTheSun)
{
	hcStarSystem system(dir.c_str());
	EXPECT_TRUE(std::filesystem::is_directory(dir))										<< "its path made";
	EXPECT_EQ(system.path, dir.string());
	EXPECT_EQ(system.date, hcDate(2000, 0, 0, 12, 0, 0))								<< "J2000, TT";
	EXPECT_EQ(system.ssObjects.numOccupiedSlots, 0u);
	const Vec3D cameraPos = system.camera.pos;
	EXPECT_NEAR(cameraPos[2], 300.0, 1e-9);
	EXPECT_NEAR(cameraPos[0], 0.0, 1e-9);
}

TEST_F(hcStarSystem_, AnAppendedBodyIsInBothSetsAndRemovedFromBoth)
{
	hcStarSystem system(dir.c_str());
	auto *earth = new hcPlanet(earthOrbit(), 5.97e24, 6.371e6, hcObliquity(), "Earth");	// the system's from then on
	const int slot = system.appendObject(*earth);
	ASSERT_GE(slot, 0);
	EXPECT_EQ(&system.ssObjects[static_cast<uint>(slot)], earth);
	EXPECT_TRUE(system.isOccupied(static_cast<uint>(slot)));

	auto *mars = new hcPlanet(earthOrbit(), 6.4e23, 3.4e6, hcObliquity(), "Mars");
	ASSERT_GE(system.appendObject(*mars), 0);
	EXPECT_THROW((void)system.removeElement(static_cast<hcDObjectND<3, 9> &>(*mars)), std::runtime_error)
																						<< "only as a body";
	EXPECT_GE(system.removeElement(*earth), 0);
	EXPECT_EQ(system.ssObjects.numOccupiedSlots, 1u);
	EXPECT_FALSE(system.isOccupied(static_cast<uint>(slot)));
	EXPECT_THROW(system.draw(0u), std::runtime_error)									<< "drawn with the time only";
}

TEST_F(hcStarSystem_, UpdatePlacesEveryBodyAtTheSystemsDate)
{
	hcStarSystem system(dir.c_str());
	auto *earth = new hcPlanet(earthOrbit(), 5.97e24, 6.371e6, hcObliquity(), "Earth");
	ASSERT_GE(system.appendObject(*earth), 0);
	system.date = hcDate(2010, 5, 1, 0, 0, 0);
	system.update();
	Vec3D place = earth->getPos(system.date);
	place *= drawScale;
	EXPECT_TRUE(std::fabs(translation(earth->compoundFragments[hcSSobject::modelSlot].object->TFmodel)[0] - place[0])
				<= 1e-6 * place.length());
}

TEST_F(hcStarSystem_, TheSolarSystemHasTheSunAndNinePlanetsTextured)
{
	if(!solarData())
		GTEST_SKIP() << "no ../data/starSystem0/textures";
	hcSolarSystem solar("../data/starSystem0");
	EXPECT_EQ(solar.ssObjects.numOccupiedSlots, 10u);
	const hcPlanet *bodies[] = {solar.sun, solar.mercury, solar.venus, solar.earth, solar.mars, solar.jupiter,
								solar.saturn, solar.uranus, solar.neptune, solar.pluto};
	const char *names[] = {"Sun", "Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"};
	for(uint i=0; i<10; ++i)
	{
		SCOPED_TRACE(names[i]);
		ASSERT_NE(bodies[i], nullptr);
		EXPECT_EQ(bodies[i]->name, names[i]);
		EXPECT_GT(bodies[i]->compoundFragments[hcSSobject::modelSlot].object->elementAt(0).texturePointer, 0u)
																						<< "its map, beside the plain colour";
	}
	EXPECT_NEAR(solar.earth->getPos(hcDate(2000, 0, 0, 12, 0, 0)).length(), 0.98333 * AU, 0.0001 * AU);
	EXPECT_FALSE(solar.sun->compoundFragments.isSlotOccupied(hcSSobject::orbitSlot))		<< "the Sun has no orbit";
}

TEST_F(hcStarSystem_, EachPlanetTurnsAsSPICEsIAUFrame)
{
	// SS1: Venus and Uranus by their south poles, Pluto's pole 3 degrees off, every W at J2000 0, the periods rounded.
	// SPICE adds small nutation terms the planets leave out: Jupiter's, Mercury's libration, Neptune's drift since J2000
	if(!solarData() || !std::filesystem::exists("../data/kernels/pck00010.tpc"))
		GTEST_SKIP() << "no textures or no SPICE kernels";
	Spicer::initialize();
	hcSolarSystem solar("../data/starSystem0");
	const hcDate date = hcDate(2000, 0, 0, 12, 0, 0) + int128(10) * 86400 * hcDate::facSec;	// the poles' drift negligible
	const double et = static_cast<double>(date.absoluteTime / hcDate::facSec);				// TDB, as TT to 2 ms
	const struct { const hcPlanet *planet; const char *frame; double tolerance; } planets[] = {
		{solar.mercury, "IAU_MERCURY", 2e-2},															// its libration, 0.01, left out {solar.venus, "IAU_VENUS", 1e-3}, {solar.earth, "IAU_EARTH", 1e-3},
		{solar.mars, "IAU_MARS", 1e-3}, {solar.jupiter, "IAU_JUPITER", 2e-3}, {solar.saturn, "IAU_SATURN", 1e-3},
		{solar.uranus, "IAU_URANUS", 1e-3}, {solar.neptune, "IAU_NEPTUNE", 1e-2}, {solar.pluto, "IAU_PLUTO", 1e-3}};
	for(const auto &body : planets)
	{
		SCOPED_TRACE(body.frame);
		SpiceDouble m[3][3];
		pxform_c(body.frame, "ECLIPJ2000", et, m);
		const Matrix4x4 orientation = body.planet->getOrientation(date);
		double cosine = -0.5, sine2 = 0.0;
		double r[3][3] = {};
		for(uint i=0; i<3; ++i)
			for(uint j=0; j<3; ++j)
				for(uint k=0; k<3; ++k)
					r[i][j] += orientation(k, i) * m[k][j];
		cosine += 0.5 * (r[0][0] + r[1][1] + r[2][2]);
		sine2 = std::hypot(r[2][1] - r[1][2], r[0][2] - r[2][0], r[1][0] - r[0][1]) / 2;
		EXPECT_LT(std::atan2(sine2, cosine) * rad2deg, body.tolerance)						<< "degrees from SPICE's";
	}
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

// SS3: the default constructors and the copies printed and called exit(1); hcStarSystem's assignment copied nothing
static_assert(!std::is_default_constructible_v<hcStarSystem> && !std::is_default_constructible_v<hcSolarSystem>);
static_assert(!std::is_copy_constructible_v<hcStarSystem> && !std::is_copy_assignable_v<hcStarSystem>);
static_assert(!std::is_copy_constructible_v<hcSolarSystem> && !std::is_copy_assignable_v<hcSolarSystem>);
static_assert(!std::is_convertible_v<std::string, hcStarSystem>,			"a path is not a system: explicit");

TEST_F(hcStarSystem_, APathThatCannotBeMadeIsReported)
{
	testing::internal::CaptureStderr();
	hcStarSystem system("/proc/hyperpac_cannot_be_made");
	EXPECT_NE(testing::internal::GetCapturedStderr().find("could not be created"), std::string::npos);
	EXPECT_EQ(system.ssObjects.numOccupiedSlots, 0u)									<< "an empty system all the same";
}

TEST_F(hcStarSystem_, ThePlanetsAreTheSystemsBodies)
{
	// SS2: the pointers were looked up by the scene's slots; they are the bodies the system owns
	if(!solarData())
		GTEST_SKIP() << "no ../data/starSystem0/textures";
	hcSolarSystem solar("../data/starSystem0");
	for(const hcPlanet *planet : {solar.sun, solar.earth, solar.pluto})
	{
		bool held = false;
		for(uint i=0; i<=solar.ssObjects.lastOccSlot; ++i)
			held = held || (solar.ssObjects.isSlotOccupied(i) && &solar.ssObjects[i] == planet);
		EXPECT_TRUE(held)																<< planet->name;
	}
}
