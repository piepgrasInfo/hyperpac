// Characterization tests for engine/hcSpacecraft — a spacecraft's trajectory and the instruments mounted on it
// (hcSpacecraft), and the craft drawn as a body of the star system with its trajectory's line (hcDSpacecraft): Ulysses
// in scene 2. Written before the refactoring, against the code as it was (refactor/units/engine/hcSpacecraft/plan.md).
// Where that behaviour was a bug, the test describes the correct behaviour, names the bug's id (the plan,
// refactor/BUGS.md) and is skipped until its own fix.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcSpacecraft.h"
#include "engine/hcConstants.h"
#include "src/instrument.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <type_traits>
#include <vector>

#include <unistd.h>

namespace fs = std::filesystem;

namespace {

constexpr int128 day = 86400 * hcDate::facSec;

// a directory of its own for each test, removed afterwards
class TempDir{
public:
	TempDir()
	{
		const ::testing::TestInfo *info = ::testing::UnitTest::GetInstance()->current_test_info();
		path_ = fs::temp_directory_path()
				/ ("hcSpacecraft_" + std::to_string(getpid()) + "_" + info->test_suite_name() + "_" + info->name());
		fs::remove_all(path_);
		fs::create_directories(path_);
	}
	TempDir(const TempDir &) = delete;
	TempDir &operator=(const TempDir &) = delete;
	~TempDir() { std::error_code ignored; fs::remove_all(path_, ignored); }

	std::string operator/(const std::string &name) const { return (path_ / name).string(); }
	std::string str() const { return path_.string(); }

private:
	fs::path path_;
};

hcDate utc(long year, uint dayOfYear) { return hcDate(year, dayOfYear, 0, 0, 0, HC_UTC, HC_GREGORIAN); }

// a daily trajectory from 1 January 2001, in the project's format: a spiral outwards from 1 AU
std::string writeTrajectory(const TempDir &dir, uint days)
{
	const std::string filename = dir / "craft.uk";
	std::ofstream out(filename);
	out << std::setprecision(17);
	for(uint i=0; i<days; ++i)
		out << (utc(2001, 0) + int128(i) * day).toString() << " " << AU * (1.0 + 0.001 * i) << " " << 0.01 * (i % 10)
			<< " " << 0.017 * i << "\n";
	return filename;
}

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double tolerance)
{
	for(uint i=0; i<3; ++i)
		if(!(std::fabs(a[i] - b[i]) <= tolerance))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i]
												 << " (tolerance " << tolerance << ")";
	return ::testing::AssertionSuccess();
}

Vec3D vertex(hcDObject3D &object, uint i)
{
	const hcDFragmentND<3, 9> &strip = object.elementAt(0);
	return Vec3D(strip.vbo_frag_data[i][0], strip.vbo_frag_data[i][1], strip.vbo_frag_data[i][2]);
}

class hcDSpacecraft_ : public HeadlessGL {};

// an instrument without observations: Instrument leaves loading them to its kinds
class Probe : public Instrument{
public:
	Probe(instrumentID id, const std::string &directory, hcSpacecraft *mount) : Instrument(id, 0.0, directory, mount) {}
	void loadObservationsVirtual(const hcDate &, const hcDate &) override {}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// hcSpacecraft

TEST(hcSpacecraft, ItIsWhereItsTrajectorySays)
{
	const TempDir dir;
	hcSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, SC_ULYSSES);
	EXPECT_EQ(craft.id, SC_ULYSSES);
	ASSERT_EQ(craft.trajectory.getNumDataPoints(), 30u);
	const hcDate date = utc(2001, 10) + day / 3;
	EXPECT_TRUE(near(craft.getPos(date), craft.trajectory.evaluateAt(date), 0.0));
}

TEST(hcSpacecraft, WithoutItsFileItIsAtTheOrigin)
{
	const TempDir dir;
	testing::internal::CaptureStderr();
	hcSpacecraft craft(dir / "none.uk", TRAJ_UK, SC_ACE);
	const Vec3D place = craft.getPos(utc(2001, 10));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(craft.trajectory.getNumDataPoints(), 0u);
	EXPECT_TRUE(near(place, Vec3D(0.0, 0.0, 0.0), 0.0));
}

TEST(hcSpacecraft, ItsAttitudeIsNotModelled)
{
	hcSpacecraft craft;
	Matrix4x4 identity;
	identity.loadIdentity();
	const Matrix4x4 orientation = craft.getOrientation(utc(2001, 10));
	for(uint i=0; i<16; ++i)
		EXPECT_EQ(orientation[i], identity[i]);
}

TEST(hcSpacecraft, MountedInstrumentsAreFoundByTheirId)
{
	const TempDir dir;
	hcSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, SC_ULYSSES);
	fs::create_directories(dir / "swics");
	auto *swics = new Probe(INST_ULYSSES_SWICS, dir / "swics", &craft);					// the craft's from then on
	craft.addInstrument(*swics);
	EXPECT_EQ(craft.getInstrument(INST_ULYSSES_SWICS), static_cast<Instrument *>(swics));
	EXPECT_EQ(craft.getInstrument(INST_ULYSSES_SWOOPS), nullptr);
	const hcDate date = utc(2001, 10);
	EXPECT_TRUE(near(swics->getPos(date), craft.getPos(date), 0.0))								<< "where its spacecraft is";
}

TEST(hcSpacecraft, ASpacecraftIsNotCopied)
{
	// HS1: a copy copied nothing - no trajectory, id 0 - and its instruments would point at the original
	EXPECT_FALSE(std::is_copy_constructible_v<hcSpacecraft>);
	EXPECT_FALSE(std::is_copy_assignable_v<hcSpacecraft>);
	EXPECT_FALSE(std::is_copy_constructible_v<hcDSpacecraft>);
	EXPECT_FALSE(std::is_copy_assignable_v<hcDSpacecraft>);
	EXPECT_FALSE(std::is_default_constructible_v<hcDSpacecraft>)									<< "it must not be used";
}

//------------------------------------------------------------------------------------------------------------
// hcDSpacecraft

TEST_F(hcDSpacecraft_, ADrawnSpacecraftHasItsModelItsLineAndHiddenAxes)
{
	const TempDir dir;
	hcDSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, 370, 2, SC_ULYSSES);
	EXPECT_EQ(craft.name, "ULYSSES");
	EXPECT_EQ(craft.mass, 370.0);
	EXPECT_EQ(craft.radius, 2.0);
	ASSERT_TRUE(craft.compoundFragments.isSlotOccupied(hcSSobject::modelSlot));
	ASSERT_TRUE(craft.compoundFragments.isSlotOccupied(hcSSobject::orbitSlot))						<< "the trajectory's line";
	ASSERT_TRUE(craft.compoundFragments.isSlotOccupied(hcSSobject::axesSlot));
	EXPECT_FALSE(craft.compoundFragments[hcSSobject::axesSlot].isVisible());

	hcDObject3D &line = *craft.compoundFragments[hcSSobject::orbitSlot].object;
	ASSERT_EQ(line.elementAt(0).numVertices, 30u)													<< "all of it, at first";
	for(const uint i : {0u, 17u, 29u})
	{
		Vec3D expected = craft.hcSpacecraft::trajectory.evaluateAtIndex(i);
		expected *= drawScale;
		EXPECT_TRUE(near(vertex(line, i), expected, 1e-5 * expected.length()))						<< "point " << i;
	}
}

TEST_F(hcDSpacecraft_, ItIsWhereItsTrajectorySaysAndUnturned)
{
	const TempDir dir;
	hcDSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, 370, 2, SC_ULYSSES);
	const hcDate date = utc(2001, 12);
	EXPECT_TRUE(near(craft.getPos(date), craft.hcSpacecraft::trajectory.evaluateAt(date), 0.0));
	const Matrix4x4 orientation = craft.getOrientation(date);
	Matrix4x4 identity;
	identity.loadIdentity();
	for(uint i=0; i<16; ++i)
		EXPECT_EQ(orientation[i], identity[i]);
}

TEST_F(hcDSpacecraft_, UpdateMovesTheLinesWindowAndPlacesTheCraft)
{
	const TempDir dir;
	hcDSpacecraft craft(writeTrajectory(dir, 800), TRAJ_UK, 370, 2, SC_ULYSSES);
	const hcDate date = utc(2001, 0) + int128(400) * day;
	hcCamera3D camera(hcPerspectiveProjection3D(), Vec3D(0.0, 0.0, 300.0));
	craft.update(date, 0.03, &camera);

	hcDObject3D &line = *craft.compoundFragments[hcSSobject::orbitSlot].object;
	EXPECT_EQ(line.elementAt(0).numVertices, 731u)													<< "a year each way";
	Vec3D place = craft.getPos(date);
	place *= drawScale;
	const Matrix4x4 &model = craft.compoundFragments[hcSSobject::modelSlot].object->TFmodel;
	EXPECT_TRUE(near(Vec3D(model(0, 3), model(1, 3), model(2, 3)), place, 1e-6 * place.length()));
}

TEST_F(hcDSpacecraft_, WithoutItsFileItHasNoLine)
{
	// HS2: the line's copy was made with new and leaked when the trajectory had no points
	const TempDir dir;
	testing::internal::CaptureStderr();
	hcDSpacecraft craft(dir / "none.uk", TRAJ_UK, 370, 2, SC_ULYSSES);
	testing::internal::GetCapturedStderr();
	EXPECT_FALSE(craft.compoundFragments.isSlotOccupied(hcSSobject::orbitSlot));
	EXPECT_TRUE(craft.compoundFragments.isSlotOccupied(hcSSobject::modelSlot));
}

TEST_F(hcDSpacecraft_, ItsInstrumentsAreFound)
{
	const TempDir dir;
	hcDSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, 370, 2, SC_ULYSSES);
	fs::create_directories(dir / "vhm");
	auto *vhm = new Probe(INST_ULYSSES_VHMFGM, dir / "vhm", &craft);
	craft.addInstrument(*vhm);
	EXPECT_EQ(craft.getInstrument(INST_ULYSSES_VHMFGM), static_cast<Instrument *>(vhm));
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_copy_constructible_v<hcSpacecraft> && !std::is_copy_assignable_v<hcSpacecraft>);
static_assert(!std::is_move_constructible_v<hcSpacecraft>,				"one craft: not moved either");
static_assert(!std::is_convertible_v<std::string, hcSpacecraft>,		"a file name is not a spacecraft: explicit");
static_assert(std::has_virtual_destructor_v<hcSpacecraft>);
static_assert(std::is_final_v<hcDSpacecraft> && !std::is_default_constructible_v<hcDSpacecraft>);

TEST_F(hcDSpacecraft_, OutsideItsTrajectoryTheCraftIsHidden)
{
	const TempDir dir;
	hcDSpacecraft craft(writeTrajectory(dir, 30), TRAJ_UK, 370, 2, SC_ULYSSES);
	craft.update(utc(2001, 10));
	EXPECT_TRUE(craft.visible);
	craft.update(utc(2001, 0) + int128(100) * day);											// after its last point
	EXPECT_FALSE(craft.visible);
	craft.update(utc(2001, 10));
	EXPECT_TRUE(craft.visible)																		<< "shown again";
}
