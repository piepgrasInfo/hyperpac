// Tests for src/carRotInfo — Carrington rotations: their start dates (crInfoList's static table, read from the
// configuration's crlist), a rotation's record (crInfo, which SynopticInfo and PFSSsolutionInfo derive from), and the
// list of rotations with the solutions computed for each (crInfoList, crListElement - scene 2's HelioMagfield).
// Characterization first, against the code as it was (refactor/units/src/carRotInfo/plan.md).
//
// The table is ../config/crlist, relative to bin/ where the tests run: rotations -10 to 2172, the start of each
// as a Julian day. The fixture loads it once; tests that need another file set dirConfig and put it back.

#include <gtest/gtest.h>

#include "src/carRotInfo.h"
#include "engine/hcTime.h"

#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <unistd.h>

extern std::string dirConfig;

namespace {

hcDate utc(long year, uint month, uint day, uint hour, uint minute)		// month and day from 1
{
	return hcDate(year, month - 1, day - 1, hour, minute, 0, HC_UTC, HC_GREGORIAN);
}

double days(const hcDate &a, const hcDate &b) { return static_cast<double>(a - b) / hcDate::facSec / 86400.0; }

class Rotations : public ::testing::Test
{
protected:
	static void SetUpTestSuite()
	{
		if (std::filesystem::exists("../config/crlist"))
			ASSERT_TRUE(crInfoList::initStaticMembers());
	}
	void SetUp() override
	{
		if (!std::filesystem::exists("../config/crlist"))
			GTEST_SKIP() << "no ../config/crlist";
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// without the table

TEST(RotationsUnloaded, AnUnloadedTableReportsAndGivesNoDate)
{
	ASSERT_EQ(crInfoList::numCRinList, 0u)								<< "the first suite: the table is not loaded yet";
	testing::internal::CaptureStderr();
	const hcDate start = crInfoList::getStartDate(2100);
	const crInfo info;
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("not initialized"), std::string::npos);
	EXPECT_EQ(start, hcDate());
	EXPECT_EQ(info.CRnum, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the table

TEST_F(Rotations, TheTableHoldsTheRotationsOfTheList)
{
	EXPECT_EQ(crInfoList::numCRinList, 2183u);
	EXPECT_EQ(crInfoList::listCRNum[0], -10);
	EXPECT_EQ(crInfoList::listCRNum[crInfoList::numCRinList - 1], 2172);
	EXPECT_EQ(crInfoList::listJulianDayNum[10], 2398140);						// rotation 0: JD 2398140.10155
	EXPECT_NEAR(crInfoList::listJulianDayFrac[10], 0.10155, 1E-9);
}

TEST_F(Rotations, ARotationStartsWhereTheListSays)
{
	// rotation 2100: "2010  8  9.6180", JD 2455418.11801
	const hcDate start = crInfoList::getStartDate(2100);
	EXPECT_NEAR(days(start, utc(2010, 8, 9, 0, 0)), 0.618, 0.01)					<< start.toSpiceString();
	EXPECT_EQ(crInfoList::getStopDate(2100), crInfoList::getStartDate(2101))	<< "it ends where the next begins";
	EXPECT_NEAR(days(crInfoList::getStopDate(2100), start), 27.3, 0.2)			<< "a synodic rotation";
}

TEST_F(Rotations, TheRotationsAgreeWithTheTimesOwnCarringtonCount)
{
	for (int cr : {1700, 1900, 2000, 2050, 2100, 2171})
	{
		const hcDate middle = crInfoList::getStartDate(cr) + static_cast<int128>(13) * 86400 * hcDate::facSec;
		EXPECT_EQ(static_cast<int>(middle.getCarringtonRotationNum()), cr)		<< "hcDate's formula";
		EXPECT_EQ(crInfoList::getCRnumber(middle), cr)							<< "the list's";
	}
}

TEST_F(Rotations, TheLastRotationLasts25Point38Days)
{
	EXPECT_NEAR(days(crInfoList::getStopDate(2172), crInfoList::getStartDate(2172)), 25.38, 1E-6);
}

TEST_F(Rotations, OutsideTheListTheDatesAreFarAway)
{
	EXPECT_LT(crInfoList::getStartDate(-11).year, -100000000);
	EXPECT_LT(crInfoList::getStopDate(-11).year, -100000000);
	EXPECT_GT(crInfoList::getStartDate(2173).year, 100000000);
	EXPECT_GT(crInfoList::getStopDate(2173).year, 100000000);
}

TEST_F(Rotations, ADateOutsideTheListHasNoRotation)
{
	EXPECT_EQ(crInfoList::getCRnumber(utc(1800, 1, 1, 0, 0)), INT_MIN);
	EXPECT_EQ(crInfoList::getCRnumber(utc(2030, 1, 1, 0, 0)), INT_MAX);
	// CR4 (refactor/BUGS.md): every date after the last rotation's start was INT_MAX, its own days included
	EXPECT_EQ(crInfoList::getCRnumber(crInfoList::getStartDate(2172) + static_cast<int128>(86400) * hcDate::facSec), 2172)
																				<< "the last rotation's days are its own";
	EXPECT_EQ(crInfoList::getCRnumber(crInfoList::getStopDate(2172) + static_cast<int128>(86400) * hcDate::facSec), INT_MAX)
																				<< "after its end, outside";
}

TEST_F(Rotations, ABlankLineInTheListLosesNoRotation)
{
	// CR3 (refactor/BUGS.md): the loader counted lines up to the first blank one and read every record: a heap
	// buffer overflow, and the rotations after the blank line beyond the count
	const std::string keep = dirConfig;
	const auto dir = std::filesystem::temp_directory_path() / ("hyperpac_test_crlist_" + std::to_string(::getpid()));
	std::filesystem::create_directories(dir);
	std::ofstream(dir / "crlist") << "  1  1853  11  10.0  1853.8  2398167.40000\n  2  1853  12  7.0  1853.9  2398194.70000\n\n"
								  << "  3  1854  1  3.0  1854.0  2398222.00000\n  4  1854  1  30.0  1854.1  2398249.30000\n\n";
	dirConfig = dir.string();
	const bool loaded = crInfoList::initStaticMembers();
	const uint count = crInfoList::numCRinList;
	const hcDate start4 = crInfoList::getStartDate(4);
	dirConfig = keep;
	ASSERT_TRUE(crInfoList::initStaticMembers())												<< "the real list again";
	std::filesystem::remove_all(dir);

	EXPECT_TRUE(loaded);
	EXPECT_EQ(count, 4u);
	EXPECT_NEAR(days(start4, utc(1854, 1, 30, 0, 0)), 0.3, 0.6)									<< "JD 2398249.3";
}

TEST_F(Rotations, AClearedTableIsUnloaded)
{
	// CR5 (refactor/BUGS.md): clearStaticMembers freed the arrays and kept the count and the pointers - a read after
	// it used freed memory, a second call freed them again; getCRnumber of an unloaded table read a null pointer
	crInfoList::clearStaticMembers();
	const uint count = crInfoList::numCRinList;
	const bool forgotten = crInfoList::listCRNum == nullptr && crInfoList::dateStart == nullptr;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const hcDate start = crInfoList::getStartDate(2100);
	crInfoList::clearStaticMembers();															// again: nothing to free
	const int cr = crInfoList::getCRnumber(utc(2010, 8, 20, 0, 0));
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	ASSERT_TRUE(crInfoList::initStaticMembers())												<< "the list again";

	EXPECT_EQ(count, 0u);
	EXPECT_TRUE(forgotten);
	EXPECT_EQ(start, hcDate())																	<< "no date, reported";
	EXPECT_EQ(cr, INT_MIN)																		<< "no rotation, reported";
	EXPECT_NE(said.find("not initialized"), std::string::npos)									<< said;
	EXPECT_EQ(crInfoList::getCRnumber(utc(2010, 8, 20, 0, 0)), 2100);
}

//------------------------------------------------------------------------------------------------------------
// a rotation's record

TEST_F(Rotations, ARecordHoldsItsRotationsDates)
{
	const crInfo info(2100);
	EXPECT_EQ(info.CRnum, 2100u);
	EXPECT_EQ(info.timeStart, crInfoList::getStartDate(2100));
	EXPECT_EQ(info.timeStop, crInfoList::getStopDate(2100));

	crInfo copy;
	copy = info;
	EXPECT_EQ(copy.timeStop, info.timeStop);
	EXPECT_EQ(crInfo(info).CRnum, 2100u);
}

TEST_F(Rotations, RecordsCompareByRotation)
{
	crInfo a(2100), b(2101), c(2100);
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a <= c);
	EXPECT_TRUE(a >= c);
	EXPECT_TRUE(a == c);
	EXPECT_FALSE(a == b);
}

TEST_F(Rotations, ARecordIsWrittenAndReadBinary)
{
	const std::filesystem::path file = std::filesystem::temp_directory_path() / "hyperpac_test_crinfo.bin";
	{
		crInfo info(2100);
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(info.exportBinary(out));
	}
	EXPECT_EQ(std::filesystem::file_size(file), sizeof(uint) + 2 * (16 + 2 * sizeof(int)))	<< "the rotation, two dates";
	crInfo read;
	{
		std::ifstream in(file, std::ios::binary);
		EXPECT_TRUE(read.importBinary(in));
	}
	EXPECT_EQ(read.CRnum, 2100u);
	EXPECT_EQ(read.timeStart, crInfoList::getStartDate(2100));
	EXPECT_EQ(read.timeStop, crInfoList::getStopDate(2100));
	std::filesystem::remove(file);
}

TEST_F(Rotations, DumpLeavesCoutsAlignmentAlone)
{
	// CR6 (refactor/BUGS.md): dump() set std::left on cout and left it so for the whole program (as IS2 did)
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill();
	testing::internal::CaptureStdout();
	crInfo(2100).dump(2);
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), fill);
	EXPECT_NE(out.find("Carrington rot #:   2100"), std::string::npos)							<< out;
}

//------------------------------------------------------------------------------------------------------------
// the list of rotations and their solutions

TEST_F(Rotations, TheListKeepsItsRotationsInOrder)
{
	crInfoList list;
	EXPECT_EQ(list.getcrListElement(2100), nullptr);
	EXPECT_TRUE(list.appendObservation(2100, ORIGIN_WSO, 0));
	EXPECT_TRUE(list.appendObservation(2050, ORIGIN_NSOKPVT, 1));
	EXPECT_TRUE(list.appendObservation(2150, ORIGIN_SOHOMDI, 2));
	EXPECT_TRUE(list.appendObservation(2075, ORIGIN_NSOGONG, 3));
	EXPECT_TRUE(list.appendObservation(2100, ORIGIN_SDOHMI, 4))					<< "a second observatory, the same rotation";

	std::vector<uint> order;
	for (const crListElement *e = list.first; e != nullptr; e = e->next)
		order.push_back(e->CRnum);
	EXPECT_EQ(order, (std::vector<uint>{2050, 2075, 2100, 2150}));
	EXPECT_EQ(list.last->CRnum, 2150u);

	const crListElement *cr2100 = list.getcrListElement(2100);
	ASSERT_NE(cr2100, nullptr);
	EXPECT_EQ(cr2100->numWSO, 1u);
	EXPECT_EQ(cr2100->WSO_solution[0], 0);
	EXPECT_EQ(cr2100->numHMI, 1u);
	EXPECT_EQ(cr2100->HMI_solution[0], 4);
	EXPECT_EQ(cr2100->timeStart, crInfoList::getStartDate(2100));
	EXPECT_EQ(list.getcrListElement(2099), nullptr);
}

TEST_F(Rotations, EveryObservatoryHasItsSolutions)
{
	crListElement cr(2100);
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_WSO, 1));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_WSO, 2));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_NSOKPVT, 3));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_SOHOMDI, 4));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_SOHOMDI_DAILY, 5));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_NSOGONG, 6));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_SDOHMI, 7));
	EXPECT_EQ(cr.numWSO, 2u);
	EXPECT_EQ(cr.WSO_solution[1], 2);
	EXPECT_EQ(cr.numKPVT, 1u);
	EXPECT_EQ(cr.numMDI, 1u);
	EXPECT_EQ(cr.numMDIDAILY, 1u);
	EXPECT_EQ(cr.MDIDAILY_solution[0], 5);
	EXPECT_EQ(cr.numGONG, 1u);
	EXPECT_EQ(cr.numHMI, 1u);
	EXPECT_EQ(cr.HMI_solution[0], 7);

	testing::internal::CaptureStderr();
	EXPECT_FALSE(cr.appendObservatory(ORIGIN_VER_DAILY, 8));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("not supported"), std::string::npos);
}

TEST_F(Rotations, AnOwnSolutionIsCountedAsOwn)
{
	// CR1 (refactor/BUGS.md): appendObservatory grew OWN_solution with numHMI as its count - numOWN stayed 0, an own
	// solution after an HMI one read through a null pointer
	crListElement cr(2100);
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_SDOHMI, 1));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_OWN, 2));
	EXPECT_TRUE(cr.appendObservatory(ORIGIN_SDOHMI, 3));
	ASSERT_EQ(cr.numOWN, 1u);
	EXPECT_EQ(cr.OWN_solution[0], 2);
	ASSERT_EQ(cr.numHMI, 2u);
	EXPECT_EQ(cr.HMI_solution[0], 1);
	EXPECT_EQ(cr.HMI_solution[1], 3);
}

TEST_F(Rotations, AnUnsupportedObservatoryAddsNoRotation)
{
	crInfoList list;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(list.appendObservation(2100, ORIGIN_VER_DAILY, 0));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(list.first, nullptr);
}

static_assert(!std::is_copy_constructible_v<crInfoList> && !std::is_copy_assignable_v<crInfoList>
			  && !std::is_copy_constructible_v<crListElement> && !std::is_copy_assignable_v<crListElement>,
			  "a list and its elements are not copied: they called exit(1) when they were");

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_copy_constructible_v<crInfo> && std::is_nothrow_move_constructible_v<crInfo>
			  && std::has_virtual_destructor_v<crInfo>, "a record: a value, and SynopticInfo's base");
static_assert(!std::is_convertible_v<uint, crInfo>, "a rotation's number is no record unless asked for");
static_assert(!std::is_move_constructible_v<crInfoList> && !std::is_move_constructible_v<crListElement>,
			  "the list owns and links its elements: neither moves");

TEST_F(Rotations, TheViewsFollowTheSolutionsAsTheyGrow)
{
	crListElement cr(2100);
	for (int pos = 0; pos < 1000; ++pos)						// the vector reallocates many times
		ASSERT_TRUE(cr.appendObservatory(ORIGIN_NSOGONG, pos));
	ASSERT_EQ(cr.numGONG, 1000u);
	for (int pos = 0; pos < 1000; ++pos)
		ASSERT_EQ(cr.GONG_solution[pos], pos);
	cr.clear();
	EXPECT_EQ(cr.numGONG, 0u);
	EXPECT_EQ(cr.GONG_solution, nullptr);
}

TEST_F(Rotations, ReloadingTheTableReplacesIt)
{
	ASSERT_TRUE(crInfoList::initStaticMembers());
	EXPECT_EQ(crInfoList::numCRinList, 2183u)											<< "not 4366";
	EXPECT_EQ(crInfoList::getCRnumber(utc(2010, 8, 20, 0, 0)), 2100);
}

TEST_F(Rotations, AClearedListIsEmptyAndFillsAgain)
{
	crInfoList list;
	ASSERT_TRUE(list.appendObservation(2100, ORIGIN_WSO, 0));
	list.clear();
	EXPECT_EQ(list.first, nullptr);
	EXPECT_EQ(list.getcrListElement(2100), nullptr);
	ASSERT_TRUE(list.appendObservation(2101, ORIGIN_WSO, 1));
	EXPECT_EQ(list.first, list.last);
}
