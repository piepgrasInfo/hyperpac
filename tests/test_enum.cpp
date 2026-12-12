// Characterization tests for src/enum - the identifiers of wavelengths, methods, models, groups, spacecraft,
// instruments and magnetogram origins, and their names. Written before the refactoring, against the code as it was
// (refactor/units/src/enum/plan.md). The names are data: src/filenames builds data file names from them, so every
// name is pinned here, spelled out, both ways. Where that behaviour was a bug - a name that does not survive the
// round trip - the test describes the correct behaviour, names the bug's id (the plan, refactor/BUGS.md) and is
// skipped until its fix: deferred, as decided for EN1 and EN2, and for EN4, found by these tests, with them.

#include <gtest/gtest.h>

#include "src/enum.h"

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

template<class Id>
using Names = std::vector<std::pair<Id, std::string>>;

const Names<euvID> euvNames = {{W171, "W171"}, {W193, "W193"}, {W195, "W195"}, {W284, "W284"}, {W304, "W304"}};

const Names<groupID> groupNames = {{GROUP_STANFORD, "Stanford"}, {GROUP_KIEL, "Kiel"}, {GROUP_BALA, "Bala"}};

const Names<modelID> modelNames = {{MODEL_PFSS, "PFSS"}, {MODEL_CSSS, "CSSS"}};

const Names<methodID> methodNames = {{METH_NUMERIC, "GridSph"}, {METH_ELLIPTICAL, "GridEll"}, {METH_SHC, "SHC"}};

const Names<spacecraftID> spacecraftNames = {
	{SC_ACE, "ACE"}, {SC_HELIOS, "HELIOS"}, {SC_SOHO, "SOHO"}, {SC_STEREOA, "STEREO-A"}, {SC_STEREOB, "STEREO-B"},
	{SC_ULYSSES, "ULYSSES"}, {SC_VOYAGER1, "VOYAGER1"}, {SC_NONE, "SC_NONE"}};

const Names<instrumentID> instrumentNames = {
	{INST_SOHO_LASCOC1, "LASCO_C1"}, {INST_SOHO_LASCOC2, "LASCO_C2"}, {INST_SOHO_LASCOC3, "LASCO_C3"},
	{INST_SOHO_EIT171, "EIT_171"}, {INST_SOHO_EIT195, "EIT_195"}, {INST_SOHO_EIT284, "EIT_284"},
	{INST_SOHO_EIT304, "EIT_304"}, {INST_ULYSSES_SWICS, "ULYSSES-SWICS"}, {INST_ULYSSES_SWOOPS, "ULYSSES-SWOOPS"},
	{INST_ULYSSES_VHMFGM, "ULYSSES-VHMFGM"}, {INST_ACE_SWEPAM_full, "ACE-SWEPAM_full"}, {INST_ACE_SWESWI, "ACE-SWESWI"},
	{INST_ACE_MAG4MIN, "ACE-MAG_4min"}, {INST_STEREO_MAG1MIN, "STEREO-MAG_1min"}, {INST_STEREO_PLASTIC, "STEREO-PLASTIC"}};

const Names<originID> originNames = {
	{ORIGIN_WSO, "WSO"}, {ORIGIN_NSOGONG, "GONG"}, {ORIGIN_NSOKPVT, "KPVT"}, {ORIGIN_SOHOMDI, "MDI"},
	{ORIGIN_SOHOMDI_DAILY, "MDIDAILY"}, {ORIGIN_VER_DAILY, "VERDAILY"}, {ORIGIN_SDOHMI, "HMI"}};	// and OWN: EN4

}	// namespace

//------------------------------------------------------------------------------------------------------------
// every identifier's name, and back

TEST(enumNames, EachWavelengthHasItsNameAndBack)
{
	for (const auto &[id, name] : euvNames)
	{
		EXPECT_EQ(getStringFromEUVid(id), name);
		EXPECT_EQ(getEUVidFromString(name), id)															<< name;
	}
}

TEST(enumNames, EachGroupHasItsNameAndBack)
{
	for (const auto &[id, name] : groupNames)
	{
		EXPECT_EQ(getStringFromGroupID(id), name);
		EXPECT_EQ(getGroupIDfromString(name), id)														<< name;
	}
}

TEST(enumNames, EachModelHasItsNameAndBack)
{
	for (const auto &[id, name] : modelNames)
	{
		EXPECT_EQ(getStringFromModelID(id), name);
		EXPECT_EQ(getModelIDfromString(name), id)														<< name;
	}
}

TEST(enumNames, EachMethodHasItsNameAndBack)
{
	for (const auto &[id, name] : methodNames)
	{
		EXPECT_EQ(getStringFromMethodID(id), name);
		EXPECT_EQ(getMethodIDfromString(name), id)														<< name;
	}
}

TEST(enumNames, TheMethodsOlderNamesAreStillRead)
{
	EXPECT_EQ(getMethodIDfromString("GridSpheric"), METH_NUMERIC);
	EXPECT_EQ(getMethodIDfromString("GridElliptic"), METH_ELLIPTICAL);
}

TEST(enumNames, EachSpacecraftHasItsNameAndBack)
{
	for (const auto &[id, name] : spacecraftNames)
	{
		EXPECT_EQ(getStringFromSpacecraftID(id), name);
		EXPECT_EQ(getSpacecraftIDFromString(name), id)													<< name;
	}
	EXPECT_EQ(getSpacecraftIDFromString("VOYAGER2"), SC_VOYAGER2)										<< "read, though not written (EN1)";
}

TEST(enumNames, EachInstrumentHasItsNameAndBack)
{
	for (const auto &[id, name] : instrumentNames)
	{
		EXPECT_EQ(getStringFromInstrumentID(id), name);
		EXPECT_EQ(getInstrumentIDfromString(name), id)													<< name;
	}
}

TEST(enumNames, EachOriginHasItsNameAndBack)
{
	for (const auto &[id, name] : originNames)
	{
		EXPECT_EQ(getStringFromOriginID(id), name);
		EXPECT_EQ(getOriginIDfromString(name), id)														<< name;
	}
}

//------------------------------------------------------------------------------------------------------------
// the unknown

TEST(enumNames, TheUnknownHaveTheirNamesWhichReadBackUnknown)
{
	EXPECT_EQ(getStringFromEUVid(WUNKNOWN), "UnknownWL");
	EXPECT_EQ(getEUVidFromString("UnknownWL"), WUNKNOWN);
	EXPECT_EQ(getStringFromGroupID(GROUP_UNKNOWN), "UnknownGroup");
	EXPECT_EQ(getGroupIDfromString("UnknownGroup"), GROUP_UNKNOWN);
	EXPECT_EQ(getStringFromModelID(MODEL_UNKNOWN), "UnknownModel");
	EXPECT_EQ(getModelIDfromString("UnknownModel"), MODEL_UNKNOWN);
	EXPECT_EQ(getStringFromMethodID(METH_UNKNOWN), "UnknownMethod");
	EXPECT_EQ(getMethodIDfromString("UnknownMethod"), METH_UNKNOWN);
	EXPECT_EQ(getStringFromInstrumentID(INST_NONE), "UnknownInstrument");
	EXPECT_EQ(getInstrumentIDfromString("UnknownInstrument"), INST_NONE);
	EXPECT_EQ(getSpacecraftIDFromString("UnknownSpacecraft"), SC_NONE);
}

TEST(enumNames, ANameNotKnownReadsAsUnknown)
{
	EXPECT_EQ(getEUVidFromString("W999"), WUNKNOWN);
	EXPECT_EQ(getGroupIDfromString("stanford"), GROUP_UNKNOWN)											<< "case matters";
	EXPECT_EQ(getModelIDfromString(""), MODEL_UNKNOWN);
	EXPECT_EQ(getMethodIDfromString("Grid"), METH_UNKNOWN);
	EXPECT_EQ(getSpacecraftIDFromString("VOYAGER3"), SC_NONE);
	EXPECT_EQ(getInstrumentIDfromString("EIT_999"), INST_NONE);
	EXPECT_EQ(getOriginIDfromString("SOLIS"), ORIGIN_UNKNOWN);
}

TEST(enumNames, TheUnknownOriginIsWrittenAsTheFileNamesHaveIt)
{
	// EN2, deferred: the name is misspelled, and data file names carry it (src/filenames.cpp)
	EXPECT_EQ(getStringFromOriginID(ORIGIN_UNKNOWN), "UnkownOrigin");
	EXPECT_EQ(getOriginIDfromString("UnkownOrigin"), ORIGIN_UNKNOWN);
}

TEST(enumNames, AnOwnMagnetogramIsWrittenOwnButReadUnknown)
{
	// EN4, deferred: "OWN" is written, and the reader has no case for it (found by these tests)
	EXPECT_EQ(getStringFromOriginID(ORIGIN_OWN), "OWN");
	EXPECT_EQ(getOriginIDfromString("OWN"), ORIGIN_UNKNOWN);
}

TEST(enumNames, VoyagerTwoIsWrittenUnknown)
{
	// EN1, deferred: the test for Voyager 2 compares with Voyager 1, which matched before it
	EXPECT_EQ(getStringFromSpacecraftID(SC_VOYAGER2), "UnknownSpacecraft");
}

//------------------------------------------------------------------------------------------------------------
// the correct behaviour of the deferred bugs

TEST(enumNames, VoyagerTwoHasItsName)
{
	// EN1: SC_VOYAGER2 is written "UnknownSpacecraft"
	GTEST_SKIP() << "EN1, deferred";
	EXPECT_EQ(getStringFromSpacecraftID(SC_VOYAGER2), "VOYAGER2");
}

TEST(enumNames, TheUnknownOriginIsSpelledRight)
{
	// EN2: "UnkownOrigin"
	GTEST_SKIP() << "EN2, deferred";
	EXPECT_EQ(getStringFromOriginID(ORIGIN_UNKNOWN), "UnknownOrigin");
}

TEST(enumNames, AnOwnMagnetogramReadsBack)
{
	// EN4: "OWN" reads as ORIGIN_UNKNOWN
	GTEST_SKIP() << "EN4, deferred";
	EXPECT_EQ(getOriginIDfromString("OWN"), ORIGIN_OWN);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

namespace {

// no name twice in a table: it would read as one identifier only
template<class Id, std::size_t N>
bool namesAreUnique(const std::array<EnumName<Id>, N> &names)
{
	for (std::size_t i = 0; i < N; ++i)
		for (std::size_t j = i + 1; j < N; ++j)
			if (names[i].second == names[j].second)
				return false;
	return true;
}

}	// namespace

TEST(enumNames, NoTableNamesTwice)
{
	EXPECT_TRUE(namesAreUnique(euvIDNames));
	EXPECT_TRUE(namesAreUnique(methodIDNames));
	EXPECT_TRUE(namesAreUnique(modelIDNames));
	EXPECT_TRUE(namesAreUnique(groupIDNames));
	EXPECT_TRUE(namesAreUnique(spacecraftIDNames));
	EXPECT_TRUE(namesAreUnique(instrumentIDNames));
	EXPECT_TRUE(namesAreUnique(originIDNames));
}

TEST(enumNames, EveryIdentifierButTheUnknownIsInItsTable)
{
	// the header's static_assert counts entries; this finds each identifier
	for (int id = W171; id < WUNKNOWN; ++id)
		EXPECT_NE(enumName(static_cast<euvID>(id), euvIDNames, "?"), "?")								<< id;
	for (int id = METH_NUMERIC; id < METH_UNKNOWN; ++id)
		EXPECT_NE(enumName(static_cast<methodID>(id), methodIDNames, "?"), "?")						<< id;
	for (int id = MODEL_PFSS; id < MODEL_UNKNOWN; ++id)
		EXPECT_NE(enumName(static_cast<modelID>(id), modelIDNames, "?"), "?")							<< id;
	for (int id = GROUP_STANFORD; id < GROUP_UNKNOWN; ++id)
		EXPECT_NE(enumName(static_cast<groupID>(id), groupIDNames, "?"), "?")							<< id;
	for (int id = SC_ACE; id <= SC_NONE; ++id)
		EXPECT_NE(enumName(static_cast<spacecraftID>(id), spacecraftIDNames, "?"), "?")				<< id;
	for (int id = INST_SOHO_LASCOC1; id <= INST_STEREO_MAG1MIN; ++id)
		EXPECT_NE(enumName(static_cast<instrumentID>(id), instrumentIDNames, "?"), "?")				<< id;
	for (int id = ORIGIN_WSO; id < ORIGIN_UNKNOWN; ++id)
		EXPECT_NE(enumName(static_cast<originID>(id), originIDNames, "?"), "?")						<< id;
}
