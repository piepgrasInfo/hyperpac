#include "src/carRotInfo.h"
#include "src/filenames.h"

#include "engine/hcTools.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>

using namespace std;

namespace {

constexpr long int farPast		= -1000000000;		// the year of the dates of rotations before the list
constexpr long int farFuture	= 1000000000;		// and after it
constexpr double lastRotationDays	= 25.38;		// the list's last rotation: its end is not listed

}	// namespace

uint crInfoList::numCRinList            = 0;
int *crInfoList::listCRNum              = nullptr;
long int *crInfoList::listJulianDayNum  = nullptr;
double *crInfoList::listJulianDayFrac   = nullptr;
hcDate *crInfoList::dateStart           = nullptr;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          CRinfo
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

crInfo::crInfo(uint crnum)
{
	init(crnum);
}

bool crInfo::operator==(const crInfo &other) const
{
	return this->CRnum == other.CRnum;
}

bool crInfo::operator>(const crInfo &other) const
{
	return this->CRnum > other.CRnum;
}

bool crInfo::operator>=(const crInfo &other) const
{
	return this->CRnum >= other.CRnum;
}

bool crInfo::operator<(const crInfo &other) const
{
	return this->CRnum < other.CRnum;
}

bool crInfo::operator<=(const crInfo &other) const
{
	return this->CRnum <= other.CRnum;
}

void crInfo::initNULL()
{
	CRnum		= 0;
	timeStart	= hcDate();
	timeStop	= hcDate();
}

void crInfo::clear()
{
	initNULL();
}

void crInfo::init(uint rotation)
{
	clear();
	CRnum		= rotation;
	timeStart 	= crInfoList::getStartDate(static_cast<int>(rotation));
	timeStop 	= crInfoList::getStopDate(static_cast<int>(rotation));
}

void crInfo::dump(uint indent) const
{
	stringstream ind;
	if(indent > 0) ind << setw(static_cast<int>(indent)) << setfill(' ') << " ";
	const ios::fmtflags flags = cout.flags();			// the dump's alignment, not the program's
	const char fill = cout.fill();
	cout << ind.str() << "Dumping crInfo:\n";
	cout << left;
	cout << ind.str() << setw(20) << setfill(' ') << "Carrington rot #: " 	<< CRnum						<< "\n";
	cout << ind.str() << setw(20) << setfill(' ') << "start time:" 			<< timeStart.toSpiceString() 	<< "\n";
	cout << ind.str() << setw(20) << setfill(' ') << "end time:" 			<< timeStop.toSpiceString()		<< "\n";
	cout.flags(flags);
	cout.fill(fill);
}

bool crInfo::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	stream.write(reinterpret_cast<const char*>(&CRnum), sizeof(uint));
	retval &= timeStart.exportBinary(stream);
	retval &= timeStop.exportBinary(stream);
	return retval;
}

bool crInfo::importBinary(std::ifstream &stream)
{
	bool retval = true;
	stream.read(reinterpret_cast<char*>(&CRnum), sizeof(uint));
	retval &= timeStart.importBinary(stream);
	retval &= timeStop.importBinary(stream);
	return retval;
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          crInfoList
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

crInfoList::~crInfoList()
{
    clear();
}

void crInfoList::clear()
{
    if(first != nullptr)
    {
        const crListElement *element0 = first;

        while(element0 != nullptr)
        {
            crListElement *const element1 = element0->next;
            delete element0;
            element0 = element1;
        }
    }
    initNULL();
}

void crInfoList::initNULL()
{
    first   = nullptr;
    last    = nullptr;
}

void crInfoList::init()
{
    clear();
}

crListElement *crInfoList::getcrListElement(uint carRotNum)
{
    crListElement *element = first;

    while(element != nullptr && element->CRnum < carRotNum)
        element = element->next;

    if(element == nullptr)		        return nullptr;
    if(element->CRnum == carRotNum) return element;
    return nullptr;
}

bool crInfoList::appendObservation(uint carRotNum, originID origin, int pos)
{
    crListElement *element = getcrListElement(carRotNum);

    if(element != nullptr)
        return element->appendObservatory(origin, pos);

    auto made = std::make_unique<crListElement>(carRotNum);
    if(!made->appendObservatory(origin, pos))
        return false;
    element = made.release();					// the list's: clear() deletes it

    if(first == nullptr)
    {
        first   = element;
        last    = element;
        return true;
    }

    if(first->CRnum > carRotNum)
    {
        element->next   = first;
        first->prev     = element;
        first           = element;        
        return true;
    }

    crListElement *oldElement = first;

    while(true)
    {

        if(oldElement   == nullptr)
        {
            element->prev       = last;
            element->prev->next = element;
            last                = element;
            return true;
        }

        if(oldElement->CRnum > carRotNum)
        {
            element->prev       = oldElement->prev;
            element->prev->next = element;
            element->next       = oldElement;
            oldElement->prev    = element;
            return true;

        }
        oldElement = oldElement->next;
    }

    return false;
}

bool crInfoList::initStaticMembers()
{
    clearStaticMembers();

    const string filename = getFilename_crlist();

    if(!doesFileExist(filename))
    {
    	PRINTERR("the rotation list '" + filename + "' does not exist");
    	return false;
    }

    std::ifstream in(filename);
    // a line: the rotation, its start's year, month, day (with fraction), fractional year, and Julian day
    std::array<string, 6> field;
    while(in >> field[0] >> field[1] >> field[2] >> field[3] >> field[4] >> field[5])
    {
        // the start's Julian day, "2455418.11801": its whole days, and the fraction after the point
        const string &jd	= field[5];
        const size_t point	= jd.find('.');
        long int days		= 0;
        double fraction		= 0.0;
        from_chars(jd.data(), jd.data() + min(point, jd.size()), days);
        if(point != string::npos)
        	from_chars(jd.data() + point, jd.data() + jd.size(), fraction);		// ".11801"

        int cr = 0;
        from_chars(field[0].data(), field[0].data() + field[0].size(), cr);
        hcDate start;
        start.setFromJD(days, fraction);

        crNumbers.push_back(cr);
        jdNumbers.push_back(days);
        jdFractions.push_back(fraction);
        starts.push_back(start);
    }

    numCRinList			= static_cast<uint>(crNumbers.size());
    listCRNum			= crNumbers.data();
    listJulianDayNum	= jdNumbers.data();
    listJulianDayFrac	= jdFractions.data();
    dateStart			= starts.data();

    return true;
}

void crInfoList::clearStaticMembers(){

    crNumbers.clear();
    jdNumbers.clear();
    jdFractions.clear();
    starts.clear();

    numCRinList			= 0;					// forgotten as well as freed: a read after it, a second call
    listCRNum			= nullptr;
    listJulianDayNum	= nullptr;
    listJulianDayFrac	= nullptr;
    dateStart			= nullptr;
}

std::optional<uint> crInfoList::indexOf(int carRotNum, hcDate &instead)
{
    if(numCRinList == 0)
	{
    	PRINTERR("the rotation list is not initialized (crInfoList::initStaticMembers): no date of rotation "
    			 + to_string(carRotNum));
    	instead = hcDate();
    	return std::nullopt;
	}

    if(carRotNum < listCRNum[0] || carRotNum > listCRNum[numCRinList-1])
    {
        instead.set(carRotNum < listCRNum[0] ? farPast : farFuture, 0, 0, 0, 0, 0);
        return std::nullopt;
    }

    for(uint i=0; i<numCRinList; ++i)
        if(carRotNum == listCRNum[i])
            return i;

    PRINTERR("rotation " + to_string(carRotNum) + " is not in the list");
    instead = hcDate();
    return std::nullopt;
}

hcDate crInfoList::stopOf(uint index)
{
    return index + 1 < numCRinList	? dateStart[index+1]			// where the next begins
    								: dateStart[index] + static_cast<int128>(lastRotationDays * 86400 * hcDate::facSec);
}

hcDate crInfoList::getStartDate(int carRotNum)
{
    hcDate instead;
    const std::optional<uint> index = indexOf(carRotNum, instead);
    return index ? dateStart[*index] : instead;
}

hcDate crInfoList::getStopDate(int carRotNum)
{
    hcDate instead;
    const std::optional<uint> index = indexOf(carRotNum, instead);
    return index ? stopOf(*index) : instead;
}

int crInfoList::getCRnumber(const hcDate &date)
{
    if(numCRinList == 0)
    {
    	PRINTERR("the rotation list is not initialized (crInfoList::initStaticMembers): no rotation of "
    			 + date.toSpiceString());
    	return std::numeric_limits<int>::min();
    }

    if(date - dateStart[0] < 0)
        return std::numeric_limits<int>::min();

    if(stopOf(numCRinList-1) - date < 0)				// after the last rotation's end - not its start
        return std::numeric_limits<int>::max();

    uint i = 0;
    while(stopOf(i) - date < 0)							// the first rotation not over by the date
        ++i;

    return listCRNum[i];
}

void crInfoList::dump() const
{
    uint i=0;
    printf("Dumping crInfoList:\n");
    const crListElement *element = first;

    while(element != nullptr)
    {
        printf("\nElement %u:\n", ++i);
        element->dump();
        element = element->next;
    }

}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          crListElement
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

crListElement::crListElement(int carRotNum)
{
    init(carRotNum);
}

crListElement::~crListElement()
{
    clear();
}

void crListElement::clear()
{
    initNULL();
}

void crListElement::initNULL()
{
    prev            	= nullptr;
    next            	= nullptr;
    for(std::vector<int> *solutions : {&wso, &kpvt, &mdi, &mdiDaily, &gong, &hmi, &own})
    	solutions->clear();
    WSO_solution    	= nullptr;
    KPVT_solution   	= nullptr;
    MDI_solution    	= nullptr;
    MDIDAILY_solution   = nullptr;
    GONG_solution   	= nullptr;
    HMI_solution    	= nullptr;
    OWN_solution		= nullptr;
    numWSO          	= 0;
    numKPVT         	= 0;
    numMDI          	= 0;
    numMDIDAILY     	= 0;
    numGONG         	= 0;
    numHMI          	= 0;
    numOWN				= 0;
}

void crListElement::init(int carRotNum)
{
    clear();
    crInfo::init(static_cast<uint>(carRotNum));
}

void crListElement::append(std::vector<int> &solutions, int *&view, uint &count, int pos)
{
    solutions.push_back(pos);
    view	= solutions.data();					// the view follows the vector, which may have moved
    count	= static_cast<uint>(solutions.size());
}

bool crListElement::appendObservatory(originID origin, int pos)
{
    if(origin == ORIGIN_WSO)		        append(wso,			WSO_solution, 		numWSO, 		pos);
    else if(origin == ORIGIN_NSOKPVT)		append(kpvt,		KPVT_solution, 		numKPVT, 		pos);
    else if(origin == ORIGIN_SOHOMDI)		append(mdi,			MDI_solution, 		numMDI, 		pos);
    else if(origin == ORIGIN_SOHOMDI_DAILY)	append(mdiDaily,	MDIDAILY_solution, 	numMDIDAILY, 	pos);
    else if(origin == ORIGIN_NSOGONG)		append(gong,		GONG_solution, 		numGONG, 		pos);
    else if(origin == ORIGIN_SDOHMI)		append(hmi,			HMI_solution, 		numHMI, 		pos);
    else if(origin == ORIGIN_OWN)			append(own,			OWN_solution, 		numOWN, 		pos);
    else
    {
        PRINTERR("observatory " + getStringFromOriginID(origin) + " not supported: no solution filed");
        return false;
    }
    return true;
}

void crListElement::dump() const
{
    printf("Dumping crListElement %i\n", CRnum);
    if(prev == nullptr)        printf("Previous: NULL");
    else			        printf("Previous: %i", prev->CRnum);
    if(next == nullptr)        printf("\tNext: NULL\n");
    else			        printf("\tNext: %i\n", next->CRnum);

    printf("WSO (%u):\t", numWSO);
    for(uint i=0; i<numWSO; ++i)	    printf("%i\t", WSO_solution[i]);

    printf("\nKPVT (%u):\t", numKPVT);
    for(uint i=0; i<numKPVT; ++i)		printf("%i\t", KPVT_solution[i]);

    printf("\nMDI (%u):\t", numMDI);
    for(uint i=0; i<numMDI; ++i)		printf("%i\t", MDI_solution[i]);

    printf("\nMDIDAILY (%u):\t", numMDIDAILY);
	for(uint i=0; i<numMDIDAILY; ++i)	printf("%i\t", MDIDAILY_solution[i]);

    printf("\nGONG (%u):\t", numGONG);
    for(uint i=0; i<numGONG; ++i)       printf("%i\t", GONG_solution[i]);

    printf("\nHMI (%u):\t", numHMI);
    for(uint i=0; i<numHMI; ++i)		printf("%i\t", HMI_solution[i]);

    printf("\nOWN (%u):\t", numOWN);
	for(uint i=0; i<numOWN; ++i)		printf("%i\t", OWN_solution[i]);

    printf("\n\n");
}

