// DMagMapping: a magnetic mapping drawn - a Magline3D fragment per line, coloured by its kind. Characterization first,
// against the code as it was (refactor/units/src/DMagMapping/plan.md). Its fragments are GL objects: the tests run in
// a headless GL context. The solution is a radial field, B_r = (r_sol / r)^2: every line open and positive.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/DMagMapping.h"
#include "src/DMagline.h"
#include "src/pfssSolution.h"
#include "engine/hcConstants.h"

#include <filesystem>
#include <functional>
#include <string>
#include <type_traits>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

constexpr uint numTheta	= 5;
constexpr uint numPhi	= 10;

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

class DMagMapping_ : public HeadlessGL
{
protected:
	PFSSsolution solution;
	hcFloat top = 0.0;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		ASSERT_TRUE(solution.solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
		SphericalGrid &grid = *solution.solver.grid;
		solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS,
										 METH_NUMERIC, GROUP_KIEL, 2.5 * r_sol, 1.0, 0, grid.numR, grid.numTheta, grid.numPhi);
		for (uint i = 0; i < grid.numGridPoints; ++i)
		{
			const hcFloat r = grid.pos[i][0];
			grid.B[i]       = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
		}
		solution.solver.solutionComputed = true;
		top = grid.upperR;
		Magline::initStaticMembers();
		Magline3D::initStaticMembers();
	}

	[[nodiscard]] bool map(DMagMapping &mapping)
	{
		bool made = false;
		quietly([&] { made = mapping.createAtHeight(solution.info, solution.solver, top, numTheta, numPhi, 0.9, true, true); });
		return made;
	}

	static uint fragments(DMagMapping &mapping)
	{
		uint n = 0;
		for (uint i = 0; i <= mapping.lastOccSlot(); ++i)
			n += mapping.isOccupied(i) ? 1u : 0u;
		return n;
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// drawing

TEST_F(DMagMapping_, ACreatedMappingIsDrawnALineAFragment)
{
	DMagMapping mapping;
	ASSERT_TRUE(map(mapping));
	ASSERT_EQ(fragments(mapping), numTheta * numPhi);
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
		{
			auto *line = dynamic_cast<Magline3D *>(&mapping.fragmentAt(j * numPhi + k));
			ASSERT_NE(line, nullptr)																	<< j << ", " << k;
			EXPECT_EQ(line->numSamples, mapping(j, k).numSamples);
			EXPECT_EQ(line->texturePointer, 1u)															<< "open, positive";
		}
	EXPECT_EQ(mapping.texContainer.numOccupiedSlots, 4u)												<< "Magline3D's colours";
}

TEST_F(DMagMapping_, ANewMappingIsHiddenAndVisibleOnceDrawn)
{
	// create3Dobject saved the visibility after hcDObject3D::init() had reset it: a mapping is visible once drawn
	DMagMapping mapping;
	EXPECT_FALSE(mapping.isVisible());
	ASSERT_TRUE(map(mapping));
	EXPECT_TRUE(mapping.isVisible());
	for (uint i = 0; i < numTheta * numPhi; ++i)
		EXPECT_TRUE(mapping.fragmentAt(i).drawOptions.visible)										<< i;
}

TEST_F(DMagMapping_, ItsVisibilityReachesEveryLine)
{
	DMagMapping mapping;
	ASSERT_TRUE(map(mapping));
	mapping.setVisibility(false);
	EXPECT_FALSE(mapping.isVisible());
	for (uint i = 0; i < numTheta * numPhi; ++i)
		EXPECT_FALSE(mapping.fragmentAt(i).drawOptions.visible)										<< i;
	mapping.setVisibility(true);
	for (uint i = 0; i < numTheta * numPhi; ++i)
		EXPECT_TRUE(mapping.fragmentAt(i).drawOptions.visible)										<< i;
}

TEST_F(DMagMapping_, AMappingReadFromAFileIsDrawnWhenAsked)
{
	MagMapping traced;
	quietly([&] { ASSERT_TRUE(traced.createAtHeight(solution.info, solution.solver, top, numTheta, numPhi, 0.9, true, true)); });
	const fs::path file = fs::temp_directory_path() / ("DMagMapping-" + std::to_string(getpid()) + ".map");
	ASSERT_TRUE(traced.exportBinary(file.string()));
	DMagMapping mapping;
	bool read = false;
	quietly([&] { read = mapping.importBinary(file.string()); });
	fs::remove(file);
	ASSERT_TRUE(read);
	EXPECT_EQ(fragments(mapping), 0u)																<< "read, not drawn";
	mapping.create3Dobject();
	EXPECT_EQ(fragments(mapping), numTheta * numPhi);
	EXPECT_TRUE(mapping.isVisible());
}

TEST_F(DMagMapping_, AMappingWithoutLinesIsNotDrawn)
{
	DMagMapping mapping;
	mapping.create3Dobject();
	EXPECT_EQ(fragments(mapping), 0u);
	EXPECT_FALSE(mapping.isVisible());
}

TEST_F(DMagMapping_, ALatticeMadeIsUntracedAndUndrawn)
{
	DMagMapping mapping(solution.info, true, true, 0.9, numTheta, numPhi, top);
	EXPECT_EQ(mapping.numTheta, numTheta);
	EXPECT_EQ(mapping.maglines.size(), numTheta * numPhi);
	EXPECT_EQ(fragments(mapping), 0u);
	EXPECT_FALSE(mapping(0, 0).valid);
	EXPECT_TRUE(mapping.isVisible())																<< "init() makes it visible";
}

TEST_F(DMagMapping_, AMappingCreatedAsAMagMappingIsDrawnAtItsHeight)
{
	// DMM1: createAtHeight took floats - it hid MagMapping's instead of overriding it: through a MagMapping& the lines
	// were traced and not drawn, and the height and bound were floats (48 m below the grid's top, 0.899999976)
	DMagMapping mapping;
	MagMapping &asMapping = mapping;
	quietly([&] { ASSERT_TRUE(asMapping.createAtHeight(solution.info, solution.solver, top, numTheta, numPhi, 0.9, true, true)); });
	EXPECT_EQ(fragments(mapping), numTheta * numPhi);
	EXPECT_EQ(mapping.getHeight(), top);
	EXPECT_EQ(mapping.maxSinLat, 0.9);
}

//------------------------------------------------------------------------------------------------------------
// copies

// DMM3: a copy's fragments were hcDObject3D's copies - plain fragments, where interpMagField casts the inverse map's to
// Magline3D (undefined on a copy); nothing copied one
static_assert(!std::is_copy_constructible_v<DMagMapping> && !std::is_copy_assignable_v<DMagMapping>,
			  "not copied: its fragments would not be Magline3D");
static_assert(!std::is_move_constructible_v<DMagMapping> && !std::is_move_assignable_v<DMagMapping>,
			  "nor moved: hcDObjectND has no moves");

//------------------------------------------------------------------------------------------------------------
// the contract after the refactoring (pass F)

static_assert(std::is_base_of_v<MagMapping, DMagMapping> && std::is_base_of_v<hcDObject3D, DMagMapping>,
			  "a mapping, and an object a scene draws");
static_assert(std::has_virtual_destructor_v<DMagMapping>, "deleted through either base");
