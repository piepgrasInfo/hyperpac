// Characterization tests for engine/hcSSObjects — the star system's bodies: hcSSobject, a compound object placed and
// turned every frame, and hcPlanet, a body on an hcOrbit turning about an hcObliquity (the Sun to Pluto; the base of
// HelioMagfield and DEUVdata, while hcDSpacecraft derives from hcSSobject). Written before the refactoring, against
// the code as it was (refactor/units/engine/hcSSObjects/plan.md). Where that behaviour was a bug, the test describes
// the correct behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own fix.
//
// The parts are slots of the compound: 0 the model, 1 the orbit line, 2 the coordinate system, 3 a Parker spiral.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcSSObjects.h"
#include "engine/hcConstants.h"
#include "engine/hcImage.h"

#include <cmath>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

#include <unistd.h>

namespace fs = std::filesystem;

namespace {

class hcSSObjects_ : public HeadlessGL {};

constexpr int128 day = 86400 * hcDate::facSec;

// the Earth's elements and rates, JPL 1800-2050, as hcStarSystem has them
hcOrbit earthOrbit()
{
	return hcOrbit(1.00000261 * AU, 0.01671123, -0.00001531 * deg2rad, 100.46457166 * deg2rad, 102.93768193 * deg2rad, 0,
				   0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981 * deg2rad, 0.32327364 * deg2rad, 0, 0);
}

const hcObliquity marsAxis(25.19 * deg2rad, 317.68 * deg2rad, 52.89 * deg2rad, 0.0, 24.62);

hcPlanet makeEarth() { return hcPlanet(earthOrbit(), 5.97e24, 6.371e6, marsAxis, "Earth"); }

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double tolerance)
{
	for(uint i=0; i<3; ++i)
		if(!(std::fabs(a[i] - b[i]) <= tolerance))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i]
												 << " (tolerance " << tolerance << ")";
	return ::testing::AssertionSuccess();
}

::testing::AssertionResult sameMatrix(const Matrix4x4 &a, const Matrix4x4 &b, double tolerance)
{
	for(uint i=0; i<4; ++i)
		for(uint j=0; j<4; ++j)
			if(!(std::fabs(a(i, j) - b(i, j)) <= tolerance))
				return ::testing::AssertionFailure() << "(" << i << ", " << j << "): " << a(i, j) << " vs " << b(i, j);
	return ::testing::AssertionSuccess();
}

bool occupied(hcSSobject &object, uint slot) { return object.compoundFragments.isSlotOccupied(slot); }

hcDObject3D &part(hcSSobject &object, uint slot) { return *object.compoundFragments[slot].object; }

Vec3D vertex(hcDObject3D &object, uint fragment, uint i)
{
	const hcDFragmentND<3, 9> &strip = object.elementAt(fragment);
	return Vec3D(strip.vbo_frag_data[i][0], strip.vbo_frag_data[i][1], strip.vbo_frag_data[i][2]);
}

Vec3D translation(const Matrix4x4 &m) { return Vec3D(m(0, 3), m(1, 3), m(2, 3)); }

std::string printedBy(const std::function<void()> &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

std::string reportedBy(const std::function<void()> &report)
{
	testing::internal::CaptureStderr();
	report();
	return testing::internal::GetCapturedStderr();
}

// a body whose position is not known: as a spacecraft outside its trajectory
class Lost : public hcSSobject{
public:
	Lost() : hcSSobject(hcOrbit(), 1.0, 1.0, "lost") {}
	Vec3D getPos(const hcDate &) const override { return Vec3D(INFINITY, INFINITY, INFINITY); }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// hcSSobject: making it

TEST_F(hcSSObjects_, ADefaultObjectHasOnlyItsCoordinateSystem)
{
	hcSSobject object;
	EXPECT_FALSE(occupied(object, 0));
	EXPECT_FALSE(occupied(object, 1));
	ASSERT_TRUE(occupied(object, 2))																<< "x, y, z arrows";
	EXPECT_EQ(part(object, 2).lastOccSlot(), 2u)														<< "three of them";
	EXPECT_EQ(std::string(object.name), "");
	EXPECT_EQ(object.mass, 0.0);
	EXPECT_EQ(object.radius, 0.0);
	EXPECT_TRUE(near(object.getPos(hcDate(2010, 0, 0, 0, 0, 0)), Vec3D(0.0, 0.0, 0.0), 0.0));
}

TEST_F(hcSSObjects_, TheBaseHasNoOrientationOfItsOwn)
{
	hcSSobject object;
	Matrix4x4 orientation, identity;
	identity.loadIdentity();
	const std::string reported = reportedBy([&]{ orientation = object.getOrientation(hcDate(2010, 0, 0, 0, 0, 0)); });
	EXPECT_TRUE(sameMatrix(orientation, identity, 0.0));
	EXPECT_NE(reported.find("no orientation of its own"), std::string::npos);
}

TEST_F(hcSSObjects_, AnObjectFromItsOrbitHasNoPartsYet)
{
	const hcOrbit orbit = earthOrbit();
	hcSSobject object(orbit, 2.0, 3.0, "probe");
	for(uint slot=0; slot<4; ++slot)
		EXPECT_FALSE(occupied(object, slot))														<< "slot " << slot;
	EXPECT_EQ(std::string(object.name), "probe");
	EXPECT_EQ(object.mass, 2.0);
	EXPECT_EQ(object.radius, 3.0);
	EXPECT_EQ(object.getOrbit().sma0, orbit.sma0);
}

TEST_F(hcSSObjects_, TheSettersSetAndTheOrbitIsHeld)
{
	hcSSobject object;
	object.setName("Ceres");
	object.setMass(9.4e20);
	object.setRadius(4.7e5);
	object.setOrbit(earthOrbit());
	EXPECT_EQ(std::string(object.name), "Ceres");
	EXPECT_EQ(object.mass, 9.4e20);
	EXPECT_EQ(object.radius, 4.7e5);
	object.getOrbit().sma0 = 2.77 * AU;
	EXPECT_EQ(object.orbit.sma0, 2.77 * AU)															<< "a reference to its own";
}

TEST_F(hcSSObjects_, ALongNameIsKeptWhole)
{
	// SO2: the name was a char[1000] written with sprintf - 1000 characters or more overflowed it
	const std::string longName(1500, 'x');
	hcSSobject object(hcOrbit(), 1.0, 1.0, longName.c_str());
	EXPECT_EQ(std::string(object.name), longName);
}

//------------------------------------------------------------------------------------------------------------
// hcPlanet: making it

TEST_F(hcSSObjects_, APlanetHasItsModelItsOrbitAndAHiddenCoordinateSystem)
{
	hcPlanet earth = makeEarth();
	ASSERT_TRUE(occupied(earth, 0))																<< "a sphere";
	ASSERT_TRUE(occupied(earth, 1))																<< "the orbit";
	ASSERT_TRUE(occupied(earth, 2))																<< "the axes";
	EXPECT_FALSE(occupied(earth, 3));
	EXPECT_FALSE(earth.compoundFragments[2].isVisible());
	EXPECT_TRUE(earth.compoundFragments[0].isVisible());
	EXPECT_EQ(earth.rotAxis.rotperiod, marsAxis.rotperiod);
	EXPECT_EQ(earth.rotAxis.rasc, marsAxis.rasc);
}

TEST_F(hcSSObjects_, ThePlanetsOrbitIsDrawnOverOnePeriodFromJ2000)
{
	hcPlanet earth = makeEarth();
	const hcOrbit orbit = earthOrbit();
	hcDObject3D &line = part(earth, 1);
	ASSERT_EQ(line.elementAt(0).numVertices, 101u)												<< "100 places and the first again";
	const hcDate start(2000, 0, 0, 0, 0, 0);														// midnight, TT
	const int128 step = orbit.getOrbitalPeriod() / 100;
	for(const uint k : {0u, 25u, 99u})
	{
		Vec3D expected = orbit.evaluateAt(start.absoluteTime + step * k);
		expected *= drawScale;
		EXPECT_TRUE(near(vertex(line, 0, k), expected, 1e-5 * expected.length()))					<< "place " << k;
	}
	EXPECT_TRUE(near(vertex(line, 0, 100), vertex(line, 0, 0), 0.0))								<< "closed";
}

TEST_F(hcSSObjects_, ThePlanetIsWhereItsOrbitSaysAndTurnsAsItsAxis)
{
	hcPlanet earth = makeEarth();
	const hcDate date(2010, 5, 1, 0, 0, 0);
	EXPECT_TRUE(near(earth.getPos(date), earthOrbit().evaluateAt(date), 0.0));
	EXPECT_TRUE(sameMatrix(earth.getOrientation(date), marsAxis.getOrientation(date), 0.0));
}

TEST_F(hcSSObjects_, ABodyWithoutMotionHasNoOrbitLine)
{
	// SO5: an orbit line was drawn for it as for a moving body - OR3's infinite period, then 101 places at the origin;
	// the line is hcOrbit's createDrawableOrbit, none without motion
	hcPlanet sun(hcOrbit(), 1.989e30, r_sol, hcObliquity(), "Sun");
	EXPECT_FALSE(occupied(sun, 1));
	EXPECT_TRUE(occupied(sun, 0));
	EXPECT_TRUE(occupied(sun, 2));
}

//------------------------------------------------------------------------------------------------------------
// copies

TEST_F(hcSSObjects_, ACopiedObjectHasTheSameFieldsAndParts)
{
	hcSSobject original(earthOrbit(), 2.0, 3.0, "probe");
	original.appendCoordinateSystem();
	const hcSSobject copy(original);
	EXPECT_EQ(std::string(copy.name), "probe");
	EXPECT_EQ(copy.mass, 2.0);
	EXPECT_EQ(copy.radius, 3.0);
	EXPECT_TRUE(copy.compoundFragments.isSlotOccupied(2));

	hcSSobject assigned;
	assigned = original;
	EXPECT_EQ(std::string(assigned.name), "probe");
	EXPECT_EQ(assigned.orbit.sma0, original.orbit.sma0);
}

TEST_F(hcSSObjects_, AnAssignedPlanetTurnsAsTheOriginal)
{
	hcPlanet earth = makeEarth();
	hcPlanet assigned;
	assigned = earth;
	EXPECT_EQ(assigned.rotAxis.rotperiod, marsAxis.rotperiod);
	EXPECT_EQ(assigned.rotAxis.decl, marsAxis.decl);
	EXPECT_TRUE(occupied(assigned, 0));
}

TEST_F(hcSSObjects_, ACopiedPlanetTurnsAsTheOriginal)
{
	// SO1: the copy constructor copied the hcSSobject part only: the copy turned about the default axis, once an hour
	hcPlanet earth = makeEarth();
	const hcPlanet copy(earth);
	EXPECT_EQ(copy.rotAxis.rotperiod, marsAxis.rotperiod);
	EXPECT_EQ(copy.rotAxis.rasc, marsAxis.rasc);
}

//------------------------------------------------------------------------------------------------------------
// update: placed, scaled and turned every frame

TEST_F(hcSSObjects_, UpdateWithACameraPlacesTheModelAndItsAxesAtTheScaledPosition)
{
	hcPlanet earth = makeEarth();
	const hcDate date(2010, 5, 1, 0, 0, 0);
	hcCamera3D camera(hcPerspectiveProjection3D(), Vec3D(0.0, 0.0, 300.0));
	const double scaler = 0.03;
	earth.update(date, scaler, &camera);

	Vec3D place = earthOrbit().evaluateAt(date);
	place *= drawScale;
	// the view's scale: a body is drawn no smaller than its true size, larger with distance
	const Vec3D cameraPos	= camera.pos;
	const Vec3D toBody		= place - cameraPos;
	const double alpha		= camera.up.cp(camera.right).getAngle(toBody);
	const double nearProj	= camera.projection.near / std::cos(alpha);
	const double viewScale	= std::max(1.0, toBody.length() * (camera.projection.top - camera.projection.bottom) * 0.5
										   / (nearProj * earth.radius * drawScale) * scaler);
	const double scale		= drawScale * earth.radius * viewScale;

	for(const uint slot : {0u, 2u})
	{
		SCOPED_TRACE(slot);
		const Matrix4x4 &model = part(earth, slot).TFmodel;
		EXPECT_TRUE(near(translation(model), place, 1e-6 * place.length()))							<< "float entries";
		EXPECT_NEAR(Vec3D(model(0, 0), model(1, 0), model(2, 0)).length(), scale, 1e-6 * scale)	<< "scaled evenly";
	}
	Matrix4x4 identity;
	identity.loadIdentity();
	EXPECT_TRUE(sameMatrix(earth.TFmodel, identity, 0.0))											<< "baked into the parts";
}

TEST_F(hcSSObjects_, UpdateWithoutACameraPlacesTheModelAtTheScaledPosition)
{
	// SO7: only with a camera was the position scaled to the drawing; without one it stayed in metres
	hcPlanet earth = makeEarth();
	const hcDate date(2010, 5, 1, 0, 0, 0);
	earth.update(date);
	const Matrix4x4 &model = part(earth, 0).TFmodel;
	Vec3D place = earthOrbit().evaluateAt(date);
	place *= drawScale;
	EXPECT_TRUE(near(translation(model), place, 1e-6 * place.length()));
	EXPECT_NEAR(Vec3D(model(0, 0), model(1, 0), model(2, 0)).length(), drawScale * 1.0, 1e-6 * drawScale)
																									<< "the drawing's scale";
}

TEST_F(hcSSObjects_, ABodyOfRadiusZeroIsScaledByTheDrawingAlone)
{
	// SO3: with a camera, the view's scale divided by the radius - NaN transformations
	hcSSobject object(earthOrbit(), 1.0, 0.0, "point");
	object.appendCoordinateSystem();
	hcCamera3D camera(hcPerspectiveProjection3D(), Vec3D(0.0, 0.0, 300.0));
	object.update(hcDate(2010, 5, 1, 0, 0, 0), 1.0, &camera);
	const Matrix4x4 &axes = part(object, 2).TFmodel;
	for(uint i=0; i<16; ++i)
		EXPECT_TRUE(std::isfinite(axes[i]))															<< "entry " << i;
	EXPECT_NEAR(Vec3D(axes(0, 0), axes(1, 0), axes(2, 0)).length(), drawScale * 1.0, 1e-6 * drawScale);
}

TEST_F(hcSSObjects_, AnObjectWithoutAKnownPlaceIsHidden)
{
	Lost lost;
	lost.appendCoordinateSystem();
	(void)printedBy([&]{ lost.update(hcDate(2010, 5, 1, 0, 0, 0)); });
	EXPECT_FALSE(lost.visible);

	hcPlanet earth = makeEarth();
	earth.visible = false;
	earth.update(hcDate(2010, 5, 1, 0, 0, 0));
	EXPECT_TRUE(earth.visible)																		<< "shown again";
}

TEST_F(hcSSObjects_, UpdateReportsAMissingModelOrAxesButNotAMissingOrbit)
{
	// SO6: a missing orbit line was reported every frame, though a body without motion or a spacecraft without
	// trajectory points has none
	hcSSobject object(earthOrbit(), 1.0, 1.0, "bare");
	const std::string reported = reportedBy([&]{ object.update(hcDate(2010, 5, 1, 0, 0, 0)); });
	EXPECT_NE(reported.find("Model object not loaded"), std::string::npos)							<< reported;
	EXPECT_EQ(reported.find("rajectory"), std::string::npos)										<< reported;
	EXPECT_NE(reported.find("coordinate system not loaded"), std::string::npos)						<< reported;
}

//------------------------------------------------------------------------------------------------------------
// visibility, textures, the dump

TEST_F(hcSSObjects_, TheCoordinateSystemAndAllPartsAreShownAndHidden)
{
	hcPlanet earth = makeEarth();
	earth.setVisible_coordinateSystem(true);
	EXPECT_TRUE(earth.compoundFragments[2].isVisible());
	earth.setVisibility(false);
	for(const uint slot : {0u, 1u, 2u})
		EXPECT_FALSE(earth.compoundFragments[slot].isVisible())										<< "slot " << slot;
	earth.setVisibility(true);
	for(const uint slot : {0u, 1u, 2u})
		EXPECT_TRUE(earth.compoundFragments[slot].isVisible())										<< "slot " << slot;

	hcSSobject bare(hcOrbit(), 1.0, 1.0, "bare");
	bare.setVisible_coordinateSystem(true);															// nothing to show: no harm
	EXPECT_FALSE(occupied(bare, 2));
}

namespace {

class hcPlanetTexture_ : public HeadlessGL
{
protected:
	void SetUp() override
	{
		HeadlessGL::SetUp();
		dir = fs::temp_directory_path() / ("hcSSObjects_" + std::to_string(getpid()));
		fs::create_directories(dir);
		hcImageRGBA img(2, 2);
		img(0, 0) = char2RGBA8(255, 0, 0, 255);
		img(1, 0) = char2RGBA8(0, 255, 0, 255);
		img(0, 1) = char2RGBA8(0, 0, 255, 255);
		img(1, 1) = char2RGBA8(255, 255, 255, 255);
		ASSERT_TRUE(img.save((dir / "map.bmp").string()));
	}
	void TearDown() override
	{
		std::error_code ignored;
		fs::remove_all(dir, ignored);
		HeadlessGL::TearDown();
	}
	fs::path dir;
};

}	// namespace

TEST_F(hcPlanetTexture_, ATextureFromAFileIsDrawnOnTheModel)
{
	hcPlanet earth = makeEarth();
	const int id = earth.addTexture((dir / "map.bmp").string());
	ASSERT_GE(id, 0);
	EXPECT_EQ(part(earth, 0).elementAt(0).texturePointer, static_cast<uint>(id));
	EXPECT_TRUE(earth.setActiveTexture(id));

	EXPECT_EQ(earth.addTexture((dir / "missing.bmp").string()), -1);
	EXPECT_EQ(earth.addFITSTexture((dir / "missing.fits").c_str()), -1);
	EXPECT_FALSE(earth.setActiveTexture(-1));
	EXPECT_FALSE(earth.setActiveTexture(id + 1))													<< "an empty slot";
}

TEST_F(hcPlanetTexture_, ATextureStructIsDrawnInItsColours)
{
	hcPlanet earth = makeEarth();
	auto *texture = new hcTextureStruct;															// the container's from then on
	ASSERT_GT(texture->initMonoTexture2D(char2RGBA8(10, 20, 30, 255)), 0);
	const int id = earth.addTexture(*texture);
	ASSERT_GE(id, 0);
	EXPECT_EQ(part(earth, 0).elementAt(0).texturePointer, static_cast<uint>(id));
	EXPECT_TRUE(part(earth, 0).elementAt(0).drawOptions.useTexColor);
}

TEST_F(hcPlanetTexture_, ATextureIdPastTheContainerIsRefused)
{
	// SO4: the id was not checked against the container before its slot was read
	hcPlanet earth = makeEarth();
	EXPECT_FALSE(earth.setActiveTexture(100000));
}

TEST_F(hcSSObjects_, TheDumpNamesTheBody)
{
	hcPlanet earth = makeEarth();
	const std::string printed = printedBy([&]{ earth.dump(); });
	EXPECT_NE(printed.find("hcSSobject Earth"), std::string::npos);
	EXPECT_NE(printed.find("Mass:\t5.970000E+24"), std::string::npos);
	EXPECT_NE(printed.find("Radius:\t6.371000E+06"), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// the Parker spiral

TEST_F(hcSSObjects_, AParkerSpiralRunsFromTheBodyDownToTheSphere)
{
	hcPlanet earth = makeEarth();
	const hcDate date(2010, 5, 1, 0, 0, 0);
	earth.plotParkerSpiral(date);
	ASSERT_TRUE(occupied(earth, 3));
	hcDObject3D &spiral = part(earth, 3);
	ASSERT_EQ(spiral.elementAt(0).numVertices, 100u);
	Vec3D start = earth.getPos(date);
	start *= drawScale;
	EXPECT_TRUE(near(vertex(spiral, 0, 0), start, 1e-5 * start.length()))							<< "at the body";
	const double lowest = vertex(spiral, 0, 99).length() / drawScale;
	EXPECT_NEAR(lowest, 2.5 * r_sol, 1e-3 * r_sol)													<< "down to 2.5 solar radii";
	for(uint i=1; i<100; ++i)
		ASSERT_LT(vertex(spiral, 0, i).length(), vertex(spiral, 0, i - 1).length())				<< "inwards, step " << i;
}

TEST_F(hcSSObjects_, NoSpiralWithoutAKnownPlace)
{
	Lost lost;
	lost.plotParkerSpiral(hcDate(2010, 5, 1, 0, 0, 0));
	EXPECT_FALSE(occupied(lost, 3));
}

TEST_F(hcSSObjects_, ASpiralForTheDifferentialRotationHasItsOwnSlot)
{
	// decided at the gate: the commented-out variant restored as a parameter, in slot 4 and blue, as it was written
	hcPlanet earth = makeEarth();
	const hcDate date(2010, 5, 1, 0, 0, 0);
	earth.plotParkerSpiral(date, 2.5 * r_sol, 450000, true);
	EXPECT_FALSE(occupied(earth, 3));
	ASSERT_TRUE(occupied(earth, 4));
	hcDObject3D &differential = part(earth, 4);
	ASSERT_EQ(differential.elementAt(0).numVertices, 100u);
	Vec3D start = earth.getPos(date);
	start *= drawScale;
	EXPECT_TRUE(near(vertex(differential, 0, 0), start, 1e-5 * start.length()))						<< "at the body";
	EXPECT_NEAR(vertex(differential, 0, 99).length() / drawScale, 2.5 * r_sol, 1e-3 * r_sol);

	earth.plotParkerSpiral(date);																	// the rigid one beside it
	ASSERT_TRUE(occupied(earth, 3));
	EXPECT_TRUE(occupied(earth, 4));
	const Vec3D apart = vertex(differential, 0, 99) - vertex(part(earth, 3), 0, 99);
	EXPECT_GT(apart.length(), 1e-6 * vertex(differential, 0, 99).length())							<< "another rotation law";
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(hcSSobject::modelSlot == 0 && hcSSobject::flaresSlot == 20,	"DPFSSsolution and interpMagField use 0 and 20");
static_assert(hcSSobject::orbitSlot == 1 && hcSSobject::axesSlot == 2 && hcSSobject::spiralSlot == 3
			  && hcSSobject::differentialSpiralSlot == 4);
static_assert(std::has_virtual_destructor_v<hcSSobject>,					"hcStarSystem owns its bodies as hcSSobjects");
static_assert(std::is_copy_constructible_v<hcPlanet> && std::is_copy_assignable_v<hcPlanet>);

TEST_F(hcSSObjects_, ACopysPartsAreItsOwn)
{
	hcPlanet earth = makeEarth();
	hcPlanet copy(earth);
	copy.setVisibility(false);
	for(const uint slot : {hcSSobject::modelSlot, hcSSobject::orbitSlot})
	{
		EXPECT_FALSE(copy.compoundFragments[slot].isVisible())										<< "slot " << slot;
		EXPECT_TRUE(earth.compoundFragments[slot].isVisible())										<< "slot " << slot;
	}
}

TEST_F(hcSSObjects_, AMovedPlanetKeepsItsPartsAndAxis)
{
	hcPlanet earth = makeEarth();
	const hcPlanet moved(std::move(earth));
	EXPECT_EQ(moved.name, "Earth");
	EXPECT_EQ(moved.rotAxis.rotperiod, marsAxis.rotperiod);
	for(const uint slot : {hcSSobject::modelSlot, hcSSobject::orbitSlot, hcSSobject::axesSlot})
		EXPECT_TRUE(moved.compoundFragments.isSlotOccupied(slot))									<< "slot " << slot;
}

TEST_F(hcSSObjects_, TheMassAndRadiusAreRead)
{
	const hcSSobject object(earthOrbit(), 2.0, 3.0, "probe");
	EXPECT_EQ(object.getMass(), 2.0);
	EXPECT_EQ(object.getRadius(), 3.0);
	EXPECT_EQ(object.getOrbit().sma0, earthOrbit().sma0)											<< "the const one";
}
