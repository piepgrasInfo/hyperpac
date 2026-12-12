#ifndef HCIMAGEFITS_H
#define HCIMAGEFITS_H

#include "engine/hcImage.h"

#include "FreeImage.h"

#include "engine/imageStatistics.h"

#include "fitsio.h"
#include "engine/hcTools.h"

#include <memory>
#include <mutex>
#include <string>

/*!	\file
 * 	\brief floating-point images backed by a FITS file (CFITSIO): loading, saving, header keys, statistics,
 * 		   rescaling (FreeImage), sine-latitude regridding and the Fourier transform (FFTW)
 *
 * 	The magnetograms and EUV maps are hcImageFITS; src/synPhotMagfield.h derives the synoptic photospheric
 * 	maps from it. A pixel (x, y) is FITS pixel (x + 1, y + 1): the first row is the file's first, the
 * 	bottom one in FITS's convention and in hcImageRGBA's.
 */

/*!	\brief a floating-point image and the FITS file it was loaded from or saved to
 *
 * 	The file stays open, read-write, from load() or save() on: the key functions read and write its header.
 * 	The image owns it and closes it in clear(), on an assignment and in the destructor. A copy is the pixels
 * 	without the file (two images cannot share a CFITSIO handle); a move takes the file and its name.
 *
 * 	Pixels are read and written in single precision, as the files hold them: after load() and save() they
 * 	are float values in double pixels. Their unit is the file's (Gauss for magnetograms).
 *
 * 	CFITSIO is not thread-safe: every call, from every image, goes through one lock. An image itself is not
 * 	thread-safe.
 */
class hcImageFITS : public hcImageFloat{
public:

    std::string filename;					/*!< \brief the open file's name; empty without one. load() and save() set it	*/

    hcImageFITS() = default;				/*!< \brief an empty image without a file					*/

    /*!	\brief a copy of the pixels, without the file
     * 	\param	other	the image copied; its file stays its own
     */
    hcImageFITS(const hcImageFITS &other);

    /*!	\brief takes the other's pixels, file and name
     * 	\param	other	left empty, without a file
     */
    hcImageFITS(hcImageFITS &&other) noexcept = default;

    /*!	\brief an image of the size, every pixel 0, without a file
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     */
    hcImageFITS(uint newWidth, uint newHeight);

    /*!	\brief loads a file, as load()
     * 	\param	path	the FITS file; when it cannot be loaded the image is empty, without a file
     */
    explicit hcImageFITS(const std::string &path);

    ~hcImageFITS() override = default;		/*!< \brief closes the file								*/

    /*!	\brief becomes a copy of the other's pixels: closes this image's file, and has none
     * 	\param	other	the image copied
     * 	\return	this image
     */
    hcImageFITS &operator=(const hcImageFITS &other);

    /*!	\brief takes the other's pixels, file and name, closing this image's file
     * 	\param	other	left empty, without a file
     * 	\return	this image
     */
    hcImageFITS &operator=(hcImageFITS &&other) noexcept = default;

    void clear();							/*!< \brief closes the file and forgets its name; the pixels stay (unlike hcImage::clear())	*/

    /*!	\brief reads the image from a FITS file, and keeps the file open for its keys
     * 	\param	path	the file, opened read-write: a read-only file cannot be loaded
     * 	\return	false when the file is missing, is not FITS, has fewer than two axes or cannot be read; the
     * 			pixels are then left as they were, but the previous file is closed
     *
     * 	The size is NAXIS1 × NAXIS2; of a cube, the first plane is read. Opening is tried ten times.
     */
    bool load(const std::string &path) override;

    /*!	\brief writes the image as a single-precision FITS file (BITPIX -32), then loads it back
     * 	\param	path	the file. Another file there is replaced; the image's own open file is rewritten,
     * 					its keys kept
     * 	\return	false when the file cannot be created or written
     */
    bool save(const std::string &path) override;

    /*!	\brief prints every header card of the open file to stdout
     * 	\return	false without an open file, or when a card cannot be read
     */
    bool dumpAllKeys() const;

    /*!	\brief reads a header key of the open file as text
     * 	\param	keyname	the key
     * 	\param	retval	its value, without the quotes; empty when it is missing
     * 	\return	false without an open file, or when the key is missing
     */
    bool readKeyString(const std::string &keyname, std::string &retval) const;

    /*!	\brief reads a header key of the open file as a number, in single precision
     * 	\param	keyname	the key
     * 	\param	value	its value; -1 when it is missing, unchanged without an open file
     * 	\return	false without an open file, or when the key is missing (reported)
     */
    bool readKeyFloat(const std::string &keyname, hcFloat &value) const;

    /*!	\brief writes a number into the open file's header, replacing the key if it is there
     * 	\param	keyname	the key, up to eight characters
     * 	\param	comment	the card's comment; empty for none
     * 	\param	value	written with six significant digits
     * 	\return	false without an open file (save first), or when CFITSIO refuses the card
     *
     * 	The card is written by hand, "KEY     = value / comment" cut to 79 characters: CFITSIO pads the
     * 	keyword in a way the SAO viewer cannot read.
     */
    bool writeKeyFloat(const std::string &keyname, const std::string &comment, hcFloat value);

    /*!	\brief writes text into the open file's header, replacing the key if it is there
     * 	\param	keyname	the key
     * 	\param	comment	the card's comment
     * 	\param	value	the text
     * 	\return	false without an open file (save first), or when CFITSIO refuses the key
     */
    bool writeKeyString(const std::string &keyname, const std::string &comment, const std::string &value);

    /*!	\brief appends a COMMENT card to the open file's header
     * 	\param	comment	the text
     * 	\return	false without an open file (save first), or when it cannot be written
     */
    bool writeKeyComment(const std::string &comment);

    /*!	\brief the most frequent value, from a histogram of the values between 0 and the 90th percentile
     * 	\param	numBins	the histogram's bins, at least 1
     * 	\return	the centre of the fullest bin, the lowest one on a tie
     *
     * 	Pixels within 1e-6 of 0 (the files' "no data" value 1e-20 included) are left out, as are negative
     * 	ones and those above the percentile.
     */
    [[nodiscard]] hcFloat getHistogramMaximum(uint numBins) const;

    /*!	\brief the pixels' statistics
     * 	\return	the count of pixels that are not 0, and getPercentiles() and getMean() of the data pixels
     */
    [[nodiscard]] ImageStatistics getImageStatistics() const;

    /*!	\brief the percentiles of the data pixels: those above 1e-6
     * 	\return	each level's value, a pixel's (the sample at that fraction of the sorted data); all 0, and an
     * 			error reported, when no pixel holds data
     */
    [[nodiscard]] percentileDataStruct getPercentiles() const;

    void normalize();						/*!< \brief maps the values linearly onto 0 … 1, the smallest to 0; a uniform image becomes NaN	*/

    /*!	\brief resizes the image with a Lanczos filter (rescaleImage()), in single precision
     * 	\param	newWidth	the new width
     * 	\param	newHeight	the new height
     */
    void rescale(uint newWidth, uint newHeight);

    /*!	\brief the correlation coefficient of two images: covariance over the product of standard deviations
     * 	\param	other	the other image; rescaled to this one's size (and reported) when it differs
     * 	\param	i		ignored: offsets were never implemented
     * 	\param	j		ignored
     * 	\return	-1 … 1; NaN when a pixel is NaN
     */
    [[nodiscard]] hcFloat crosscor(const hcImageFITS &other, uint i, uint j) const;

    /*!	\brief the discrete Fourier transform, F(kx, ky) = Σ f(x, y) exp(-2πi (kx x / width + ky y / height)),
     * 		   not normalised
     * 	\param	real	receives the real part, this image's size
     * 	\param	imag	receives the imaginary part
     */
    void fft(hcImageFITS &real, hcImageFITS &imag) const;

    /*!	\brief becomes the inverse transform of a spectrum, divided by width × height: fft_inv() after fft() gives
     * 		   the image back
     * 	\param	real	the real part
     * 	\param	imag	the imaginary part; only ky ≤ height / 2 is read, the rest is taken to be Hermitian
     * 	\return	false, the image unchanged, when the two parts differ in size
     */
    bool fft_inv(const hcImageFITS &real, const hcImageFITS &imag);

private:

    /*!	\brief closes a FITS file under the lock: the file handle's deleter */
    struct FileCloser
    {
    	void operator()(fitsfile *file) const;		/*!< \brief closes it, reporting a failure	*/
    };

    std::unique_ptr<fitsfile, FileCloser> file;	/*!< \brief the open FITS file, or null						*/

    inline static std::mutex mutexFits;			/*!< \brief CFITSIO calls, from every image, one at a time		*/
};

/*!	\brief resizes an image with one of FreeImage's filters, in single precision
 * 	\param	dataIn		the image
 * 	\param	dataOut		receives the resized image
 * 	\param	widthOut	its width
 * 	\param	heightOut	its height
 * 	\param	filter		FreeImage's filter
 * 	\param	debug		ignored
 * 	\return	true
 */
bool rescaleImage(const hcImageFITS &dataIn, hcImageFITS &dataOut, uint widthOut, uint heightOut,
		FREE_IMAGE_FILTER filter=FILTER_LANCZOS3, bool debug=false);

/*!	\brief regrids a map in longitude and sine latitude to another such grid
 * 	\param	imgIn		the map: columns in longitude, the first pixel's left border at 0, rows evenly in
 * 						sin(latitude) from -maxSLin (row 0, south) to maxSLin
 * 	\param	maxSLin		the sin(latitude) of its northernmost pixel centre
 * 	\param	imgOut		receives the regridded map, laid out the same way
 * 	\param	wOut		its width
 * 	\param	hOut		its height
 * 	\param	maxSLout	the sin(latitude) of its northernmost pixel centre (getMaxSinLat())
 * 	\param	linSinLat	interpolate and average linearly in sin(latitude); false: in latitude
 * 	\param	debug		ignored
 * 	\return	false when the output's outermost pixels would reach beyond a pole, or when it is finer in one
 * 			direction and coarser in the other (not implemented)
 *
 * 	A finer grid interpolates bilinearly, a coarser one averages the input pixels weighted by their overlap.
 * 	Output rows beyond the input's are filled outward from the last row inside, each pixel the mean of the
 * 	three next to it there.
 *
 * 	\todo the averaging is a box filter, poor for magnetograms; and the first pixel's left border is put at
 * 		  longitude 0, where FITS (after Todd Hoeksema) puts its centre.
 * 	\todo the two mixed cases: their unfinished code is in the source, after the early return.
 */
bool rescaleSinLatGrid(const hcImageFITS &imgIn,  hcFloat maxSLin,
		  	  	       hcImageFITS &imgOut, uint wOut, uint hOut, hcFloat maxSLout,
		  	  	       bool linSinLat=true, bool debug=false);

/*!	\brief the mean and standard deviation of an image's data pixels: those above 1e-6
 * 	\param	img		the image
 * 	\param	mean	receives the mean; NaN without data
 * 	\param	std		receives the standard deviation (of the population)
 */
void getMean(const hcImageFITS &img, hcFloat &mean, hcFloat &std);

/*!	\brief the mean and standard deviation of the values above 1e-6
 * 	\param	data			the values
 * 	\param	numDataPoints	how many
 * 	\param	mean			receives the mean; NaN without data
 * 	\param	std				receives the standard deviation (of the population)
 */
void getMean(const hcFloat *data, uint numDataPoints, hcFloat &mean, hcFloat &std);

/*!	\brief the image's percentiles, as img.getPercentiles()
 * 	\param	img		the image
 * 	\param	perc	receives them
 */
void getPercentiles(const hcImageFITS &img, percentiles &perc);

/*!	\brief writes a contour map of a magnetic synoptic map, as WSO draws them, next to it (".contour.BMP") - parked:
 * 	called nowhere (src/pfss.h's declaration is commented out); moved from engine/negotiator
 * 	\param	filename	the map, a FITS file
 * 	\param	microTesla	whether its values are in microtesla (else in units 100 times larger)
 * 	\param	mapNo		the contours: 0 WSO's photospheric (0, ±100, ±500, ±1000, ±2000), else its coronal at 2.5 r_sol
 * 						(0, ±1, ±2, ±5, ±10, ±20) - any other number left them unset before
 */
void createWSOlikeContourMap(char *filename, bool microTesla, uint mapNo = 0);

#endif
