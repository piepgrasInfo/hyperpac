// Tests for src/pfssSolutionInfo - what describes a PFSS solution: its synoptic map (SynopticInfo), the model, method and
// group, the source surface, the grid, and when and how long it was computed. Its binary record is part of every map
// file (MagMapping::exportBinary). Characterization first, against the code as it was
// (refactor/units/src/pfssSolutionInfo/plan.md); the record's bugs, deferred at the gate (PI3-PI5,
// binary-record.pdf), are pinned as they are. Reading a record skips under AddressSanitizer: SynopticInfo's
// importBinary, which it calls first, deletes a new double through a char * (open, for src/synPhotMagfield).

#include <gtest/gtest.h>

#include "src/pfssSolutionInfo.h"
#include "src/carRotInfo.h"
#include "engine/hcConstants.h"

#include <compare>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <new>
#include <sstream>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

const hcDate computed(2020, 1, 2, 3, 4, 5);

PFSSsolutionInfo full(methodID method = METH_ELLIPTICAL)
{
	PFSSsolutionInfo info(SynopticInfo(ORIGIN_SOHOMDI, 14.5/15.0, 2100, 0), sizeof(hcFloat), MODEL_PFSS, method, GROUP_KIEL,
						  2.5 * r_sol, 1.25, 9, 35, 87, 175);
	info.dateComputed		= computed;
	info.computationTime	= 42;
	info.solutionSteps		= 1234;
	return info;
}

void expectSetup(const PFSSsolutionInfo &info)
{
	EXPECT_EQ(info.CRnum, 2100u);
	EXPECT_EQ(info.instrument, ORIGIN_SOHOMDI);
	EXPECT_DOUBLE_EQ(info.maxSinLat, 14.5/15.0);
	EXPECT_EQ(info.sizeofFloat, sizeof(hcFloat));
	EXPECT_EQ(info.model, MODEL_PFSS);
	EXPECT_EQ(info.method, METH_ELLIPTICAL);
	EXPECT_EQ(info.group, GROUP_KIEL);
	EXPECT_DOUBLE_EQ(info.rss, 2.5 * r_sol);
	EXPECT_DOUBLE_EQ(info.ell, 1.25);
	EXPECT_EQ(info.orderSHC, 9u);
	EXPECT_EQ(info.numR, 35u);
	EXPECT_EQ(info.numTheta, 87u);
	EXPECT_EQ(info.numPhi, 175u);
}

struct File
{
	fs::path path = fs::temp_directory_path() / ("pfssSolutionInfo_" + std::to_string(getpid()) + "_"
					+ ::testing::UnitTest::GetInstance()->current_test_info()->name());
	~File() { fs::remove(path); }
};

}	// namespace

class PFSSsolutionInfoTest : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { ASSERT_TRUE(crInfoList::initStaticMembers()); }
};

TEST_F(PFSSsolutionInfoTest, ADefaultInfoDescribesNoSolution)
{
	const PFSSsolutionInfo info;
	EXPECT_EQ(info.method, METH_NUMERIC);
	EXPECT_EQ(info.sizeofFloat, 0u);
	EXPECT_EQ(info.rss, 0.0);
	EXPECT_EQ(info.ell, 0.0);
	EXPECT_EQ(info.orderSHC, 0u);
	EXPECT_EQ(info.numR + info.numTheta + info.numPhi, 0u);
	EXPECT_EQ(info.computationTime, 0u);
	EXPECT_EQ(info.dateComputed, hcDate(1970, 0, 0, 0, 0, 0));
	EXPECT_EQ(info.CRnum, 0u);
	EXPECT_EQ(info.instrument, ORIGIN_UNKNOWN);
	EXPECT_EQ(info.maxSinLat, 1.0);
}

TEST_F(PFSSsolutionInfoTest, ItsConstructorAndInitSetTheSetupAndKeepTheComputation)
{
	expectSetup(full());
	PFSSsolutionInfo info = full();
	info.init(SynopticInfo(ORIGIN_WSO, 0.9, 2101, 0), sizeof(hcFloat), MODEL_CSSS, METH_SHC, GROUP_STANFORD, 2.0 * r_sol, 1.0, 4, 20,
			  40, 80);
	EXPECT_EQ(info.CRnum, 2101u);
	EXPECT_EQ(info.instrument, ORIGIN_WSO);
	EXPECT_EQ(info.model, MODEL_CSSS);
	EXPECT_EQ(info.method, METH_SHC);
	EXPECT_EQ(info.group, GROUP_STANFORD);
	EXPECT_DOUBLE_EQ(info.rss, 2.0 * r_sol);
	EXPECT_EQ(info.orderSHC, 4u);
	EXPECT_EQ(info.numPhi, 80u);
	EXPECT_EQ(info.dateComputed, computed)						<< "kept";
	EXPECT_EQ(info.computationTime, 42u)						<< "kept";
	EXPECT_EQ(info.solutionSteps, 1234u)						<< "kept";
}

TEST_F(PFSSsolutionInfoTest, ACopyHasTheSetupAndTheComputationsDateAndTime)
{
	const PFSSsolutionInfo a = full();
	const PFSSsolutionInfo b(a);
	expectSetup(b);
	EXPECT_EQ(b.dateComputed, computed);
	EXPECT_EQ(b.computationTime, 42u);
	PFSSsolutionInfo c;
	c = a;
	expectSetup(c);
	EXPECT_EQ(c.dateComputed, computed);
	EXPECT_EQ(c.computationTime, 42u);
}

TEST_F(PFSSsolutionInfoTest, ItsLineIsTheFootpointRecordsColumns)
{
	EXPECT_EQ(full().toString(), "2100    GridEll        MDI 2.5000 1.2500    9   35   87  175 0.9667 ");
	PFSSsolutionInfo info = full(METH_NUMERIC);
	info.CRnum = 66;
	EXPECT_EQ(info.toString(), "0066    GridSph        MDI 2.5000 1.2500    9   35   87  175 0.9667 ");
}

TEST_F(PFSSsolutionInfoTest, ItsDumpTellsTheSetup)
{
	testing::internal::CaptureStdout();
	full().dump();
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("Dumping PFSSsolutionInfo:\n"), std::string::npos);
	EXPECT_NE(said.find("float:              double\n"), std::string::npos);
	EXPECT_NE(said.find("Model:              PFSS\n"), std::string::npos);
	EXPECT_NE(said.find("Group:              Kiel\n"), std::string::npos);
	EXPECT_NE(said.find("Method:             GridEll\n"), std::string::npos);
	EXPECT_NE(said.find("rss:                2.5\n"), std::string::npos);
	EXPECT_NE(said.find("numP:               175\n"), std::string::npos);
	EXPECT_NE(said.find("compTime:           42\n"), std::string::npos);
}

TEST_F(PFSSsolutionInfoTest, ItsDumpLeavesCoutsFormatAlone)
{
	// PI7: it left cout left-aligned, as IN14's dumps did
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill('*');
	testing::internal::CaptureStdout();
	full().dump();
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), '*');
	std::cout.flags(flags);
	std::cout.fill(fill);
}

TEST_F(PFSSsolutionInfoTest, InfosAreOrderedByRotationThenSourceSurface)
{
	PFSSsolutionInfo a = full();
	PFSSsolutionInfo b = full();
	EXPECT_TRUE(a == b);
	EXPECT_FALSE(a > b);
	EXPECT_FALSE(a < b);
	b.CRnum = 2101;
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a < b);
	EXPECT_FALSE(a == b);
	b = full();
	b.rss = 2.6 * r_sol;
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a < b);
	b = full();
	b.numPhi = 176;
	EXPECT_TRUE(b > a);
	EXPECT_FALSE(a == b);
}

TEST_F(PFSSsolutionInfoTest, ADefaultInfoSetsEveryField)
{
	// PI1 (refactor/BUGS.md): the model, the group and the solution steps were left as the storage held them
	alignas(PFSSsolutionInfo) unsigned char storage[sizeof(PFSSsolutionInfo)];
	std::memset(storage, 0xAB, sizeof storage);
	const auto *info = new (storage) PFSSsolutionInfo();
	int model = 0;
	int group = 0;
	std::memcpy(&model, &info->model, sizeof model);				// as bytes: an unset enum is no value to load
	std::memcpy(&group, &info->group, sizeof group);
	EXPECT_EQ(model, MODEL_UNKNOWN);
	EXPECT_EQ(group, GROUP_UNKNOWN);
	EXPECT_EQ(info->solutionSteps, 0u);
	info->~PFSSsolutionInfo();
}

TEST_F(PFSSsolutionInfoTest, ACopyHasTheSolutionSteps)
{
	// PI2: the copy left them unset, the assignment kept the target's
	const PFSSsolutionInfo a = full();
	alignas(PFSSsolutionInfo) unsigned char storage[sizeof(PFSSsolutionInfo)];
	std::memset(storage, 0xAB, sizeof storage);
	const auto *copy = new (storage) PFSSsolutionInfo(a);
	EXPECT_EQ(copy->solutionSteps, 1234u);
	copy->~PFSSsolutionInfo();
	PFSSsolutionInfo assigned;
	assigned.solutionSteps = 5;
	assigned = a;
	EXPECT_EQ(assigned.solutionSteps, 1234u);
}

TEST_F(PFSSsolutionInfoTest, TwoInfosAreEqualOrOneIsGreater)
{
	// PI6: == compared neither the method nor the model or group, > ordered by the method - two infos only the method
	// apart were equal and greater at once, and < said neither
	PFSSsolutionInfo a = full(METH_ELLIPTICAL);
	PFSSsolutionInfo b = full(METH_NUMERIC);
	EXPECT_FALSE(a == b);
	EXPECT_TRUE(a > b);
	EXPECT_TRUE(b < a);

	const std::vector<std::function<void(PFSSsolutionInfo &)>> changes = {
		[](PFSSsolutionInfo &i) { i.CRnum = 2101; },			[](PFSSsolutionInfo &i) { i.rss = 2.6 * r_sol; },
		[](PFSSsolutionInfo &i) { i.ell = 1.3; },				[](PFSSsolutionInfo &i) { i.method = METH_SHC; },
		[](PFSSsolutionInfo &i) { i.orderSHC = 10; },			[](PFSSsolutionInfo &i) { i.instrument = ORIGIN_WSO; },
		[](PFSSsolutionInfo &i) { i.maxSinLat = 0.9; },			[](PFSSsolutionInfo &i) { i.dailyID = 3; },
		[](PFSSsolutionInfo &i) { i.numR = 36; },				[](PFSSsolutionInfo &i) { i.numTheta = 88; },
		[](PFSSsolutionInfo &i) { i.numPhi = 176; },			[](PFSSsolutionInfo &i) { i.model = MODEL_CSSS; },
		[](PFSSsolutionInfo &i) { i.group = GROUP_BALA; },		[](PFSSsolutionInfo &i) { i.sinLatFormat = false; }};
	for(size_t k=0; k<changes.size(); ++k)
	{
		PFSSsolutionInfo x = full();
		PFSSsolutionInfo y = full();
		changes[k](y);
		const int xy = int(x < y) + int(x == y) + int(x > y);
		const int yx = int(y < x) + int(y == x) + int(y > x);
		EXPECT_EQ(xy, 1)										<< "field " << k;
		EXPECT_EQ(yx, 1)										<< "field " << k;
		EXPECT_FALSE(x == y)									<< "field " << k;
		EXPECT_NE(x < y, y < x)									<< "field " << k;
	}
	PFSSsolutionInfo z = full();
	z.sizeofFloat = 4;
	z.solutionSteps = 1;
	EXPECT_TRUE(z == full())									<< "what was computed and how is no part of what solution it is";
}

//------------------------------------------------------------------------------------------------------------
// the binary record - its bugs deferred (PI3-PI5, binary-record.pdf)

TEST_F(PFSSsolutionInfoTest, ItsRecordIsItsFieldsInOrder)
{
	const File file;
	PFSSsolutionInfo info = full();
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(info.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file.path), 153u)				<< "4 + SynopticInfo's 73 + 3*4 + 2*8 + 4*4 + the date's 24 + 2*4";
	std::ifstream in(file.path, std::ios::binary);
	uint32_t sizeofFloat = 0;
	in.read(reinterpret_cast<char *>(&sizeofFloat), 4);
	EXPECT_EQ(sizeofFloat, 8u);
	in.seekg(4 + 73 + 12);									// the size, SynopticInfo, model, method, group
	double rss = 0.0;
	in.read(reinterpret_cast<char *>(&rss), 8);
	EXPECT_DOUBLE_EQ(rss, 2.5 * r_sol);
	in.seekg(-8, std::ios::end);
	uint32_t time = 0, steps = 0;
	in.read(reinterpret_cast<char *>(&time), 4);
	in.read(reinterpret_cast<char *>(&steps), 4);
	EXPECT_EQ(time, 42u);
	EXPECT_EQ(steps, 1234u);
}

TEST_F(PFSSsolutionInfoTest, ARecordReadBackIsTheInfoButItsFloatSize)
{
	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	const File file;
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(full().exportBinary(out));
	}
	PFSSsolutionInfo read;
	std::ifstream in(file.path, std::ios::binary);
	ASSERT_TRUE(read.importBinary(in));
	EXPECT_EQ(read.CRnum, 2100u);
	EXPECT_EQ(read.model, MODEL_PFSS);
	EXPECT_EQ(read.method, METH_ELLIPTICAL);
	EXPECT_EQ(read.group, GROUP_KIEL);
	EXPECT_DOUBLE_EQ(read.rss, 2.5 * r_sol);
	EXPECT_DOUBLE_EQ(read.ell, 1.25);
	EXPECT_EQ(read.numTheta, 87u);
	EXPECT_EQ(read.dateComputed, computed);
	EXPECT_EQ(read.computationTime, 42u);
	EXPECT_EQ(read.solutionSteps, 1234u);
	EXPECT_EQ(read.sizeofFloat, 0u)							<< "PI3: the reader's own, not the record's 8";
}

TEST_F(PFSSsolutionInfoTest, ARecordOfFourByteFloatsHoldsHalfDoubles)
{
	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	// PI4: each float is the first four bytes of the double - on this little-endian machine its low half
	const File file;
	PFSSsolutionInfo info = full();
	info.sizeofFloat = 4;
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(info.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file.path), 145u);
	const auto lowHalf = [](double value)
	{
		uint64_t bits = 0;
		std::memcpy(&bits, &value, 8);
		const uint32_t low = static_cast<uint32_t>(bits);
		float f = 0.0F;
		std::memcpy(&f, &low, 4);
		return static_cast<double>(f);
	};
	PFSSsolutionInfo read;
	std::ifstream in(file.path, std::ios::binary);
	ASSERT_TRUE(read.importBinary(in));
	EXPECT_EQ(read.rss, lowHalf(2.5 * r_sol))				<< "PI4";
	EXPECT_EQ(read.ell, lowHalf(1.25))						<< "PI4";
	EXPECT_EQ(read.numPhi, 175u);
}

TEST_F(PFSSsolutionInfoTest, ADefaultInfosRecordCannotBeReadBack)
{
	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	// PI4: its float size is 0 - rss and ell take no bytes, and the reader refuses the size
	const File file;
	{
		std::ofstream out(file.path, std::ios::binary);
		PFSSsolutionInfo info;
		info.solutionSteps = 0;
		ASSERT_TRUE(info.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file.path), 137u);
	PFSSsolutionInfo read;
	std::ifstream in(file.path, std::ios::binary);
	EXPECT_FALSE(read.importBinary(in));
}

TEST_F(PFSSsolutionInfoTest, ARecordCutInItsLastFieldsReadsAsWhole)
{
	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	// PI5: no stream state is checked after the date - every cut from 145 bytes on reads as a whole record
	const File file;
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(full().exportBinary(out));
	}
	const fs::path cut = file.path.string() + "_cut";
	uint whole = 0;
	uint first = 0;
	for(uint n=0; n<153; ++n)
	{
		fs::copy_file(file.path, cut, fs::copy_options::overwrite_existing);
		fs::resize_file(cut, n);
		PFSSsolutionInfo read;
		std::ifstream in(cut, std::ios::binary);
		if(read.importBinary(in))
		{
			if(whole++ == 0)	first = n;
		}
	}
	fs::remove(cut);
	EXPECT_EQ(whole, 8u)									<< "PI5";
	EXPECT_EQ(first, 145u)									<< "PI5";
}

TEST_F(PFSSsolutionInfoTest, ARecordReadAndWrittenAgainCannotBeReadBack)
{
	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	// PI3 then PI4: the info read has float size 0, so its record has no floats - and is refused
	const File file;
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(full().exportBinary(out));
	}
	PFSSsolutionInfo read;
	{
		std::ifstream in(file.path, std::ios::binary);
		ASSERT_TRUE(read.importBinary(in));
	}
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(read.exportBinary(out));
	}
	EXPECT_EQ(fs::file_size(file.path), 137u)				<< "PI3, PI4";
	PFSSsolutionInfo again;
	std::ifstream in(file.path, std::ios::binary);
	EXPECT_FALSE(again.importBinary(in))					<< "PI3, PI4";
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(std::is_copy_constructible_v<PFSSsolutionInfo> && std::is_copy_assignable_v<PFSSsolutionInfo>, "a value");
static_assert(std::has_virtual_destructor_v<PFSSsolutionInfo>,							"deleted through SynopticInfo");
static_assert(std::three_way_comparable<PFSSsolutionInfo, std::partial_ordering>,		"ordered by its fields");

TEST_F(PFSSsolutionInfoTest, ConstInfosCompareAndACopyIsEqual)
{
	const PFSSsolutionInfo a = full();
	const PFSSsolutionInfo copy(a);
	EXPECT_TRUE(copy == a);
	EXPECT_EQ(a <=> copy, std::partial_ordering::equivalent);
	PFSSsolutionInfo later = full();
	later.CRnum = 2101;
	const PFSSsolutionInfo &constLater = later;
	EXPECT_TRUE(a < constLater);
	EXPECT_TRUE(constLater >= a);
	PFSSsolutionInfo noRadius = full();
	noRadius.rss = std::numeric_limits<hcFloat>::quiet_NaN();
	EXPECT_EQ(noRadius <=> a, std::partial_ordering::unordered)		<< "a NaN radius is no place in the order";
	EXPECT_FALSE(noRadius == noRadius);
}

TEST_F(PFSSsolutionInfoTest, ItsRecordIsTheOldCodesByteForByte)
{
	// the record the code before pass B wrote for the same info, as hex - the layout the map files hold
	const std::string old =
		"08000000080000003408000000d8f450f0dea4040000000000000000000000000000000000502937bc3bad0400000000"
		"000000000000000000000000030000000000000001efeeeeeeeeeeee3f0000000002000000010000000000000ccee8d9"
		"41000000000000f43f090000002300000057000000af00000000b21b774e51cc08000000000000000000000000000000"
		"002a000000d2040000";
	const File file;
	{
		std::ofstream out(file.path, std::ios::binary);
		ASSERT_TRUE(full().exportBinary(out));
	}
	std::ifstream in(file.path, std::ios::binary);
	const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	std::string hex;
	for(const unsigned char c : bytes)
	{
		static const char digits[] = "0123456789abcdef";
		hex += digits[c >> 4];
		hex += digits[c & 0xF];
	}
	EXPECT_EQ(hex, old);

	// SynopticInfo's importBinary stopped ASan here (new-delete-type-mismatch) - synPhotMagfield's SP1, fixed
	PFSSsolutionInfo read;
	std::ifstream again(file.path, std::ios::binary);
	ASSERT_TRUE(read.importBinary(again));
	read.sizeofFloat = sizeof(hcFloat);						// PI3, deferred: not kept
	EXPECT_TRUE(read == full());
	EXPECT_EQ(read.solutionSteps, 1234u);
	EXPECT_EQ(read.dateComputed, computed);
}
