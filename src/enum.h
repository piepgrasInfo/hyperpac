#ifndef ENUM_H
#define ENUM_H

/*!	\file
 * 	\brief the identifiers of the observations and solutions - wavelengths, methods, models, groups, spacecraft,
 * 		   instruments, magnetogram origins - and their names
 *
 * 	The names are data: src/filenames builds and parses the data files' names from them, so each is written as it
 * 	always was. One table per identifier serves both directions - an identifier's name is its first entry, and
 * 	every entry is read - so a name written is a name read back. A name not in a table reads as the identifier's
 * 	unknown value. The unit's plan and report are under refactor/units/src/enum/.
 */

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

/*!	\brief an EUV wavelength of the coronal images	*/
enum euvID {
	W171,					/*!< \brief 171 Angstrom, Fe IX		*/
	W193,					/*!< \brief 193 Angstrom, Fe XII		*/
	W195,					/*!< \brief 195 Angstrom, Fe XII		*/
	W284,					/*!< \brief 284 Angstrom, Fe XV		*/
	W304,					/*!< \brief 304 Angstrom, He II		*/
	WUNKNOWN				/*!< \brief none of these				*/
};

/*!	\brief how a PFSS solution is computed	*/
enum methodID {
	METH_NUMERIC,			/*!< \brief finite differences on a spherical grid				*/
	METH_SHC,				/*!< \brief spherical-harmonic coefficients						*/
	METH_ELLIPTICAL,		/*!< \brief finite differences on an elliptical grid			*/
	METH_UNKNOWN			/*!< \brief none of these										*/
};

/*!	\brief the coronal model	*/
enum modelID {
	MODEL_PFSS,				/*!< \brief potential field, source surface						*/
	MODEL_CSSS,				/*!< \brief current sheet, source surface						*/
	MODEL_UNKNOWN			/*!< \brief none of these										*/
};

/*!	\brief whose solution it is	*/
enum groupID {
	GROUP_STANFORD,			/*!< \brief Stanford's spherical-harmonic coefficient files		*/
	GROUP_KIEL,				/*!< \brief this program's own								*/
	GROUP_BALA,				/*!< \brief a CSSS coefficient file, Bala's					*/
	GROUP_UNKNOWN			/*!< \brief none of these										*/
};

/*!	\brief a spacecraft	*/
enum spacecraftID {
	SC_ACE,					/*!< \brief Advanced Composition Explorer						*/
	SC_SOHO,				/*!< \brief Solar and Heliospheric Observatory					*/
	SC_STEREOA,				/*!< \brief STEREO Ahead										*/
	SC_STEREOB,				/*!< \brief STEREO Behind										*/
	SC_ULYSSES,				/*!< \brief Ulysses												*/
	SC_HELIOS,				/*!< \brief Helios												*/
	SC_VOYAGER1,			/*!< \brief Voyager 1											*/
	SC_VOYAGER2,			/*!< \brief Voyager 2: written without its name (EN1)			*/
	SC_NONE					/*!< \brief none												*/
};

/*!	\brief an instrument aboard a spacecraft, with its data product	*/
enum instrumentID {
	INST_NONE,				/*!< \brief none												*/
	INST_SOHO_LASCOC1,		/*!< \brief SOHO's LASCO coronagraph C1							*/
	INST_SOHO_LASCOC2,		/*!< \brief LASCO C2											*/
	INST_SOHO_LASCOC3,		/*!< \brief LASCO C3											*/
	INST_SOHO_EIT171,		/*!< \brief SOHO's EUV imager EIT at 171 Angstrom				*/
	INST_SOHO_EIT195,		/*!< \brief EIT at 195 Angstrom									*/
	INST_SOHO_EIT284,		/*!< \brief EIT at 284 Angstrom									*/
	INST_SOHO_EIT304,		/*!< \brief EIT at 304 Angstrom									*/
	INST_ULYSSES_SWICS,		/*!< \brief Ulysses' solar wind ion composition spectrometer		*/
	INST_ULYSSES_VHMFGM,	/*!< \brief Ulysses' magnetometers, VHM and FGM					*/
	INST_ULYSSES_SWOOPS,	/*!< \brief Ulysses' solar wind plasma experiment				*/
	INST_ACE_SWEPAM_full,	/*!< \brief ACE's solar wind plasma monitor, the full product	*/
	INST_ACE_MAG4MIN,		/*!< \brief ACE's magnetometer, four-minute averages				*/
	INST_ACE_SWESWI,		/*!< \brief ACE's SWEPAM and SWICS together						*/
	INST_STEREO_PLASTIC,	/*!< \brief STEREO's plasma and suprathermal ion instrument		*/
	INST_STEREO_MAG1MIN		/*!< \brief STEREO's magnetometer, one-minute averages			*/
};

/*!	\brief where a photospheric magnetogram comes from: its observatory, instrument or series	*/
enum originID {
	ORIGIN_WSO,				/*!< \brief the Wilcox Solar Observatory						*/
	ORIGIN_NSOGONG,			/*!< \brief NSO's GONG											*/
	ORIGIN_NSOKPVT,			/*!< \brief NSO's Kitt Peak Vacuum Telescope					*/
	ORIGIN_SOHOMDI,			/*!< \brief SOHO's MDI, synoptic maps							*/
	ORIGIN_SOHOMDI_DAILY,	/*!< \brief MDI, daily maps										*/
	ORIGIN_VER_DAILY,		/*!< \brief the daily VER maps									*/
	ORIGIN_SDOHMI,			/*!< \brief SDO's HMI											*/
	ORIGIN_OWN,				/*!< \brief this program's own format: read back unknown (EN4)	*/
	ORIGIN_UNKNOWN			/*!< \brief none of these										*/
};

/*!	\brief an identifier and one of its names	*/
template<class Id>
using EnumName = std::pair<Id, std::string_view>;

/*!	\brief an identifier's name: its first entry in a table
 * 	\param	id		the identifier
 * 	\param	names	the table
 * 	\param	unknown	the name of an identifier not in the table
 * 	\return	the name
 */
template<class Id, std::size_t N>
[[nodiscard]] std::string enumName(Id id, const std::array<EnumName<Id>, N> &names, std::string_view unknown)
{
	for (const auto &[entry, name] : names)
		if (entry == id)
			return std::string(name);
	return std::string(unknown);
}

/*!	\brief the identifier a name stands for
 * 	\param	name	the name; case matters
 * 	\param	names	the table
 * 	\param	unknown	the identifier of a name not in the table
 * 	\return	the identifier
 */
template<class Id, std::size_t N>
[[nodiscard]] Id enumFromName(std::string_view name, const std::array<EnumName<Id>, N> &names, Id unknown)
{
	for (const auto &[entry, entryName] : names)
		if (entryName == name)
			return entry;
	return unknown;
}

inline constexpr auto euvIDNames = std::to_array<EnumName<euvID>>({{W171, "W171"}, {W193, "W193"}, {W195, "W195"}, {W284, "W284"}, {W304, "W304"}});
	/*!< \brief the wavelengths' names	*/

inline constexpr auto methodIDNames = std::to_array<EnumName<methodID>>({
	{METH_NUMERIC, "GridSph"}, {METH_NUMERIC, "GridSpheric"}, {METH_ELLIPTICAL, "GridEll"},
	{METH_ELLIPTICAL, "GridElliptic"}, {METH_SHC, "SHC"}});
	/*!< \brief the methods' names, and the older spellings still read	*/

inline constexpr auto modelIDNames = std::to_array<EnumName<modelID>>({{MODEL_PFSS, "PFSS"}, {MODEL_CSSS, "CSSS"}});
	/*!< \brief the models' names	*/

inline constexpr auto groupIDNames = std::to_array<EnumName<groupID>>({{GROUP_STANFORD, "Stanford"}, {GROUP_KIEL, "Kiel"}, {GROUP_BALA, "Bala"}});
	/*!< \brief the groups' names	*/

inline constexpr auto spacecraftIDNames = std::to_array<EnumName<spacecraftID>>({
	{SC_ACE, "ACE"}, {SC_HELIOS, "HELIOS"}, {SC_SOHO, "SOHO"}, {SC_STEREOA, "STEREO-A"}, {SC_STEREOB, "STEREO-B"},
	{SC_ULYSSES, "ULYSSES"}, {SC_VOYAGER1, "VOYAGER1"}, {SC_VOYAGER2, "VOYAGER2"}, {SC_NONE, "SC_NONE"}});
	/*!< \brief the spacecraft's names	*/

inline constexpr auto instrumentIDNames = std::to_array<EnumName<instrumentID>>({
	{INST_SOHO_LASCOC1, "LASCO_C1"}, {INST_SOHO_LASCOC2, "LASCO_C2"}, {INST_SOHO_LASCOC3, "LASCO_C3"},
	{INST_SOHO_EIT171, "EIT_171"}, {INST_SOHO_EIT195, "EIT_195"}, {INST_SOHO_EIT284, "EIT_284"},
	{INST_SOHO_EIT304, "EIT_304"}, {INST_ULYSSES_SWICS, "ULYSSES-SWICS"}, {INST_ULYSSES_SWOOPS, "ULYSSES-SWOOPS"},
	{INST_ULYSSES_VHMFGM, "ULYSSES-VHMFGM"}, {INST_ACE_SWEPAM_full, "ACE-SWEPAM_full"}, {INST_ACE_SWESWI, "ACE-SWESWI"},
	{INST_ACE_MAG4MIN, "ACE-MAG_4min"}, {INST_STEREO_MAG1MIN, "STEREO-MAG_1min"}, {INST_STEREO_PLASTIC, "STEREO-PLASTIC"}});
	/*!< \brief the instruments' names	*/

inline constexpr auto originIDNames = std::to_array<EnumName<originID>>({
	{ORIGIN_WSO, "WSO"}, {ORIGIN_NSOGONG, "GONG"}, {ORIGIN_NSOKPVT, "KPVT"}, {ORIGIN_SOHOMDI, "MDI"},
	{ORIGIN_SOHOMDI_DAILY, "MDIDAILY"}, {ORIGIN_VER_DAILY, "VERDAILY"}, {ORIGIN_SDOHMI, "HMI"}, {ORIGIN_OWN, "OWN"}});
	/*!< \brief the magnetogram origins' names	*/

// the solution files store these identifiers as four bytes read from the object (src/pfssSolutionInfo.cpp,
// src/instrument.cpp, src/synPhotMagfield.cpp): their size is part of the files' format
static_assert(sizeof(euvID) == sizeof(int) && sizeof(methodID) == sizeof(int) && sizeof(modelID) == sizeof(int)
			  && sizeof(groupID) == sizeof(int) && sizeof(spacecraftID) == sizeof(int)
			  && sizeof(instrumentID) == sizeof(int) && sizeof(originID) == sizeof(int), "the files' four bytes");

// every identifier but the unknown has a name - one added without its name does not compile; the methods' table
// holds two older names besides (test_enum checks each entry)
static_assert(std::size(euvIDNames) == WUNKNOWN && std::size(modelIDNames) == MODEL_UNKNOWN
			  && std::size(groupIDNames) == GROUP_UNKNOWN && std::size(spacecraftIDNames) == SC_NONE + 1
			  && std::size(instrumentIDNames) == INST_STEREO_MAG1MIN && std::size(originIDNames) == ORIGIN_UNKNOWN,
			  "a name for every identifier");

/*!	\brief a wavelength's name \param id the wavelength \return its name, "UnknownWL" for WUNKNOWN			*/
[[nodiscard]] inline std::string getStringFromEUVid(euvID id)				{ return enumName(id, euvIDNames, "UnknownWL"); }

/*!	\brief a group's name \param group the group \return its name, "UnknownGroup" for GROUP_UNKNOWN			*/
[[nodiscard]] inline std::string getStringFromGroupID(groupID group)		{ return enumName(group, groupIDNames, "UnknownGroup"); }

/*!	\brief a model's name \param model the model \return its name, "UnknownModel" for MODEL_UNKNOWN			*/
[[nodiscard]] inline std::string getStringFromModelID(modelID model)		{ return enumName(model, modelIDNames, "UnknownModel"); }

/*!	\brief a method's name \param method the method \return its name, "UnknownMethod" for METH_UNKNOWN		*/
[[nodiscard]] inline std::string getStringFromMethodID(methodID method)	{ return enumName(method, methodIDNames, "UnknownMethod"); }

/*!	\brief a spacecraft's name
 * 	\param	id	the spacecraft
 * 	\return	its name; "UnknownSpacecraft" for Voyager 2, which reads back as SC_VOYAGER2: EN1, deferred (refactor/BUGS.md)
 */
[[nodiscard]] inline std::string getStringFromSpacecraftID(spacecraftID id)
{
	if(id == SC_VOYAGER2)
		return "UnknownSpacecraft";													// EN1, deferred
	return enumName(id, spacecraftIDNames, "UnknownSpacecraft");
}

/*!	\brief an instrument's name \param id the instrument \return its name, "UnknownInstrument" for INST_NONE	*/
[[nodiscard]] inline std::string getStringFromInstrumentID(instrumentID id)	{ return enumName(id, instrumentIDNames, "UnknownInstrument"); }

/*!	\brief a magnetogram origin's name
 * 	\param	id	the origin
 * 	\return	its name; "UnkownOrigin", misspelled as data file names carry it, for ORIGIN_UNKNOWN: EN2, deferred
 */
[[nodiscard]] inline std::string getStringFromOriginID(originID id)		{ return enumName(id, originIDNames, "UnkownOrigin"); }

/*!	\brief the wavelength a name stands for \param str the name \return the wavelength, WUNKNOWN if none		*/
[[nodiscard]] inline euvID getEUVidFromString(const std::string &str)				{ return enumFromName(str, euvIDNames, WUNKNOWN); }

/*!	\brief the group a name stands for \param str the name \return the group, GROUP_UNKNOWN if none			*/
[[nodiscard]] inline groupID getGroupIDfromString(const std::string &str)			{ return enumFromName(str, groupIDNames, GROUP_UNKNOWN); }

/*!	\brief the model a name stands for \param str the name \return the model, MODEL_UNKNOWN if none			*/
[[nodiscard]] inline modelID getModelIDfromString(const std::string &str)			{ return enumFromName(str, modelIDNames, MODEL_UNKNOWN); }

/*!	\brief the method a name stands for, the older spellings too \param str the name \return the method, METH_UNKNOWN if none	*/
[[nodiscard]] inline methodID getMethodIDfromString(const std::string &str)		{ return enumFromName(str, methodIDNames, METH_UNKNOWN); }

/*!	\brief the spacecraft a name stands for \param sc the name \return the spacecraft, SC_NONE if none			*/
[[nodiscard]] inline spacecraftID getSpacecraftIDFromString(const std::string &sc)	{ return enumFromName(sc, spacecraftIDNames, SC_NONE); }

/*!	\brief the instrument a name stands for \param instr the name \return the instrument, INST_NONE if none		*/
[[nodiscard]] inline instrumentID getInstrumentIDfromString(const std::string &instr) { return enumFromName(instr, instrumentIDNames, INST_NONE); }

/*!	\brief the magnetogram origin a name stands for
 * 	\param	str	the name
 * 	\return	the origin, ORIGIN_UNKNOWN if none; ORIGIN_UNKNOWN for "OWN", which ORIGIN_OWN is written: EN4, deferred
 */
[[nodiscard]] inline originID getOriginIDfromString(const std::string &str)
{
	if(str == "OWN")
		return ORIGIN_UNKNOWN;														// EN4, deferred
	return enumFromName(str, originIDNames, ORIGIN_UNKNOWN);
}

#endif // ENUM_H
