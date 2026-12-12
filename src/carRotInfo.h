#ifndef CARROTINFO_H
#define CARROTINFO_H

#include "engine/hcTime.h"

#include "src/enum.h"

#include <optional>
#include <vector>


/*!	\file
 * 	\brief Carrington rotations: their dates, a rotation's record, and the list of rotations with their solutions
 *
 * 	The rotations' start dates are a table read once from the configuration's crlist (getFilename_crlist()) - main.cpp
 * 	loads it at start, crInfoList::initStaticMembers() - and every rotation's record (crInfo) asks it for its dates;
 * 	SynopticInfo and PFSSsolutionInfo are such records. Scene 2's HelioMagfield files every solution it loads under
 * 	its rotation and observatory in a crInfoList, and finds them by date. The plan and report are under
 * 	refactor/units/src/carRotInfo/.
 */

/*!	\brief a Carrington rotation's record: its number and dates
 *
 * 	A value, polymorphic: SynopticInfo derives from it. The dates are the table's (crInfoList) when the record is
 * 	made or init(); a record of a rotation outside the table has dates far before or after it, and with the table not
 * 	loaded none (reported) - rotation 0, the default, included. Records compare by rotation.
 *
 * 	**Binary layout** (exportBinary(), part of every solution file through SynopticInfo): the rotation as a uint,
 * 	then the start and the stop as hcDate::exportBinary() writes them.
 */
class crInfo{
public:

	uint CRnum	= 0;		/*!< \brief the rotation's number								*/
	hcDate timeStart;		/*!< \brief its start, as the table has it						*/
	hcDate timeStop;		/*!< \brief its end: the next rotation's start					*/

	/*!	\brief a rotation's record, its dates from the table
	 * 	\param	crNum	the rotation
	 */
	explicit crInfo(uint crNum = 0);
	crInfo(const crInfo &other)				= default;	/*!< \brief a copy \param other the record		*/
	crInfo(crInfo &&other) noexcept			= default;	/*!< \brief moves, as copies \param other the record	*/
	virtual ~crInfo()						= default;	/*!< \brief a base of SynopticInfo			*/

	crInfo &operator=(const crInfo &other)	= default;	/*!< \brief a copy \param other the record \return this	*/
	crInfo &operator=(crInfo &&other) noexcept	= default;	/*!< \brief moves \param other the record \return this	*/

	/*!	\brief whether two records are of the same rotation \param other the other \return whether	*/
	[[nodiscard]] bool operator==(const crInfo &other) const;
	/*!	\brief whether this rotation is later \param other the other \return whether						*/
	[[nodiscard]] bool operator>(const crInfo &other) const;
	/*!	\brief whether this rotation is earlier \param other the other \return whether					*/
	[[nodiscard]] bool operator<(const crInfo &other) const;
	/*!	\brief whether this rotation is not earlier \param other the other \return whether				*/
	[[nodiscard]] bool operator>=(const crInfo &other) const;
	/*!	\brief whether this rotation is not later \param other the other \return whether					*/
	[[nodiscard]] bool operator<=(const crInfo &other) const;

	/*!	\brief writes the record (the class's binary layout)
	 * 	\param	stream	the stream, binary
	 * 	\return	whether the dates were written
	 */
	bool exportBinary(std::ofstream &stream) const;

	/*!	\brief reads a record exportBinary() wrote
	 * 	\param	stream	the stream, binary
	 * 	\return	whether the dates were read
	 */
	bool importBinary(std::ifstream &stream);

	void initNULL();		/*!< \brief rotation 0, no dates: no lookup								*/
	void clear();			/*!< \brief as initNULL()												*/

	/*!	\brief becomes a rotation's record, its dates from the table
	 * 	\param	rotation	the rotation
	 */
	void init(uint rotation);

	/*!	\brief prints the record to stdout, cout's format left as it was
	 * 	\param	indent	spaces before each line
	 */
	void dump(uint indent=0) const;
};

class crListElement;

/*!	\brief the rotations' start dates (static), and a list of rotations with the solutions filed under them
 *
 * 	**The table** is static: initStaticMembers() reads it from the configuration's crlist - one rotation a line:
 * 	number, year, month, day with fraction, fractional year, Julian day of the start - and clearStaticMembers()
 * 	unloads it. Its public pointers and count view the table's storage and are valid while it is loaded.
 * 	A rotation ends where the next begins; the last one 25.38 days after its start.
 *
 * 	**The list** - an object - holds a crListElement per rotation that has solutions, sorted by rotation, linked
 * 	through \c first, \c last and the elements' \c prev and \c next; it owns them. Neither copyable nor movable. Not
 * 	thread-safe.
 */
class crInfoList{
public:
    static uint numCRinList;            /*!< \brief how many rotations the table holds; 0 while not loaded		*/
    static int *listCRNum;              /*!< \brief their numbers, ascending; null while not loaded				*/
    static long int *listJulianDayNum;  /*!< \brief their starts' Julian days, the whole days					*/
    static double *listJulianDayFrac;   /*!< \brief their starts' Julian days, the fractions						*/
    static hcDate *dateStart;           /*!< \brief their starts												*/
    crListElement *first	= nullptr;	/*!< \brief the list's earliest rotation; null when empty				*/
	crListElement *last		= nullptr;	/*!< \brief its latest													*/


    crInfoList() = default;							/*!< \brief an empty list								*/
    crInfoList(const crInfoList &other) = delete;	/*!< \brief not copyable: it owns its elements			*/
    crInfoList(crInfoList &&other) = delete;		/*!< \brief not movable								*/
    ~crInfoList();									/*!< \brief destroys its elements						*/

    crInfoList &operator=(const crInfoList &other) = delete;	/*!< \brief not copyable	*/
    crInfoList &operator=(crInfoList &&other) = delete;		/*!< \brief not movable	*/

    void clear();		/*!< \brief destroys the elements: an empty list								*/
    void initNULL();	/*!< \brief forgets the elements without destroying them						*/
    void init();		/*!< \brief as clear()														*/

    /*!	\brief a rotation's element
     * 	\param	carRotNum	the rotation
     * 	\return	its element, the list's; null when the list has none
     */
    [[nodiscard]] crListElement *getcrListElement(uint carRotNum);

    /*!	\brief files a solution under its rotation, the rotation's element made if missing
     * 	\param	carRotNum	the rotation
     * 	\param	origin		the observatory of its magnetogram
     * 	\param	pos			the solution's position in its set (HelioMagfield's)
     * 	\return	false, reported, for an observatory the elements do not keep - nothing filed
     */
    bool appendObservation(uint carRotNum, originID origin, int pos);

    /*!	\brief loads the table from the configuration's crlist; a loaded one is replaced
     * 	\return	false, reported, when the file does not exist
     */
    static bool initStaticMembers();

    static void clearStaticMembers();	/*!< \brief unloads the table: the count 0, the pointers null			*/

    /*!	\brief a rotation's start
     * 	\param	carRotNum	the rotation
     * 	\return	its start; a date in year -1e9 or 1e9 for a rotation before or after the table; none, reported,
     * 			with the table not loaded
     */
    [[nodiscard]] static hcDate getStartDate(int carRotNum);

    /*!	\brief a rotation's end
     * 	\param	carRotNum	the rotation
     * 	\return	the next rotation's start, or 25.38 days after the last one's; outside the table and unloaded as
     * 			getStartDate()
     */
    [[nodiscard]] static hcDate getStopDate(int carRotNum);

    /*!	\brief the rotation of a date: the first not over by it (a date at a rotation's end is that rotation's)
     * 	\param	date	the date
     * 	\return	the rotation; INT_MIN before the table or with it not loaded (reported), INT_MAX after its last
     * 			rotation's end
     */
    [[nodiscard]] static int getCRnumber(const hcDate &date);

    void dump() const;		/*!< \brief prints the list's elements to stdout							*/

private:

    /*!	\brief the position of a rotation in the table
     * 	\param	carRotNum	the rotation
     * 	\param	instead		set, when it is not there, to the date to give instead: far before or after the list,
     * 						or none (reported) when the table is not loaded or does not hold the rotation
     * 	\return	its position; none when it is not there
     */
    static std::optional<uint> indexOf(int carRotNum, hcDate &instead);

    /*!	\brief the end of the rotation at a position: the next one's start, or 25.38 days after the last one's
     * 	\param	index	the position
     * 	\return	its end
     */
    static hcDate stopOf(uint index);

    static inline std::vector<int> crNumbers;			/*!< \brief the table's numbers, which listCRNum views		*/
    static inline std::vector<long int> jdNumbers;		/*!< \brief viewed by listJulianDayNum						*/
    static inline std::vector<double> jdFractions;		/*!< \brief viewed by listJulianDayFrac					*/
    static inline std::vector<hcDate> starts;			/*!< \brief viewed by dateStart							*/
};

/*!	\brief a rotation in a crInfoList, with the solutions filed under it by observatory
 *
 * 	For each observatory the positions of its solutions in HelioMagfield's set, in the order filed: the pointer views
 * 	them (null while none), the count says how many. The views follow every appendObservatory(). Owned by its list,
 * 	linked to its neighbours; neither copyable nor movable.
 */
class crListElement : public crInfo{
public:

    crListElement *prev			= nullptr;	/*!< \brief the list's previous rotation; null for the first	*/
    crListElement *next			= nullptr;	/*!< \brief its next; null for the last							*/

    int *WSO_solution			= nullptr;	/*!< \brief WSO's solutions										*/
    int *KPVT_solution			= nullptr;	/*!< \brief Kitt Peak's											*/
    int *MDI_solution			= nullptr;	/*!< \brief MDI's synoptic maps'								*/
    int *MDIDAILY_solution		= nullptr;	/*!< \brief MDI's daily maps'									*/
    int *GONG_solution			= nullptr;	/*!< \brief GONG's												*/
    int *HMI_solution			= nullptr;	/*!< \brief HMI's												*/
    int *OWN_solution			= nullptr;	/*!< \brief the program's own magnetograms'						*/

    uint numWSO					= 0;		/*!< \brief how many WSO_solution views							*/
    uint numKPVT				= 0;		/*!< \brief how many KPVT_solution views							*/
    uint numMDI					= 0;		/*!< \brief how many MDI_solution views							*/
    uint numMDIDAILY			= 0;		/*!< \brief how many MDIDAILY_solution views						*/
    uint numGONG				= 0;		/*!< \brief how many GONG_solution views							*/
    uint numHMI					= 0;		/*!< \brief how many HMI_solution views							*/
    uint numOWN					= 0;		/*!< \brief how many OWN_solution views							*/

    /*!	\brief a rotation without solutions, its dates from the table
     * 	\param	carRotNum	the rotation
     */
    explicit crListElement(int carRotNum=0);
    crListElement(const crListElement &other) = delete;	/*!< \brief not copyable: its list links it	*/
    crListElement(crListElement &&other) = delete;		/*!< \brief not movable						*/
    ~crListElement() override;							/*!< \brief its solutions forgotten			*/

    crListElement &operator=(const crListElement &other) = delete;	/*!< \brief not copyable	*/
    crListElement &operator=(crListElement &&other) = delete;		/*!< \brief not movable	*/

    void clear();		/*!< \brief as initNULL()															*/
    void initNULL();	/*!< \brief no solutions, no neighbours												*/

    /*!	\brief becomes a rotation without solutions
     * 	\param	carRotNum	the rotation
     */
    void init(int carRotNum);

    /*!	\brief files a solution under its observatory
     * 	\param	origin	the observatory: WSO, KPVT, MDI, MDI's daily maps, GONG, HMI or the program's own
     * 	\param	pos		the solution's position in HelioMagfield's set
     * 	\return	false, reported, for another observatory
     */
    bool appendObservatory(originID origin, int pos);

    void dump() const;	/*!< \brief prints the rotation, its neighbours and its solutions to stdout			*/

private:

    std::vector<int> wso, kpvt, mdi, mdiDaily, gong, hmi, own;		/*!< \brief the solutions the pointers view	*/

    /*!	\brief appends a solution and moves its view and count along
     * 	\param	solutions	an observatory's solutions
     * 	\param	view		its pointer
     * 	\param	count		its count
     * 	\param	pos			the solution's position
     */
    static void append(std::vector<int> &solutions, int *&view, uint &count, int pos);
};

#endif // CARROTINFO_H
