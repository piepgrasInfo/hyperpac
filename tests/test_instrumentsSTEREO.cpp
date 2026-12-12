// Tests for src/instrumentsSTEREO — STEREO's instruments and their records: PLASTIC (solar wind plasma, one-minute)
// and MAG (the magnetic field, one-minute). Parked: STEREO's crafts are commented out in scene 2; XuBorovskyCompare's
// analysis would read them. Characterization first, against the code as it was
// (refactor/units/src/instrumentsSTEREO/plan.md); the findings are pinned as they are - ST2, ST5, ST6, ST11 and ST13
// deferred, explained in the unit's PDFs. PLASTIC's records turn their position with SPICE (HEEQ2HAE): their tests need
// the kernels under data/kernels, not in git, and are skipped without them.

#include <gtest/gtest.h>

#include "src/instrumentsSTEREO.h"
#include "engine/hcSpacecraft.h"
#include "engine/spice.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

bool kernelsPresent() { return fs::exists("../data/kernels/de430.bsp"); }

// a PLASTIC line, tab-separated: the time (field 6, "YYYY-MM-DD/hh:mm:ss", UT), proton density (8, 1/cm^3),
// temperature (10, K), the velocity in RTN (14-16, km/s), the craft's distance (35, km), HEEQ longitude and latitude
// (38, 39, deg); -1E31 is a missing value
std::string plasticLine(const std::string &dens = "5.0", int fields = 40, const std::string &time = "2008-03-01/12:00:00")
{
	std::string line;
	for (int i = 0; i < fields; ++i)
	{
		std::string field = "0";
		if (i == 6) field = time;
		if (i == 8) field = dens;
		if (i == 10) field = "100000";
		if (i == 14) field = "400";
		if (i == 35) field = "1.5e8";
		if (i == 38) field = "10";
		if (i == 39) field = "5";
		line += (i ? "\t" : "") + field;
	}
	return line;
}

// a MAG line, blank-separated: the date ("DD-MM-YYYY") and time ("hh:mm:ss.mmm", UT), |B| (2, nT), the field in RTN
// (19-21, nT), the craft's position (22-24, AU); -1E30 is a missing value
std::string magLine(const std::string &br = "3.0", int fields = 25, const std::string &time = "12:00:00.000")
{
	std::string line = "01-03-2008 " + time;
	for (int i = 2; i < fields; ++i)
	{
		std::string field = "0";
		if (i == 2) field = "3.0";
		if (i == 19) field = br;
		if (i == 22) field = "0.6";
		if (i == 23) field = "0.8";
		line += " " + field;
	}
	return line;
}

double cosine(const Vec3D &a, const Vec3D &b) { return (a * b) / (a.length() * b.length()); }

}	// namespace

class STEREOplasma : public ::testing::Test
{
protected:
	fs::path dir = fs::temp_directory_path() / ("hyperpac_test_stereo_plasma_" + std::to_string(getpid()));
	static void SetUpTestSuite() { if (kernelsPresent()) Spicer::initialize(); }
	void SetUp() override
	{
		if (!kernelsPresent()) GTEST_SKIP() << "no SPICE kernels under ../data/kernels";
		fs::create_directories(dir);
	}
	void TearDown() override { fs::remove_all(dir); }
};

class STEREO : public ::testing::Test
{
protected:
	fs::path dir = fs::temp_directory_path() / ("hyperpac_test_stereo_" + std::to_string(getpid()));
	void SetUp() override { fs::create_directories(dir); }
	void TearDown() override { fs::remove_all(dir); }
};

// ---- PLASTIC ----

TEST_F(STEREOplasma, ALineGivesThePlasmaInSI)
{
	const ObsSTEREO_PLASTIC_1min obs(plasticLine());
	EXPECT_EQ(obs.instrument, INST_STEREO_PLASTIC);
	EXPECT_EQ(obs.date, hcDate(2008, 2, 0, 12, 0, 0, HC_UTC));
	EXPECT_DOUBLE_EQ(obs.densProton, 5.0E6)																<< "1/cm^3 to 1/m^3";
	EXPECT_DOUBLE_EQ(obs.tempProton, 100000.0);
	EXPECT_NEAR(obs.velocity.length(), 400000.0, 1E-3)													<< "km/s to m/s, turned";
	EXPECT_DOUBLE_EQ(obs.speed, obs.velocity.length());
	EXPECT_DOUBLE_EQ(obs.getSpeed(), obs.speed);
	EXPECT_NEAR(obs.pos_HAE.length(), 1.5E11, 1.0)														<< "km to m, HEEQ to HAE";
	EXPECT_NEAR(cosine(obs.velocity, obs.pos_HAE), 1.0, 1E-6)												<< "a radial wind";
}

TEST_F(STEREOplasma, AFillValueIsNoValue)
{
	const ObsSTEREO_PLASTIC_1min obs(plasticLine("-1E31"));
	EXPECT_EQ(obs.densProton, 0.0);
}

TEST_F(STEREOplasma, AveragingCountsAGapAsZero)
{
	// ST2 (deferred: averages-with-gaps.pdf)
	ObsSTEREO_PLASTIC_1min a(plasticLine("5.0")), b(plasticLine("-1E31"));
	a += b;
	a /= 2;
	EXPECT_DOUBLE_EQ(a.densProton, 2.5E6);
}

TEST_F(STEREOplasma, AShortLineIsARecord)
{
	// ST11 (deferred: short-lines-and-bad-times.pdf): a 20-field line, the craft's position read from nothing
	const ObsSTEREO_PLASTIC_1min obs(plasticLine("5.0", 20));
	EXPECT_EQ(obs.instrument, INST_STEREO_PLASTIC);
	EXPECT_EQ(obs.pos_HAE.length(), 0.0);
}

TEST_F(STEREOplasma, TheLoaderSkipsComments)
{
	{
		std::ofstream out(dir / "plastic_2008");
		out << "# a comment\n" << plasticLine("5.0", 40, "2008-03-01/12:00:00") << "\n" << plasticLine("6.0", 40, "2008-03-02/12:00:00") << "\n";
	}
	InstSTEREO_PLASTIC_1min plastic(dir.string());
	plastic.loadObservationsVirtual(hcDate(2008, 2, 0, 0, 0, 0, HC_UTC), hcDate(2008, 2, 1, 18, 0, 0, HC_UTC));
	EXPECT_EQ(plastic.observations.numElements, 2u);
}

// ---- MAG ----

TEST(ObsSTEREO_MAG_1min_, ALineGivesTheFieldInHAE)
{
	const ObsSTEREO_MAG_1min obs(magLine());
	EXPECT_EQ(obs.instrument, INST_STEREO_MAG1MIN);
	EXPECT_EQ(obs.date, hcDate(2008, 2, 0, 12, 0, 0, HC_UTC))												<< "DD-MM-YYYY";
	EXPECT_NEAR(obs.B.length(), 3.0E-9, 1E-21)															<< "nT to T";
	EXPECT_DOUBLE_EQ(obs.b_abs, 3.0E-9);
	EXPECT_NEAR((obs.pos_HAE - Vec3D(0.6 * AU, 0.8 * AU, 0.0)).length(), 0.0, 1E-3)						<< "AU to m";
	EXPECT_NEAR(cosine(obs.B, obs.pos_HAE), 1.0, 1E-9)													<< "radial: along the craft's position";
	EXPECT_EQ(ObsSTEREO_MAG_1min(magLine("-1E30")).B, Vec3D(0.0, 0.0, 0.0))								<< "a fill value";
}

TEST(ObsSTEREO_MAG_1min_, AveragingCountsAGapAsZero)
{
	// ST5 (deferred: averages-with-gaps.pdf)
	ObsSTEREO_MAG_1min a(magLine("3.0")), b(magLine("-1E30"));
	a += b;
	a /= 2;
	EXPECT_NEAR(a.B.length(), 1.5E-9, 1E-21);
}

TEST(ObsSTEREO_MAG_1min_, AShortLineIsARecord)
{
	// ST11 (deferred)
	const ObsSTEREO_MAG_1min obs(magLine("3.0", 16));
	EXPECT_EQ(obs.instrument, INST_STEREO_MAG1MIN);
	EXPECT_EQ(obs.B.length(), 0.0);
}

TEST(ObsSTEREO_MAG_1min_, ARecordCutShortReadsAsWhole)
{
	// ST13 (deferred: cut-records.pdf)
	const ObsSTEREO_MAG_1min written(magLine());
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_stereo_cut_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file), 84u)														<< "the magnetometer's 52 bytes, |B|, the position";
	fs::resize_file(file, 83);
	std::ifstream in(file, std::ios::binary);
	ObsSTEREO_MAG_1min read;
	EXPECT_TRUE(read.importBinary(in, sizeof(hcFloat)));
	fs::remove(file);
}

TEST(ObsSTEREO_, DumpsLeaveCoutsAlignmentAlone)
{
	// recorded in BUGS.md by instrument's refactoring: they left cout left-aligned, as IN14
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill('*');
	testing::internal::CaptureStdout();
	ObsSTEREO_MAG_1min(magLine()).dump();
	ObsSTEREO_PLASTIC_1min().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), '*');
	EXPECT_NE(said.find("babs"), std::string::npos)															<< said;
	std::cout.fill(fill);
}

TEST(ObsSTEREO_, AddingARecordOfAnotherKindThrows)
{
	// the other was cast with a pointer and its null dereferenced (UL18's bug)
	ObsSTEREO_PLASTIC_1min plastic;
	EXPECT_THROW(plastic += ObservationVelocity(), std::bad_cast);
	ObsSTEREO_MAG_1min mag;
	EXPECT_THROW(mag += ObservationMagnetometer(), std::bad_cast);
}

TEST_F(STEREO, OneBadTimeEndsTheMagnetometersLoad)
{
	// ST6 (deferred: short-lines-and-bad-times.pdf)
	{
		std::ofstream out(dir / "mag_2008");
		out << magLine("3.0", 25, "12:00:00.000") << "\n" << "a line without a time\n" << magLine("3.0", 25, "12:01:00.000") << "\n";
	}
	InstSTEREO_MAG_1min mag(dir.string());
	testing::internal::CaptureStderr();
	mag.loadObservationsVirtual(hcDate(2008, 0, 0, 0, 0, 0, HC_UTC), hcDate(2008, 11, 30, 0, 0, 0, HC_UTC));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(mag.observations.numElements, 1u);
}

// ---- the instruments ----

TEST(InstSTEREO_, TheirIdsAndPeriods)
{
	EXPECT_EQ(InstSTEREO_PLASTIC_1min().id, INST_STEREO_PLASTIC);
	EXPECT_EQ(InstSTEREO_MAG_1min().id, INST_STEREO_MAG1MIN);
	EXPECT_EQ(InstSTEREO_PLASTIC_1min().samplePeriod, 60.0);
	EXPECT_EQ(InstSTEREO_MAG_1min().samplePeriod, 60.0);
}

TEST(ObsSTEREO_MAG_1min_, ADefaultRecordHoldsZeros)
{
	// what the compilation reader makes: its |B| was left uninitialised (UL1's bug)
	const ObsSTEREO_MAG_1min mag;
	const ObsSTEREO_MAG_1min copy(mag);
	EXPECT_EQ(copy.b_abs, 0.0);
	EXPECT_EQ(copy.pos_HAE, Vec3D(0.0, 0.0, 0.0));
}

TEST_F(STEREO, AnInstrumentsCopyAndAssignmentAreTheInstrument)
{
	// UL14's bug: the copy printed "not implemented" (its bases copied), the assignment copied nothing
	{
		std::ofstream out(dir / "mag_2008");
		out << magLine() << "\n";
	}
	InstSTEREO_MAG_1min mag(dir.string());
	mag.loadObservationsVirtual(hcDate(2008, 0, 0, 0, 0, 0, HC_UTC), hcDate(2008, 11, 30, 0, 0, 0, HC_UTC));
	testing::internal::CaptureStderr();
	const InstSTEREO_MAG_1min copy(mag);
	InstSTEREO_MAG_1min assigned;
	assigned = mag;
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(said.find("not implemented"), std::string::npos)												<< said;
	EXPECT_EQ(copy.observations.numElements, 1u);
	EXPECT_EQ(assigned.observations.numElements, 1u);
}

// ---- the contract after the refactoring (pass F) ----

static_assert(!std::is_convertible_v<std::string, ObsSTEREO_PLASTIC_1min> && !std::is_convertible_v<std::string, ObsSTEREO_MAG_1min>,
			  "a line is read on purpose");
static_assert(!std::is_convertible_v<std::string, InstSTEREO_MAG_1min>, "a directory is no instrument");
static_assert(std::is_copy_constructible_v<InstSTEREO_PLASTIC_1min> && std::is_copy_assignable_v<InstSTEREO_MAG_1min>);
static_assert(std::is_same_v<decltype(std::declval<const ObsSTEREO_MAG_1min &>().clone()), ObsSTEREO_MAG_1min *>);

TEST(ObsSTEREO_, APlasticRecordWithoutSpiceIsWrittenAndReadBack)
{
	ObsSTEREO_PLASTIC_1min written;
	written.date = hcDate(2008, 2, 0, 12, 0, 0, HC_UTC);
	written.instrument = INST_STEREO_PLASTIC;
	written.densProton = 5.0E6;
	written.velocity = Vec3D(1.0, 2.0, 3.0);
	written.pos_HAE = Vec3D(4.0, 5.0, 6.0);
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_stereo_f_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file), 136u)																<< "two base records, the position";
	std::ifstream in(file, std::ios::binary);
	ObsSTEREO_PLASTIC_1min read;
	ASSERT_TRUE(read.importBinary(in, sizeof(hcFloat)));
	EXPECT_EQ(read.date, written.date);
	EXPECT_EQ(read.densProton, 5.0E6);
	EXPECT_EQ(read.velocity, Vec3D(1.0, 2.0, 3.0));
	EXPECT_EQ(read.pos_HAE, Vec3D(4.0, 5.0, 6.0));
	fs::remove(file);
}

TEST(ObsSTEREO_, ACloneIsOfItsKind)
{
	const ObsSTEREO_MAG_1min mag(magLine());
	const std::unique_ptr<Observation> copy(static_cast<const Observation &>(mag).clone());
	const auto *same = dynamic_cast<const ObsSTEREO_MAG_1min *>(copy.get());
	ASSERT_NE(same, nullptr);
	EXPECT_EQ(same->B, mag.B);
	EXPECT_EQ(same->b_abs, mag.b_abs);
}

TEST(ObsSTEREO_, ALineWithoutATimeOfDayIsNoRecord)
{
	testing::internal::CaptureStderr();
	const ObsSTEREO_MAG_1min mag("01-03-2008 noon 3.0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 3.0 0 0 0.6 0.8 0");
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(mag.instrument, INST_NONE);
	EXPECT_NE(said.find("noon"), std::string::npos)															<< said;
}

TEST(InstSTEREO_, ADumpPrintsItsKinds)
{
	testing::internal::CaptureStdout();
	InstSTEREO_MAG_1min().dump();
	InstSTEREO_PLASTIC_1min().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("InstrumentMagnetometer"), std::string::npos)										<< "through its parent: " << said;
	EXPECT_NE(said.find("InstrumentXuBorovsky"), std::string::npos)										<< said;
}
