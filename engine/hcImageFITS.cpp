#include "engine/hcImageFITS.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "fftw3.h"
#include "engine/hcConstants.h"
#include "extern/soil/SOIL.h"

using namespace std;

namespace {

// reports a failed CFITSIO call as PRINTERR would at the caller's line, with CFITSIO's explanation, then
// empties CFITSIO's message stack onto stderr
void reportFitsError(int line, const string &what, int status)
{
	std::array<char, FLEN_STATUS> text{};
	fits_get_errstatus(status, text.data());
	cerr << genStreamMessage(__FILE__, line, what + " (CFITSIO " + to_string(status) + ": " + text.data() + ")");
	fits_report_error(stderr, status);
}

// whether a value is data: the files mark missing data with 1e-20, and the statistics count values above 1e-6
bool holdsData(hcFloat value)
{
	return fabs(value - 1E-20) > 1E-6 && value > 0.0;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageFITS
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcImageFITS::hcImageFITS(const hcImageFITS &other) :
	hcImageFloat(other)								// the pixels, not the file
{}

hcImageFITS::hcImageFITS(uint newWidth, uint newHeight) :
	hcImageFloat(newWidth, newHeight)
{}

hcImageFITS::hcImageFITS(const std::string &path)
{
	hcImageFITS::load(path);
}

void hcImageFITS::FileCloser::operator()(fitsfile *file) const
{
	int status = 0;

	const lock_guard<mutex> lock(mutexFits);
	if (fits_close_file(file, &status))
		reportFitsError(__LINE__, "the FITS file could not be closed", status);
}

void hcImageFITS::clear()
{
	file.reset();
	filename.clear();
}

hcImageFITS &hcImageFITS::operator =(const hcImageFITS &other)
{
	if(this == &other)
		return *this;

	clear();									// closes this image's file: the copy has none
	hcImageFloat::operator=(other);

	return *this;
}

bool hcImageFITS::load(const string &path)
{
	if (!checkFileEx(path, "FITShandler::load"))	return false;

	clear();
	this->filename		= path;
	bool result			= true;
	const long firstPixel 	= 1;
	float nullval		= 1E-20f;
	int bugCounter 		= 0;
	std::array<long, 2> numAxes{};

	int status			= 0;
	int nfound			= 0;
	int anynull			= 0;

	fitsfile *opened	= nullptr;						// the image's file once its data are read

	const lock_guard<mutex> lock(mutexFits);
	while ((bugCounter++ < 10) && fits_open_file(&opened, path.data(), READWRITE, &status))
		if (bugCounter < 10)	status = 0;		// CFITSIO does nothing while status holds an error: retry from 0

	if (bugCounter > 10)
	{
		reportFitsError(__LINE__, "'" + path + "' could not be opened", status);
		result = false;
	}

	if (result && fits_read_keys_lng(opened, "NAXIS", 1, 2, numAxes.data(), &nfound, &status))
	{
		reportFitsError(__LINE__, "the size of '" + path + "' could not be read; trying again", status);
		int closeStatus = 0;						// not clear(): it locks the mutex this already holds
		fits_close_file(opened, &closeStatus);
		opened		= nullptr;
		status 		= 0;
		bugCounter 	= 0;
		result 		= true;
		while ((bugCounter++ < 10) && fits_open_file(&opened, path.data(), READWRITE, &status))
			if (bugCounter < 10)	status = 0;

		if(bugCounter > 10)
		{
			reportFitsError(__LINE__, "'" + path + "' could not be opened again", status);
			result = false;
		}

		if (result && fits_read_keys_lng(opened, "NAXIS", 1, 2, numAxes.data(), &nfound, &status))
		{
			reportFitsError(__LINE__, "the size of '" + path + "' could not be read again", status);
			result = false;
		}
	}

	if(result && nfound < 2)						// NAXIS1 alone: the height would be whatever numAxes[1] held
	{
		PRINTERR("'" + path + "' has " + to_string(nfound) + " image axis; two are needed");
		result = false;
	}

	if(result)
	{
		const auto numPixels = static_cast<uint>(numAxes[0] * numAxes[1]);
		std::vector<float> inArray(numPixels);		// this is necessary because data is stored in single precision,
													// hcImageFloat might be double

		if(fits_read_img(opened, TFLOAT, firstPixel, numPixels, &nullval, inArray.data(), &anynull, &status))
		{
			reportFitsError(__LINE__, "the image in '" + path + "' could not be read", status);
			result = false;
		}

		if(result)									// read before init(): a failed load leaves the pixels alone
		{
			init(static_cast<uint>(numAxes[0]), static_cast<uint>(numAxes[1]));
			std::copy(inArray.begin(), inArray.end(), data.get());
		}
	}

	if(!result && opened != nullptr)					// opened, but not an image this can read: not its file
	{
		int closeStatus = 0;
		fits_close_file(opened, &closeStatus);
	}
	else if(result)
		file.reset(opened);							// empty since clear(): nothing is closed under the lock

	if(!result)
	{
		PRINTERR("'" + path + "' could not be loaded as a FITS image");
		filename.clear();
	}
	return result;
}

bool hcImageFITS::dumpAllKeys() const
{
	if(!file)
	{
		PRINTERR("no FITS file is open");
		return false;
	}
	std::array<char, FLEN_CARD> card{};
	int status = 0, nkeys = 0;

	const lock_guard<mutex> lock(mutexFits);
	fits_get_hdrspace(file.get(), &nkeys, nullptr, &status);

	for (int ii = 1; ii <= nkeys; ii++)
	{
		fits_read_record(file.get(), ii, card.data(), &status);
		cout << card.data() << "\n";
	}

	if (status)	reportFitsError(__LINE__, "the keys of '" + filename + "' could not be read", status);
	return(status==0);
}

bool hcImageFITS::readKeyString(const string &keyname, string &retval) const
{
	retval = "";

	if (!file)
	{
		PRINTERR("no FITS file is open to read '" + keyname + "' from");
		return false;
	}

	int status 		= 0;
	bool result 	= true;
	std::array<char, FLEN_COMMENT> comment{};
	std::array<char, FLEN_VALUE> val{};

	const lock_guard<mutex> lock(mutexFits);
	if(fits_read_key(file.get(), TSTRING, keyname.data(), val.data(), comment.data(), &status))
		result = false;

	retval = val.data();
	return result;
}

bool hcImageFITS::readKeyFloat(const string &keyname, hcFloat &value) const
{
	if (!file)
	{
		PRINTERR("no FITS file is open to read '" + keyname + "' from");
		return false;
	}

	int status 		= 0;
	bool result 	= true;
	std::array<char, FLEN_COMMENT> comment{};
	float val		= -1.0;

	const lock_guard<mutex> lock(mutexFits);
	if (fits_read_key(file.get(), TFLOAT, keyname.data(), &val, comment.data(), &status))
	{
		reportFitsError(__LINE__, "key '" + keyname + "' not found", status);
		result = false;
	}

	value = val;

	return result;
}

bool hcImageFITS::writeKeyFloat(const string &keyname, const string &comment, hcFloat value)
{
	int status 	= 0;
	bool result = true;

	if(!file)
	{
		PRINTERR("no FITS file is open to write '" + keyname + "' to: save the image first");
		return false;
	}

	// the card is written by hand: CFITSIO pads the keyword in a way the SAO viewer cannot read

	stringstream payload;
	payload << std::setw(7) << std::left << keyname << " = " << value;
	if(!comment.empty()) payload << " / " << comment;

	const string card = payload.str().substr(0, 79);		// a card is 80 characters: what snprintf into 80 kept

	const lock_guard<mutex> lock(mutexFits);
	if (fits_update_card(file.get(), keyname.data(), card.c_str(), &status))
	{
		reportFitsError(__LINE__, "key '" + keyname + "' could not be written", status);
		result = false;
	}

	return result;
}

bool hcImageFITS::writeKeyString(const string &keyname, const string &comment, const string &value)
{
	int status 	= 0;
	string val 	= value;

	if(!file)
	{
		PRINTERR("no FITS file is open to write '" + keyname + "' to: save the image first");
		return false;
	}

	const lock_guard<mutex> lock(mutexFits);
	if (fits_update_key(file.get(), TSTRING, keyname.data(), static_cast<void*>(val.data()), comment.data(), &status))
	{
		reportFitsError(__LINE__, "key '" + keyname + "' could not be written", status);
		return false;
	}

	return true;
}

bool hcImageFITS::writeKeyComment(const string &comment)
{
	int status 	= 0;
	bool result = true;

	if(!file)
	{
		PRINTERR("no FITS file is open to write a comment to: save the image first");
		return false;
	}

	const lock_guard<mutex> lock(mutexFits);
	if (fits_write_comment(file.get(), comment.data(), &status))
	{
		reportFitsError(__LINE__, "comment '" + comment + "' could not be written", status);
		result = false;
	}

	return result;
}

bool hcImageFITS::save(const string &path)
{
	bool retval			= true;
	const long numElements 	= width * height;
	const long fpixel 		= 1;
	const int naxis 			= 2;
	std::array<long, 2> naxes	= { width, height };
	int status 			= 0;
	const int bitpix 			= FLOAT_IMG;

	{
		const lock_guard<mutex> lock(mutexFits);		// released before load() below takes it
		if(!file || path != filename)
		{
			int closeStatus = 0;
			if(file)									// another file is open: close it, not lose it
				fits_close_file(file.release(), &closeStatus);
			(void)remove(path.data());					// nothing there is fine
			fitsfile *created = nullptr;
			if (fits_create_file(&created, path.data(), &status))
			{
				reportFitsError(__LINE__, "'" + path + "' could not be created", status);
				retval = false;
			}
			else if (fits_create_img(created, bitpix, naxis, naxes.data(), &status))
			{
				reportFitsError(__LINE__, "the image in '" + path + "' could not be created", status);
				retval = false;
			}

			if(!retval)
			{
				if(created != nullptr)						// created, but without an image: not a file to keep open
					fits_close_file(created, &closeStatus);
				return false;
			}
			file.reset(created);						// empty: nothing is closed under the lock
		}

		std::vector<float> outArray(static_cast<size_t>(numElements));

		for(uint x=0; x<width;++x)
			for(uint y=0; y<height; ++y)
				outArray[y * width + x] = static_cast<float>(content(x,y));

		if (fits_write_img(file.get(), TFLOAT, fpixel, numElements, outArray.data(), &status))
		{
			reportFitsError(__LINE__, "the image could not be written to '" + path + "'", status);
			retval = false;
		}

		if (fits_close_file(file.get(), &status))
		{
			reportFitsError(__LINE__, "'" + path + "' could not be closed", status);
			retval = false;
		}
		else	(void)file.release();					// closed
	}

	if(!retval)	return false;

	return hcImageFITS::load(path);
}

hcFloat hcImageFITS::getHistogramMaximum(uint numBins) const
{
	const percentiles perc = getPercentiles();
	const hcFloat maxVal		= perc.perc90();
	const hcFloat dVal		= maxVal/numBins;
	std::vector<uint> binCount(numBins, 0);

	for(uint x=0; x<width; ++x)
		for(uint y=0;y<height; ++y)
		{
			const hcFloat val	= content(x,y);
			if(holdsData(val) && val <= maxVal)
			{
				uint ind = static_cast<uint>(floor(val/dVal));
				if(ind >= numBins)				// val == maxVal, a pixel's value: the last bin is closed
					ind = numBins - 1;
				++binCount[ind];
			}
		}

	uint max 	= 0;
	uint maxI	= 0;

	for(uint i=0; i<numBins; ++i)
		if(binCount[i] > max)
		{
			max 	= binCount[i];
			maxI	= i;
		}

	const hcFloat retval = dVal*(2*maxI+1)/2.0;

	return retval;
}

ImageStatistics hcImageFITS::getImageStatistics() const
{
	ImageStatistics retval;
	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			if(data[y * width + x] != 0.0)	++retval.numPixels;

	retval.perc	= getPercentiles();
	getMean(*this, retval.mean, retval.stddev);

	return retval;
}

percentileDataStruct hcImageFITS::getPercentiles() const
{
	percentileDataStruct retval;

	uint count = 0;
	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			if(holdsData(content(x,y)))
				++count;
		}

	std::vector<hcFloat> arr(count);
	count			= 0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			if(holdsData(content(x,y)))
				arr[count++] = content(x,y);

	if(count == 0)
	{
		PRINTERR("no pixel holds data: there are no percentiles");
		return retval;
	}

	std::sort(arr.begin(), arr.end());

	retval = percentiles::fromSortedSamples(arr.data(), count);

	return retval;
}

void hcImageFITS::normalize()
{
	hcFloat omin	= numeric_limits<hcFloat>::infinity();
	hcFloat omax	= -numeric_limits<hcFloat>::infinity();

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const hcFloat val = operator ()(x,y);
			if(val > omax)
				omax = val;
			if(val < omin)
				omin = val;
		}

	const hcFloat nmax	= 1.0;
	const hcFloat nmin	= 0.0;
	const hcFloat tf 		= (nmax-nmin)/(omax-omin);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const hcFloat val 	= operator ()(x,y);
			const hcFloat nval	= (val-omin) * tf + nmin;
			operator()(x,y) = nval;
		}
}

void hcImageFITS::rescale(uint newWidth, uint newHeight)
{
	hcImageFITS newImage;
	rescaleImage(*this, newImage, newWidth, newHeight, FILTER_LANCZOS3, true);
	init(newWidth, newHeight);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			this->operator ()(x,y) = newImage(x,y);
}

hcFloat hcImageFITS::crosscor(const hcImageFITS &other, uint /*i*/, uint /*j*/) const
{
	hcImageFITS otherCpy(other);

	if(other.width != width || other.height != height)
	{
		PRINTERR("the other image is " + to_string(other.width) + " x " + to_string(other.height) + ", this one "
		         + to_string(width) + " x " + to_string(height) + ": the other is rescaled to match");
		otherCpy.rescale(width, height);
	}

	hcFloat thisAve 	= 0.0;
	hcFloat otherAve	= 0.0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const hcFloat thisVal 	= content(x,y);
			const hcFloat otherVal	= otherCpy(x,y);

			if(!std::isnan(thisVal))
				thisAve += thisVal;

			if(!std::isnan(otherVal))
				otherAve += otherVal;
		}

	thisAve 	/= width * height;
	otherAve	/= width * height;

	hcFloat fDenom	= 0.0f;
	hcFloat gDenom	= 0.0f;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			hcFloat f	 = content(x,y) 	- thisAve;
			hcFloat g	 = otherCpy(x,y) 	- otherAve;
			f *= f;
			g *= g;

			fDenom	+= f;
			gDenom	+= g;
		}

	const hcFloat denom	= sqrt(fDenom * gDenom);
	hcFloat correl	= 0.0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			correl += (content(x, y) - thisAve) * (otherCpy(x,y) - otherAve);

	correl /= denom;

	return correl;
}

void hcImageFITS::fft(hcImageFITS &real, hcImageFITS &imag) const
{
	const uint hHalf	= height / 2 + 1;		// FFTW's real transform keeps the last axis' non-redundant half
	std::vector<double> in(width*height);
	const std::unique_ptr<fftw_complex[], decltype(&fftw_free)> out(
		static_cast<fftw_complex*>(fftw_malloc(sizeof(fftw_complex) * width * hHalf)), fftw_free);

	real.init(width, height);
	imag.init(width, height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			in[y + height*x] = data[y*width+x];


	fftw_plan p			= fftw_plan_dft_r2c_2d(static_cast<int>(width), static_cast<int>(height), in.data(), out.get(), FFTW_ESTIMATE);

	fftw_execute(p);
	fftw_destroy_plan(p);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			// the other half is the complex conjugate of the coefficient at (-x, -y)
			const bool stored	= y < hHalf;
			const uint xs		= stored ? x : (width  - x) % width;
			const uint ys		= stored ? y : height - y;
			real(x,y) = out[ys + hHalf*xs][0];
			imag(x,y) = stored ? out[ys + hHalf*xs][1] : -out[ys + hHalf*xs][1];
		}
}

bool hcImageFITS::fft_inv(const hcImageFITS &real, const hcImageFITS &imag)
{
	if(real.width != imag.width || real.height != imag.height)
	{
		PRINTERR("the real part is " + to_string(real.width) + " x " + to_string(real.height) + ", the imaginary "
		         + to_string(imag.width) + " x " + to_string(imag.height));
		return false;
	}

	init(real.width, real.height);

	const uint hHalf	= height / 2 + 1;		// FFTW's inverse real transform reads the non-redundant half
	std::vector<double> out(width*height);
	const std::unique_ptr<fftw_complex[], decltype(&fftw_free)> in(
		static_cast<fftw_complex*>(fftw_malloc(sizeof(fftw_complex) * width * hHalf)), fftw_free);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<hHalf; ++y)
		{
			in[y + hHalf*x][0] = real.content(x,y);
			in[y + hHalf*x][1] = imag.content(x,y);
		}


	fftw_plan p			= fftw_plan_dft_c2r_2d(static_cast<int>(width), static_cast<int>(height), in.get(), out.data(), FFTW_ESTIMATE);

	fftw_execute(p);
	fftw_destroy_plan(p);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			operator()(x,y) = out[y + height*x] / (width*height);

	return true;
}

bool rescaleImage(const hcImageFITS &dataIn, hcImageFITS &dataOut, uint widthOut, uint heightOut, FREE_IMAGE_FILTER filter, bool /*debug*/)
{
	const uint widthIn	= dataIn.width;
	const uint heightIn	= dataIn.height;
	std::vector<float> imgCopy1(widthIn*heightIn);
	std::vector<float> imgCopy2(widthOut*heightOut);

	dataOut.init(widthOut, heightOut);

	for(uint x=0; x<widthIn; ++x)
		for(uint y=0; y<heightIn; ++y)
			imgCopy1[y*widthIn+x] = static_cast<float>(dataIn.content(x,y));

	using Bitmap		= std::unique_ptr<FIBITMAP, decltype(&FreeImage_Unload)>;
	const Bitmap imgIn(FreeImage_AllocateT(FIT_FLOAT, static_cast<int>(widthIn), static_cast<int>(heightIn)), FreeImage_Unload);
	const uint inRowBytes 	= widthIn  * sizeof(float);

	for (uint i=0; i<heightIn; ++i)
	{
	    BYTE* ptr2Line = FreeImage_GetScanLine(imgIn.get(), static_cast<int>(i));
	    std::copy_n(reinterpret_cast<const BYTE*>(imgCopy1.data())+(inRowBytes*i), inRowBytes, ptr2Line);
	}

	const Bitmap imgOut(FreeImage_Rescale(imgIn.get(), static_cast<int>(widthOut), static_cast<int>(heightOut), filter), FreeImage_Unload);
	const uint outRowBytes	= widthOut * sizeof(float);

	for (uint i=0; i<heightOut; ++i)
	{
		BYTE* ptr2Line = FreeImage_GetScanLine(imgOut.get(), static_cast<int>(i));
		std::copy_n(ptr2Line, outRowBytes, reinterpret_cast<BYTE*>(imgCopy2.data())+(outRowBytes*i));
	}

	for(uint x=0; x<widthOut; ++x)
		for(uint y=0; y<heightOut; ++y)
			 dataOut(x,y) = imgCopy2[y*widthOut+x];

	return true;
}

/*	The grids (the header has the todos: the box filter, and the first pixel's position in longitude):
 *
 * 				0				2PI
 * 				|---magnetogram---|
 * 			   |-|-|-|-|-|-|-|-|-|		<-- FITS, after Todd Hoeksema: pixel coordinates are centres
 * 			   	|-|-|-|-|-|-|-|-|-|		<-- here: the first pixel's left border at 0
 *
 * 	  theta_0 	-> north-most pixel (near theta=0.0)
 * 	  theta_N-1 -> south-most pixel (near theta=PI)
 *
 *    tb_m  ---------    	(theta boundary minus - upper pixel boundary)
 *    				|
 *    				|
 *    				|
 *    t			-----		(theta - position of pixel)
 *    			    |
 *    			    |
 *    			    |
 *    tb_p  ---------	    (theta boundary plus - lower pixel boundary)
 */
bool rescaleSinLatGrid(const hcImageFITS &imgIn,  hcFloat maxSLin,
					   hcImageFITS &imgOut, uint wOut, uint hOut, hcFloat maxSLout, bool linSinLat, bool /*debug*/)
{
	const uint wIn	= imgIn.width;
	const uint hIn	= imgIn.height;

	imgOut.init(wOut, hOut);

	const hcFloat minSLin			= -maxSLin;
	const hcFloat minSLout		= -maxSLout;

	const hcFloat dSinLatO		= (maxSLout - minSLout) / (hOut-1);
	const hcFloat dSinLatI		= (maxSLin  - minSLin)	/ (hIn-1);
	const hcFloat northBorderO 	= maxSLout + dSinLatO * 1.0/2.0;
	const hcFloat southBorderO 	= minSLout - dSinLatO * 1.0/2.0;



	const hcFloat maxCosThetaI	= maxSLin;
	const hcFloat minCosThetaI	= minSLin;
	const hcFloat maxCosThetaO	= maxSLout;

	const hcFloat dCosThetaI		= -dSinLatI;
	const hcFloat dCosThetaO		= -dSinLatO;

	if(northBorderO > 1.0 || southBorderO < -1.0)
	{
		PRINTERR("the output grid reaches beyond a pole: its borders lie at sin(latitude) " + to_string(northBorderO)
		         + " and " + to_string(southBorderO) + " (pixel centres to " + to_string(maxSLout) + ", "
		         + to_string(hOut) + " rows)");
		return false;
	}

	const bool interpolateTheta	= fabs(dCosThetaI) >= fabs(dCosThetaO);	// new image has higher resolution in (cos(theta))-direction
	const bool interpolatePhi		= 2 * PI / wIn >= 2 * PI / wOut;		// new image has higher resolution in phi - direction

	for(uint nThetaO=0; nThetaO<hOut; ++nThetaO)
	{
		for(uint nPhiO=0; nPhiO<wOut; ++nPhiO)
		{

			const hcFloat cosThetaO		= maxCosThetaO + (nThetaO          ) * dCosThetaO;
			const hcFloat upperPixBoundO	= maxCosThetaO + (nThetaO - 1.0/2.0) * dCosThetaO;	//cos(theta) of upper pixel boundary
			const hcFloat lowerPixBoundO	= maxCosThetaO + (nThetaO + 1.0/2.0) * dCosThetaO;	//cos(theta) of lower pixel boundary

			const hcFloat phiO			= (nPhiO + 1.0/2.0) * 2 * PI / wOut;	// WARNING: see comments in the header of this function
			const hcFloat leftPixBoundO	=  nPhiO        	* 2 * PI / wOut;	// WARNING: see comments in the header of this function
			const hcFloat rightPixBoundO	= (nPhiO + 1.0) 	* 2 * PI / wOut;	// WARNING: see comments in the header of this function

			if(lowerPixBoundO > maxCosThetaI || upperPixBoundO < minCosThetaI)	// 		lower pixel boundary of out-img lies north of northernmost pixel of in-img
			{																	// OR   upper pixel boundary of out-img lies south of southernmost pixel in in-img
				imgOut(nPhiO, hOut - nThetaO - 1) = 0.0;
				continue;
			}

			if(interpolateTheta && interpolatePhi)	// new image has a higher resolution in both (cos(theta))- and phi-direction
			{
				uint nThetaI 	= 1;
				uint nPhiI		= 1;

				while(maxCosThetaI + (nThetaI          ) * dCosThetaI > cosThetaO && ++nThetaI < hIn-1);

				const hcFloat cosTheta_m	= maxCosThetaI + (nThetaI - 1.0    ) * dCosThetaI;
				const hcFloat cosTheta_p	= maxCosThetaI + (nThetaI          ) * dCosThetaI;
				const hcFloat dctm		= linSinLat																		?
									  (cosThetaO - cosTheta_m) 				/ dCosThetaI							:	// relative delta cos(theta) to midpoint
									  (acos(cosThetaO) - acos(cosTheta_m))  / (acos(cosTheta_p) - acos(cosTheta_m));	// relative delta theta to midpoint

				while((nPhiI + 1.0/2.0) * 2 * PI / wIn    < phiO && ++nPhiI < wIn);
				const hcFloat phi_m		= (nPhiI - 1.0/2.0) * 2 * PI / wIn;
				const hcFloat dpm			= (phiO      - phi_m)  					/ (2 * PI / wIn);							// relative delta phi to midpoint
				const hcFloat val_mm		= imgIn.content(nPhiI - 1				, hIn - 1 - (nThetaI - 1)	);
				const hcFloat val_pm		= imgIn.content(nPhiI - 1				, hIn - 1 - (nThetaI)		);
				const hcFloat val_mp		= imgIn.content((nPhiI==wIn ? 0 : nPhiI), hIn - 1 - (nThetaI - 1)	);
				const hcFloat val_pp		= imgIn.content((nPhiI==wIn ? 0 : nPhiI), hIn - 1 - (nThetaI)    	);

				const hcFloat valMid_m	= (1 - dctm) * val_mm    + dctm * val_pm;
				const hcFloat valMid_p	= (1 - dctm) * val_mp    + dctm * val_pp;

				const hcFloat val			= (1 - dpm)  * valMid_m	 + dpm  * valMid_p;

				imgOut(nPhiO, hOut - nThetaO - 1) = val;
			}
			else if(!interpolateTheta && !interpolatePhi)	// new image has lower resolution in both theta- and phi-direction
			{
				hcFloat val 	= 0.0;
				hcFloat denom	= 0.0;

				for(uint nThetaI=0; nThetaI<hIn; ++nThetaI)
				{
					const hcFloat upperPixBoundI	= maxCosThetaI + (nThetaI - 1.0/2.0) * dCosThetaI;
					const hcFloat lowerPixBoundI	= maxCosThetaI + (nThetaI + 1.0/2.0) * dCosThetaI;

					if(lowerPixBoundI > upperPixBoundO || upperPixBoundI < lowerPixBoundO)
						continue;

					for(uint nPhiI=0; nPhiI<wIn; ++nPhiI)
					{
						const hcFloat leftPixBoundI	=  nPhiI  		    * 2 * PI / wIn;
						const hcFloat rightPixBoundI	= (nPhiI + 1.0    ) * 2 * PI / wIn;
						const hcFloat pixValI			= imgIn.content(nPhiI ,hIn - 1 - nThetaI);

						if(rightPixBoundI <= leftPixBoundO || leftPixBoundI >= rightPixBoundO)
							continue;

						const hcFloat dPhi 		= 	rightPixBoundO >= rightPixBoundI 										?
												std::min(rightPixBoundI-leftPixBoundO, rightPixBoundI-leftPixBoundI) 		:
												rightPixBoundO - leftPixBoundI;

						hcFloat dCosTheta	= 	lowerPixBoundO <= lowerPixBoundI 										?
												std::min(upperPixBoundO - lowerPixBoundI, upperPixBoundI - lowerPixBoundI) 	:
												upperPixBoundI - lowerPixBoundO;

						if(!linSinLat)
							dCosTheta		= 	lowerPixBoundO <= lowerPixBoundI 										?
												std::min(acos(lowerPixBoundI)-acos(upperPixBoundO), acos(lowerPixBoundI) - acos(upperPixBoundI)):
												acos(lowerPixBoundO) - acos(upperPixBoundI);

						const hcFloat area		= dCosTheta * dPhi;
						const hcFloat addval		= area * pixValI;
						val					+= addval;
						denom				+= area;
					}
				}

				val 		/= denom;
				imgOut(nPhiO, hOut - nThetaO - 1) = val;
			}
			else if(interpolateTheta && !interpolatePhi) 	// new image has higher resolution in theta direction but lower res. in phi direction
			{
				PRINTERR("finer in latitude and coarser in longitude is not implemented");
				return false;
				hcFloat valUp		= 0.0;
				hcFloat valDown 	= 0.0;
				hcFloat denomUp		= 0.0;
				hcFloat denomDown	= 0.0;

				for(uint nThetaI=0; nThetaI<hIn; ++nThetaI)
				{
					const hcFloat cosThetaI		= maxCosThetaI + (nThetaI          ) * dCosThetaI;

					if(fabs(cosThetaO-cosThetaI) > fabs(dCosThetaI))
						continue;

					for(uint nPhiI=0; nPhiI<wIn; ++ nPhiI)
					{
						const hcFloat leftPixBoundI	=  nPhiI  			* 2 * PI / wIn;
						const hcFloat rightPixBoundI	= (nPhiI + 1.0) 	* 2 * PI / wIn;
						const hcFloat pixValI			= imgIn.content(nPhiI, hIn - 1 - nThetaI);

						if(rightPixBoundI <= leftPixBoundO || leftPixBoundI >= rightPixBoundO)
							continue;

						const hcFloat dPhi 		= 	rightPixBoundO >= rightPixBoundI ?
												std::min(rightPixBoundI-leftPixBoundO, rightPixBoundI-leftPixBoundI) :
												rightPixBoundO - leftPixBoundI;

						(cosThetaO - cosThetaI < 0 ? valUp 	: valDown) 	+= dPhi*pixValI;
						(cosThetaO - cosThetaI < 0 ? denomUp: denomDown)+= dPhi;
					}
				}

				valUp 	/= denomUp;
				valDown	/= denomDown;

				uint nThetaI = 1;
				while(maxCosThetaI + nThetaI * dCosThetaI > cosThetaO && ++nThetaI < hIn-1);

				const hcFloat cosTheta_m	= maxCosThetaI + (nThetaI - 1.0    ) * dCosThetaI;

				const hcFloat dctm		= (cosThetaO - cosTheta_m) 	/ dCosThetaI;
				const hcFloat val 		= (1 - dctm) * valUp + dctm * valDown;
				imgOut(nPhiO, hOut - nThetaO - 1) = val;
			}
			else// !interpolateTheta && interpolate Phi		// new image has higher resolution in phi direction but lower res in theta direction
			{
				PRINTERR("coarser in latitude and finer in longitude is not implemented");
				return false;
				hcFloat valLeft		= 0.0;
				hcFloat valRight 	= 0.0;
				hcFloat denomLeft	= 0.0;
				hcFloat denomRight	= 0.0;

				for(uint nThetaI=0; nThetaI<hIn; ++nThetaI)
				{
					const hcFloat upperPixBoundI	= maxCosThetaI + (nThetaI - 1.0/2.0) * dCosThetaI;
					const hcFloat lowerPixBoundI	= maxCosThetaI + (nThetaI + 1.0/2.0) * dCosThetaI;

					if(lowerPixBoundI > upperPixBoundO || upperPixBoundI < lowerPixBoundO)
						continue;

					const hcFloat dCosTheta	= 	lowerPixBoundO <= lowerPixBoundI ?
											std::min(upperPixBoundO - lowerPixBoundI, upperPixBoundI - lowerPixBoundI) :
											upperPixBoundI - lowerPixBoundO;

					for(uint nPhiI=0; nPhiI<wIn; ++ nPhiI)
					{
						const hcFloat phiI			= (nPhiI + 1.0/2.0)	* 2 * PI / wIn;
						if(fabs(phiO-phiI) > 2 * PI / wIn)
							continue;

						const hcFloat pixValI			= imgIn.content(nPhiI, hIn - 1 - nThetaI);

						(phiO-phiI > 0 ? valLeft	: valRight)		+= dCosTheta * pixValI;
						(phiO-phiI > 0 ? denomLeft	: denomRight)	+= dCosTheta;
					}
				}

				valLeft  /= denomLeft;
				valRight /= denomRight;

				uint nPhiI = 1;
				while((nPhiI + 1.0/2.0) * 2 * PI / wIn < phiO && ++nPhiI < wIn);
				const hcFloat phi_m	= (nPhiI - 1.0/2.0) * 2 * PI / wIn;		// WARNING: see comments in the header of this function
				const hcFloat dpm		= (phiO  - phi_m) 	/(2 * PI / wIn);	// WARNING: see comments in the header of this function

				const hcFloat val		= (1 - dpm)  * valLeft	+ dpm * valRight;
				imgOut(nPhiO, hOut - nThetaO - 1) = val;
			}
		}
	}

	// the following takes care of pixels that lie outside the boundaries of the input image
	// it is just a simple averaging of neighboring pixels in the next line
	int nThetaO 		= -1;
	hcFloat cosThetaO	= 0.0;
	do
	{
		++nThetaO;
		cosThetaO = maxCosThetaO + (nThetaO          ) * dCosThetaO;
	}
	while(cosThetaO > maxCosThetaI);

	while(--nThetaO >= 0)
	{
		for(uint nPhiO = 0; nPhiO<wOut; ++nPhiO)
		{
			const hcFloat val_m	= imgOut((nPhiO==0 	 	? wOut-1 	: nPhiO-1)	, hOut - 1 - static_cast<uint>(nThetaO + 1));
			const hcFloat val		= imgOut(nPhiO									, hOut - 1 - static_cast<uint>(nThetaO + 1));
			const hcFloat val_p	= imgOut((nPhiO==wOut-1 ? 0 		: nPhiO+1)	, hOut - 1 - static_cast<uint>(nThetaO + 1));

			imgOut(nPhiO,hOut - static_cast<uint>(nThetaO) - 1 ) = 1.0/3.0 * (val_m + val + val_p);
		}
	}

	while(cosThetaO > minCosThetaI)
	{
		++nThetaO;
		cosThetaO =  maxCosThetaO + nThetaO * dCosThetaO;
	}

	--nThetaO;
	while(++nThetaO < static_cast<int>(hOut))
	{
		for(uint nPhiO=0; nPhiO<wOut; ++nPhiO)
		{
			const hcFloat val_m	= imgOut((nPhiO==0 	 ? wOut-1 	: nPhiO-1)	, hOut - 1 - static_cast<uint>(nThetaO-1));
			const hcFloat val		= imgOut(nPhiO								, hOut - 1 - static_cast<uint>(nThetaO-1));
			const hcFloat val_p	= imgOut((nPhiO==wOut-1 ? 0 	: nPhiO+1)	, hOut - 1 - static_cast<uint>(nThetaO-1));

			imgOut(nPhiO, hOut - static_cast<uint>(nThetaO) - 1) = 1.0/3.0 * (val_m + val + val_p);
		}
	}

	return true;
}

void getMean(const hcImageFITS &img, hcFloat &mean, hcFloat &std)
{
	uint count 	= 0;
	mean		= 0.0;
	std			= 0.0;

	for(uint x=0; x<img.width; ++x)
		for(uint y=0; y<img.height; ++y)
		{
			if(holdsData(img.content(x,y)))
			{
				++count;
				mean += img.content(x,y);
			}
		}
	mean /= count;

	for(uint x=0; x<img.width; ++x)
		for(uint y=0; y<img.height; ++y)
			if(holdsData(img.content(x,y)))
				std	+= (img.content(x,y) - mean) * (img.content(x,y) - mean);

	std = sqrt(std/count);
}

void getMean(const hcFloat *data, uint numDataPoints, hcFloat &mean, hcFloat &std)
{
	uint count 	= 0;
	mean		= 0.0;
	std			= 0.0;

	for(uint x=0; x<numDataPoints; ++x)
		if(holdsData(data[x]))
		{
			++count;
			mean += data[x];
		}

	mean /= count;

	for(uint x=0; x<numDataPoints; ++x)
		if(holdsData(data[x]))
			std	+= (data[x] - mean) * (data[x] - mean);

	std = sqrt(std/count);
}

void getPercentiles(const hcImageFITS &img, percentiles &perc)
{
	perc = img.getPercentiles();
}

void createWSOlikeContourMap(char *filename, bool microTesla, uint mapNo)
{
    if(!doesFileExist(filename))
    {
        PRINTERR(string("the map ") + filename + " is not found: no contour map");
        return;
    }

    // the levels (microtesla) and their colours, pale to saturated as the field grows; blue positive, red negative
    struct Contour { float level; /*!< \brief microtesla */ uint colour; /*!< \brief RGBA8 */ };	/*!< \brief a contour: its level and colour */
    const std::vector<Contour> contours = mapNo == 0
        ? std::vector<Contour>{ {0,     char2RGBA8(0,   0,   0,   255)},                // WSO's photospheric maps
                                {100,   char2RGBA8(150, 150, 255, 255)}, {-100,  char2RGBA8(255, 150, 150, 255)},
                                {500,   char2RGBA8(100, 100, 255, 255)}, {-500,  char2RGBA8(255, 100, 100, 255)},
                                {1000,  char2RGBA8(50,  50,  255, 255)}, {-1000, char2RGBA8(255, 50,  50,  255)},
                                {2000,  char2RGBA8(0,   0,   255, 255)}, {-2000, char2RGBA8(255, 0,   0,   255)}}
        : std::vector<Contour>{ {0,     char2RGBA8(0,   0,   0,   255)},                // its coronal ones, 2.5 r_sol
                                {1,     char2RGBA8(150, 150, 255, 255)}, {-1,    char2RGBA8(255, 150, 150, 255)},
                                {2,     char2RGBA8(100, 100, 255, 255)}, {-2,    char2RGBA8(255, 100, 100, 255)},
                                {5,     char2RGBA8(50,  50,  255, 255)}, {-5,    char2RGBA8(255, 50,  50,  255)},
                                {10,    char2RGBA8(0,   0,   255, 255)}, {-10,   char2RGBA8(255, 0,   0,   255)},
                                {20,    char2RGBA8(0,   0,   155, 255)}, {-20,   char2RGBA8(155, 0,   0,   255)}};

    hcImageFITS img(filename);
    const uint width    = img.width;
    const uint height   = img.height;
    std::vector<uint> contourMap(static_cast<size_t>(width) * height, char2RGBA8(255, 255, 255, 255));

    // each cell of four pixels a contour crosses - some of its corners beyond the level, not all - has those
    // corners drawn in the level's colour; a later level overdraws an earlier one
    for(uint x=0; x+1<width; ++x)
        for(uint y=0; y+1<height; ++y)
            for(const Contour &c : contours)
            {
                const hcFloat level = microTesla ? c.level : c.level / 100;
                const auto beyond = [&img, level](uint px, uint py)
                {
                    return level >= 0 ? img(px, py) > level : img(px, py) < level;
                };
                const std::array<std::pair<uint, uint>, 4> corners = {{{x, y}, {x+1, y}, {x, y+1}, {x+1, y+1}}};
                uint numBeyond = 0;
                for(const auto &[px, py] : corners)
                    numBeyond += beyond(px, py) ? 1u : 0u;
                if(numBeyond == 0 || numBeyond == 4)
                    continue;
                for(const auto &[px, py] : corners)
                    if(beyond(px, py))
                        contourMap[static_cast<size_t>(py) * width + px] = c.colour;
            }

    std::vector<uint> contourMapOut(contourMap.size());                         // the rows top down
    for(uint y=0; y<height; ++y)
        for(uint x=0; x<width; ++x)
            contourMapOut[static_cast<size_t>(y) * width + x] = contourMap[static_cast<size_t>(height - y - 1) * width + x];

    const string newfilename = string(filename) + ".contour.BMP";
    SOIL_save_image(newfilename.data(), SOIL_SAVE_TYPE_BMP, static_cast<int>(width), static_cast<int>(height), 4,
                    reinterpret_cast<unsigned char*>(contourMapOut.data()));
}
