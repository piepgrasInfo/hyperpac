#include "src/swregimes.h"
#include "engine/hcTools.h"


#include <charconv>
#include <fstream>
#include <iostream>
#include <memory>
#include <regex>

using namespace std;

namespace {

// the number a field begins with, as strtol() read it: 0 where there is none
uint number(const string &field)
{
	uint value = 0;
	from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SWstream
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

SWstream::SWstream(const std::string &line)
{
	if(line.empty())
	{
		PRINTERR("an empty line is no stream");
		return;
	}

	// identify list
	const bool cr			= numTabEntries(line, "\t") > 5;
	const bool cr_verena	= numTabEntries(line, " ") == 11 && numTabEntries(line, "\t") == 1;
	const bool jian		= numTabEntries(line, "\t") == 5;

	static const regex pat_hhmm("^([0-9]{2})([0-9]{2}).*", std::regex_constants::icase);
	static const regex pat_hh_mm("^([0-9]{1,2}):([0-9]{1,2}).*", std::regex_constants::icase);
	match_results<string::const_iterator> what;



	if(cr)
	{
		spacecraft		= SC_ACE;
		const string strStart	= strParser(line, "\t", 0);
		const string strEnd	= strParser(line, "\t", 2);

		const string ymdStart	= strParser(strStart, " ", 0);
		const string hhmmStart= strParser(strStart, " ", 1);

		const string ymdEnd	= strParser(strEnd, " ", 0);
		const string hhmmEnd	= strParser(strEnd, " ", 1);

		const uint yearS 		= number(strParser(ymdStart, "/", 0));
		const uint monthS		= number(strParser(ymdStart, "/", 1));
		const uint dayS 		= number(strParser(ymdStart, "/", 2));

		const uint yearE 		= number(strParser(ymdEnd, "/", 0));
		const uint monthE		= number(strParser(ymdEnd, "/", 1));
		const uint dayE 		= number(strParser(ymdEnd, "/", 2));

		if(!regex_search(hhmmStart, what, pat_hhmm))
		{
			PRINTERR("'" + hhmmStart + "' is no HHMM time; the stream's start: '" + strStart + "'");
			return;
		}
		else
		{
			const uint hourS	= number(what[1]);
			const uint minS	= number(what[2]);
			start		= hcDate(yearS, monthS-1, dayS-1, hourS, minS, 0, HC_UTC, HC_GREGORIAN);
		}

		if(!regex_search(hhmmEnd, what, pat_hhmm))
		{
			PRINTERR("'" + hhmmEnd + "' is no HHMM time; the stream's end: '" + strEnd + "'");
			return;
		}
		else
		{
			const uint hourE	= number(what[1]);
			const uint minE	= number(what[2]);
			end			= hcDate(yearE, monthE-1, dayE-1, hourE, minE, 0, HC_UTC, HC_GREGORIAN);
		}
	}
	else if(cr_verena)
	{
		spacecraft		= SC_ACE;

		const uint yearS 		= number(strParser(line, " ", 1));
		const uint monthS		= number(strParser(line, " ", 2));
		const uint dayS 		= number(strParser(line, " ", 3));

		const uint yearE 		= number(strParser(line, " ", 6));
		const uint monthE		= number(strParser(line, " ", 7));
		const uint dayE 		= number(strParser(line, " ", 8));

		const uint hourS		= number(strParser(line, " ", 4));
		const uint minS		= number(strParser(line, " ", 5));
		start			= hcDate(yearS, monthS-1, dayS-1, hourS, minS, 0, HC_UTC, HC_GREGORIAN);

		const uint hourE		= number(strParser(line, " ", 9));
		const uint minE		= number(strParser(line, " ", 10));
		end				= hcDate(yearE, monthE-1, dayE-1, hourE, minE, 0, HC_UTC, HC_GREGORIAN);
	}
	else if(jian)
	{
		string strSC	= strParser(line, "\t", 1);

		if(     strSC[0] == 'A')	spacecraft	= SC_STEREOA;
		else if(strSC[0] == 'B')	spacecraft	= SC_STEREOB;
		else
		{
			PRINTERR("spacecraft '" + strSC + "' is neither STEREO A nor B");
			return;
		}

		const string strStart	= strParser(line, "\t", 2);
		const string strEnd	= strParser(line, "\t", 4);

		const string hhmmStart= strParser(strStart, " ", 3);
		const string hhmmEnd	= strParser(strEnd, " ", 3);

		const uint yearS 		= number(strParser(strStart, " ", 0));
		const uint doyS 		= number(strParser(strStart, " ", 1));

		const uint yearE 		= number(strParser(strEnd, " ", 0));
		const uint doyE 		= number(strParser(strEnd, " ", 1));

		if(!regex_search(hhmmStart, what, pat_hh_mm))
		{
			PRINTERR("'" + hhmmStart + "' is no HH:MM time; the stream's start: '" + strStart + "'");
			return;
		}
		else
		{
			const uint hourS	= number(what[1]);
			const uint minS	= number(what[2]);
			start		= hcDate(yearS, doyS-1, hourS, minS, 0, HC_UTC, HC_GREGORIAN);
		}

		if(!regex_search(hhmmEnd, what, pat_hh_mm))
		{
			PRINTERR("'" + hhmmEnd + "' is no HH:MM time; the stream's end: '" + strEnd + "'");
			return;
		}
		else
		{
			const uint hourE	= number(what[1]);
			const uint minE	= number(what[2]);
			end		= hcDate(yearE, doyE-1, hourE, minE, 0, HC_UTC, HC_GREGORIAN);
		}
	}
	else
	{
		PRINTERR("a line of no list known (" + to_string(numTabEntries(line, "\t")) + " tab-separated fields): '" + line + "'");
		return;
	}

	read = true;									// every way that is no stream returned above
}

bool SWstream::valid() const
{
	return read;
}

bool SWstream::operator==(const SWstream &other) const
{
	return start == other.start;
}

std::strong_ordering SWstream::operator<=>(const SWstream &other) const
{
	return start <=> other.start;
}

void SWstream::dump() const
{
	cout << "SWstream:";
	cout << start.toSpiceString() << "\t";
	cout << end.toSpiceString() << "\t";
	cout << getStringFromSpacecraftID(spacecraft) << "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SWregime
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

SWregime::SWregime(const std::string &file, spacecraftID id) :
	spacecraft(id),
	filename(file)
{
	loadFile(file);
}

bool SWregime::loadFile(const std::string &file)
{
	std::ifstream infile(file);

	if(infile.fail())
	{
		PRINTERR("the list '" + file + "' cannot be opened");
		return false;
	}

	string line;

	while (std::getline(infile, line))
	{
		if(line[0] == '#' || line.empty()) continue;

		auto stream = make_unique<SWstream>(line);
		if(stream->valid() && (spacecraft == SC_NONE || stream->spacecraft == spacecraft))	// SC_NONE: every stream
			streams.insertElement(*stream.release());										// the list owns it
	}
	return true;
}

SWstream *SWregime::getStreamAt(const hcDate &date)
{
	// a plain search, in the order of the starts: several spacecraft's streams overlap, which a binary search over
	// the starts cannot see past; a list holds hundreds
	for(uint i=0; i<streams.numElements; ++i)
		if(streams[i].start <= date && date <= streams[i].end)
			return &streams[i];

	return nullptr;
}

void SWregime::dump() const
{
	cout << "Dumping SWregime:\nNumber of SWstreams: " << streams.numElements << "\n";

}
