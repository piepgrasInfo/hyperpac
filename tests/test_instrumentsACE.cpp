// Tests for src/instrumentsACE — ACE's instruments and their records: SWEPAM and SWESWI (solar wind plasma) and MAG
// (the magnetic field, 4-minute averages). Parked: ACE's craft is commented out in scene 2; XuBorovskyCompare's
// analysis would read them. Characterization first, against the code as it was
// (refactor/units/src/instrumentsACE/plan.md); the findings are pinned as they are - AC1, AC4 and AC17 deferred,
// explained in the unit's PDFs. The plasma records turn their velocity with SPICE (GSE2HAE): their tests need the
// kernels under data/kernels, not in git, and are skipped without them.

#include <gtest/gtest.h>

#include "src/instrumentsACE.h"
#include "engine/hcSpacecraft.h"
#include "engine/math/hcCoordTransform.h"
#include "engine/spice.h"

#include <cmath>
#include <cstdint>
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

// a SWEPAM or SWESWI line: year, day, hour, minute, second, the fractional year (UT), the fractional day, the ACE
// epoch (s), proton density (1/cm^3), temperature (K), He4 to proton ratio, speed (km/s), the velocity in GSE, RTN and
// GSM (km/s), the craft's position in GSE and GSM (km); SWESWI's lines go on: the 64-s samples used, two flags
std::string plasmaLine(const std::string &fpYear = "2007.5", const std::string &epoch = "100000.0",
					   const std::string &vRTN = "400.0 0.0 0.0")
{
	return "2007 182 12 0 0 " + fpYear + " 182.5 " + epoch + " 5.0 100000 0.04 400.0 -400.0 0.0 0.0 " + vRTN
			+ " -400.0 0.0 0.0 1500000.0 0.0 0.0 1500000.0 0.0 0.0 30 1 0";
}

// a MAG line: the date's fields, the fractional year, the fractional day, the epoch, a field, then B in RTN (nT)
std::string magLine(const std::string &fpYear = "2007.5", const std::string &bRTN = "3.0 0.0 0.0")
{
	return "2007 182 12 0 0 " + fpYear + " 182.5 100000 0 " + bRTN;
}

const Vec3D craftAt(120.0 * r_sol, 170.0 * r_sol, 20.0 * r_sol);		// off every axis (the lesson of UL5's test)

struct Fixed : hcSpacecraft
{
	Vec3D getPos(const hcDate &) const override { return craftAt; }
};

double cosine(const Vec3D &a, const Vec3D &b) { return (a * b) / (a.length() * b.length()); }

}	// namespace

// the plasma records: SPICE's kernels needed
class ACEplasma : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { if (kernelsPresent()) Spicer::initialize(); }
	void SetUp() override { if (!kernelsPresent()) GTEST_SKIP() << "no SPICE kernels under ../data/kernels"; }
};

class ACE : public ::testing::Test
{
protected:
	fs::path dir = fs::temp_directory_path() / ("hyperpac_test_ace_" + std::to_string(getpid()));
	Fixed craft;
	void SetUp() override { fs::create_directories(dir); }
	void TearDown() override { fs::remove_all(dir); }
	void file(const std::string &name, const std::vector<std::string> &lines)
	{
		std::ofstream out(dir / name);
		out << "a header\nBEGIN DATA\n";
		for (const std::string &line : lines)
			out << line << "\n";
	}
};

// ---- the plasma records ----

TEST_F(ACEplasma, ALineGivesThePlasmaInSI)
{
	const ObsACE_SWESWI obs(plasmaLine());
	EXPECT_EQ(obs.instrument, INST_ACE_SWESWI);
	EXPECT_EQ(obs.date, hcDate(2007.5, HC_UTC, HC_GREGORIAN))												<< "the fractional year, UT";
	EXPECT_DOUBLE_EQ(obs.densProton, 5.0E6)																<< "1/cm^3 to 1/m^3";
	EXPECT_DOUBLE_EQ(obs.tempProton, 100000.0);
	EXPECT_DOUBLE_EQ(obs.ratioHE4toProt, 0.04);
	EXPECT_DOUBLE_EQ(obs.speedProt, 400000.0)																<< "km/s to m/s";
	EXPECT_DOUBLE_EQ(obs.speed, obs.speedProt);
	EXPECT_EQ(obs.velProton_RTN, Vec3D(400000.0, 0.0, 0.0));
	EXPECT_EQ(obs.velProton_GSE, Vec3D(-400000.0, 0.0, 0.0));
	EXPECT_EQ(obs.posGSE, Vec3D(1.5E9, 0.0, 0.0))															<< "km to m";
	EXPECT_DOUBLE_EQ(obs.ACEepoch, 100000.0);
	EXPECT_EQ(obs.n64, 30);
	EXPECT_TRUE(obs.swicsflag);
	EXPECT_FALSE(obs.qualflag);
	EXPECT_NEAR(obs.velocity.length(), 400000.0, 1E-3)													<< "a rotation of the RTN velocity";
}

TEST_F(ACEplasma, AFillValueIsNoValue)
{
	const std::string line = "2007 182 12 0 0 2007.5 182.5 100000.0 -9999.9 -9999.9 -9999.9 -9999.9 -9999.9 0.0 0.0 "
							 "400.0 0.0 0.0 -400.0 0.0 0.0 1500000.0 0.0 0.0 1500000.0 0.0 0.0 30 1 0";
	const ObsACE_SWESWI obs(line);
	EXPECT_EQ(obs.densProton, 0.0);
	EXPECT_EQ(obs.tempProton, 0.0);
	EXPECT_EQ(obs.speedProt, 0.0);
	EXPECT_EQ(obs.velProton_GSE, Vec3D(0.0, 0.0, 0.0))													<< "a vector with one fill value";
}

TEST_F(ACEplasma, TheVelocityIsTurnedAt1977)
{
	// AC1 (deferred: velocity-at-1977.pdf): the RTN velocity is turned at the craft's position before the date is
	// set - at 1977-01-01. In July the right velocity points nearly the other way
	const ObsACE_SWESWI obs(plasmaLine("2007.55"));
	const Vec3D right = HGRTN2HAE(obs.velProton_RTN, GSE2HAE(obs.posGSE, obs.date), obs.date);
	EXPECT_LT(cosine(obs.velocity, right), -0.9);
	const ObsACE_SWEPAM_full swepam(plasmaLine("2007.55"));
	EXPECT_NEAR((swepam.velocity - obs.velocity).length(), 0.0, 1E-6)										<< "SWEPAM's the same";
}

TEST_F(ACEplasma, SwepamReadsTheSameColumns)
{
	const ObsACE_SWEPAM_full obs(plasmaLine());
	EXPECT_EQ(obs.instrument, INST_ACE_SWEPAM_full);
	EXPECT_DOUBLE_EQ(obs.densProton, 5.0E6);
	EXPECT_DOUBLE_EQ(obs.speedProt, 400000.0);
	EXPECT_EQ(obs.posGSM, Vec3D(1.5E9, 0.0, 0.0));
}

TEST_F(ACEplasma, AveragingDividesTheEpochItNeverSummed)
{
	// AC4 (deferred: epoch-and-cut-records.pdf)
	ObsACE_SWESWI a(plasmaLine("2007.5", "100000.0")), b(plasmaLine("2007.5", "100060.0"));
	a += b;
	a /= 2;
	EXPECT_DOUBLE_EQ(a.ACEepoch, 50000.0);
	EXPECT_DOUBLE_EQ(a.densProton, 5.0E6)																	<< "the others average";
	EXPECT_EQ(a.n64, 60)																					<< "the samples behind it, summed";
}

TEST_F(ACEplasma, AMissingValueMakesTheAverageMissing)
{
	ObsACE_SWESWI a(plasmaLine()), b(plasmaLine());
	b.tempProton = 0.0;
	a += b;
	EXPECT_EQ(a.tempProton, 0.0);
}

TEST_F(ACEplasma, ARecordIsReadBackWhole)
{
	const ObsACE_SWESWI written(plasmaLine());
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_ace_record_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file), 262u)		<< "two base records of 52 and 60 bytes, three values, five vectors, n64, two flags";
	std::ifstream in(file, std::ios::binary);
	ObsACE_SWESWI read;
	ASSERT_TRUE(read.importBinary(in, sizeof(hcFloat)));
	EXPECT_EQ(read.date, written.date);
	EXPECT_EQ(read.velProton_GSM, written.velProton_GSM);
	EXPECT_EQ(read.n64, written.n64);
	EXPECT_EQ(read.swicsflag, written.swicsflag);
	fs::remove(file);
}

TEST_F(ACEplasma, ARecordCutShortReadsAsWhole)
{
	// AC17 (deferred: epoch-and-cut-records.pdf): the fields after the bases' are read unchecked
	const ObsACE_SWESWI written(plasmaLine());
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_ace_cut_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	fs::resize_file(file, 261);
	std::ifstream in(file, std::ios::binary);
	ObsACE_SWESWI read;
	EXPECT_TRUE(read.importBinary(in, sizeof(hcFloat)));
	fs::remove(file);
}

TEST(ObsACE_, AShortLineIsNoRecord)
{
	// AC8: the check asked strParser for an empty field, which it never gives (UL15's bug) - a short line became a
	// record; SWESWI's checked SWEPAM's 27 fields and read its three more from nothing
	testing::internal::CaptureStderr();
	EXPECT_EQ(ObsACE_MAG_4min("2007 182 12 0 0 2007.5", craftAt).instrument, INST_NONE);
	EXPECT_EQ(ObsACE_SWEPAM_full("2007 182 12 0 0 2007.5").instrument, INST_NONE);
	const std::string swepamOnly = "2007 182 12 0 0 2007.5 182.5 100000.0 5.0 100000 0.04 400.0 -400.0 0.0 0.0 400.0 0.0 "
								   "0.0 -400.0 0.0 0.0 1500000.0 0.0 0.0 1500000.0 0.0 0.0";
	EXPECT_EQ(ObsACE_SWESWI(swepamOnly).instrument, INST_NONE)												<< "SWESWI's three fields missing";
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("no SWESWI record"), std::string::npos)											<< said;
	EXPECT_EQ(ObsACE_SWESWI("").instrument, INST_NONE)														<< "an empty line, quietly";
}

TEST(ObsACE_, ADefaultRecordHoldsZeros)
{
	// what the compilation reader makes: the records' own fields were left uninitialised, the two bools among them
	const ObsACE_SWESWI sweswi;
	const ObsACE_SWESWI copy(sweswi);
	EXPECT_EQ(copy.ACEepoch, 0.0);
	EXPECT_EQ(copy.ratioHE4toProt, 0.0);
	EXPECT_EQ(copy.speedProt, 0.0);
	EXPECT_EQ(copy.n64, 0);
	EXPECT_FALSE(copy.swicsflag);
	EXPECT_FALSE(copy.qualflag);
	const ObsACE_SWEPAM_full swepam;
	EXPECT_EQ(swepam.ACEepoch, 0.0);
	EXPECT_EQ(swepam.speedProt, 0.0);
}

// ---- the magnetometer ----

TEST(ObsACE_MAG_4min_, ALineGivesTheFieldInHAE)
{
	const ObsACE_MAG_4min obs(magLine(), craftAt);
	EXPECT_EQ(obs.instrument, INST_ACE_MAG4MIN);
	EXPECT_EQ(obs.date, hcDate(2007.5, HC_UTC, HC_GREGORIAN));
	EXPECT_NEAR(obs.B.length(), 3.0E-9, 1E-21)															<< "nT to T";
	EXPECT_NEAR(cosine(obs.B, craftAt), 1.0, 1E-9)														<< "radial: along the craft's position";
	EXPECT_EQ(ObsACE_MAG_4min(magLine("2007.5", "3.0 0.0 -999.9"), craftAt).B, Vec3D(0.0, 0.0, 0.0))	<< "a fill value";
}

TEST(ObsACE_, DumpsLeaveCoutsAlignmentAlone)
{
	// AC6 (refactor/BUGS.md, found by instrument's refactoring): they left cout left-aligned, as IN14 did
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill('*');
	testing::internal::CaptureStdout();
	ObsACE_MAG_4min(magLine(), craftAt).dump();
	ObsACE_SWESWI().dump();
	ObsACE_SWEPAM_full().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), '*');
	EXPECT_NE(said.find("n64"), std::string::npos)															<< said;
	std::cout.fill(fill);
}

TEST(ObsACE_, AddingARecordOfAnotherKindThrows)
{
	// AC5: the other was cast with a pointer and its null dereferenced (UL18's bug)
	ObsACE_SWESWI sweswi;
	EXPECT_THROW(sweswi += ObservationVelocity(), std::bad_cast);
	EXPECT_THROW(sweswi += ObsACE_SWEPAM_full(), std::bad_cast);
	ObsACE_SWEPAM_full swepam;
	EXPECT_THROW(swepam += ObservationXuBorovsky(), std::bad_cast);
	ObsACE_MAG_4min mag;
	EXPECT_THROW(mag += ObservationSpeed(), std::bad_cast);
}

// ---- the instruments ----

TEST(InstACE_, TheirIdsAndPeriods)
{
	EXPECT_EQ(InstACE_SWEPAM_full().id, INST_ACE_SWEPAM_full);
	EXPECT_EQ(InstACE_SWESWI().id, INST_ACE_SWESWI);
	EXPECT_EQ(InstACE_MAG_4min().id, INST_ACE_MAG4MIN);
	EXPECT_EQ(InstACE_SWEPAM_full().samplePeriod, 0.0);
	EXPECT_EQ(InstACE_SWESWI().samplePeriod, 720.0);
	EXPECT_EQ(InstACE_MAG_4min().samplePeriod, 240.0);
}

TEST_F(ACE, TheMagnetometerLoadsThePeriodAfterTheHeader)
{
	file("mag_2007", {magLine("2007.49"), magLine("2007.50"), magLine("2007.60")});
	InstACE_MAG_4min mag(dir.string(), &craft);
	testing::internal::CaptureStdout();
	mag.loadObservationsVirtual(hcDate(2007.495, HC_UTC, HC_GREGORIAN), hcDate(2007.55, HC_UTC, HC_GREGORIAN));
	testing::internal::GetCapturedStdout();
	ASSERT_EQ(mag.observations.numElements, 1u);
	EXPECT_EQ(mag.observations[0].date, hcDate(2007.50, HC_UTC, HC_GREGORIAN));
	EXPECT_NEAR(cosine(dynamic_cast<ObsACE_MAG_4min &>(mag.observations[0]).B, craftAt), 1.0, 1E-9)	<< "the craft's position";
}

TEST_F(ACE, AnInstrumentsCopyAndAssignmentAreTheInstrument)
{
	// AC10 (UL14's bug): the copy printed "not implemented" (its bases copied), the assignment copied nothing
	file("mag_2007", {magLine("2007.50")});
	InstACE_MAG_4min mag(dir.string(), &craft);
	testing::internal::CaptureStdout();
	mag.loadObservationsVirtual(hcDate(2007.4, HC_UTC, HC_GREGORIAN), hcDate(2007.6, HC_UTC, HC_GREGORIAN));
	testing::internal::GetCapturedStdout();
	testing::internal::CaptureStderr();
	const InstACE_MAG_4min copy(mag);
	InstACE_MAG_4min assigned;
	assigned = mag;
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(said.find("not implemented"), std::string::npos)												<< said;
	EXPECT_EQ(copy.observations.numElements, 1u);
	EXPECT_EQ(assigned.observations.numElements, 1u);
	EXPECT_EQ(assigned.spacecraft, &craft);
}

TEST_F(ACEplasma, AnInstrumentPlacesItselfByItsRecords)
{
	const fs::path dir = fs::temp_directory_path() / ("hyperpac_test_ace_sweswi_" + std::to_string(getpid()));
	fs::create_directories(dir);
	{
		std::ofstream out(dir / "sweswi_2007");
		out << "BEGIN DATA\n" << plasmaLine("2007.50") << "\n";
	}
	InstACE_SWESWI sweswi(dir.string());
	sweswi.loadObservationsVirtual(hcDate(2007.4, HC_UTC, HC_GREGORIAN), hcDate(2007.6, HC_UTC, HC_GREGORIAN));
	ASSERT_EQ(sweswi.observations.numElements, 1u);
	const hcDate when(2007.50, HC_UTC, HC_GREGORIAN);
	EXPECT_NEAR((sweswi.getPos(when) - GSE2HAE(Vec3D(1.5E9, 0.0, 0.0), when)).length(), 0.0, 1.0)		<< "its record's, at its date";
	fs::remove_all(dir);
}

TEST(ObsACE_, TheirVelocityBaseIsAlignedAsItsTypeNeeds)
{
	// IN15 (refactor/BUGS.md): the second base, ObservationVelocity, was placed by its fields' alignment (8) at offset
	// 24 - its type needs 16 (hcDate's int128): UBSan, "constructor call on misaligned address" (as IN12)
	const ObsACE_SWESWI sweswi;
	const ObsACE_SWEPAM_full swepam;
	const auto offset = [](const ObservationVelocity &base) { return reinterpret_cast<std::uintptr_t>(&base) % alignof(ObservationVelocity); };
	EXPECT_EQ(offset(sweswi), 0u);
	EXPECT_EQ(offset(swepam), 0u);
}

// ---- the contract after the refactoring (pass F) ----

static_assert(!std::is_convertible_v<std::string, ObsACE_SWEPAM_full> && !std::is_convertible_v<std::string, ObsACE_SWESWI>
			  && !std::is_convertible_v<std::string, ObsACE_MAG_4min>, "a line is read on purpose");
static_assert(!std::is_convertible_v<std::string, InstACE_MAG_4min>, "a directory is no instrument");
static_assert(std::is_copy_constructible_v<InstACE_SWESWI> && std::is_copy_assignable_v<InstACE_SWEPAM_full>);
static_assert(std::is_same_v<decltype(std::declval<const ObsACE_SWESWI &>().clone()), ObsACE_SWESWI *>);

TEST(ObsACE_, ARecordWithoutSpiceIsWrittenAndReadBack)
{
	// a record made as the compilation reader makes them, its values set: SWESWI's own fields after SWEPAM's columns
	ObsACE_SWESWI written;
	written.date = hcDate(2007.5, HC_UTC, HC_GREGORIAN);
	written.instrument = INST_ACE_SWESWI;
	written.speedProt = 400000.0;
	written.ACEepoch = 100000.0;
	written.velProton_GSM = Vec3D(1.0, 2.0, 3.0);
	written.posGSE = Vec3D(4.0, 5.0, 6.0);
	written.n64 = 7;
	written.qualflag = true;
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_ace_f_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	std::ifstream in(file, std::ios::binary);
	ObsACE_SWESWI read;
	ASSERT_TRUE(read.importBinary(in, sizeof(hcFloat)));
	EXPECT_EQ(read.date, written.date);
	EXPECT_EQ(read.speedProt, 400000.0);
	EXPECT_EQ(read.ACEepoch, 100000.0);
	EXPECT_EQ(read.velProton_GSM, Vec3D(1.0, 2.0, 3.0));
	EXPECT_EQ(read.posGSE, Vec3D(4.0, 5.0, 6.0));
	EXPECT_EQ(read.n64, 7);
	EXPECT_TRUE(read.qualflag);
	fs::remove(file);
}

TEST(ObsACE_, ACloneIsOfItsKind)
{
	ObsACE_MAG_4min mag(magLine(), craftAt);
	const std::unique_ptr<Observation> copy(static_cast<const Observation &>(mag).clone());
	const auto *same = dynamic_cast<const ObsACE_MAG_4min *>(copy.get());
	ASSERT_NE(same, nullptr);
	EXPECT_EQ(same->B, mag.B);
}

TEST(InstACE_, ADumpPrintsItsKinds)
{
	testing::internal::CaptureStdout();
	InstACE_MAG_4min().dump();
	InstACE_SWESWI().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("InstrumentMagnetometer"), std::string::npos)										<< "through its parent: " << said;
	EXPECT_NE(said.find("InstrumentXuBorovsky"), std::string::npos)										<< said;
}
