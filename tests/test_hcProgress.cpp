// hcProgress: what a long computation tells the thread that waits for it - a run of steps, each with a share from 0
// to 1 and a line of detail - and how it is asked to stop. The PFSS computation reports to one from its own thread
// and its tracing threads; scene 2 and --compute read it.
#include <gtest/gtest.h>
#include "engine/hcProgress.h"
#include <chrono>
#include <thread>
#include <type_traits>
#include <vector>

static_assert(!std::is_copy_constructible_v<hcProgress> && !std::is_copy_assignable_v<hcProgress>, "shared, not copied");

TEST(hcProgress, ANewProgressIsNotRunning)
{
	const hcProgress progress;
	const hcProgress::Snapshot now = progress.snapshot();
	EXPECT_FALSE(now.running);
	EXPECT_EQ(now.step, 0u);
	EXPECT_EQ(now.steps, 0u);
	EXPECT_EQ(now.fraction, 0.0);
	EXPECT_TRUE(now.label.empty());
	EXPECT_FALSE(progress.stopRequested());
}

TEST(hcProgress, ARunCountsItsStepsAndTellsWhatEachDoes)
{
	hcProgress progress;
	progress.start(3);
	EXPECT_TRUE(progress.snapshot().running);
	EXPECT_EQ(progress.snapshot().step, 0u)				<< "no step begun yet";
	EXPECT_EQ(progress.snapshot().steps, 3u);
	progress.begin("solving");
	progress.set(0.25, "sweep 100");
	hcProgress::Snapshot now = progress.snapshot();
	EXPECT_EQ(now.step, 1u);
	EXPECT_EQ(now.label, "solving");
	EXPECT_EQ(now.detail, "sweep 100");
	EXPECT_DOUBLE_EQ(now.fraction, 0.25);
	progress.begin("mapping");
	now = progress.snapshot();
	EXPECT_EQ(now.step, 2u);
	EXPECT_EQ(now.label, "mapping");
	EXPECT_TRUE(now.detail.empty())						<< "the last step's detail is gone";
	EXPECT_EQ(now.fraction, 0.0)						<< "a new step begins at 0";
}

TEST(hcProgress, AStepsShareNeverRunsBackwardsAndStaysBetween0And1)
{
	hcProgress progress;
	progress.start(1);
	progress.begin("tracing");
	progress.set(0.6);
	progress.set(0.4);									// a slower thread reporting late
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 0.6);
	progress.set(0.5, "late");
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 0.6);
	EXPECT_EQ(progress.snapshot().detail, "late")		<< "the detail is the last one all the same";
	progress.set(7.0);
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 1.0);
	progress.begin("next");
	progress.set(-3.0);
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 0.0);
}

TEST(hcProgress, ASkippedStepIsCountedAndLeavesWhatIsShown)
{
	hcProgress progress;
	progress.start(3);
	progress.begin("solving");
	progress.set(1.0);
	progress.skip();									// its result is stored already
	const hcProgress::Snapshot now = progress.snapshot();
	EXPECT_EQ(now.step, 2u);
	EXPECT_EQ(now.label, "solving");
	EXPECT_DOUBLE_EQ(now.fraction, 1.0);
}

TEST(hcProgress, ARunLongerThanPlannedGrowsItsPlan)
{
	hcProgress progress;
	progress.start(1);
	progress.begin("one");
	progress.begin("two");
	progress.skip();
	EXPECT_EQ(progress.snapshot().step, 3u);
	EXPECT_EQ(progress.snapshot().steps, 3u)			<< "never step 3 of 1";
}

TEST(hcProgress, AStopIsAskedUntilItIsTakenBack)
{
	hcProgress progress;
	progress.start(1);
	EXPECT_FALSE(progress.stopRequested());
	progress.requestStop();
	EXPECT_TRUE(progress.stopRequested());
	progress.finish();
	EXPECT_TRUE(progress.stopRequested())				<< "whoever asks afterwards still learns it was stopped";
	progress.start(1);
	EXPECT_TRUE(progress.stopRequested())				<< "a run's start leaves it: a stop asked while its thread got going holds";
	progress.clearStopRequest();
	EXPECT_FALSE(progress.stopRequested());
}

TEST(hcProgress, FinishEndsTheRunAndKeepsItsTime)
{
	hcProgress progress;
	progress.start(1);
	progress.begin("working");
	std::this_thread::sleep_for(std::chrono::milliseconds(30));
	EXPECT_GE(progress.snapshot().secondsInStep, 0.02);
	EXPECT_GE(progress.snapshot().secondsInRun, 0.02);
	progress.finish();
	const hcProgress::Snapshot ended = progress.snapshot();
	EXPECT_FALSE(ended.running);
	EXPECT_GE(ended.secondsInRun, 0.02);
	std::this_thread::sleep_for(std::chrono::milliseconds(30));
	EXPECT_DOUBLE_EQ(progress.snapshot().secondsInRun, ended.secondsInRun)	<< "the clock stopped with the run";
}

TEST(hcProgress, ANewRunForgetsTheLast)
{
	hcProgress progress;
	progress.start(2);
	progress.begin("old");
	progress.set(0.9, "old detail");
	progress.finish();
	progress.start(5);
	const hcProgress::Snapshot now = progress.snapshot();
	EXPECT_EQ(now.step, 0u);
	EXPECT_EQ(now.steps, 5u);
	EXPECT_TRUE(now.label.empty());
	EXPECT_EQ(now.fraction, 0.0);
}

TEST(hcProgress, TheTimeLeftIsToldOnlyWithEnoughBehindIt)
{
	hcProgress::Snapshot step;
	step.fraction		= 0.25;
	step.secondsInStep	= 100.0;
	EXPECT_DOUBLE_EQ(step.secondsLeftInStep(), 300.0)	<< "three times what a quarter took";
	step.fraction		= 0.01;
	EXPECT_LT(step.secondsLeftInStep(), 0.0)			<< "under 2 % says nothing yet";
	step.fraction		= 0.5;
	step.secondsInStep	= 2.0;
	EXPECT_LT(step.secondsLeftInStep(), 0.0)			<< "nor do two seconds";
	step.fraction		= 1.0;
	step.secondsInStep	= 60.0;
	EXPECT_DOUBLE_EQ(step.secondsLeftInStep(), 0.0);
}

TEST(hcProgress, ManyThreadsReportAndTheLargestShareStands)
{
	hcProgress progress;
	progress.start(1);
	progress.begin("tracing");
	constexpr int threads	= 8;
	constexpr int each		= 500;
	std::vector<std::thread> workers;
	for (int t = 0; t < threads; ++t)
		workers.emplace_back([&progress, t]
		{
			for (int i = 1; i <= each; ++i)
			{
				progress.set(static_cast<double>(i) / each, "thread " + std::to_string(t));
				(void)progress.snapshot();
				(void)progress.stopRequested();
			}
		});
	for (std::thread &worker : workers)
		worker.join();
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 1.0);
	EXPECT_EQ(progress.snapshot().detail.rfind("thread ", 0), 0u);
}
