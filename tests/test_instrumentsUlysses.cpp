// Tests for src/instrumentsUlysses — Ulysses' instruments and their records: SWICS (ion composition), SWOOPS (solar
// wind plasma) and VHM/FGM (magnetic field). Scene 2 makes the three and asks SWICS's speed every frame.
// Characterization first, against the code as it was (refactor/units/src/instrumentsUlysses/plan.md); the findings
// are pinned as they are, and their fixes change these pins. The data files are not in the repository: the lines
// are built from their columns as the parsers read them.

#include <gtest/gtest.h>

#include "src/instrumentsUlysses.h"
#include "engine/hcSpacecraft.h"

#include <cmath>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

// a SWICS line: a leading blank, the date (year, day of year, hour, minute, second), then for alpha, C6+, O6+, Ne8+,
// Mg10+, Si9+, Si10+ and Fe11+ each a density, a speed (km/s) and a temperature (K) - here 6 ... 29, the column
std::string swicsLine(const std::string &date = "1995 001 12 00 00")
{
	std::string line = " " + date;
	for (int column = 6; column <= 29; ++column)
		line += " " + std::to_string(column);
	return line;
}

// a SWOOPS line: a leading blank, year (two digits), day of year, hour, minute, second, distance (AU), heliographic
// latitude and longitude (deg), proton and alpha density (1/cm^3), two temperatures (K), the velocity in RTN (km/s),
// a quality condition
std::string swoopsLine(const std::string &longitude = "0.0", const std::string &date = "95 001 12 00 00")
{
	return " " + date + " 1.340 10.0 " + longitude + " 2.50 0.100 100000 90000 400.0 0.0 0.0 1";
}

// a VHM/FGM line: year (two digits), day of year, hour (fractional), the field in RTN (nT), its mean magnitude, the
// number of vectors averaged; with or without a leading blank
std::string vhmLine(bool leadingBlank = true, const std::string &hour = "12.5")
{
	return std::string(leadingBlank ? " " : "") + "95 001 " + hour + " 3.0 0.0 0.0 3.2 120";
}

const Vec3D craftAt(120.0 * r_sol, 170.0 * r_sol, 20.0 * r_sol);		// about an AU from the Sun, off every axis

struct Fixed : hcSpacecraft
{
	Vec3D getPos(const hcDate &) const override { return craftAt; }
};

hcDate ut(long yr, uint doy, uint h, uint m, uint s) { return hcDate(yr, doy, h, m, s, HC_UTC); }

double cosine(const Vec3D &a, const Vec3D &b) { return (a * b) / (a.length() * b.length()); }

}	// namespace

class Ulysses : public ::testing::Test
{
protected:
	fs::path dir = fs::temp_directory_path() / ("hyperpac_test_ulysses_" + std::to_string(getpid()));
	Fixed craft;
	void SetUp() override { fs::create_directories(dir); }
	void TearDown() override { fs::remove_all(dir); }
	std::string file(const std::string &name, const std::vector<std::string> &lines)
	{
		std::ofstream out(dir / name);
		for (const std::string &line : lines)
			out << line << "\n";
		return (dir / name).string();
	}
};

// ---- the records ----

TEST(ObsULYSSES_SWICS_, ALineGivesTheIonsInSI)
{
	const ObsULYSSES_SWICS obs(swicsLine());
	EXPECT_EQ(obs.instrument, INST_ULYSSES_SWICS);
	EXPECT_EQ(obs.date, ut(1995, 0, 12, 0, 0))																<< "UL12: the file's UT, read as TT";
	EXPECT_DOUBLE_EQ(obs.densAlpha, 6.0 / 1E6);
	EXPECT_DOUBLE_EQ(obs.velAlpha, 7000.0)																<< "km/s to m/s";
	EXPECT_DOUBLE_EQ(obs.tempAlpha, 8.0);
	EXPECT_DOUBLE_EQ(obs.densC6, 9.0);
	EXPECT_DOUBLE_EQ(obs.velFE11, 28000.0);
	EXPECT_DOUBLE_EQ(obs.tempFE11, 29.0);
	EXPECT_DOUBLE_EQ(obs.speed, obs.velAlpha)																<< "the alpha particles' speed";
}

TEST(ObsULYSSES_SWICS_, ItsTextIsItsLine)
{
	// UL14 (refactor/BUGS.md): it returned "ObservationUSWICS::toString not implemented"
	const ObsULYSSES_SWICS obs(swicsLine("1995 032 06 07 08"));
	const ObsULYSSES_SWICS again(obs.toString());
	EXPECT_EQ(again.date, obs.date)																		<< obs.toString();
	EXPECT_DOUBLE_EQ(again.densAlpha, obs.densAlpha);
	EXPECT_DOUBLE_EQ(again.velC6, obs.velC6);
	EXPECT_DOUBLE_EQ(again.tempFE11, obs.tempFE11);
	EXPECT_DOUBLE_EQ(again.speed, obs.speed);
}

TEST(ObsULYSSES_SWICS_, RecordsAverageEveryIon)
{
	ObsULYSSES_SWICS a(swicsLine()), b(swicsLine());
	b.velO6 = 3.0 * a.velO6;
	b.tempSI9 = 0.0;
	a += b;
	a /= 2;
	EXPECT_DOUBLE_EQ(a.velO6, 2.0 * 13000.0);
	EXPECT_DOUBLE_EQ(a.tempSI9, 23.0 / 2.0)																<< "a zero is a value here";
	EXPECT_DOUBLE_EQ(a.speed, 7000.0);
}

TEST(ObsULYSSES_SWOOPS_, ALineGivesThePlasma)
{
	const ObsULYSSES_SWOOPS obs(swoopsLine(), craftAt);
	EXPECT_EQ(obs.instrument, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(obs.date, ut(1995, 0, 12, 0, 0))																<< "UL12: the file's UT, read as TT";
	EXPECT_DOUBLE_EQ(obs.densProt, 2.5E6)																	<< "UL3: 1/cm^3 to 1/m^3, it multiplied by 1E-6";
	EXPECT_DOUBLE_EQ(obs.densAlpha, 0.1E6);
	EXPECT_DOUBLE_EQ(obs.tempLarge, 100000.0);
	EXPECT_DOUBLE_EQ(obs.tempSmall, 90000.0);
	EXPECT_TRUE(obs.condition);
	EXPECT_NEAR(obs.velocity.length(), 400000.0, 1E-6)														<< "a rotation of the RTN velocity";
	EXPECT_DOUBLE_EQ(obs.getSpeed(), obs.velocity.length());
	EXPECT_DOUBLE_EQ(obs.speed, 400000.0)																	<< "UL4: it was computed before the velocity";
	EXPECT_EQ(obs.velRTN, Vec3D(400000.0, 0.0, 0.0))														<< "the file's";
	EXPECT_NEAR(obs.posHG[0], 1.34 * AU, 1.0)																<< "the file's position, heliographic";
	EXPECT_NEAR(obs.posHG[1], 10.0 * deg2rad, 1E-12);
	EXPECT_NEAR(obs.posHG[2], 0.0, 1E-12);
}

TEST(ObsULYSSES_SWOOPS_, TheVelocityIsTurnedAtTheCraftsPosition)
{
	// UL5: the RTN frame was built from (r, 90 - latitude, longitude), degrees and all, read as HAE cartesian - radial
	// wind came out along HAE x wherever the craft was
	const ObsULYSSES_SWOOPS here(swoopsLine(), craftAt), opposite(swoopsLine(), -1.0 * craftAt);
	EXPECT_NEAR(cosine(here.velocity, craftAt), 1.0, 1E-9)													<< "radial: along the craft's position";
	EXPECT_NEAR(cosine(opposite.velocity, craftAt), -1.0, 1E-9);
	EXPECT_EQ(here.pos_HAE, craftAt);
}

TEST(ObsULYSSES_SWOOPS_, WithoutTheCraftsPositionThereIsNoVelocityInHAE)
{
	const ObsULYSSES_SWOOPS obs(swoopsLine());
	EXPECT_EQ(obs.velocity, Vec3D(0.0, 0.0, 0.0));
	EXPECT_DOUBLE_EQ(obs.speed, 400000.0)																	<< "the speed is the frame's own";
}

TEST(ObsULYSSES_SWOOPS_, ItsTextIsItsLine)
{
	// unpackSWOOPS writes the yearly files the instrument reads through toString(): it wrote the turned velocity into
	// the RTN columns, which a reading turned again
	const std::string line = " 95 001 12 00 00 1.340 10.0 50.0 2.50 0.100 100000 90000 400.0 20.0 5.0 1";
	const ObsULYSSES_SWOOPS obs(line, craftAt);
	const ObsULYSSES_SWOOPS again(obs.toString(), craftAt);
	EXPECT_EQ(again.date, obs.date);
	EXPECT_DOUBLE_EQ(again.densProt, obs.densProt);
	EXPECT_DOUBLE_EQ(again.tempLarge, obs.tempLarge);
	EXPECT_EQ(again.condition, obs.condition);
	EXPECT_NEAR((again.velRTN - obs.velRTN).length(), 0.0, 1E-6);
	EXPECT_NEAR((again.velocity - obs.velocity).length(), 0.0, 1E-6);
	EXPECT_NEAR(again.posHG[2], 50.0 * deg2rad, 1E-9);
}

TEST(ObsULYSSES_SWOOPS_, ItsTextKeepsTheSigns)
{
	// UL16: zero-filled to a width before the sign - a southern latitude and a negative component, "0-10" and "00-5",
	// read back as 0 in the yearly files unpackSWOOPS writes
	const std::string line = " 95 001 12 00 00 1.340 -10.0 -50.0 2.50 0.100 100000 90000 400.0 -20.0 -5.0 1";
	const ObsULYSSES_SWOOPS obs(line, craftAt);
	const ObsULYSSES_SWOOPS again(obs.toString(), craftAt);
	EXPECT_NEAR(again.posHG[1], -10.0 * deg2rad, 1E-9)													<< obs.toString();
	EXPECT_NEAR(again.posHG[2], -50.0 * deg2rad, 1E-9);
	EXPECT_NEAR((again.velRTN - obs.velRTN).length(), 0.0, 1E-6);
}

TEST(ObsULYSSES_SWOOPS_, RecordsAverageTheirConditionByAnd)
{
	ObsULYSSES_SWOOPS a(swoopsLine()), b(swoopsLine());
	b.condition = false;
	b.densProt = 3.0 * a.densProt;
	a += b;
	a /= 2;
	EXPECT_FALSE(a.condition);
	EXPECT_DOUBLE_EQ(a.densProt, 2.0 * 2.5E6);
}

TEST(ObsULYSSES_VHMFGM_, ALineGivesTheFieldInHAE)
{
	const ObsULYSSES_VHMFGM obs(vhmLine(), craftAt);
	EXPECT_EQ(obs.instrument, INST_ULYSSES_VHMFGM);
	EXPECT_EQ(obs.date, ut(1995, 0, 12, 30, 0))																<< "fractional hours; UL12: UT, read as TT";
	EXPECT_NEAR(obs.B.length(), 3.0E-9, 1E-21)																<< "nT to T";
	EXPECT_NEAR(cosine(obs.B, craftAt), 1.0, 1E-9)															<< "radial: along the craft's position";
	EXPECT_DOUBLE_EQ(obs.mag, 3.2);
	EXPECT_EQ(obs.num, 120u);
	const ObsULYSSES_VHMFGM unblanked(vhmLine(false), craftAt);
	EXPECT_EQ(unblanked.date, obs.date)																	<< "with or without a leading blank";
	EXPECT_EQ(unblanked.num, 120u);
}

TEST(ObsULYSSES_VHMFGM_, RecordsAverageTheMagnitudeAndCountTheVectors)
{
	ObsULYSSES_VHMFGM a(vhmLine(), craftAt), b(vhmLine(), craftAt);
	b.mag = 4.8;
	a += b;
	a /= 2;
	EXPECT_DOUBLE_EQ(a.mag, 4.0);
	EXPECT_EQ(a.num, 240u)																				<< "the vectors behind the average";
}

TEST(ObsULYSSES_, ADefaultRecordHoldsZeros)
{
	// UL1 (refactor/BUGS.md): what the compilation reader makes - its own fields were left uninitialised, and copying
	// its bool undefined (UBSan)
	const ObsULYSSES_SWOOPS swoops;
	const ObsULYSSES_SWOOPS copy(swoops);
	EXPECT_FALSE(copy.condition);
	EXPECT_EQ(copy.densProt, 0.0);
	EXPECT_EQ(copy.tempSmall, 0.0);
	const ObsULYSSES_SWICS swics;
	EXPECT_EQ(swics.densAlpha, 0.0);
	EXPECT_EQ(swics.velFE11, 0.0);
	EXPECT_EQ(swics.tempO6, 0.0);
	const ObsULYSSES_VHMFGM vhm;
	EXPECT_EQ(vhm.mag, 0.0);
	EXPECT_EQ(vhm.num, 0u);
}

TEST(ObsULYSSES_, AShortLineIsNoRecord)
{
	// UL15: the check asked strParser for an empty last field, which it never gives ("\n" past the last one) - a
	// file's header became a record of zeros
	testing::internal::CaptureStderr();
	const ObsULYSSES_SWOOPS swoops(" a header");
	const ObsULYSSES_SWICS swics(" 1995 001 12 00 00 1 2 3");
	const ObsULYSSES_VHMFGM vhm(" 95 001 12.5 3.0", craftAt);
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(swoops.instrument, INST_NONE);
	EXPECT_EQ(swics.instrument, INST_NONE);
	EXPECT_EQ(vhm.instrument, INST_NONE);
	EXPECT_NE(said.find("a header"), std::string::npos)														<< said;
	EXPECT_EQ(ObsULYSSES_SWOOPS("").instrument, INST_NONE)													<< "an empty line, quietly";
}

TEST(ObsULYSSES_, ACloneIsOfItsKind)
{
	const ObsULYSSES_SWOOPS obs(swoopsLine("50.0"), craftAt);
	const std::unique_ptr<Observation> copy(static_cast<const Observation &>(obs).clone());
	const auto *same = dynamic_cast<const ObsULYSSES_SWOOPS *>(copy.get());
	ASSERT_NE(same, nullptr);
	EXPECT_DOUBLE_EQ(same->tempSmall, 90000.0);
	EXPECT_EQ(same->velocity, obs.velocity);
}

// ---- the instruments ----

TEST(InstULYSSES_, TheirIds)
{
	EXPECT_EQ(InstULYSSES_SWICS().id, INST_ULYSSES_SWICS);
	EXPECT_EQ(InstULYSSES_SWOOPS().id, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(InstULYSSES_VHMFGM().id, INST_ULYSSES_VHMFGM)												<< "UL13: it was SWOOPS's";
}

TEST_F(Ulysses, AnInstrumentLoadsThePeriodsRecords)
{
	file("swics95.dat", {swicsLine("1995 001 12 00 00"), swicsLine("1995 002 12 00 00"), swicsLine("1995 003 12 00 00")});
	InstULYSSES_SWICS swics(dir.string(), &craft);
	swics.loadObservationsVirtual(ut(1995, 0, 18, 0, 0), ut(1995, 1, 18, 0, 0));
	ASSERT_EQ(swics.observations.numElements, 1u);
	EXPECT_EQ(swics.observations[0].date, ut(1995, 1, 12, 0, 0));
	EXPECT_DOUBLE_EQ(swics.getSpeed(ut(1995, 1, 13, 0, 0)), 7000.0)										<< "within six hours: no sample period";
}

TEST_F(Ulysses, TheSwoopsFilesAreNamedByYear)
{
	file("1995", {swoopsLine("0.0", "95 001 12 00 00"), swoopsLine("0.0", "95 002 12 00 00")});
	file("1996", {swoopsLine("0.0", "96 001 12 00 00")});
	InstULYSSES_SWOOPS swoops(dir.string(), &craft);
	swoops.loadObservationsVirtual(ut(1995, 0, 0, 0, 0), ut(1995, 364, 0, 0, 0));
	EXPECT_EQ(swoops.observations.numElements, 2u);
}

TEST_F(Ulysses, TheMagnetometerTakesTheCraftsPosition)
{
	file("vhm95.dat", {vhmLine(true, "12.5"), vhmLine(true, "13.5")});
	InstULYSSES_VHMFGM vhm(dir.string(), &craft);
	vhm.loadObservationsVirtual(ut(1995, 0, 0, 0, 0), ut(1995, 1, 0, 0, 0));
	ASSERT_EQ(vhm.observations.numElements, 2u);
	EXPECT_NEAR(cosine(dynamic_cast<ObsULYSSES_VHMFGM &>(vhm.observations[0]).B, craftAt), 1.0, 1E-9);
}

TEST_F(Ulysses, TheSwoopsVelocityTakesTheCraftsPosition)
{
	file("1995", {swoopsLine("0.0", "95 001 12 00 00")});
	InstULYSSES_SWOOPS swoops(dir.string(), &craft);
	swoops.loadObservationsVirtual(ut(1995, 0, 0, 0, 0), ut(1995, 364, 0, 0, 0));
	ASSERT_EQ(swoops.observations.numElements, 1u);
	EXPECT_NEAR(cosine(dynamic_cast<ObsULYSSES_SWOOPS &>(swoops.observations[0]).velocity, craftAt), 1.0, 1E-9);
}

TEST_F(Ulysses, ACompilationKeepsTheWholeRecords)
{
	// UL2 (refactor/BUGS.md): no binary I/O of their own - a compilation kept the bases' fields only
	file("1995", {" 95 001 12 00 00 1.340 -10.0 50.0 2.50 0.100 100000 90000 400.0 20.0 5.0 1"});
	file("swics95.dat", {swicsLine()});
	file("vhm95.dat", {vhmLine()});
	const hcDate start = ut(1995, 0, 0, 0, 0), end = ut(1995, 1, 0, 0, 0);

	InstULYSSES_SWOOPS swoops(dir.string(), &craft);
	swoops.loadObservationsVirtual(start, end);
	ASSERT_TRUE(swoops.exportBinary((dir / "swoops.bin").string()));
	InstULYSSES_SWOOPS swoopsRead(dir.string(), &craft);
	ASSERT_TRUE(swoopsRead.importBinary((dir / "swoops.bin").string(), &craft));
	const auto &written = dynamic_cast<const ObsULYSSES_SWOOPS &>(swoops.observations[0]);
	const auto &read = dynamic_cast<const ObsULYSSES_SWOOPS &>(swoopsRead.observations[0]);
	EXPECT_EQ(read.densProt, written.densProt);
	EXPECT_EQ(read.densAlpha, written.densAlpha);
	EXPECT_EQ(read.tempLarge, written.tempLarge);
	EXPECT_EQ(read.tempSmall, written.tempSmall);
	EXPECT_EQ(read.condition, written.condition);
	EXPECT_EQ(read.pos_HAE, written.pos_HAE);
	EXPECT_EQ(read.posHG, written.posHG);
	EXPECT_EQ(read.velRTN, written.velRTN);
	EXPECT_EQ(read.velocity, written.velocity);
	EXPECT_EQ(read.speed, written.speed);

	InstULYSSES_SWICS swics(dir.string(), &craft);
	swics.loadObservationsVirtual(start, end);
	ASSERT_TRUE(swics.exportBinary((dir / "swics.bin").string()));
	InstULYSSES_SWICS swicsRead(dir.string(), &craft);
	ASSERT_TRUE(swicsRead.importBinary((dir / "swics.bin").string(), &craft));
	const auto &ions = dynamic_cast<const ObsULYSSES_SWICS &>(swicsRead.observations[0]);
	EXPECT_DOUBLE_EQ(ions.densAlpha, 6.0 / 1E6);
	EXPECT_DOUBLE_EQ(ions.velO6, 13000.0);
	EXPECT_DOUBLE_EQ(ions.tempFE11, 29.0);

	InstULYSSES_VHMFGM vhm(dir.string(), &craft);
	vhm.loadObservationsVirtual(start, end);
	ASSERT_TRUE(vhm.exportBinary((dir / "vhm.bin").string()));
	InstULYSSES_VHMFGM vhmRead(dir.string(), &craft);
	ASSERT_TRUE(vhmRead.importBinary((dir / "vhm.bin").string(), &craft));
	const auto &field = dynamic_cast<const ObsULYSSES_VHMFGM &>(vhmRead.observations[0]);
	EXPECT_DOUBLE_EQ(field.mag, 3.2);
	EXPECT_EQ(field.num, 120u);
}

TEST_F(Ulysses, AnOldCompilationIsMadeAgainFromTheData)
{
	// UL2: a compilation written before the records kept their own fields is refused, and the data loaded again
	file("1995", {swoopsLine("0.0", "95 001 12 00 00")});
	const hcDate start = ut(1995, 0, 0, 0, 0), end = ut(1995, 1, 0, 0, 0);
	std::stringstream name;
	name.precision(2);
	name << std::fixed << dir.string() << "/compilations/" << start.toString() << "_to_" << end.toString() << "_cad" << 0.0;
	fs::create_directories(dir / "compilations");
	{
		std::ofstream out(name.str(), std::ios::binary);		// the header, then the velocity record only
		const uint sizeofFloat = sizeof(hcFloat), len = static_cast<uint>(dir.string().size()), numEl = 1;
		const int id = INST_ULYSSES_SWOOPS;
		const hcFloat period = 0.0;
		out.write(reinterpret_cast<const char *>(&sizeofFloat), sizeof(uint));
		out.write(reinterpret_cast<const char *>(&id), sizeof(int));
		out.write(reinterpret_cast<const char *>(&period), sizeof(hcFloat));
		out.write(reinterpret_cast<const char *>(&len), sizeof(uint));
		out.write(dir.string().data(), len);
		out.write(reinterpret_cast<const char *>(&numEl), sizeof(uint));
		const ObsULYSSES_SWOOPS old(swoopsLine("0.0", "95 001 12 00 00"), craftAt);
		ASSERT_TRUE(old.ObservationVelocity::exportBinary(out));
	}
	InstULYSSES_SWOOPS swoops(dir.string(), &craft);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool loaded = swoops.loadObservations(start, end);
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(loaded);
	ASSERT_EQ(swoops.observations.numElements, 1u);
	EXPECT_DOUBLE_EQ(dynamic_cast<const ObsULYSSES_SWOOPS &>(swoops.observations[0]).densProt, 2.5E6)	<< "the data's, not the old record's";
}

TEST_F(Ulysses, AnInstrumentsCopyAndAssignmentAreTheInstrument)
{
	// UL14 (refactor/BUGS.md): the copy printed "not implemented" (its bases copied), the assignment copied nothing
	file("swics95.dat", {swicsLine()});
	InstULYSSES_SWICS swics(dir.string(), &craft);
	swics.loadObservationsVirtual(ut(1995, 0, 0, 0, 0), ut(1995, 1, 0, 0, 0));
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const InstULYSSES_SWICS copy(swics);
	InstULYSSES_SWICS assigned;
	assigned = swics;
	InstULYSSES_VHMFGM vhm;
	vhm = InstULYSSES_VHMFGM(dir.string(), &craft);
	const std::string said = testing::internal::GetCapturedStderr() + testing::internal::GetCapturedStdout();
	EXPECT_EQ(said.find("not implemented"), std::string::npos)												<< said;
	EXPECT_EQ(copy.observations.numElements, 1u);
	EXPECT_EQ(assigned.observations.numElements, 1u);
	EXPECT_EQ(assigned.spacecraft, &craft);
	EXPECT_EQ(assigned.id, INST_ULYSSES_SWICS);
	EXPECT_EQ(vhm.spacecraft, &craft);
}

// ---- unpackSWOOPS, parked ----

TEST_F(Ulysses, TheArchiveIsUnpackedIntoYearlyFiles)
{
	if(!fs::exists("/usr/bin/zip") || !fs::exists("/usr/bin/unzip"))
		GTEST_SKIP() << "zip and unzip are needed";
	const fs::path packed = dir / "packed", out = dir / "out";
	fs::create_directories(packed);
	fs::create_directories(out);
	{
		std::ofstream daily(packed / "u95001bam.dat");			// a header, then two records out of order
		daily << " yr doy hr mn sc\n" << swoopsLine("0.0", "95 001 13 00 00") << "\n" << swoopsLine("0.0", "95 001 12 00 00") << "\n";
	}
	const std::string zip = "cd '" + packed.string() + "' && zip -q bamion95.zip u95001bam.dat && rm u95001bam.dat";
	ASSERT_EQ(std::system(zip.c_str()), 0);
	std::ofstream(packed / "x;touch pwned;bamion95.zip") << "x";	// a name that only contains an archive's
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool unpacked = unpackSWOOPS(packed.string(), out.string());
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(unpacked);
	EXPECT_FALSE(fs::exists(packed / "pwned"))															<< "no shell";
	EXPECT_FALSE(fs::exists("pwned"));
	std::ifstream yearly(out / "1995");
	std::string first, second, third;
	ASSERT_TRUE(std::getline(yearly, first));
	ASSERT_TRUE(std::getline(yearly, second));
	EXPECT_FALSE(std::getline(yearly, third))															<< "the header is no record";
	EXPECT_EQ(ObsULYSSES_SWOOPS(first).date, ut(1995, 0, 12, 0, 0))									<< "by date";
	EXPECT_DOUBLE_EQ(ObsULYSSES_SWOOPS(second).densProt, 2.5E6);
	EXPECT_FALSE(fs::exists(out / "1996"))																<< "only the years it has";
}

// ---- the contract after the refactoring (pass F) ----

static_assert(!std::is_convertible_v<std::string, ObsULYSSES_SWICS> && !std::is_convertible_v<std::string, ObsULYSSES_SWOOPS>
			  && !std::is_convertible_v<std::string, ObsULYSSES_VHMFGM>, "a line is read on purpose");
static_assert(!std::is_convertible_v<std::string, InstULYSSES_SWICS>, "a directory is no instrument");
static_assert(std::is_copy_constructible_v<InstULYSSES_SWOOPS> && std::is_copy_assignable_v<InstULYSSES_VHMFGM>);
static_assert(std::is_same_v<decltype(std::declval<const ObsULYSSES_SWOOPS &>().clone()), ObsULYSSES_SWOOPS *>);

TEST(ObsULYSSES_, AddingARecordOfAnotherKindThrows)
{
	// the pointer cast's null was dereferenced once the base's part had passed: a speed record into SWICS's
	ObsULYSSES_SWICS swics(swicsLine());
	EXPECT_THROW(swics += ObservationSpeed(), std::bad_cast);
	ObsULYSSES_SWOOPS swoops(swoopsLine(), craftAt);
	EXPECT_THROW(swoops += ObservationVelocity(), std::bad_cast);
	ObsULYSSES_VHMFGM vhm(vhmLine(), craftAt);
	EXPECT_THROW(vhm += ObservationMagnetometer(), std::bad_cast);
}

TEST_F(Ulysses, ARecordCutShortIsNotRead)
{
	const ObsULYSSES_SWOOPS written(swoopsLine(), craftAt);
	{
		std::ofstream out(dir / "record", std::ios::binary);
		ASSERT_TRUE(written.exportBinary(out));
	}
	std::string bytes;
	{
		std::ifstream in(dir / "record", std::ios::binary);
		bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	}
	std::ofstream(dir / "short", std::ios::binary) << bytes.substr(0, bytes.size() - 1);
	std::ifstream in(dir / "short", std::ios::binary);
	ObsULYSSES_SWOOPS read;
	EXPECT_FALSE(read.importBinary(in, sizeof(hcFloat)))												<< "the condition's byte missing";
}

TEST(ObsULYSSES_, ADumpPrintsItsKinds)
{
	testing::internal::CaptureStdout();
	ObsULYSSES_SWOOPS(swoopsLine(), craftAt).dump();
	InstULYSSES_SWOOPS().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("ObsULYSSES_SWOOPS"), std::string::npos);
	EXPECT_NE(said.find("InstrumentVelocity"), std::string::npos)										<< "through its parent: " << said;
}
