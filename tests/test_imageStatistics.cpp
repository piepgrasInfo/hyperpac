// Characterization tests for ImageStatistics - an image's count of non-zero pixels, percentiles, mean and standard
// deviation, summed and averaged over several images. Written before the refactoring, against the code as it was
// (refactor/units/engine/imageStatistics/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own fix.
//
// The statistics of an image itself are tested with hcImageFITS::getImageStatistics() (tests/test_hcImageFITS.cpp).

#include <gtest/gtest.h>

#include "engine/imageStatistics.h"

#include <ios>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// the percentiles of 1, 2, ..., n
percentiles percentilesUpTo(uint n)
{
	std::vector<hcFloat> sorted;
	for (uint i = 1; i <= n; ++i)
		sorted.push_back(i);
	return percentiles::fromSortedSamples(sorted.data(), n);
}

}	// namespace

TEST(imageStatistics, ADefaultIsEmpty)
{
	const ImageStatistics stats;
	EXPECT_EQ(stats.numPixels, 0u);
	EXPECT_EQ(stats.mean, 0.0);
	EXPECT_EQ(stats.stddev, 0.0);
	EXPECT_EQ(stats.perc.perc50(), 0.0);
	EXPECT_EQ(stats.perc.perc100(), 0.0);
}

TEST(imageStatistics, ItHoldsWhatItIsGiven)
{
	const ImageStatistics stats(percentilesUpTo(10), 12, 5.5, 0.25);
	EXPECT_EQ(stats.numPixels, 12u);
	EXPECT_EQ(stats.mean, 5.5);
	EXPECT_EQ(stats.stddev, 0.25);
	EXPECT_EQ(stats.perc.perc100(), 10.0);
	const ImageStatistics copy(stats);
	EXPECT_EQ(copy.mean, 5.5);
	EXPECT_EQ(copy.perc.perc100(), 10.0);
	ImageStatistics assigned;
	assigned = stats;
	EXPECT_EQ(assigned.numPixels, 12u);
}

TEST(imageStatistics, ASumAddsTheCountsMeansAndPercentiles)
{
	ImageStatistics sum(percentilesUpTo(10), 12, 5.5, 0.25);
	sum += ImageStatistics(percentilesUpTo(20), 8, 2.5, 1.0);
	EXPECT_EQ(sum.numPixels, 20u);
	EXPECT_EQ(sum.mean, 8.0);
	EXPECT_EQ(sum.perc.perc100(), 30.0);
}

TEST(imageStatistics, ASumAddsTheDeviations)
{
	// IS1: += added the other's mean to the standard deviation
	ImageStatistics sum(percentilesUpTo(10), 12, 5.5, 0.25);
	sum += ImageStatistics(percentilesUpTo(20), 8, 2.5, 1.0);
	EXPECT_EQ(sum.stddev, 1.25);
}

TEST(imageStatistics, AnAverageDividesEverything)
{
	ImageStatistics sum(percentilesUpTo(10), 21, 9.0, 3.0);
	sum /= 2.0;
	EXPECT_EQ(sum.numPixels, 10u)															<< "a count: truncated";
	EXPECT_EQ(sum.mean, 4.5);
	EXPECT_EQ(sum.stddev, 1.5);
	EXPECT_EQ(sum.perc.perc100(), 5.0);
}

TEST(imageStatistics, TheLineHasTheCountMeanDeviationThenThePercentiles)
{
	const ImageStatistics stats(percentilesUpTo(10), 12, 5.5, 0.25);
	EXPECT_EQ(stats.toString(), "    12 5.5000 0.2500 " + stats.perc.toString());
}

TEST(imageStatistics, DumpPrintsTheCountMeanAndDeviation)
{
	const ImageStatistics stats(percentilesUpTo(10), 12, 5.5, 0.25);
	testing::internal::CaptureStdout();
	stats.dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("# pixels:           12"), std::string::npos)								<< out;
	EXPECT_NE(out.find("mean:               5.5"), std::string::npos)								<< out;
	EXPECT_NE(out.find("stddev:             0.25"), std::string::npos)							<< out;
}

TEST(imageStatistics, DumpLeavesCoutsAlignmentAlone)
{
	// IS2: dump() left cout left-aligned, for the whole program
	const ImageStatistics stats(percentilesUpTo(10), 12, 5.5, 0.25);
	const std::ios::fmtflags before = std::cout.flags();
	testing::internal::CaptureStdout();
	stats.dump();
	(void)testing::internal::GetCapturedStdout();
	EXPECT_EQ(std::cout.flags(), before);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_nothrow_default_constructible_v<ImageStatistics> && std::is_copy_constructible_v<ImageStatistics>
			  && std::is_nothrow_move_constructible_v<ImageStatistics> && std::is_copy_assignable_v<ImageStatistics>,
			  "a value type: the compiler's members");
static_assert(std::is_same_v<decltype(std::declval<ImageStatistics &>() += ImageStatistics()), ImageStatistics &>
			  && std::is_same_v<decltype(std::declval<ImageStatistics &>() /= 2.0), ImageStatistics &>,
			  "the operators return the object");

TEST(imageStatistics, AnAverageIsOneExpression)
{
	ImageStatistics a(percentilesUpTo(10), 12, 5.0, 1.0), b(percentilesUpTo(10), 8, 3.0, 2.0);
	const ImageStatistics average = (a += b) /= 2.0;
	EXPECT_EQ(average.numPixels, 10u);
	EXPECT_EQ(average.mean, 4.0);
	EXPECT_EQ(average.stddev, 1.5);
	EXPECT_EQ(&(a += b), &a);
}
