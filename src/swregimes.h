#ifndef SWREGIMES_H
#define SWREGIMES_H

#include "engine/hcSortedList.h"
#include "engine/hcTime.h"
#include "src/enum.h"

#include <compare>
#include <string>

/*!	\file
 * 	\brief solar wind streams - interplanetary coronal mass ejections - from published lists, looked up by date
 *
 * 	Three lists are read, one stream a line, the format told by the line:
 * 	- Cane & Richardson's ACE list: more than five tab-separated fields, the 1st and 3rd start and end as
 * 	  "YYYY/MM/DD HHMM";
 * 	- its space-separated variant: eleven fields, no tab - a number, then start and end as year, month, day,
 * 	  hour, minute;
 * 	- Jian's STEREO list: five tab-separated fields - a number, the spacecraft A or B, start, something, end, the
 * 	  times as "YYYY DOY MonDD HH:MM".
 *
 * 	Times are UTC. The XuBorovskyCompare analyses include or exclude a list's streams. Parked: the lists
 * 	(../data/icme/) are not in the repository, and the star system makes its lists after an exit(1). The plan and
 * 	report are under refactor/units/src/swregimes/.
 */

/*!	\brief one solar wind stream: when it passed, and which spacecraft saw it
 *
 * 	A value. Streams compare and sort by their start only (operator==, operator<=>).
 */
class SWstream{
public:

	hcDate start;							/*!< \brief when it reached the spacecraft, UTC						*/
	hcDate end;								/*!< \brief when it had passed, UTC									*/
	spacecraftID spacecraft = SC_NONE;		/*!< \brief the spacecraft that saw it: ACE, STEREO-A or -B			*/

	SWstream() = default;					/*!< \brief no stream: not valid()										*/

	/*!	\brief the stream of a list's line (the file's description says which lines)
	 * 	\param	line	the line; one that is no stream is reported, and the stream is not valid()
	 */
	explicit SWstream(const std::string &line);

	/*!	\brief whether it was read from a stream's line
	 * 	\return	false for a default stream and for a line that is none
	 */
	[[nodiscard]] bool valid() const;

	/*!	\brief whether two streams start at the same time
	 * 	\param	other	the other stream
	 * 	\return	whether the starts are the same
	 */
	[[nodiscard]] bool operator==(const SWstream &other) const;

	/*!	\brief the order of two streams: by their starts
	 * 	\param	other	the other stream
	 * 	\return	the starts' order
	 */
	[[nodiscard]] std::strong_ordering operator<=>(const SWstream &other) const;

	void dump() const;						/*!< \brief prints start, end and spacecraft to stdout					*/

private:

	bool read = false;						/*!< \brief whether a line was read into it							*/
};

/*!	\brief a list's streams, of one spacecraft or of all, sorted by start, and the stream at a date
 *
 * 	A value: copies hold their own streams. Not thread-safe.
 */
class SWregime{
public:

	spacecraftID spacecraft = SC_NONE;		/*!< \brief the streams' spacecraft; SC_NONE: every spacecraft's		*/
	std::string filename;					/*!< \brief the list it was made from									*/
	hcSortedListStorage<SWstream> streams;	/*!< \brief the streams, sorted by start; owned						*/

	SWregime() = default;					/*!< \brief no list, no streams										*/

	/*!	\brief a list's streams
	 * 	\param	file	the list; one that cannot be opened is reported, and there are no streams
	 * 	\param	id		the spacecraft whose streams are kept; SC_NONE keeps every spacecraft's
	 */
	explicit SWregime(const std::string &file, spacecraftID id = SC_NONE);

	/*!	\brief adds a list's streams of the spacecraft: lines beginning with '#' and blank ones skipped, lines that are
	 * 		   no stream reported and skipped
	 * 	\param	file	the list
	 * 	\return	false, reported, when it cannot be opened
	 */
	bool loadFile(const std::string &file);

	/*!	\brief the stream that passed at a date: the first, by start, whose start and end hold it; streams may overlap
	 * 		   (several spacecraft's)
	 * 	\param	date	the date
	 * 	\return	the stream, the list's; nullptr when none holds the date
	 */
	[[nodiscard]] SWstream *getStreamAt(const hcDate &date);

	void dump() const;						/*!< \brief prints the number of streams to stdout						*/
};

#endif
