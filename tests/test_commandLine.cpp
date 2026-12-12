// The program's command line (engine/commandLine.h): --scene N, --compute, --help, and what is said about anything
// else. main() acts on the result.
#include <gtest/gtest.h>
#include "engine/commandLine.h"
#include <initializer_list>
#include <string>
#include <vector>

namespace {

CommandLine parse(std::initializer_list<const char *> arguments)
{
	std::vector<const char *> argv = {"hyperpac"};
	argv.insert(argv.end(), arguments);
	return parseCommandLine(static_cast<int>(argv.size()), argv.data());
}

}	// namespace

TEST(commandLine, WithoutArgumentsTheProgramRunsAsEver)
{
	const CommandLine line = parse({});
	EXPECT_EQ(line.scene, -1)		<< "the default scene";
	EXPECT_FALSE(line.compute);
	EXPECT_FALSE(line.help);
	EXPECT_TRUE(line.error.empty());
}

TEST(commandLine, ASceneIsChosenByItsNumber)
{
	EXPECT_EQ(parse({"--scene", "1"}).scene, 1);
	EXPECT_EQ(parse({"--scene", "0"}).scene, 0);
	EXPECT_TRUE(parse({"--scene", "3"}).error.empty());
}

TEST(commandLine, ASceneThatIsNoNumberFromZeroOnIsRefused)
{
	for (const char *bad : {"one", "-1", "2x", "", "1.5"})
	{
		const CommandLine line = parse({"--scene", bad});
		EXPECT_FALSE(line.error.empty())								<< "'" << bad << "'";
		EXPECT_EQ(line.scene, -1)										<< "'" << bad << "'";
	}
	EXPECT_NE(parse({"--scene"}).error.find("needs a number"), std::string::npos);
}

TEST(commandLine, ComputeAndHelpAreFlags)
{
	EXPECT_TRUE(parse({"--compute"}).compute);
	EXPECT_TRUE(parse({"--help"}).help);
	EXPECT_TRUE(parse({"-h"}).help);
	const CommandLine both = parse({"--compute", "--scene", "2"});
	EXPECT_TRUE(both.compute);
	EXPECT_EQ(both.scene, 2);
	EXPECT_TRUE(both.error.empty());
}

TEST(commandLine, AnUnknownArgumentIsNamed)
{
	const CommandLine line = parse({"--compute", "--fast"});
	EXPECT_NE(line.error.find("--fast"), std::string::npos)				<< line.error;
}

TEST(commandLine, TheUsageNamesEveryOptionAndTheProgram)
{
	const std::string text = usage("bin/hyperpac");
	EXPECT_EQ(text.rfind("usage: bin/hyperpac", 0), 0u);
	for (const char *option : {"--scene", "--compute", "--help"})
		EXPECT_NE(text.find(option), std::string::npos)					<< option;
	EXPECT_EQ(text.back(), '\n');
}
