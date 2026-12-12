// Tests for src/swregimes — solar wind streams (ICMEs) from three published lists, one per line, and the list of a
// spacecraft's streams looked up by date: Cane & Richardson's ACE list, its space-separated variant, Jian's STEREO
// list. Characterization first, against the code as it was (refactor/units/src/swregimes/plan.md). The lists
// themselves (../data/icme/) are not in the repository: the lines below are made in their formats.

#include <gtest/gtest.h>

#include "src/swregimes.h"
#include "engine/hcTime.h"

#include <compare>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace {

hcDate utc(long year, uint month, uint day, uint hour, uint minute)		// month and day from 1
{
	return hcDate(year, month - 1, day - 1, hour, minute, 0, HC_UTC, HC_GREGORIAN);
}

// Cane & Richardson: start and end as "YYYY/MM/DD HHMM", tab-separated with further columns
std::string caneRichardson(const std::string &start, const std::string &end)
{
	return start + "\t" + "2007/05/21 2300" + "\t" + end + "\tx\ty\tz";
}

// Jian: number, spacecraft A or B, start and end as "YYYY DOY MonDD HH:MM", tab-separated
std::string jian(char sc, const std::string &start, const std::string &end)
{
	return std::string("1\t") + sc + "\t" + start + "\tx\t" + end;
}

class SWlist : public ::testing::Test
{
protected:
	std::filesystem::path file = std::filesystem::temp_directory_path()
								 / ("hyperpac_test_swregimes_" + std::to_string(getpid()) + ".txt");
	void TearDown() override { std::filesystem::remove(file); }
	void write(const std::vector<std::string> &lines)
	{
		std::ofstream out(file);
		for (const std::string &line : lines)
			out << line << "\n";
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// a stream from a line

TEST(SWstream_, ACaneRichardsonLineIsAnACEStream)
{
	const SWstream stream(caneRichardson("2007/05/21 2240", "2007/05/22 1300"));
	EXPECT_EQ(stream.spacecraft, SC_ACE);
	EXPECT_EQ(stream.start, utc(2007, 5, 21, 22, 40));
	EXPECT_EQ(stream.end, utc(2007, 5, 22, 13, 0));
}

TEST(SWstream_, ASpaceSeparatedLineIsAnACEStream)
{
	const SWstream stream("17 2007 5 21 22 40 2007 5 22 13 0");
	EXPECT_EQ(stream.spacecraft, SC_ACE);
	EXPECT_EQ(stream.start, utc(2007, 5, 21, 22, 40));
	EXPECT_EQ(stream.end, utc(2007, 5, 22, 13, 0));
}

TEST(SWstream_, AJianLineIsASTEREOStream)
{
	const SWstream a(jian('A', "2007 141 May21 22:40", "2007 142 May22 13:00"));
	EXPECT_EQ(a.spacecraft, SC_STEREOA);
	EXPECT_EQ(a.start, utc(2007, 5, 21, 22, 40))											<< "day of year 141";
	EXPECT_EQ(a.end, utc(2007, 5, 22, 13, 0));
	const SWstream b(jian('B', "2008 2 Jan02 3:05", "2008 3 Jan03 4:10"));
	EXPECT_EQ(b.spacecraft, SC_STEREOB);
	EXPECT_EQ(b.start, utc(2008, 1, 2, 3, 5))												<< "H:MM";
}

TEST(SWstream_, AnUnknownSpacecraftIsReported)
{
	testing::internal::CaptureStderr();
	const SWstream c(jian('C', "2007 141 May21 22:40", "2007 142 May22 13:00"));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("spacecraft"), std::string::npos);
}

TEST(SWstream_, AnEmptyOrUnknownLineIsReported)
{
	testing::internal::CaptureStderr();
	const SWstream empty("");
	EXPECT_NE(testing::internal::GetCapturedStderr().find("empty line"), std::string::npos);
	testing::internal::CaptureStderr();
	const SWstream unknown("what is this");
	EXPECT_NE(testing::internal::GetCapturedStderr().find("what is this"), std::string::npos);
}

TEST(SWstream_, StreamsCompareByTheirStart)
{
	SWstream early(caneRichardson("2007/05/21 2240", "2007/05/22 1300"));
	SWstream late(caneRichardson("2007/06/01 0000", "2007/06/02 0000"));
	SWstream sameStart(caneRichardson("2007/05/21 2240", "2007/05/30 0000"));
	EXPECT_TRUE(early < late);
	EXPECT_TRUE(late > early);
	EXPECT_TRUE(early <= late);
	EXPECT_TRUE(late >= early);
	EXPECT_TRUE(early == sameStart)															<< "the end does not count";
	EXPECT_FALSE(early == late);
}

TEST(SWstream_, ACopyIsTheStream)
{
	// SW1 (refactor/BUGS.md): the copy constructor and assignment printed "ass op not implemented", copied nothing
	const SWstream original(jian('B', "2007 141 May21 22:40", "2007 142 May22 13:00"));
	const SWstream copy(original);
	EXPECT_EQ(copy.start, original.start);
	EXPECT_EQ(copy.end, original.end);
	EXPECT_EQ(copy.spacecraft, SC_STEREOB);
	SWstream assigned(caneRichardson("2007/05/21 2240", "2007/05/22 1300"));
	assigned = original;
	EXPECT_EQ(assigned.spacecraft, SC_STEREOB);
	EXPECT_EQ(assigned.end, original.end);
}

//------------------------------------------------------------------------------------------------------------
// a spacecraft's streams

TEST_F(SWlist, AListHoldsItsSpacecraftsStreamsInOrder)
{
	write({"# Jian's list",
		   jian('A', "2007 160 Jun09 00:00", "2007 161 Jun10 00:00"),
		   jian('B', "2007 141 May21 22:40", "2007 142 May22 13:00"),
		   jian('A', "2007 141 May21 22:40", "2007 142 May22 13:00"),
		   ""});
	const SWregime a(file.string(), SC_STEREOA);
	ASSERT_EQ(a.streams.numElements, 2u);
	EXPECT_EQ(a.streams.elements[0]->start, utc(2007, 5, 21, 22, 40))						<< "sorted by start";
	EXPECT_EQ(a.streams.elements[1]->start, utc(2007, 6, 9, 0, 0));
	EXPECT_EQ(a.spacecraft, SC_STEREOA);
	EXPECT_EQ(a.filename, file.string());

	const SWregime b(file.string(), SC_STEREOB);
	EXPECT_EQ(b.streams.numElements, 1u);
}

TEST_F(SWlist, ACopiedListHoldsTheSameStreams)
{
	write({jian('A', "2007 160 Jun09 00:00", "2007 161 Jun10 00:00"), jian('A', "2007 141 May21 22:40", "2007 142 May22 13:00")});
	const SWregime a(file.string(), SC_STEREOA);
	const SWregime copy(a);
	ASSERT_EQ(copy.streams.numElements, 2u);
	EXPECT_NE(copy.streams.elements[0], a.streams.elements[0])							<< "its own streams";
	EXPECT_EQ(copy.streams.elements[1]->start, a.streams.elements[1]->start);
	EXPECT_EQ(copy.spacecraft, SC_STEREOA);
	EXPECT_EQ(copy.filename, a.filename);
}

TEST_F(SWlist, ALineThatIsNoStreamIsSkipped)
{
	// SW2 (refactor/BUGS.md): such a line left the spacecraft uninitialised, which loadFile then compared; an ACE line
	// with a bad time was loaded as a stream of default dates
	write({caneRichardson("2007/05/21 2240", "2007/05/22 1300"), caneRichardson("2007/06/01 xx00", "2007/06/02 0000"),
		   "what is this", jian('C', "2007 141 May21 22:40", "2007 142 May22 13:00")});
	testing::internal::CaptureStderr();
	testing::internal::CaptureStdout();
	const SWregime ace(file.string(), SC_ACE);
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	ASSERT_EQ(ace.streams.numElements, 1u);
	EXPECT_EQ(ace.streams.elements[0]->start, utc(2007, 5, 21, 22, 40));

	testing::internal::CaptureStderr();
	testing::internal::CaptureStdout();
	const SWstream badTime(caneRichardson("2007/06/01 xx00", "2007/06/02 0000")), unknown("what is this");
	const SWstream craftC(jian('C', "2007 141 May21 22:40", "2007 142 May22 13:00")), empty("");
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	EXPECT_FALSE(badTime.valid());
	EXPECT_FALSE(unknown.valid());
	EXPECT_FALSE(craftC.valid());
	EXPECT_FALSE(empty.valid());
	EXPECT_EQ(craftC.spacecraft, SC_NONE)													<< "not left uninitialised";
	EXPECT_TRUE(SWstream(caneRichardson("2007/05/21 2240", "2007/05/22 1300")).valid());
}

TEST_F(SWlist, NoSpacecraftLoadsEveryStream)
{
	// SW3 (refactor/BUGS.md): SC_NONE, documented to load every stream, loaded none
	write({jian('A', "2007 141 May21 22:40", "2007 142 May22 13:00"), caneRichardson("2007/05/01 0000", "2007/05/02 0000"),
		   jian('B', "2007 160 Jun09 00:00", "2007 161 Jun10 00:00")});
	const SWregime all(file.string());
	ASSERT_EQ(all.streams.numElements, 3u);
	EXPECT_EQ(all.streams.elements[0]->spacecraft, SC_ACE)									<< "sorted by start";
	EXPECT_EQ(all.streams.elements[1]->spacecraft, SC_STEREOA);
	EXPECT_EQ(all.streams.elements[2]->spacecraft, SC_STEREOB);
}

TEST_F(SWlist, AStreamIsFoundUnderAnotherThatOverlapsIt)
{
	// SW3: several spacecraft's streams overlap; the binary search assumed they do not
	write({caneRichardson("2007/01/01 0000", "2007/01/30 0000"), jian('A', "2007 5 Jan05 00:00", "2007 6 Jan06 00:00"),
		   jian('B', "2007 10 Jan10 00:00", "2007 11 Jan11 00:00")});
	SWregime all(file.string());
	ASSERT_EQ(all.streams.numElements, 3u);
	EXPECT_EQ(all.getStreamAt(utc(2007, 1, 20, 0, 0)), &all.streams[0])					<< "ACE's long stream";
	EXPECT_EQ(all.getStreamAt(utc(2007, 1, 10, 12, 0)), &all.streams[0])					<< "the first that holds the date";
}

TEST_F(SWlist, AMissingListIsReported)
{
	testing::internal::CaptureStderr();
	SWregime none((file.string() + ".missing"), SC_ACE);
	EXPECT_NE(testing::internal::GetCapturedStderr().find(".missing"), std::string::npos);
	EXPECT_EQ(none.streams.numElements, 0u);
	testing::internal::CaptureStderr();
	EXPECT_FALSE(none.loadFile(file.string() + ".missing"));
	testing::internal::GetCapturedStderr();
}

//------------------------------------------------------------------------------------------------------------
// the stream at a date

TEST_F(SWlist, TheStreamAtADateIsFound)
{
	write({caneRichardson("2007/01/10 0000", "2007/01/12 0000"), caneRichardson("2007/02/01 0000", "2007/02/03 0000"),
		   caneRichardson("2007/03/01 0000", "2007/03/05 0000")});
	SWregime ace(file.string(), SC_ACE);
	ASSERT_EQ(ace.streams.numElements, 3u);

	EXPECT_EQ(ace.getStreamAt(utc(2007, 1, 11, 0, 0)), &ace.streams[0]);
	EXPECT_EQ(ace.getStreamAt(utc(2007, 2, 1, 0, 0)), &ace.streams[1])						<< "its start counts";
	EXPECT_EQ(ace.getStreamAt(utc(2007, 3, 5, 0, 0)), &ace.streams[2])						<< "its end too";
	EXPECT_EQ(ace.getStreamAt(utc(2007, 1, 20, 0, 0)), nullptr)							<< "between two";
	EXPECT_EQ(ace.getStreamAt(utc(2006, 12, 1, 0, 0)), nullptr)							<< "before the first";
	EXPECT_EQ(ace.getStreamAt(utc(2007, 4, 1, 0, 0)), nullptr)								<< "after the last";
}

TEST_F(SWlist, TheSearchFindsWhatALinearSearchFinds)
{
	std::vector<std::string> lines;
	for (uint day = 1; day <= 360; day += 7)		// 52 streams of 3 days, a gap of 4 between
	{
		const hcDate s = utc(2007, 1, 1, 0, 0) + static_cast<int128>(day) * 86400 * hcDate::facSec;
		const hcDate e = s + static_cast<int128>(3) * 86400 * hcDate::facSec;
		char buf[64];
		std::snprintf(buf, sizeof buf, "%ld/%02u/%02u %02u%02u", s.year, s.month + 1, s.dom + 1, s.hour, s.minute);
		std::string start = buf;
		std::snprintf(buf, sizeof buf, "%ld/%02u/%02u %02u%02u", e.year, e.month + 1, e.dom + 1, e.hour, e.minute);
		lines.push_back(caneRichardson(start, buf));
	}
	write(lines);
	SWregime ace(file.string(), SC_ACE);
	ASSERT_EQ(ace.streams.numElements, lines.size());

	std::mt19937 rng(7);
	std::uniform_int_distribution<long> hours(-24 * 30, 24 * 400);
	for (uint i = 0; i < 2000; ++i)
	{
		const hcDate date = utc(2007, 1, 1, 0, 0) + static_cast<int128>(hours(rng)) * 3600 * hcDate::facSec;
		SWstream *expected = nullptr;
		for (uint k = 0; k < ace.streams.numElements; ++k)
			if (ace.streams[k].start <= date && date <= ace.streams[k].end)
				expected = &ace.streams[k];
		ASSERT_EQ(ace.getStreamAt(date), expected)											<< date.toSpiceString();
	}
}

TEST(SWregime_, AnEmptyListHasNoStreamAnywhere)
{
	testing::internal::CaptureStderr();
	SWregime none("", SC_ACE);
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(none.getStreamAt(utc(2007, 1, 1, 0, 0)), nullptr);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_copy_constructible_v<SWstream> && std::is_copy_assignable_v<SWstream>
			  && std::is_default_constructible_v<SWstream>, "a stream is a value");
static_assert(!std::is_convertible_v<std::string, SWstream>, "a line is read on purpose");
static_assert(std::three_way_comparable<SWstream>, "ordered by start");
static_assert(std::is_copy_constructible_v<SWregime> && std::is_nothrow_move_constructible_v<SWregime>,
			  "a list copies its streams, and moves them");
static_assert(!std::is_convertible_v<std::string, SWregime>, "a file is read on purpose");

TEST(SWstream_, ADefaultStreamIsNoStream)
{
	const SWstream none;
	EXPECT_FALSE(none.valid());
	EXPECT_EQ(none.spacecraft, SC_NONE);
	EXPECT_TRUE((none <=> none) == 0);
}

TEST_F(SWlist, AMovedListHoldsTheStreams)
{
	write({jian('A', "2007 141 May21 22:40", "2007 142 May22 13:00")});
	SWregime a(file.string(), SC_STEREOA);
	const SWregime moved(std::move(a));
	ASSERT_EQ(moved.streams.numElements, 1u);
	EXPECT_EQ(moved.streams.elements[0]->spacecraft, SC_STEREOA);
}

TEST(SWregime_, ADefaultListHasNoStreamsAndSaysNothing)
{
	testing::internal::CaptureStderr();
	SWregime none;
	EXPECT_EQ(testing::internal::GetCapturedStderr(), "")									<< "it read '' before pass A";
	EXPECT_EQ(none.streams.numElements, 0u);
	EXPECT_EQ(none.getStreamAt(utc(2007, 1, 1, 0, 0)), nullptr);
}
