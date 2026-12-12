#include "engine/imageStatistics.h"

#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;


ImageStatistics::ImageStatistics(const percentiles &percs, uint pixels, hcFloat average, hcFloat deviation) :
	numPixels(pixels), perc(percs), mean(average), stddev(deviation)
{}

ImageStatistics &ImageStatistics::operator+=(const ImageStatistics &other)
{
	numPixels 	+= other.numPixels;
	mean		+= other.mean;
	stddev		+= other.stddev;
	perc		+= other.perc;
	return *this;
}

ImageStatistics &ImageStatistics::operator/=(hcFloat factor)
{
	numPixels	= static_cast<uint>(numPixels / factor);		// a count: truncated
	mean		/= factor;
	stddev		/= factor;
	perc		/= factor;
	return *this;
}

string ImageStatistics::toString() const
{
	stringstream retval;
	retval.precision(4);
	retval << setw(6) << setfill(' ') << numPixels 	<< " ";	// 0
	retval << fixed << mean 						<< " ";	// 1
	retval << fixed << stddev						<< " "; // 2
	retval << perc.toString();								// 3->21
	return retval.str();
}

void ImageStatistics::dump() const
{
	const ios::fmtflags flags = cout.flags();			// the dump's alignment, not the program's
	cout << left;
	cout << "Dumping ImageStatistics:\n";
	cout << setw(20) << setfill(' ') << "# pixels:" << numPixels 	<< "\n";
	cout << setw(20) << setfill(' ') << "mean:" 	<< mean 		<< "\n";
	cout << setw(20) << setfill(' ') << "stddev:" 	<< stddev 		<< "\n";
	cout.flags(flags);
}
