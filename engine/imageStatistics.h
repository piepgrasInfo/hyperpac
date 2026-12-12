#ifndef IMAGESTATISTICS_H
#define IMAGESTATISTICS_H

/*!	\file
 * 	\brief the statistics of an image: how many pixels hold data, their percentiles, mean and standard deviation
 *
 * 	hcImageFITS::getImageStatistics() computes them; src/pfssSolution sums and averages them over images, and
 * 	src/footpointData writes them to its files (toString()). The unit's plan and report are under
 * 	refactor/units/engine/imageStatistics/; it lived in src/ until its pass D.
 */

#include "engine/hcTools.h"

#include <string>

/*!	\brief an image's statistics, or their sum or average over several images
 *
 * 	As hcImageFITS::getImageStatistics() fills it: the count of the pixels that are not zero, and the percentiles,
 * 	mean and standard deviation of the pixels holding data (getPercentiles(), getMean()). A sum (+=) adds every
 * 	figure; an average divides the sum (/=), the pixel count truncated. The standard deviation of an average is
 * 	the mean of the deviations, not a pooled one: the analysis' choice.
 *
 * 	A value type: copied and compared by its four public figures, which keep no invariant between them.
 */
class ImageStatistics{
public:

	uint numPixels = 0;			/*!< \brief the pixels that are not zero										*/
	percentiles perc;			/*!< \brief the percentiles of the pixels holding data							*/
	hcFloat mean = 0.0;			/*!< \brief their mean															*/
	hcFloat stddev = 0.0;		/*!< \brief their standard deviation											*/

	ImageStatistics() = default;	/*!< \brief no pixels, every figure zero										*/

	/*!	\brief the statistics given
	 * 	\param	percs		the percentiles
	 * 	\param	pixels		the pixels that are not zero
	 * 	\param	average		the mean
	 * 	\param	deviation	the standard deviation
	 */
	ImageStatistics(const percentiles &percs, uint pixels, hcFloat average, hcFloat deviation);

	/*!	\brief adds another image's statistics, figure by figure: the first step of an average
	 * 	\param	other	the other's
	 * 	\return	this sum
	 */
	ImageStatistics &operator+=(const ImageStatistics &other);

	/*!	\brief divides every figure: the second step of an average
	 * 	\param	factor	the number of images summed
	 * 	\return	this average; the pixel count truncated
	 */
	ImageStatistics &operator/=(hcFloat factor);

	/*!	\brief one line of figures, as footpointData's files hold them
	 * 	\return	the pixel count, six wide; the mean and the deviation, four decimals; then the percentiles'
	 * 			percentiles::toString(); each followed by a space
	 */
	[[nodiscard]] std::string toString() const;

	void dump() const;			/*!< \brief prints the count, mean and deviation to stdout, its own alignment	*/
};

#endif
