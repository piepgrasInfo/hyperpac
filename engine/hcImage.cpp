#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>
#include "engine/hcImage.h"

#include "FreeImage.h"
#ifdef GUI
#include "extern/soil/SOIL.h"
#endif

#include "gsl/gsl_rng.h"
#include "gsl/gsl_randist.h"
#include "gsl/gsl_cdf.h"
#include "engine/hcConstants.h"

using namespace std;

namespace {

// a random number generator of GSL's taus2 kind, seeded, freed when it goes
std::unique_ptr<gsl_rng, decltype(&gsl_rng_free)> seededGenerator(uint seed)
{
    std::unique_ptr<gsl_rng, decltype(&gsl_rng_free)> rng(gsl_rng_alloc(gsl_rng_taus2), gsl_rng_free);
    gsl_rng_set(rng.get(), seed);
    return rng;
}

// a colour channel from arithmetic on channels: rounded, and kept within 0 ... 255 (the bilinear weights
// extrapolate a little at the image's edges)
unsigned char channel(float value)
{
    return static_cast<unsigned char>(std::lround(std::clamp(value, 0.0f, 255.0f)));
}

// src over dst, weighted by src's alpha; the alpha the larger of the two. The channels are rounded, as the
// interpolation's: truncated, a colour drawn over itself lost a unit (IM14)
uint blend(uint dst, uint src)
{
    unsigned char rDst, gDst, bDst, aDst;
    unsigned char rSrc, gSrc, bSrc, aSrc;
    RGBA82char(src, rSrc, gSrc, bSrc, aSrc);
    RGBA82char(dst, rDst, gDst, bDst, aDst);

    const auto alpha    = static_cast<float>(aSrc / 255.0);
    const auto mix      = [alpha](unsigned char d, unsigned char s)
    {
        return channel((1 - alpha) * static_cast<float>(d) + alpha * static_cast<float>(s));
    };
    return char2RGBA8(mix(rDst, rSrc), mix(gDst, gSrc), mix(bDst, bSrc), std::max(aDst, aSrc));
}

// sorts ascending; kept over std::sort, whose order is undefined for NaN, which magnetograms can hold (the
// windows are 9 to 25 values)
void sortBubble(std::vector<hcFloat> &values)
{
	bool changed = true;
	while(changed)
	{
		changed = false;
		for(std::size_t i=1; i<values.size(); ++i)
			if(values[i-1] > values[i])
			{
				std::swap(values[i-1], values[i]);
				changed = true;
			}
	}
}

// the exponent of the power of two nearest to number, the lower one on a tie
uint nearestPowerOfTwo(uint number)
{
    uint i = 1;
    while((1u << i) < number)
        ++i;
    const long long n       = number;
    const long long below   = 1LL << (i - 1);
    const long long above   = 1LL << i;
    return std::llabs(below - n) <= std::llabs(above - n) ? i - 1 : i;
}

}	// namespace

hcFloat getMaxSinLat(uint numPixels, hcFloat northPixelBorder)
{
	return (northPixelBorder * (numPixels-1) / numPixels);
}

/*! gives information on pixels for different coordinate schemes
 *
 * 	case 1 - Hoeksema
 *
 * 				image stretches in meridional direction from maxSinLat to minSinLat, where
 * 				the center coordinates of the outermost pixels are maxSinLat and minSinLat,
 * 				the border of the pixels lie even further out
 *
 * 				------
 * 				|    |
 * 				|    |   --- maxSinLat
 * 				|    |
 * 				------
 *
 * 	case 2 - mine
 *
 * 				------   --- maxSinLat
 * 				|    |
 * 				|    |
 * 				|    |
 * 				------
 */
void bordertest(uint numPixels, hcFloat minSinLat, hcFloat maxSinLat)
{
	const hcFloat dSinLat1	= (maxSinLat - minSinLat) / (numPixels-1);
	const hcFloat dSinLat2	= (maxSinLat - minSinLat) / numPixels;

	std::vector<hcFloat> dist1(numPixels);	// distances between pixel centers in rad (case 1)
	std::vector<hcFloat> dist2(numPixels);	// distances between pixel centers in rad (case 2)
	std::vector<hcFloat> pos1(numPixels);	// center positions of pixels in rad (case 1)
	std::vector<hcFloat> pos2(numPixels);	// center positions of pixels in rad (case 2)
	std::vector<hcFloat> size1(numPixels);	// pixel size in rad (case 1)
	std::vector<hcFloat> size2(numPixels);	// pixel size in rad (case 2)

	printf("\nnumPixels:\t%u\n", numPixels);
	printf("maxSinLat:\t%E\n", maxSinLat);
	printf("minSinLat:\t%E\n", minSinLat);

	printf("\nAngular center position of pixels:\n");
	printf("pixel#\ttheta/rad(c1)\ttheta/rad(c2)\n");
	for(uint i=0; i<numPixels; ++i)
	{
		pos1[i]		= PI/2.0 - asin(maxSinLat - dSinLat1 * i);
		pos2[i]		= PI/2.0 - asin(maxSinLat - dSinLat2 * (i+1.0/2.0));
		printf("%u\t%E\t%E\n", i, pos1[i], pos2[i]);
	}

	printf("\nAngular size of pixels:\n");
	printf("pixel#\tsize/rad(c1)\tsize/rad(c2)\n");
	for(uint i=0; i<numPixels; ++i)
	{
		size1[i]	= asin(maxSinLat - dSinLat1 * (i - 1.0/2.0)) - asin(maxSinLat - dSinLat1 * (i + 1.0/2.0));
		size2[i]	= asin(maxSinLat - dSinLat2 * i)       		 - asin(maxSinLat - dSinLat2 * (i + 1.0));
		printf("%u\t%E\t%E\n", i, size1[i], size2[i]);
	}

	printf("\nAngular resolution in numPixels/rad:\n");
	printf("pixel#\tcase 1\tcase 2\n");
	for(uint i=0; i<numPixels; ++i)
	{
		printf("%u\t%E\t%E\n", i, 1/size1[i], 1/size2[i]);
	}

	printf("\nAngular distance to previous pixels\n");
	printf("pixel#\tdist/rad(c1)\tdist/rad(c2)\n");
	for(uint i=0; i<numPixels; ++i)
	{
		if(i==0)
		{
			dist1[i] = 0.0;
			dist2[i] = 0.0;
		}
		else
		{
			dist1[i] = pos1[i] - pos1[i-1];
			dist2[i] = pos2[i] - pos2[i-1];
		}

		printf("%u\t%E\t%E\n", i, dist1[i], dist2[i]);
	}

	hcFloat lat 	= asin(maxSinLat+1.0/2.0*dSinLat1);
	hcFloat theta	= PI/2.0 - lat;
	printf("\nCase 1 north border:\nsin(lat)\tlat/rad\t\tlat/deg\t\ttheta/rad\ttheta/deg\n%E\t%E\t%E\t%E\t%E\n",
				maxSinLat+1.0/2.0*dSinLat1, lat, lat*rad2deg, theta, theta*rad2deg);

	lat 	= asin(maxSinLat);
	theta	= PI/2.0 - lat;
	printf("\nCase 1 north border:\nsin(lat)\tlat/rad\t\tlat/deg\t\ttheta/rad\ttheta/deg\n%E\t%E\t%E\t%E\t%E\n",
					maxSinLat, lat, lat*rad2deg, theta, theta*rad2deg);
}

void setBackgroundColor(hcImageRGBA &img, uint bgColor)
{
    uint x,y;
    for(y=0;y<img.height;++y)
        for(x=0;x<img.width;++x)
            img(x,y) = bgColor;
}

uint insertSubimage(uint *dest, uint destWidth, uint destHeight, const uint *src, uint srcWidth, uint srcHeight,
                    uint insertPosX, uint insertPosY)
{
    if(srcWidth + insertPosX > destWidth)
    {
        PRINTERR("the subimage does not fit: destination width " + to_string(destWidth) + ", subimage width "
                 + to_string(srcWidth) + " at x " + to_string(insertPosX));
        return 0;
    }
    if(srcHeight + insertPosY > destHeight)
    {
        PRINTERR("the subimage does not fit: destination height " + to_string(destHeight) + ", subimage height "
                 + to_string(srcHeight) + " at y " + to_string(insertPosY));
        return 0;
    }

    for(uint x=0;x<srcWidth;++x)
        for(uint y=0;y<srcHeight;++y)
        {
            uint &target = dest[(y + insertPosY) * destWidth + (x + insertPosX)];
            target = blend(target, src[y * srcWidth + x]);
        }
    return 1;
}






void interpolateRectangularImage_orig(const uint *image_in, uint *image_out, uint width_in, uint height_in, uint width_out, uint height_out)
{
    std::vector<uint> tempImage;            // the input rounded to a power of two
    std::vector<uint> tempImage2;           // the halving's output

    float scaleFactorWidth 	= static_cast<float>(width_in)  / static_cast<float>(width_out);
    float scaleFactorHeight = static_cast<float>(height_in) / static_cast<float>(height_out);

    // if input image is twice as wide / tall, it has to be treated special to not
    // lose energy in image space (due to unsampled pixels in input image)
    if(scaleFactorWidth >= 2 || scaleFactorHeight >= 2)
    {
        uint newWidthIn 	= 1u << nearestPowerOfTwo(width_in);
        uint newHeightIn 	= 1u << nearestPowerOfTwo(height_in);

        tempImage.assign(newWidthIn * newHeightIn, 0);

        interpolateRectangularImage_orig(image_in, tempImage.data(), width_in, height_in, newWidthIn, newHeightIn);

        scaleFactorWidth 	= static_cast<float>(newWidthIn)  / static_cast<float>(width_out);
        scaleFactorHeight 	= static_cast<float>(newHeightIn) / static_cast<float>(height_out);

        tempImage2.assign(newWidthIn * newHeightIn, 0);

        if(scaleFactorWidth < 2 && scaleFactorHeight < 2)   // the rounding alone was enough: sample the rounded image
        {
            image_in    = tempImage.data();
            width_in    = newWidthIn;
            height_in   = newHeightIn;
        }

        while(scaleFactorWidth >= 2 || scaleFactorHeight >= 2)
        {
            unsigned char r1 = 0;
            unsigned char r2 = 0;
            unsigned char g1 = 0;
            unsigned char g2 = 0;
            unsigned char b1 = 0;
            unsigned char b2 = 0;
            unsigned char a1 = 0;
            unsigned char a2 = 0;

            bool signal = false;

            if(scaleFactorWidth >= 2)
            {
                signal = true;
                for(uint i=0;i<newWidthIn/2;++i)
                    for(uint j=0;j<newHeightIn;++j)
                    {
                        RGBA82char(tempImage[j * newWidthIn + 2*i],     r1, g1, b1, a1);
                        RGBA82char(tempImage[j * newWidthIn + 2*i + 1], r2, g2, b2, a2);
                        if(a2 > a1)
                        	a1 = a2;
                        tempImage2[j * newWidthIn/2 + i] = char2RGBA8(channel(0.5f*static_cast<float>(r1+r2)), channel(0.5f*static_cast<float>(g1+g2)),
                                                                      channel(0.5f*static_cast<float>(b1+b2)), a1);
                    }

                newWidthIn = newWidthIn / 2;
                scaleFactorWidth = static_cast<float>(newWidthIn) / static_cast<float>(width_out);
            }

            if(scaleFactorHeight >= 2)
            {
                if(signal)
                {
                    for(uint i=0;i<newWidthIn;++i)
                        for(uint j=0;j<newHeightIn;++j)
                            tempImage[j*newWidthIn+i] = tempImage2[j*newWidthIn+i];
                }
                for(uint i=0;i<newWidthIn;++i)
                    for(uint j=0;j<newHeightIn/2;++j)
                    {
                        RGBA82char(tempImage[(2*j) * newWidthIn + i],   r1, g1, b1, a1);
                        RGBA82char(tempImage[(2*j+1) * newWidthIn + i], r2, g2, b2, a2);
                        if(a2 > a1)
							a1 = a2;
                        tempImage2[j * newWidthIn + i] = char2RGBA8(channel(0.5f*static_cast<float>(r1+r2)), channel(0.5f*static_cast<float>(g1+g2)),
                                                                    channel(0.5f*static_cast<float>(b1+b2)), a1);
                    }

                newHeightIn = newHeightIn / 2;
                scaleFactorHeight = static_cast<float>(newHeightIn) / static_cast<float>(height_out);
            }

            // image still more than twice as wide/tall ? copy new image and repeat
            // : set new width_in / height_in, repoint image_in and let the
            // algorithm work its magic
            if (scaleFactorWidth >= 2 || scaleFactorHeight >= 2)
            {
                for(uint i=0;i<newWidthIn;++i)
                    for(uint j=0;j<newHeightIn;++j)
                         tempImage[j*newWidthIn+i] = tempImage2[j*newWidthIn+i];
            }
            else
            {
                image_in = tempImage2.data();
                width_in = newWidthIn;
                height_in = newHeightIn;
            }
        }
    }

    for(uint i_out = 0; i_out < width_out; ++i_out)
        for(uint j_out = 0; j_out < height_out; ++j_out)
        {
            // the input pixel at or left of / below the output pixel's centre, and the one after it (the edge
            // again at the last column and row)
            const uint i    = static_cast<uint>(std::max(0.0, std::floor((scaleFactorWidth  * (i_out + 0.5)) - 0.5)));
            const uint j    = static_cast<uint>(std::max(0.0, std::floor((scaleFactorHeight * (j_out + 0.5)) - 0.5)));
            const uint ip   = i + 1 < width_in  ? i + 1 : i;
            const uint jp   = j + 1 < height_in ? j + 1 : j;

            const auto xOut = static_cast<float>((i_out    + 0.5) / width_out);
            const auto yOut = static_cast<float>((j_out    + 0.5) / height_out);
            const auto xi   = static_cast<float>((i        + 0.5) / width_in);
            const auto xip  = static_cast<float>((i + 1    + 0.5) / width_in);
            const auto yi   = static_cast<float>((j        + 0.5) / height_in);
            const auto yip  = static_cast<float>((j + 1    + 0.5) / height_in);

            unsigned char r_ij, g_ij, b_ij, a_ij, r_ipj, g_ipj, b_ipj, a_ipj;
            unsigned char r_ijp, g_ijp, b_ijp, a_ijp, r_ipjp, g_ipjp, b_ipjp, a_ipjp;

            RGBA82char(image_in[j   * width_in  + i],   r_ij,   g_ij,   b_ij,   a_ij);
            RGBA82char(image_in[j   * width_in  + ip],  r_ipj,  g_ipj,  b_ipj,  a_ipj);
            RGBA82char(image_in[jp  * width_in  + i],   r_ijp,  g_ijp,  b_ijp,  a_ijp);
            RGBA82char(image_in[jp  * width_in  + ip],  r_ipjp, g_ipjp, b_ipjp, a_ipjp);

            float a1 = (xip - xOut) / (xip - xi);
            float a2 = 1 - a1;
            const auto lerp = [&a1, &a2](float lower, float upper) { return a1 * lower + a2 * upper; };

            const float rIntL = lerp(r_ij, r_ipj);
            const float gIntL = lerp(g_ij, g_ipj);
            const float bIntL = lerp(b_ij, b_ipj);
            const float aIntL = std::max(a_ij, a_ipj);

            const float rIntU = lerp(r_ijp, r_ipjp);
            const float gIntU = lerp(g_ijp, g_ipjp);
            const float bIntU = lerp(b_ijp, b_ipjp);
            const float aIntU = std::max(a_ijp, a_ipjp);

            a1 = (yip - yOut) / (yip - yi);
            a2 = 1 - a1;

            image_out[j_out * width_out + i_out] = char2RGBA8(channel(lerp(rIntL, rIntU)), channel(lerp(gIntL, gIntU)),
                                                              channel(lerp(bIntL, bIntU)), channel(lerp(aIntL, aIntU)));
        }
}

void createLogPlot(const float *image_in, uint width, uint height, uint *image_out)
{
    const float maxValue = 4;
    const float minValue = 2;

    for(uint x=0;x<width;++x)
        for(uint y=0;y<height;++y)
        {
            const uint ind 	= y*width+x;
            const int sign 	= image_in[ind] > 0 ? 1 : -1;
            const float value = std::min(1.0f, static_cast<float>(log10(fabs(image_in[ind]) * pow(10, minValue) + 1) / (maxValue+minValue)));

            // 192 + 64 reaches 256 at saturation: capped
            const auto strong   = static_cast<unsigned char>(std::min(192 * value + 64, 255.0f));
            const auto weak     = static_cast<unsigned char>(64 * (1-value));

            image_out[ind] = char2RGBA8(sign > 0 ? strong : weak, weak, sign < 0 ? strong : weak, 255);
        }
}

void createOneSidedLogPlot(const float *image_in, uint width, uint height, uint *image_out)
{
    const float maxValue = 2;
    const float minValue = 4;

    for(uint x=0;x<width;++x)
        for(uint y=0;y<height;++y)
        {
            const uint ind 	    = y*width+x;
            const float value   = std::min(1.0f, static_cast<float>(log10(fabs(image_in[ind]) * pow(10, minValue) + 1) / (maxValue+minValue)));
            const auto red      = static_cast<unsigned char>(255 * value);

            image_out[ind] = image_in[ind] > 0 ? char2RGBA8(red, 0, 0, 255) : char2RGBA8(0, 0, 0, 255);
        }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageRGBA
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcImageRGBA::hcImageRGBA(uint newWidth, uint newHeight, uint color)
{
    init(newWidth, newHeight, color);
}

void hcImageRGBA::init(uint newWidth, uint newHeight, uint color)
{
    init(newWidth, newHeight);
    setBackgroundColor(color);
}

uint hcImageRGBA::numNotBlackPixels() const
{
	uint retval = 0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			unsigned char r, g, b, a;
			const uint color = data[y*width+x];

			RGBA82char(color, r, g, b, a);

			if(r != 0 || g != 0 || b != 0)
				++retval;
		}

	return retval;
}

void hcImageRGBA::magDiff(const hcImage &img1, const hcImage &img2)
{
	if(img1.width != img2.width || img1.height != img2.height)
	{
		PRINTERR("the images' sizes differ: " + to_string(img1.width) + " x " + to_string(img1.height) + " and "
		         + to_string(img2.width) + " x " + to_string(img2.height));
		return;
	}

	init(img1.width, img1.height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			unsigned char r1, r2, g1, g2, b1, b2, a1, a2;
			RGBA82char(img1.content(x, y), r1, g1, b1, a1);
			RGBA82char(img2.content(x, y), r2, g2, b2, a2);

			const bool same 	= r1==r2 && g1==g2 && b1==b2;
			(*this)(x, y) 		= same ? char2RGBA8(0, 0, 0, 255) : char2RGBA8(r1, g1, b1, 255);
		}
}

void hcImageRGBA::setBackgroundColor(uint bgColor, int insertPosX, int insertPosY, uint subWidth, uint subHeight)
{
    if(subWidth == 0)
        subWidth = width;

    if(subHeight == 0)
        subHeight = height;

    // signed: the region may start outside
    const int heightTo  = std::min(insertPosY + static_cast<int>(subHeight), static_cast<int>(height));
    const int widthTo   = std::min(insertPosX + static_cast<int>(subWidth),  static_cast<int>(width));
    const int widthFrom = std::max(insertPosX, 0);

    // through the raw buffer: the menus clear their canvas here, and in the project's -O0 build every data[i]
    // would be a chain of calls
    uint *const pixels  = data.get();
    for(int y=std::max(insertPosY, 0); y<heightTo; ++y)
    {
        uint *const row = pixels + static_cast<uint>(y) * width;
        for(int x=widthFrom; x<widthTo; ++x)
            row[x] = bgColor;
    }
}

bool hcImageRGBA::insertSubimage(const hcImage &src, int insertPosX, int insertPosY)
{
    // the part of src that falls inside this image; what lies outside is skipped
    const int fromX = std::max(-insertPosX, 0);
    const int toX   = std::min(static_cast<int>(src.width),  static_cast<int>(width)  - insertPosX);
    const int fromY = std::max(-insertPosY, 0);
    const int toY   = std::min(static_cast<int>(src.height), static_cast<int>(height) - insertPosY);

    // row by row through the raw buffers: the menus draw every payload through here (see setBackgroundColor)
    const uint *const in    = src.getData();
    uint *const out         = data.get();
    for(int y=fromY; y<toY; ++y)
    {
        const uint *const inRow = in  + static_cast<uint>(y) * src.width;
        uint *const outRow      = out + static_cast<uint>(y + insertPosY) * width;
        for(int x=fromX; x<toX; ++x)
            outRow[x + insertPosX] = blend(outRow[x + insertPosX], inRow[x]);
    }

    return true;
}

bool hcImageRGBA::interpolateRectangularImage(uint width_out, uint height_out)
{
    if(data == nullptr || width == 0 || height == 0)
    {
        PRINTERR("the image is empty: " + to_string(width) + " x " + to_string(height));
        return false;
    }

    std::vector<uint> image_out(width_out * height_out);
    interpolateRectangularImage_orig(data.get(), image_out.data(), width, height, width_out, height_out);

    init(width_out, height_out);
    std::copy(image_out.begin(), image_out.end(), data.get());
    return true;
}


bool hcImageRGBA::save(const string &filename)
{
	FIBITMAP *bitmap	= FreeImage_Allocate(static_cast<int>(width), static_cast<int>(height), 32);
	if(bitmap == nullptr)
		return false;

	for (uint y=0; y<height; ++y)
		for(uint x=0; x<width; ++x)
		{
			RGBQUAD val;
			const uint d = content(x, y);
			unsigned char r, g, b, a;
			RGBA82char(d, r, g, b, a);
			val.rgbRed 		= r;
			val.rgbGreen 	= g;
			val.rgbBlue 	= b;
			val.rgbReserved	= a;					// the alpha channel of a 32-bit bitmap
			FreeImage_SetPixelColor(bitmap, x, y, &val);
		}

	const bool saved = FreeImage_Save(FIF_BMP, bitmap, filename.data());
	FreeImage_Unload(bitmap);

    return saved;
}

#ifdef GUI
bool hcImageRGBA::load(const string &filename)
{
    if(!checkFileEx(filename, "hcImageRGBA::load"))
    {
    	PRINTERR("file '" + filename + "' does not exist");
        return false;
    }

    int channels = 0, width_in = 0, height_in = 0;

    const std::unique_ptr<unsigned char, decltype(&SOIL_free_image_data)> image(
        SOIL_load_image(filename.data(), &width_in, &height_in, &channels, SOIL_LOAD_AUTO), SOIL_free_image_data);
    const unsigned char *imageData = image.get();
    if(imageData == nullptr)                       // SOIL could not decode it: its sizes are not set
    {
        PRINTERR("'" + filename + "' could not be read as an image: " + SOIL_last_result());
        return false;
    }

    if(channels != 4 && channels != 3)          // checked before init(): a failed load leaves the image alone
    {
        PRINTERR("'" + filename + "' has " + to_string(channels) + " channels; 3 or 4 are supported");
        return false;
    }

    init(static_cast<uint>(width_in), static_cast<uint>(height_in));

    for(uint x=0; x<width; ++x)
        for(uint y=0; y<height; ++y)
        {
        	if(channels == 4)
				data[(height - y - 1) * width + x] =
						char2RGBA8(imageData[(y*width+x)*4 + 0], imageData[(y*width+x)*4 + 1],
								   imageData[(y*width+x)*4 + 2], imageData[(y*width+x)*4 + 3]);
			else                                // 3: checked above
				data[(height - y - 1) * width + x] =
						char2RGBA8(imageData[(y*width+x)*3 + 0], imageData[(y*width+x)*3 + 1],
								   imageData[(y*width+x)*3 + 2], 255);
        }

    return true;
}
#endif

bool hcImageRGBA::loadFromArray(const uint *array, uint newWidth, uint newHeight)
{
    init(newWidth, newHeight);
    std::copy_n(array, newWidth * newHeight, data.get());
    return true;
}


void hcImageRGBA::dump() const
{
    printf("--- Dumping hcImageRGBA:\n");
    hcImage<uint>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageFloat
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


hcImageFloat::hcImageFloat(uint newWidth, uint newHeight, float color)
{
    init(newWidth, newHeight, color);
}

void hcImageFloat::init(uint newWidth, uint newHeight, float color)
{
    init(newWidth, newHeight);
    setBackgroundColor(color);
}

void hcImageFloat::reldiffImage(const hcImageFloat &img0, const hcImageFloat &img1)
{
	if(img0.width != img1.width || img0.height != img1.height)
	{
		PRINTERR("the images' sizes differ: " + to_string(img0.width) + " x " + to_string(img0.height) + " and "
		         + to_string(img1.width) + " x " + to_string(img1.height));
		return;
	}

	init(img0.width, img0.height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			(*this)(x, y) = fabs(img0.data[y * width + x] - img1.data[y * width + x])/fabs(img0.data[y * width + x]);
}

void hcImageFloat::diffImage(const hcImageFloat &img0, const hcImageFloat &img1)
{
	if(img0.width != img1.width || img0.height != img1.height)
	{
		PRINTERR("the images' sizes differ: " + to_string(img0.width) + " x " + to_string(img0.height) + " and "
		         + to_string(img1.width) + " x " + to_string(img1.height));
		return;
	}

	init(img0.width, img0.height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			(*this)(x, y) = img0.data[y * width + x] - img1.data[y * width + x];
}

float hcImageFloat::absMean() const
{
	float retval = 0.0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
			retval = static_cast<float>(retval + fabs(content(x, y)));	// summed in double, kept in float, as before

	retval /= static_cast<float>(width*height);

	return retval;
}

void hcImageFloat::setBackgroundColor(float bgColor, int insertPosX, int insertPosY, uint subWidth, uint subHeight)
{
    if(subWidth == 0)	subWidth = width;
    if(subHeight == 0)	subHeight = height;

    // signed: the region may start outside
    const int heightTo  = std::min(insertPosY + static_cast<int>(subHeight), static_cast<int>(height));
    const int widthTo   = std::min(insertPosX + static_cast<int>(subWidth),  static_cast<int>(width));

    for(int y=std::max(insertPosY, 0); y<heightTo; ++y)
        for(int x=std::max(insertPosX, 0); x<widthTo; ++x)
            data[static_cast<uint>(y) * width + static_cast<uint>(x)] = bgColor;
}

bool hcImageFloat::insertSubimage(const hcImageFloat &src, int insertPosX, int insertPosY)
{
    for(uint x=0; x<src.width; ++x)
        for(uint y=0; y<src.height; ++y)
        {
            const int dx = static_cast<int>(x) + insertPosX;
            const int dy = static_cast<int>(y) + insertPosY;
            if(dx < 0 || dy < 0 || dx >= static_cast<int>(width) || dy >= static_cast<int>(height))
                continue;                               // outside this image: skipped

            data[static_cast<uint>(dy) * width + static_cast<uint>(dx)] = src.content(x, y);
        }

    return true;
}


bool hcImageFloat::save(const string & /*filename*/)
{
    PRINTERR("saving a float image is not implemented");

    return false;
}

bool hcImageFloat::load(const string &filename)
{
    if(!checkFileEx(filename, "hcImageFloat::load"))
        return false;

    PRINTERR("loading a float image is not implemented");

    return false;
}

bool hcImageFloat::loadFromArray(const float *array, uint newWidth, uint newHeight)
{
    init(newWidth, newHeight);
    std::copy_n(array, newWidth * newHeight, data.get());      // float to hcFloat, as before
    return true;
}

void hcImageFloat::addHomWhiteNoise(float sigma, uint seed)
{
	const auto rng = seededGenerator(seed);

	for(uint x=0; x<width; ++x)
		for(uint y=0;y<height; ++y)
			data[y * width + x] += gsl_ran_gaussian(rng.get(), sigma);

}

void hcImageFloat::addPixelNoise(float fraction, uint seed)
{
	const auto rng = seededGenerator(seed);

	for(uint x=0; x<width; ++x)
		for(uint y=0;y<height; ++y)
		{
			const uint ind 	= y * width + x;
			const auto sigma = static_cast<float>(fabs(data[ind]) * fraction);
			data[ind] 	+= gsl_ran_gaussian(rng.get(), sigma);
		}

}

void hcImageFloat::addSignedFractionNoise(float fraction, uint seed)
{
	const auto rng = seededGenerator(seed);

	for(uint x=0; x<width; ++x)
		for(uint y=0;y<height; ++y)
		{
			const uint ind 		= y * width + x;
			const double pixVal	= data[ind];
			const double rand 	= gsl_rng_uniform(rng.get());
			const int sign		= rand < 0.5 ? -1 : +1;
			const double retval	= sign * pixVal * fraction;
			data[ind]		+= retval;
		}

}

hcFloat hcImageFloat::meanSquaredDiff(const hcImage &other) const
{
	double difference = 0.0;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const double d	= content(x, y) - other.content(x, y);
			difference 		+= d * d;
		}

	difference /= width * height;
	return difference;
}

void hcImageFloat::meanFilter(uint windowWidth, bool circular)
{
	hcImageFloat temp(width, height);
	const int half	= static_cast<int>(windowWidth / 2);
	const uint side	= 2 * (windowWidth / 2) + 1;			// the pixels the loops below visit per direction

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			float mean = 0.0;
			for(int xx=-half; xx<=half; ++xx)
				for(int yy=-half; yy<=half; ++yy)
					mean = static_cast<float>(mean + data[neighbour(x, y, xx, yy, circular)]);	// summed in double, kept in float
			mean 			/= static_cast<float>(side * side);
			temp(x,y) 		= mean;
		}

	*this = std::move(temp);
}


void hcImageFloat::medianFilter(uint windowWidth, bool circular)
{
	hcImageFloat temp(width, height);
	const int half			= static_cast<int>(windowWidth / 2);
	const uint side			= 2 * (windowWidth / 2) + 1;	// the pixels the loops below visit per direction
	const uint numPixels 	= side * side;					// odd: the median is the middle one
	std::vector<hcFloat> window(numPixels);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			uint i = 0;
			for(int xx=-half; xx<=half; ++xx)
				for(int yy=-half; yy<=half; ++yy)
					window[i++] = data[neighbour(x, y, xx, yy, circular)];

			sortBubble(window);
			temp(x,y) = window[numPixels/2];
		}

	*this = std::move(temp);
}

uint hcImageFloat::neighbour(uint x, uint y, int dx, int dy, bool circular) const
{
	const int w		= static_cast<int>(width);
	const int h		= static_cast<int>(height);
	int nx			= static_cast<int>(x) + dx;
	const int ny	= std::clamp(static_cast<int>(y) + dy, 0, h - 1);	// y is clamped at the edges

	if(nx < 0)			nx = circular ? nx + w : 0;
	else if(nx >= w)	nx = circular ? nx - w : w - 1;

	return static_cast<uint>(ny * w + nx);
}



void hcImageFloat::dump() const
{
    printf("--- Dumping hcImageFloat:\n");
    hcImage<hcFloat>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageVec3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


void hcImageVec3D::dump() const
{
    printf("--- Dumping hcImageVec3D:\n");
    hcImage<Vec3D>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageInt
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


void hcImageInt::dump() const
{
    printf("--- Dumping hcImageInt:\n");
    hcImage<int>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageBool
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


void hcImageBool::dump() const
{
    printf("--- Dumping hcImageBool:\n");
    hcImage<bool>::dump();
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcScribble
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcScribble::hcScribble(double relativeWidth, double x, double y, hcImageRGBA *target) :
    canvas(target),
    relPosX(-2.0),              // outside the canvas: the first draw() sees a new position
    relPosY(-2.0),
    newRelPosX(x),
    newRelPosY(y),
    relWidth(relativeWidth)
{}

void hcScribble::init(double relativeWidth, double x, double y, hcImageRGBA *target)
{
    *this = hcScribble(relativeWidth, x, y, target);
}

void hcScribble::setCanvas(hcImageRGBA *target)
{
	canvas = target;
}

void hcScribble::reinit()
{
    canvasOrig.init(0, 0);
}

bool hcScribble::updateScaledScribble()
{
    if(!updatePosition())
        return false;

    const auto [pxWidth, pxHeight] = scaledSize();

    hcImageRGBA::operator=(original);
    canvasOrig.init(pxWidth, pxHeight);
    interpolateRectangularImage(pxWidth, pxHeight);

    return true;
}

bool hcScribble::updatePosition()
{
    if(canvas == nullptr)
        return false;

    const auto [pxWidth, pxHeight] = scaledSize();
    const auto posX = static_cast<uint>(posTransform(-1, 1, 0, static_cast<float>(canvas->width),  static_cast<float>(relPosX)));
    const auto posY = static_cast<uint>(posTransform(-1, 1, 0, static_cast<float>(canvas->height), static_cast<float>(relPosY)));
    insertPosX      = static_cast<int>(posX - pxWidth  / 2.0);     // truncated towards zero, as before
    insertPosY      = static_cast<int>(posY - pxHeight / 2.0);

    return true;
}

std::pair<uint, uint> hcScribble::scaledSize() const
{
    const double aspectRatio    = static_cast<double>(original.width) / original.height;
    const auto pxWidth          = static_cast<uint>(relWidth * canvas->width / 2.0);
    const auto pxHeight         = static_cast<uint>(pxWidth / aspectRatio);
    return {pxWidth, pxHeight};
}

bool hcScribble::draw()
{
	if(canvas == nullptr)
		return false;

	const bool posBool 	= newRelPosX == relPosX && newRelPosY == relPosY;
	bool initiated	= canvasOrig.width != 0;

	if(posBool && initiated)
        return false;

	initiated = redrawOrig();

    this->relPosX = newRelPosX;
    this->relPosY = newRelPosY;

    if(!initiated)
        updateScaledScribble();
    else
        updatePosition();

    canvas->extractSubimage(insertPosX, insertPosY, canvasOrig);
    canvas->insertSubimage(*this, insertPosX, insertPosY);

    return true;
}

bool hcScribble::redrawOrig()
{
    if(canvasOrig.width == 0)
        return false;

    canvas->insertSubimage(canvasOrig, insertPosX, insertPosY);
    return true;
}

void hcScribble::dump() const
{
    printf("--- Dumping hcScribble:\n");
    printf("insertPosX/Y:\t%d/%d\n", insertPosX, insertPosY);
    printf("relPosX/Y:\t\t%E / %E\n", relPosX, relPosY);
    printf("newRelPosX/Y:\t%E / %E\n", newRelPosX, newRelPosY);
    printf("relWidth:\t\t%E\n", relWidth);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcScribbleVertLine
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcScribbleVertLine::hcScribbleVertLine() :
    hcScribbleVertLine(char2RGBA8(0, 0, 0, 255), 0.1, 0.0, 0.0, nullptr)
{}

hcScribbleVertLine::hcScribbleVertLine(uint color, double relativeWidth, double x, double y, hcImageRGBA *target) :
    hcScribble(relativeWidth, x, y, target)
{
    original.init(1, 100, color);
}

void hcScribbleVertLine::init(uint color, double relativeWidth, double x, double y, hcImageRGBA *target)
{
    hcScribble::init(relativeWidth, x, y, target);
    original.init(1, 100, color);
}

void hcScribbleVertLine::dump() const
{
    printf("--- Dumping hcScribbleVertLine:\n");
    hcScribble::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcScribbleDot
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcScribbleDot::hcScribbleDot() :
    hcScribbleDot(char2RGBA8(0, 0, 0, 255), 0.1, 0.0, 0.0, nullptr)
{}

hcScribbleDot::hcScribbleDot(uint color, double relativeWidth, double x, double y, hcImageRGBA *target) :
    hcScribble(relativeWidth, x, y, target)
{
    original.init(1, 1, color);
}

void hcScribbleDot::init(uint color, double relativeWidth, double x, double y, hcImageRGBA *target)
{
    hcScribble::init(relativeWidth, x, y, target);
    original.init(1, 1, color);
}

void hcScribbleDot::dump() const
{
    printf("--- Dumping hcScribbleDot:\n");
    hcScribble::dump();
}
