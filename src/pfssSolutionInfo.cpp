#include "src/pfssSolutionInfo.h"

#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <tuple>

#include "engine/hcConstants.h"

using namespace std;

namespace {

/*!	\brief cout's format kept for the scope of a dump: dump() left cout left-aligned (PI7, as IN14's)	*/
class CoutFormat
{
	const std::ios::fmtflags flags	= cout.flags();		/*!< \brief cout's flags when the dump began	*/
	const char fill					= cout.fill();		/*!< \brief its fill character then			*/

public:
	CoutFormat() = default;
	CoutFormat(const CoutFormat &) = delete;
	CoutFormat(CoutFormat &&) = delete;
	CoutFormat &operator=(const CoutFormat &) = delete;
	CoutFormat &operator=(CoutFormat &&) = delete;
	/*!	\brief restores cout's flags and fill	*/
	~CoutFormat()
	{
		cout.flags(flags);
		cout.fill(fill);
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          PFSSsolutionInfo
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

PFSSsolutionInfo::PFSSsolutionInfo(const SynopticInfo &synInf, uint floatSize, modelID solutionModel, methodID solutionMethod,
									groupID solutionGroup, hcFloat ssRadius, hcFloat ssEllipticity, uint order, uint shells,
									uint latitudes, uint longitudes) :
	SynopticInfo(synInf),
	sizeofFloat(floatSize),
	model(solutionModel),
	method(solutionMethod),
	group(solutionGroup),
	rss(ssRadius),
	ell(ssEllipticity),
	orderSHC(order),
	numR(shells),
	numTheta(latitudes),
	numPhi(longitudes)
{}

// the order the old operator> kept, then what its operator== compared or should have and the order did not: == compared
// neither the method nor the model or group, > ordered by the method, so two infos were equal and greater at once (PI6)
std::partial_ordering PFSSsolutionInfo::operator<=>(const PFSSsolutionInfo &other) const
{
	return std::tie(CRnum, rss, ell, method, orderSHC, instrument, maxSinLat, dailyID, numR, numTheta, numPhi, model, group, sinLatFormat)
	   <=> std::tie(other.CRnum, other.rss, other.ell, other.method, other.orderSHC, other.instrument, other.maxSinLat, other.dailyID,
					other.numR, other.numTheta, other.numPhi, other.model, other.group, other.sinLatFormat);
}

bool PFSSsolutionInfo::operator==(const PFSSsolutionInfo &other) const
{
	return (*this <=> other) == 0;
}

void PFSSsolutionInfo::init(const SynopticInfo &synInf, uint floatSize, modelID solutionModel, methodID solutionMethod,
							groupID solutionGroup, hcFloat ssRadius, hcFloat ssEllipticity, uint order, uint shells, uint latitudes,
							uint longitudes)
{
	SynopticInfo::operator=(synInf);
	sizeofFloat	= floatSize;
	model		= solutionModel;
	method		= solutionMethod;
	group		= solutionGroup;
	rss			= ssRadius;
	ell			= ssEllipticity;
	orderSHC	= order;
	numR		= shells;
	numTheta	= latitudes;
	numPhi		= longitudes;
}

// TODO (PI4, deferred, refactor/units/src/pfssSolutionInfo/binary-record.pdf): rss and ell are written as the first
// sizeofFloat bytes of a double - with 4 its low half, with 0 nothing, and the record cannot be read back
bool PFSSsolutionInfo::exportBinary(std::ofstream &stream)
{
	bool retval = true;
	stream.write(reinterpret_cast<char*>(&sizeofFloat),		sizeof(uint));
	SynopticInfo::exportBinary(stream);
	stream.write(reinterpret_cast<char*>(&model),			sizeof(int));
	stream.write(reinterpret_cast<char*>(&method),			sizeof(int));
	stream.write(reinterpret_cast<char*>(&group),			sizeof(int));
	stream.write(reinterpret_cast<char*>(&rss),				sizeofFloat);
	stream.write(reinterpret_cast<char*>(&ell),				sizeofFloat);
	stream.write(reinterpret_cast<char*>(&orderSHC), 		sizeof(uint));
	stream.write(reinterpret_cast<char*>(&numR), 			sizeof(uint));
	stream.write(reinterpret_cast<char*>(&numTheta), 		sizeof(uint));
	stream.write(reinterpret_cast<char*>(&numPhi), 			sizeof(uint));
	retval &= dateComputed.exportBinary(stream);
	stream.write(reinterpret_cast<char*>(&computationTime), sizeof(uint));
	stream.write(reinterpret_cast<char*>(&solutionSteps), 	sizeof(uint));
	return retval;
}

// TODO (PI3, PI5, deferred, binary-record.pdf): the record's float size is not kept in sizeofFloat; SynopticInfo's
// result is dropped and the stream is not asked after the date, so a record cut in its last 8 bytes reads as whole
bool PFSSsolutionInfo::importBinary(std::ifstream &stream)
{
	bool retval = true;
	uint sizeoffloat	= 0;
	stream.read(reinterpret_cast<char*>(&sizeoffloat),	sizeof(uint));
	if(sizeoffloat != 4 && sizeoffloat != 8) return false;

	// one zeroed buffer for both floats, as the new float or double it replaces: a read cut short leaves what was there.
	// It was deleted as a char * - new-delete-type-mismatch
	std::array<char, sizeof(double)> buffer{};
	const auto readFloat = [&stream, &buffer, sizeoffloat]
	{
		stream.read(buffer.data(), sizeoffloat);
		if(sizeoffloat == 4)
		{
			float value = 0.0F;
			std::memcpy(&value, buffer.data(), sizeof(float));
			return static_cast<hcFloat>(value);
		}
		double value = 0.0;
		std::memcpy(&value, buffer.data(), sizeof(double));
		return static_cast<hcFloat>(value);
	};

	SynopticInfo::importBinary(stream);
	stream.read(reinterpret_cast<char*>(&model),			sizeof(int));
	stream.read(reinterpret_cast<char*>(&method),			sizeof(int));
	stream.read(reinterpret_cast<char*>(&group),			sizeof(int));
	rss = readFloat();
	ell = readFloat();
	stream.read(reinterpret_cast<char*>(&orderSHC), 		sizeof(uint));
	stream.read(reinterpret_cast<char*>(&numR), 			sizeof(uint));
	stream.read(reinterpret_cast<char*>(&numTheta), 		sizeof(uint));
	stream.read(reinterpret_cast<char*>(&numPhi), 			sizeof(uint));
	retval &= dateComputed.importBinary(stream);
	stream.read(reinterpret_cast<char*>(&computationTime), sizeof(uint));
	stream.read(reinterpret_cast<char*>(&solutionSteps), 	sizeof(uint));
	return retval;
}

string PFSSsolutionInfo::toString() const
{
	stringstream retval;
	retval.precision(4);
	retval << setw(4) 	<< setfill('0') << CRnum						 		<< " ";
	retval << setw(10) 	<< setfill(' ') << getStringFromMethodID(method) 		<< " ";
	retval << setw(10) 	<< setfill(' ') << getStringFromOriginID(instrument)	<< " ";
	retval << fixed 	<< rss/r_sol											<< " ";
	retval << ell 																<< " ";
	retval << setw(4)	<< orderSHC 											<< " ";
	retval << setw(4) 	<< setfill(' ') << numR									<< " ";
	retval << setw(4) 	<< setfill(' ') << numTheta								<< " ";
	retval << setw(4) 	<< setfill(' ') << numPhi								<< " ";
	retval << maxSinLat															<< " ";
	return retval.str();
}

void PFSSsolutionInfo::dump(uint indent) const
{
	const CoutFormat keep;
	stringstream ind;
	if(indent > 0) ind << setw(static_cast<int>(indent)) << setfill(' ') << " ";
	cout << ind.str() << "Dumping PFSSsolutionInfo:\n";
	SynopticInfo::dump(indent+1);
	cout << left;
    cout << ind.str() << setw(20) << setfill(' ') << "float:" <<(sizeofFloat==4?"single":(sizeofFloat==8?"double":(sizeofFloat==16?"long double":"unknown"))) << "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "Model:"			<< getStringFromModelID(model)		<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "Group:"			<< getStringFromGroupID(group)		<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "Method:"			<< getStringFromMethodID(method)	<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "rss:"				<< rss / r_sol						<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "ell:"				<< ell								<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "orderSHC:"		<< orderSHC							<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "numR:"			<< numR								<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "numT:"			<< numTheta							<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "numP:"			<< numPhi							<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "dailyID:"			<< dailyID							<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "compTime:"		<< computationTime					<< "\n";
    cout << ind.str() << setw(20) << setfill(' ') << "timestamp:"		<< dateComputed.toSpiceString()		<< "\n";
    fflush(stdout);
}
