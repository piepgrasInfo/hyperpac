// Tests for src/instrument — in-situ observations (magnetic field, solar wind speed, velocity, proton density and
// temperature, images) and the instruments that hold them: found by date, averaged into longer samples, kept in
// binary compilations; and the coronagraph Imager's configuration. Ulysses' instruments are live in scene 2.
// Characterization first, against the code as it was (refactor/units/src/instrument/plan.md); the findings are
// pinned as they are, and their fixes change these pins.

#include <gtest/gtest.h>

#include "src/instrument.h"
#include "src/instrumentsUlysses.h"
#include "engine/hcSpacecraft.h"
#include "src/magline.h"

#include <climits>
#include <cmath>
#include <compare>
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

const hcDate t0(2007, 0, 0, 0, 0, 0);
hcDate at(long seconds) { return t0 + static_cast<int128>(seconds) * hcDate::facSec; }
long secondsOf(const Observation *obs) { return obs ? static_cast<long>((obs->date - t0) / hcDate::facSec) : -1; }

// an instrument whose observations the test puts in
class Probe : public InstrumentSpeed
{
public:
	uint loads = 0;		// how often loadObservationsVirtual ran
	Probe(hcFloat period, const std::string &directory, hcSpacecraft *mount, instrumentID id = INST_ULYSSES_SWOOPS)
		: Instrument(id, period, directory, mount), InstrumentSpeed(id, period, directory, mount) {}
	std::unique_ptr<Observation> newObservation() const override { return std::make_unique<ObsULYSSES_SWOOPS>(); }
	void loadObservationsVirtual(const hcDate &, const hcDate &) override
	{
		++loads;
		for (int i = 0; i < 10; ++i)
		{
			auto *obs = new ObsULYSSES_SWOOPS();			// a velocity: its speed is the velocity's length
			obs->densProt = obs->densAlpha = obs->tempLarge = obs->tempSmall = 0.0;	// UL1 (BUGS.md): left unset
			obs->condition = false;
			obs->date = at(60 * i);
			obs->instrument = INST_ULYSSES_SWOOPS;
			obs->speed = 400000.0 + 1000.0 * i;
			obs->velocity = Vec3D(obs->speed, 0.0, 0.0);
			observations.insertElement(*obs);
		}
	}
	void speeds(std::initializer_list<double> values, long period = 60)
	{
		long i = 0;
		for (const double v : values)
		{
			auto *obs = new ObservationSpeed(at(period * i++), INST_ULYSSES_SWOOPS);
			obs->speed = v;
			observations.insertElement(*obs);
		}
	}
};

class Instruments : public ::testing::Test
{
protected:
	fs::path dir = fs::temp_directory_path() / ("hyperpac_test_instrument_" + std::to_string(getpid()));
	hcSpacecraft craft;
	void SetUp() override { fs::create_directories(dir / "obs"); }
	void TearDown() override { fs::remove_all(dir); }
};

template<class T>
std::string bytesOf(T &obs)
{
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_obs_" + std::to_string(getpid()));
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(obs.exportBinary(out));
	}
	std::ifstream in(file, std::ios::binary);
	std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	fs::remove(file);
	return bytes;
}

template<class T>
T readBack(const std::string &bytes, bool *ok = nullptr)
{
	const fs::path file = fs::temp_directory_path() / ("hyperpac_test_obs_in_" + std::to_string(getpid()));
	std::ofstream(file, std::ios::binary) << bytes;
	T read;
	std::ifstream in(file, std::ios::binary);
	const bool result = read.importBinary(in, sizeof(hcFloat));
	if (ok) *ok = result;
	fs::remove(file);
	return read;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// observations

TEST(Observation_, AnObservationIsADateAndAnInstrument)
{
	const Observation a(at(60), INST_ACE_MAG4MIN), b(at(120), INST_ACE_MAG4MIN);
	EXPECT_EQ(a.date, at(60));
	EXPECT_EQ(a.instrument, INST_ACE_MAG4MIN);
	Observation c(a);
	EXPECT_TRUE(c == a);
	EXPECT_TRUE(c < b);
	EXPECT_TRUE(const_cast<Observation &>(b) > c);
	EXPECT_TRUE(c <= const_cast<Observation &>(a));
	EXPECT_TRUE(c >= const_cast<Observation &>(a));
}

TEST(Observation_, TheBaseObservationsTextIsItsDateAndInstrument)
{
	// IN8 (refactor/BUGS.md): it computed the instrument's name and returned ""
	Observation a(hcDate(2007, 0, 0, 1, 0, 0, HC_UTC), INST_ACE_MAG4MIN);
	EXPECT_EQ(a.toString(), hcDate(2007, 0, 0, 1, 0, 0, HC_UTC).toString() + "\t" + getStringFromInstrumentID(INST_ACE_MAG4MIN));
}

TEST(Observation_, AMagnetometerObservationAveragesItsField)
{
	ObservationMagnetometer a(at(0), INST_ACE_MAG4MIN), b(at(60), INST_ACE_MAG4MIN), none(at(120), INST_ACE_MAG4MIN);
	a.B = Vec3D(1.0, 2.0, 3.0);
	b.B = Vec3D(3.0, 4.0, 5.0);
	a += b;
	a /= 2;
	EXPECT_EQ(a.getB()[0], 2.0);
	EXPECT_EQ(a.getB()[2], 4.0);
	a += none;
	EXPECT_EQ(a.getB().length(), 0.0)													<< "a missing value spoils the sum";
	std::unique_ptr<ObservationMagnetometer> copy(b.clone());
	EXPECT_EQ(copy->B[1], 4.0);
	EXPECT_EQ(copy->date, at(60));
}

TEST(Observation_, ASpeedXuBorovskyAndVelocityObservationAverage)
{
	ObservationXuBorovsky x(at(0), INST_ACE_SWEPAM_full), y(at(60), INST_ACE_SWEPAM_full);
	x.speed = 400.0; x.densProton = 4.0; x.tempProton = 1E5;
	y.speed = 500.0; y.densProton = 6.0; y.tempProton = 3E5;
	x += y;
	x /= 2;
	EXPECT_EQ(x.getSpeed(), 450.0);
	EXPECT_EQ(x.getDensity(), 5.0);
	EXPECT_EQ(x.getTemperature(), 2E5);

	ObservationVelocity v(at(0), INST_STEREO_PLASTIC);
	v.velocity = Vec3D(3.0, 4.0, 0.0);
	EXPECT_EQ(v.getSpeed(), 5.0)															<< "the velocity's length";
	EXPECT_EQ(v.getVelocity()[1], 4.0);
}

TEST(Observation_, AVirtualBaseIsAlignedAsItsTypeNeeds)
{
	// IN12 (refactor/BUGS.md): the ABI placed ObservationSpeed, a virtual base, by its own fields' alignment (8);
	// its type needs 16 (hcDate's int128): UBSan reported every access through it
	ObservationXuBorovsky x;
	ObservationVelocity v;
	EXPECT_EQ(reinterpret_cast<std::uintptr_t>(static_cast<ObservationSpeed *>(&x)) % alignof(ObservationSpeed), 0u);
	EXPECT_EQ(reinterpret_cast<std::uintptr_t>(static_cast<ObservationSpeed *>(&v)) % alignof(ObservationSpeed), 0u);
}

TEST(Observation_, TheRecordsAreAsLongAsTheirFields)
{
	Observation o(at(60), INST_ACE_MAG4MIN);
	ObservationMagnetometer m(at(60), INST_ACE_MAG4MIN);
	ObservationSpeed s(at(60), INST_ACE_SWEPAM_full);
	ObservationXuBorovsky x(at(60), INST_ACE_SWEPAM_full);
	ObservationVelocity v(at(60), INST_STEREO_PLASTIC);
	EXPECT_EQ(bytesOf(o).size(), 28u)															<< "the date (24), the instrument (4)";
	EXPECT_EQ(bytesOf(m).size(), 52u)															<< "and B";
	EXPECT_EQ(bytesOf(s).size(), 36u)															<< "and the speed";
	EXPECT_EQ(bytesOf(x).size(), 52u)															<< "and density, temperature";
	EXPECT_EQ(bytesOf(v).size(), 60u)															<< "and the velocity";
}

TEST(Observation_, ARecordIsReadBack)
{
	ObservationMagnetometer m(at(60), INST_ACE_MAG4MIN);
	m.B = Vec3D(1E-9, -2E-9, 3E-9);
	const ObservationMagnetometer mr = readBack<ObservationMagnetometer>(bytesOf(m));
	EXPECT_EQ(mr.date, at(60));
	EXPECT_EQ(mr.instrument, INST_ACE_MAG4MIN);
	EXPECT_EQ(mr.B[1], -2E-9);

	ObservationXuBorovsky x(at(120), INST_ACE_SWEPAM_full);
	x.speed = 450000.0; x.densProton = 5E6; x.tempProton = 1E5;
	ObservationXuBorovsky xr = readBack<ObservationXuBorovsky>(bytesOf(x));
	EXPECT_EQ(xr.getSpeed(), 450000.0);
	EXPECT_EQ(xr.getTemperature(), 1E5);

	ObservationVelocity v(at(180), INST_STEREO_PLASTIC);
	v.speed = 5.0; v.velocity = Vec3D(3.0, 4.0, 0.0);
	ObservationVelocity vr = readBack<ObservationVelocity>(bytesOf(v));
	EXPECT_EQ(vr.velocity[0], 3.0);
	EXPECT_EQ(vr.date, at(180));
}

TEST(Observation_, AVelocityRecordCutShortIsNotRead)
{
	// IN5 (refactor/BUGS.md): ObservationVelocity::importBinary returned true, whatever was read
	ObservationVelocity v(at(180), INST_STEREO_PLASTIC);
	bool ok = true;
	testing::internal::CaptureStderr();
	(void)readBack<ObservationVelocity>(bytesOf(v).substr(0, 40), &ok);
	testing::internal::GetCapturedStderr();
	EXPECT_FALSE(ok);
	(void)readBack<ObservationVelocity>(bytesOf(v), &ok);
	EXPECT_TRUE(ok)																				<< "a whole one is";

	ObservationMagnetometer m(at(60), INST_ACE_MAG4MIN);										// nor did the others look
	(void)readBack<ObservationMagnetometer>(bytesOf(m).substr(0, 30), &ok);
	EXPECT_FALSE(ok);
	ObservationXuBorovsky x(at(60), INST_ACE_SWEPAM_full);
	(void)readBack<ObservationXuBorovsky>(bytesOf(x).substr(0, 44), &ok);
	EXPECT_FALSE(ok);
	Observation o(at(60), INST_ACE_MAG4MIN);
	(void)readBack<Observation>(bytesOf(o).substr(0, 26), &ok);
	EXPECT_FALSE(ok);
}

TEST(Observation_, AnImageIsADateAFileAndAnInstrument)
{
	const hcDate oneOClock(2007, 0, 0, 1, 0, 0, HC_UTC);										// the line keeps whole UTC seconds
	ObservationImage image(oneOClock, INST_SOHO_LASCOC2, "c2.fits");
	const std::string line = image.toString();
	EXPECT_NE(line.find("c2.fits"), std::string::npos)										<< line;
	const ObservationImage read(line);
	EXPECT_EQ(read.filename, "c2.fits");
	EXPECT_EQ(read.instrument, INST_SOHO_LASCOC2);
	EXPECT_EQ(read.date - oneOClock, 0);

	const ObservationImage copy(image);
	EXPECT_EQ(copy.filename, "c2.fits")														<< "IN7: the copy dropped the name";
	std::unique_ptr<ObservationImage> cloned(image.clone());
	EXPECT_EQ(cloned->filename, "c2.fits")													<< "and so did clone()";
	ObservationImage assigned(at(0), INST_NONE, "");
	assigned = image;
	EXPECT_EQ(assigned.filename, "c2.fits")													<< "the assignment copies it";
}

//------------------------------------------------------------------------------------------------------------
// an instrument

TEST_F(Instruments, AnInstrumentListsTheFilesOfItsDirectory)
{
	std::ofstream(dir / "obs" / "a.dat") << "x";
	std::ofstream(dir / "obs" / "b.dat") << "x";
	std::ofstream(dir / "obs" / "info") << "x";
	std::ofstream(dir / "obs" / "config") << "x";
	fs::create_directories(dir / "obs" / "compilations");
	const Probe probe(60.0, (dir / "obs").string(), &craft);
	EXPECT_EQ(probe.id, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(probe.samplePeriod, 60.0);
	EXPECT_EQ(probe.spacecraft, &craft);
	EXPECT_EQ(probe.observationFiles.numElements, 2u)											<< "not info, config or directories";
}

TEST_F(Instruments, AnInstrumentWithoutAMountKnowsWhatItIs)
{
	// IN1 (refactor/BUGS.md): init returned before setting anything when there was no mount
	const Probe loose(60.0, (dir / "obs").string(), nullptr);
	EXPECT_EQ(loose.id, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(loose.samplePeriod, 60.0);
	EXPECT_EQ(loose.spacecraft, nullptr);
	testing::internal::CaptureStderr();
	const Vec3D where = const_cast<Probe &>(loose).getPos(at(0));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no spacecraft"), std::string::npos);
	EXPECT_EQ(where.length(), 0.0)																<< "reported, not read through a null pointer";
}

TEST_F(Instruments, ACopiedInstrumentHoldsItsObservationsAndFiles)
{
	// IN7 (refactor/BUGS.md): the copy scanned the directory again and copied no observation
	std::ofstream(dir / "obs" / "a.dat") << "x";
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	std::ofstream(dir / "obs" / "b.dat") << "x";											// after the original listed its files
	const Probe copy(probe);
	EXPECT_EQ(copy.observationFiles.numElements, 1u)											<< "its files, not the directory's now";
	ASSERT_EQ(copy.observations.numElements, 10u);
	EXPECT_NE(&copy.observations[0], &probe.observations[0])									<< "its own";
	EXPECT_NE(dynamic_cast<ObsULYSSES_SWOOPS *>(&copy.observations[3]), nullptr)				<< "of their kind";
	EXPECT_EQ(copy.getSpeed(at(180)), 403000.0);
	EXPECT_EQ(copy.spacecraft, &craft);

	Probe other(30.0, (dir / "obs").string(), &craft);
	other = probe;
	EXPECT_EQ(other.samplePeriod, 60.0);
	EXPECT_EQ(other.observations.numElements, 10u);
}

TEST_F(Instruments, AMissingDirectoryIsReported)
{
	testing::internal::CaptureStderr();
	const Probe probe(60.0, (dir / "none").string(), &craft);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("does not exist"), std::string::npos);
	EXPECT_EQ(probe.observationFiles.numElements, 0u);
}

TEST_F(Instruments, TheObservationAtADateIsTheLatestBeforeIt)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400, 410, 420, 430, 440, 450, 460, 470, 480, 490});						// 0 to 540 s
	EXPECT_EQ(secondsOf(probe.getObservation(at(150), 90.0)), 120);
	EXPECT_EQ(secondsOf(probe.getObservation(at(30), 90.0)), 0);
	EXPECT_EQ(secondsOf(probe.getObservation(at(-1), 90.0)), -1)								<< "before the first: none";
	EXPECT_EQ(probe.getSpeed(at(150)), 420.0)													<< "within 1.5 periods";
}

TEST_F(Instruments, AtASamplesOwnTimeItIsFound)
{
	// IN2 (refactor/BUGS.md): the search gave the sample before at 120, 300, 540 s, and nothing after the last
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400, 410, 420, 430, 440, 450, 460, 470, 480, 490});
	for (long s : {0L, 60L, 120L, 300L, 480L, 540L})
		EXPECT_EQ(secondsOf(probe.getObservation(at(s), 90.0)), s);
	EXPECT_EQ(secondsOf(probe.getObservation(at(570), 90.0)), 540)							<< "the last sample's period";
	EXPECT_EQ(secondsOf(probe.getObservation(at(640), 90.0)), -1)								<< "older than allowed: none";
}

TEST_F(Instruments, TheGettersAskTheObservationOfTheirKind)
{
	class Field : public InstrumentMagnetometer
	{
	public:
		Field(hcSpacecraft *mount) : Instrument(INST_ACE_MAG4MIN, 60.0, "", mount), InstrumentMagnetometer(INST_ACE_MAG4MIN, 60.0, "", mount) {}
		void loadObservationsVirtual(const hcDate &, const hcDate &) override {}
	};
	testing::internal::CaptureStderr();
	Field field(&craft);
	testing::internal::GetCapturedStderr();
	auto *obs = new ObservationMagnetometer(at(0), INST_ACE_MAG4MIN);
	obs->B = Vec3D(1.0, 0.0, 0.0);
	field.observations.insertElement(*obs);
	EXPECT_EQ(field.getB(at(30))[0], 1.0)														<< "the only sample, within 1.5 periods";
	auto *later = new ObservationMagnetometer(at(200), INST_ACE_MAG4MIN);
	later->B = Vec3D(2.0, 0.0, 0.0);
	field.observations.insertElement(*later);
	EXPECT_EQ(field.getB(at(30))[0], 1.0);
	EXPECT_EQ(field.getB(at(100)).length(), 0.0)												<< "older than 1.5 periods: none";
}

TEST_F(Instruments, ACompilationIsWrittenAndReadBack)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));
	// the header, then ten SWOOPS records: a velocity record (60 bytes), three vectors, four values and the condition
	EXPECT_EQ(fs::file_size(file), 24u + (dir / "obs").string().size() + 10u * (60u + 3u * 24u + 4u * 8u + 1u));

	Probe read(0.0, (dir / "obs").string(), &craft);
	ASSERT_TRUE(read.importBinary(file, &craft));
	EXPECT_EQ(read.id, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(read.samplePeriod, 60.0)																<< "the file's";
	ASSERT_EQ(read.observations.numElements, 10u);
	EXPECT_EQ(read.getSpeed(at(150)), 402000.0);
	EXPECT_NE(dynamic_cast<ObsULYSSES_SWOOPS *>(&read.observations[0]), nullptr)			<< "Ulysses' own kind";
}

TEST_F(Instruments, ACompilationThatIsNoneLeavesTheInstrumentAlone)
{
	// IN4 (refactor/BUGS.md): the list was sized from the file before its id was checked - an unknown id left null
	// entries that the next lookup dereferenced; the stream was never checked
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));
	std::string bytes;
	{
		std::ifstream in(file, std::ios::binary);
		bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	}

	Probe read(60.0, (dir / "obs").string(), &craft);
	read.speeds({400, 410});
	std::string unknown = bytes;
	const int lasco = INST_SOHO_LASCOC2;
	unknown.replace(4, sizeof(int), reinterpret_cast<const char *>(&lasco), sizeof(int));		// the id
	std::ofstream((dir / "unknown").string(), std::ios::binary) << unknown;
	std::ofstream((dir / "short").string(), std::ios::binary) << bytes.substr(0, bytes.size() - 30);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(read.importBinary((dir / "unknown").string(), &craft));
	EXPECT_FALSE(read.importBinary((dir / "short").string(), &craft));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(read.observations.numElements, 2u)													<< "as it was";
	EXPECT_EQ(read.getSpeed(at(60)), 410.0);
	EXPECT_EQ(read.samplePeriod, 60.0);
}

TEST_F(Instruments, AnotherInstrumentsCompilationIsRefused)
{
	// the instrument makes the observations its compilation is read into: one of another instrument's would be read
	// as its own kind of record (the base read any known kind, and the instrument became that one)
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));

	Probe read(60.0, (dir / "obs").string(), &craft, INST_ACE_MAG4MIN);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(read.importBinary(file, &craft));
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("no compilation of instrument"), std::string::npos)						<< said;
	EXPECT_EQ(read.id, INST_ACE_MAG4MIN);
	EXPECT_EQ(read.observations.numElements, 0u);
}

TEST_F(Instruments, AnInstrumentThatMakesNoObservationsReadsNoCompilation)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));

	struct Plain : InstrumentSpeed		// the base's newObservation
	{
		Plain(const std::string &directory, hcSpacecraft *mount)
			: Instrument(INST_ULYSSES_SWOOPS, 60.0, directory, mount), InstrumentSpeed(INST_ULYSSES_SWOOPS, 60.0, directory, mount) {}
		void loadObservationsVirtual(const hcDate &, const hcDate &) override {}
	} plain((dir / "obs").string(), &craft);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(plain.importBinary(file, &craft));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(plain.newObservation(), nullptr);
}

TEST_F(Instruments, EachInstrumentMakesItsOwnObservations)
{
	EXPECT_NE(dynamic_cast<ObsULYSSES_SWICS *>(InstULYSSES_SWICS().newObservation().get()), nullptr);
	EXPECT_NE(dynamic_cast<ObsULYSSES_SWOOPS *>(InstULYSSES_SWOOPS().newObservation().get()), nullptr);
	EXPECT_NE(dynamic_cast<ObsULYSSES_VHMFGM *>(InstULYSSES_VHMFGM().newObservation().get()), nullptr);
}

TEST_F(Instruments, ALongDirectoryNameIsWrittenAndReadWhole)
{
	// IN4: the name went through a char[1000] both ways - a longer one over-read on writing, overflowed on reading
	testing::internal::CaptureStderr();
	Probe probe(60.0, "/nowhere/" + std::string(1500, 'd'), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));
	Probe read(60.0, (dir / "obs").string(), &craft);
	EXPECT_TRUE(read.importBinary(file, &craft));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(read.directory, probe.directory);
	EXPECT_EQ(read.observations.numElements, 10u);
}

TEST_F(Instruments, LoadingWritesACompilationAndReadsItTheSecondTime)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	testing::internal::CaptureStdout();
	const bool first = probe.loadObservations(at(0), at(600));
	EXPECT_EQ(probe.loads, 1u);
	Probe again(60.0, (dir / "obs").string(), &craft);
	const bool second = again.loadObservations(at(0), at(600));
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(again.loads, 0u)																	<< "read from the compilation";
	EXPECT_EQ(again.observations.numElements, 10u);
	EXPECT_TRUE(first)																			<< "IN3: it said false when it loaded";
	EXPECT_TRUE(second);
	EXPECT_EQ(fs::is_directory(dir / "obs" / "compilations"), true);
}

TEST_F(Instruments, ACompilationThatCannotBeReadIsMadeAgainFromTheData)
{
	// UL2 (refactor/BUGS.md): a compilation of shorter records - written before a record kept its own fields - is
	// refused by importBinary; loading then took nothing. It loads the data and writes the compilation again
	Probe probe(60.0, (dir / "obs").string(), &craft);
	testing::internal::CaptureStdout();
	ASSERT_TRUE(probe.loadObservations(at(0), at(600)));
	testing::internal::GetCapturedStdout();
	const fs::path compiled = *fs::directory_iterator(dir / "obs" / "compilations");
	std::ofstream(compiled, std::ios::binary | std::ios::trunc) << "an old compilation";

	Probe again(60.0, (dir / "obs").string(), &craft);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool loaded = again.loadObservations(at(0), at(600));
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(loaded);
	EXPECT_EQ(again.loads, 1u)																		<< "from the data";
	EXPECT_EQ(again.observations.numElements, 10u);
	Probe third(60.0, (dir / "obs").string(), &craft);
	ASSERT_TRUE(third.importBinary(compiled.string(), &craft))										<< "written again";
	EXPECT_EQ(third.observations.numElements, 10u);
}

TEST_F(Instruments, AResampledCompilationThatCannotBeReadIsMadeAgain)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400, 410, 420, 430});
	fs::create_directories(dir / "obs" / "compilations");
	testing::internal::CaptureStdout();
	ASSERT_TRUE(probe.resample(120.0));
	testing::internal::GetCapturedStdout();
	const fs::path compiled = *fs::directory_iterator(dir / "obs" / "compilations");
	std::ofstream(compiled, std::ios::binary | std::ios::trunc) << "an old compilation";

	Probe again(60.0, (dir / "obs").string(), &craft);
	again.speeds({400, 410, 420, 430});
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool resampled = again.resample(120.0);
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(resampled);
	ASSERT_EQ(again.observations.numElements, 2u)													<< "resampled from its observations";
	EXPECT_EQ(again.getSpeed(at(0)), 405.0);
}

TEST_F(Instruments, ResamplingAveragesIntoLongerSamples)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400, 410, 420, 430, 440, 450});
	testing::internal::CaptureStdout();
	ASSERT_TRUE(probe.resample(120.0));
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(probe.samplePeriod, 120.0);
	ASSERT_EQ(probe.observations.numElements, 3u);
	EXPECT_EQ(probe.getSpeed(at(0)), 405.0);
	EXPECT_EQ(secondsOf(&probe.observations[1]), 120)											<< "a bin's first sample's date";
	EXPECT_EQ(dynamic_cast<ObservationSpeed &>(probe.observations[2]).speed, 445.0);
	EXPECT_TRUE(fs::exists(dir / "obs" / "compilations"));
}

TEST_F(Instruments, ResamplingKeepsEveryBinItsOwn)
{
	// IN6 (refactor/BUGS.md): the bins went into a list of 2^20 entries by index - past its end beyond that (not run
	// here: a million observations take minutes to insert); now the resampled list itself becomes the instrument's
	Probe probe(1.0, (dir / "obs").string(), &craft);
	for (uint i = 0; i < 3000; ++i)
	{
		auto *obs = new ObservationSpeed(at(i), INST_ULYSSES_SWOOPS);
		obs->speed = 400.0 + i % 2;
		probe.observations.insertElement(*obs);
	}
	testing::internal::CaptureStdout();
	ASSERT_TRUE(probe.resample(2.0));
	testing::internal::GetCapturedStdout();
	ASSERT_EQ(probe.observations.numElements, 1500u);
	EXPECT_EQ(probe.getSpeed(at(2998)), 400.5);
	EXPECT_EQ(probe.observations.numMaxSlots >= probe.observations.numElements, true);
}

TEST_F(Instruments, ResamplingToAShorterPeriodIsRefused)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400, 410});
	testing::internal::CaptureStderr();
	EXPECT_FALSE(probe.resample(30.0));
	testing::internal::GetCapturedStderr();
}

//------------------------------------------------------------------------------------------------------------
// the imager (parked)

TEST_F(Instruments, AnImagersConfigListsItsImages)
{
	const fs::path config = dir / "config";
	{
		std::ofstream out(config);
		out << ObservationImage(at(0), INST_SOHO_LASCOC2, "a.fits").toString() << "\n"
			<< ObservationImage(at(43200), INST_SOHO_LASCOC2, "b.fits").toString() << "\n";
	}
	testing::internal::CaptureStderr();
	const Imager imager(0.1, config.string(), &craft);
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(imager.id, INST_SOHO_LASCOC2);
	EXPECT_EQ(imager.fov, 0.1);
	ASSERT_EQ(imager.observations.numElements, 2u);
	// IN9 (refactor/BUGS.md): it gave the first image within a day, not the nearest
	const ObservationImage *noon = imager.getObservation(at(43200), 86400);
	ASSERT_NE(noon, nullptr);
	EXPECT_EQ(noon->filename, "b.fits");
	EXPECT_EQ(imager.getObservation(at(25200), 86400)->filename, "b.fits")					<< "07:00 is nearer noon";
	EXPECT_EQ(imager.getObservation(at(3600), 86400)->filename, "a.fits");
	EXPECT_EQ(imager.getObservation(at(43200 + 3 * 86400), 86400), nullptr)					<< "none within a day";
	EXPECT_NE(imager.getObservation(at(43200), UINT_MAX), nullptr)							<< "no wrap-around";
}

TEST_F(Instruments, AnImagersConfigLineThatIsNoImageIsSkipped)
{
	// IN9: such a line became an image of 1977 without a file; the directory was "Imager::init TODO"
	const fs::path config = dir / "config";
	{
		std::ofstream out(config);
		out << ObservationImage(at(0), INST_SOHO_LASCOC2, "a.fits").toString() << "\n" << "no image here\n";
	}
	testing::internal::CaptureStderr();
	const Imager imager(0.1, config.string(), &craft);
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(imager.observations.numElements, 1u);
	EXPECT_EQ(imager.directory, dir.string())													<< "the config's";
	EXPECT_EQ(said.find("Imager::init TODO"), std::string::npos)								<< said;
}

TEST_F(Instruments, ACopiedImagerIsTheImager)
{
	// IN7: Imager's copy printed "not implemented" and copied nothing
	const fs::path config = dir / "config";
	std::ofstream(config) << ObservationImage(at(0), INST_SOHO_LASCOC2, "a.fits").toString() << "\n";
	testing::internal::CaptureStderr();
	const Imager imager(0.1, config.string(), &craft);
	testing::internal::GetCapturedStderr();
	testing::internal::CaptureStdout();
	const Imager copy(imager);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(said.find("not implemented"), std::string::npos)									<< said;
	EXPECT_EQ(copy.fov, 0.1);
	EXPECT_EQ(copy.id, INST_SOHO_LASCOC2);
	ASSERT_EQ(copy.observations.numElements, 1u);
	EXPECT_EQ(copy.getObservation(at(0))->filename, "a.fits");
}

TEST_F(Instruments, AConfigIsMadeFromADirectorysTimeStampedFiles)
{
	std::ofstream(dir / "obs" / "c2_2007-01-01T120000Z.fits") << "x";
	std::ofstream(dir / "obs" / "c2_2007-01-02T000000Z.fits") << "x";
	std::ofstream(dir / "obs" / "readme.txt") << "x";
	ASSERT_TRUE(Imager::createConfigFile((dir / "obs").string(), INST_SOHO_LASCOC2));
	std::ifstream in(dir / "obs" / "config");
	std::string first;
	ASSERT_TRUE(std::getline(in, first));
	EXPECT_EQ(ObservationImage(first).date, hcDate(2007, 0, 0, 12, 0, 0, HC_UTC));
	std::string second;
	EXPECT_TRUE(std::getline(in, second));
	EXPECT_FALSE(std::getline(in, second))														<< "the readme is no image";
}

namespace {

// a LASCO file as the archive names it, its observation time in its header
void lascoFile(const fs::path &path, const std::string &timeObs)
{
	hcImageFITS img(2, 2);
	ASSERT_TRUE(img.save(path.string()));
	ASSERT_TRUE(img.writeKeyString("TIME-OBS", "", timeObs));
}

const std::string lascoRegex = ".*([0-9]{4})([0-9]{2})([0-9]{2})_[0-9]*\\.fits";

}	// namespace

TEST_F(Instruments, RenamedObservationsAreCopiedUnderTheirTime)
{
	fs::create_directories(dir / "out");
	lascoFile(dir / "obs" / "c2_20070101_42.fits", "12:30:05.123");
	ASSERT_TRUE(Imager::renameObservations((dir / "obs").string(), (dir / "out").string(), lascoRegex, "c2"));
	const std::string expected = "c2_" + hcDate(2007, 0, 0, 12, 30, 5, HC_UTC).toString() + "_42.fits";	// FITS times are UTC
	EXPECT_TRUE(fs::exists(dir / "out" / expected))													<< expected;
}

TEST_F(Instruments, RenamingIntoAMissingDirectoryIsRefused)
{
	lascoFile(dir / "obs" / "c2_20070101_42.fits", "12:30:05");
	testing::internal::CaptureStderr();
	bool renamed = true;
	EXPECT_NO_THROW(renamed = Imager::renameObservations((dir / "obs").string(), (dir / "missing").string(), lascoRegex, "c2"));
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_FALSE(renamed);
	EXPECT_NE(said.find("missing"), std::string::npos)												<< said;
}

TEST(findLASCOdownloads_, AnArchivesFileIsSavedByCameraAndDate)
{
	const std::string html = R"(<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/lasco/level_05/990102/c2/22001.fts">x</a>
<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/lasco/level_05/070304/c3/31002.fts">y</a>
<a href="https://example.com/other.fts">z</a>)";
	const std::vector<Download> found = findLASCOdownloads(html, "/data");
	ASSERT_EQ(found.size(), 2u);
	EXPECT_EQ(found[0].url, "https://seal.nascom.nasa.gov//archive/soho/private/data/processed/lasco/level_05/990102/c2/22001.fts");
	EXPECT_EQ(found[0].file, "/data/c2/c2_level05_19990102_22001.fits");
	EXPECT_EQ(found[1].file, "/data/c3/c3_level05_20070304_31002.fits");
}

TEST(findLASCOdownloads_, ALinkThatOnlyContainsAnArchivesAddressIsNoDownload)
{
	const std::string html = R"(<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/lasco/level_05/990102/c2/22001.fts;touch pwned">x</a>
<a href="$(touch pwned)https://seal.nascom.nasa.gov//archive/soho/private/data/processed/lasco/level_05/990102/c2/22001.fts">y</a>)";
	EXPECT_TRUE(findLASCOdownloads(html, "/data").empty());
}

TEST(findEITdownloads_, AnArchivesFileOfAnyMonthIsFound)
{
	const std::string html = R"(<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/eit/lz/1997/01/efz19970105.010203">x</a>
<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/eit/lz/1997/03/efz19970307.040506">y</a>)";
	const std::vector<Download> found = findEITdownloads(html, "/data");
	ASSERT_EQ(found.size(), 2u);
	EXPECT_EQ(found[0].file, "/data/19970105_010203.fits");
	EXPECT_EQ(found[1].url, "https://seal.nascom.nasa.gov//archive/soho/private/data/processed/eit/lz/1997/03/efz19970307.040506");
	EXPECT_EQ(found[1].file, "/data/19970307_040506.fits");
}

TEST(findEITdownloads_, ALinkThatOnlyContainsAnArchivesAddressIsNoDownload)
{
	const std::string html = R"(<a href="https://seal.nascom.nasa.gov//archive/soho/private/data/processed/eit/lz/1997/01/efz19970105.010203 && touch pwned">x</a>)";
	EXPECT_TRUE(findEITdownloads(html, "/data").empty());
}

TEST_F(Instruments, ADownloadFromAPageThatIsNotThereIsRefused)
{
	testing::internal::CaptureStderr();
	EXPECT_FALSE(downloadLASCOimages((dir / "none.html").string(), dir.string()));
	EXPECT_FALSE(downloadEITimages((dir / "none.html").string(), dir.string()));
	testing::internal::GetCapturedStderr();
}

TEST_F(Instruments, DumpsLeaveCoutsAlignmentAlone)
{
	// IN14 (refactor/BUGS.md): every dump set std::left and the fill on cout, for the whole program (as IS2, CR6)
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill('*');
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(60));
	testing::internal::CaptureStdout();
	probe.dump();
	probe.observations[0].dump();
	ObservationXuBorovsky(t0, INST_ACE_SWESWI).dump();
	ObservationMagnetometer(t0, INST_ACE_MAG4MIN).dump();
	ObservationImage(t0, INST_SOHO_LASCOC2, "a.fits").dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), '*');
	EXPECT_NE(said.find("speed:"), std::string::npos)													<< said;
	std::cout.fill(fill);
}

TEST(undrawImage_, WhatTheOccluderHidesIsBlackened)
{
	hcImageRGBA canvas(3, 2);
	hcImageBool occ(3, 2);
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 2; ++y)
		{
			canvas(x, y) = 0xFFFFFFFF;
			occ(x, y) = x != 1;
		}
	undrawImage(canvas, occ);
	EXPECT_EQ(canvas(1, 0), char2RGBA8(0, 0, 0, 255));
	EXPECT_EQ(canvas(0, 0), 0xFFFFFFFFu);
}

TEST(undrawImage_, AValueCanvasIsZeroedNotColoured)
{
	// IN10 (refactor/BUGS.md): an RGBA canvas was told by sizeof - an hcImageFloat is as large, and got packed colours
	hcImageFloat canvas(3, 2);
	hcImageBool occ(3, 2);
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 2; ++y)
		{
			canvas(x, y) = 7.0f;
			occ(x, y) = x != 1;
		}
	ASSERT_EQ(sizeof(hcImageFloat), sizeof(hcImageRGBA))										<< "the case it went wrong in";
	undrawImage(canvas, occ);
	EXPECT_EQ(canvas(1, 0), 0.0f);
	EXPECT_EQ(canvas(0, 0), 7.0f);
}

namespace {

struct Fixed : hcSpacecraft
{
	Vec3D getPos(const hcDate &) const override { return Vec3D(215.0 * r_sol, 0.0, 0.0); }		// an AU from the Sun
};

}	// namespace

TEST_F(Instruments, TheMultiThreadedLineOfSightDrawsEveryPixel)
{
	// IN10: its threads read and wrote their counters without the mutex, re-scanned every pixel per dispatch, could
	// destroy the mutex under a worker, and called exit(1); now a pool of joined threads takes the pixels in turn
	Magline::initStaticMembers();
	const hcDate noon(2007, 0, 0, 12, 0, 0, HC_UTC);
	std::ofstream(dir / "config") << ObservationImage(noon, INST_SOHO_LASCOC2, "none.fits").toString() << "\n";
	Fixed fixed;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	Imager imager(0.05, (dir / "config").string(), &fixed);
	SphericalGrid grid;
	ASSERT_TRUE(grid.init(true, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 9));
	for (uint i = 0; i < grid.numGridPoints; ++i)
	{
		const hcFloat r = grid.pos[i][0];
		grid.B[i] = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
	}
	hcImageFITS canvas(5, 4);
	hcImageBool occ(5, 4);
	for (uint x = 0; x < 5; ++x)
		for (uint y = 0; y < 4; ++y)
		{
			canvas(x, y) = -1.0;
			occ(x, y) = true;		// behind the occulter: no field line traced (100 per pixel take seconds), every pixel dispatched
		}
	const bool drawn = imager.drawMagneticLOS_MP(canvas, occ, 6.0 * r_sol, 5.0 * r_sol, noon, 2.5 * r_sol, grid);
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	ASSERT_TRUE(drawn);
	for (uint x = 0; x < 5; ++x)
		for (uint y = 0; y < 4; ++y)
			EXPECT_EQ(canvas(x, y), 0.0)															<< x << "/" << y << ": written";
}

// ---- the contract after the refactoring (pass F) ----

static_assert(std::has_virtual_destructor_v<Observation> && std::has_virtual_destructor_v<Instrument>,
			  "both are deleted through their bases");
static_assert(std::is_abstract_v<Instrument>, "an instrument says how its files are read");
static_assert(!std::is_convertible_v<hcDate, Observation> && !std::is_convertible_v<hcDate, ObservationVelocity>,
			  "a date is no record");
static_assert(!std::is_convertible_v<std::string, ObservationImage>, "a config line is read on purpose");
static_assert(!std::is_convertible_v<hcFloat, Imager>, "a field of view is no imager");
static_assert(alignof(ObservationSpeed) == alignof(Observation), "IN12: placed as its type needs, also as a virtual base");
static_assert(std::is_copy_constructible_v<ObservationXuBorovsky> && std::is_copy_assignable_v<ObservationVelocity>);
static_assert(std::is_same_v<decltype(std::declval<const ObservationVelocity &>().clone()), ObservationVelocity *>,
			  "clone() is const and keeps its kind");

TEST(Observation_, ACloneIsOfItsKindWithItsValues)
{
	ObservationVelocity velocity(at(60), INST_ULYSSES_SWOOPS);
	velocity.speed = 400.0;
	velocity.velocity = Vec3D(1.0, 2.0, 3.0);
	const Observation &base = velocity;
	const std::unique_ptr<Observation> copy(base.clone());
	const auto *same = dynamic_cast<const ObservationVelocity *>(copy.get());
	ASSERT_NE(same, nullptr);
	EXPECT_EQ(same->date, at(60));
	EXPECT_EQ(same->instrument, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(same->velocity, Vec3D(1.0, 2.0, 3.0));
	EXPECT_EQ(same->speed, 400.0);
}

TEST(Observation_, RecordsCompareByDateAlone)
{
	const Observation a(at(0), INST_ACE_MAG4MIN), b(at(0), INST_ULYSSES_SWICS), c(at(60), INST_ACE_MAG4MIN);
	EXPECT_TRUE(a == b)																			<< "the instrument is not compared";
	EXPECT_TRUE(a < c);
	EXPECT_TRUE(c > b);
	EXPECT_EQ(a <=> b, std::strong_ordering::equal);
}

TEST(Observation_, AddingARecordOfAnotherKindThrows)
{
	// the pointer cast's null was dereferenced; the reference cast throws
	ObservationMagnetometer field(at(0));
	const ObservationSpeed speed(at(0));
	EXPECT_THROW(field += speed, std::bad_cast);
	ObservationSpeed sum(at(0));
	sum.speed = 1.0;
	EXPECT_NO_THROW(sum += ObservationVelocity(at(0)))											<< "a velocity record is a speed record";
}

TEST_F(Instruments, ARecordOfOtherFloatsIsRefused)
{
	ObservationSpeed written(at(0), INST_ULYSSES_SWICS);
	written.speed = 400.0;
	const std::string file = (dir / "record").string();		// the records write to file streams
	{
		std::ofstream stream(file, std::ios::binary);
		ASSERT_TRUE(written.exportBinary(stream));
	}
	std::ifstream in(file, std::ios::binary);
	ObservationSpeed read;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(read.importBinary(in, sizeof(float)));
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("4-byte floats"), std::string::npos)										<< said;
}

TEST_F(Instruments, TheGettersFindOnlyTheirKind)
{
	struct Velocities : InstrumentVelocity
	{
		explicit Velocities(hcSpacecraft *mount)
			: Instrument(INST_ULYSSES_SWOOPS, 60.0, "", mount), InstrumentSpeed(INST_ULYSSES_SWOOPS, 60.0, "", mount),
			  InstrumentVelocity(INST_ULYSSES_SWOOPS, 60.0, "", mount) {}
		void loadObservationsVirtual(const hcDate &, const hcDate &) override {}
	} velocities(&craft);
	auto *speed = new ObservationSpeed(at(0), INST_ULYSSES_SWOOPS);	// a speed record, no velocity
	speed->speed = 400.0;
	velocities.observations.insertElement(*speed);
	EXPECT_EQ(velocities.InstrumentSpeed::getSpeed(at(0)), 400.0);
	EXPECT_EQ(velocities.getVelocity(at(0)), Vec3D(0.0, 0.0, 0.0))								<< "a speed record has no velocity";
	EXPECT_EQ(velocities.getSpeed(at(0)), 0.0)														<< "nor a velocity's length";
}

TEST_F(Instruments, ACopiedInstrumentIsItsOwn)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.speeds({400.0, 410.0});
	Probe copy(probe);
	dynamic_cast<ObservationSpeed &>(copy.observations[0]).speed = 1.0;
	EXPECT_EQ(probe.getSpeed(at(0)), 400.0)														<< "the observations are cloned, not shared";
	EXPECT_EQ(copy.getSpeed(at(0)), 1.0);
	EXPECT_EQ(copy.spacecraft, &craft)																<< "the mount is shared";
}

TEST_F(Instruments, ACompilationsHeaderIsTheDocumentedLayout)
{
	Probe probe(60.0, (dir / "obs").string(), &craft);
	probe.loadObservationsVirtual(at(0), at(600));
	const std::string file = (dir / "compiled").string();
	ASSERT_TRUE(probe.exportBinary(file));
	std::ifstream in(file, std::ios::binary);
	uint sizeofFloat = 0, len = 0, numEl = 0;
	int id = 0;
	hcFloat period = 0.0;
	in.read(reinterpret_cast<char *>(&sizeofFloat), sizeof(uint));
	in.read(reinterpret_cast<char *>(&id), sizeof(int));
	in.read(reinterpret_cast<char *>(&period), sizeof(hcFloat));
	in.read(reinterpret_cast<char *>(&len), sizeof(uint));
	std::string directory(len, '\0');
	in.read(directory.data(), len);
	in.read(reinterpret_cast<char *>(&numEl), sizeof(uint));
	ASSERT_TRUE(in.good());
	EXPECT_EQ(sizeofFloat, sizeof(hcFloat));
	EXPECT_EQ(id, INST_ULYSSES_SWOOPS);
	EXPECT_EQ(period, 60.0);
	EXPECT_EQ(directory, (dir / "obs").string());
	EXPECT_EQ(numEl, 10u);
	hcDate first;
	ASSERT_TRUE(first.importBinary(in));
	EXPECT_EQ(first, at(0))																			<< "then the records, by date";
}
