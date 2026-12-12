#ifndef HCIMAGE_H
#define HCIMAGE_H

/*!	\file
 * 	\brief images as rectangles of pixels — RGBA colour, floating point, vectors, integers, flags — the
 * 		   scribbles drawn into colour images, and a few functions on raw RGBA arrays
 *
 * 	An image is width × height pixels stored row-major: pixel (x, y) is element y * width + x. hcImageRGBA packs
 * 	a colour into one uint with char2RGBA8() (engine/hcTools.h), alpha in the highest byte; its rows are kept as
 * 	OpenGL textures want them, the first row at the bottom, and load() and save() convert. hcImageFloat carries
 * 	the magnetograms (engine/hcImageFITS.h builds on it); hcImageVec3D, hcImageInt and hcImageBool are the
 * 	template with their pixel type.
 *
 * 	Loading goes through SOIL (only in builds with GUI defined), saving through FreeImage.
 */

#include "engine/hcTools.h"
#include "engine/math/hcVec.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using uint = unsigned int;			/*!< \brief sizes, coordinates and packed RGBA8 colours	*/



//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImage
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a rectangle of pixels of type T, row-major: pixel (x, y) is element y * width + x
 *
 * 	A value type: a copy copies the pixels, a move takes them and leaves the source an empty 0 × 0 image,
 * 	assignment is copy-and-swap. The image owns its pixels.
 *
 * 	\c width and \c height are public, to be read: written directly they no longer describe the pixels.
 * 	init(), clear() and assignment change them, and keep the invariant — \c data holds width * height pixels,
 * 	and is null exactly when that is 0. operator() and content() check the pixel and throw std::out_of_range
 * 	outside the image.
 *
 * 	load() and save() are the file I/O of the kinds that have it; here they do nothing and return false.
 * 	Not thread-safe; const access from several threads at once is.
 *
 * 	\tparam	T	the pixel: default-constructible (a new pixel is T{}, zero for numbers) and copyable
 */
template <class T>
class hcImage{
protected:
	std::unique_ptr<T[]> data;			/*!< \brief width * height pixels, row-major; null for an empty image	*/

public:

    uint width  = 0;					/*!< \brief pixels per row; read it, change it through init()			*/
    uint height = 0;					/*!< \brief rows; read it, change it through init()					*/

    hcImage() = default;                /*!< \brief an empty image, 0 × 0         */

    /*!	\brief an image of the size, every pixel T{}
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     */
    hcImage(uint newWidth, uint newHeight);

    /*!	\brief a copy of the pixels
     * 	\param	other	the image copied
     */
    hcImage(const hcImage &other);

    /*!	\brief takes the other's pixels
     * 	\param	other	left empty, 0 × 0
     */
    hcImage(hcImage &&other) noexcept;

    virtual ~hcImage() = default;		/*!< \brief the pixels go with the image	*/

    /*!	\brief copies or moves, by the argument: copy-and-swap
     * 	\param	other	the image to become
     * 	\return	this image
     */
    hcImage &operator=(hcImage other) noexcept;

    /*!	\brief exchanges two images' pixels and sizes
     * 	\param	a	one image
     * 	\param	b	the other
     */
    friend void swap(hcImage &a, hcImage &b) noexcept
    {
        using std::swap;
        swap(a.data, b.data);
        swap(a.width, b.width);
        swap(a.height, b.height);
    }

    /*!	\brief a pixel, to read or write
     * 	\param	x	the column, from 0
     * 	\param	y	the row, from 0
     * 	\return	the pixel
     * 	\throws	std::out_of_range	outside the image
     */
    T &operator()(uint x, uint y);

    /*!	\brief a pixel's value
     * 	\param	x	the column, from 0
     * 	\param	y	the row, from 0
     * 	\return	a copy of the pixel
     * 	\throws	std::out_of_range	outside the image
     */
    [[nodiscard]] T content(uint x, uint y) const;

    void clear();						/*!< \brief empties the image: 0 × 0, no pixels	*/

    /*!	\brief makes the image this size, every pixel T{} — what it held is gone
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     */
    void init(uint newWidth, uint newHeight);

    /*!	\brief a part of this image, as a new one
     * 	\param	extractPosX	its left column in this image; may be negative
     * 	\param	extractPosY	its first row in this image; may be negative
     * 	\param	partWidth	its width
     * 	\param	partHeight	its height
     * 	\return	the part; where it lies outside this image, its pixels are T{}
     */
    [[nodiscard]] hcImage extractSubimage(int extractPosX, int extractPosY, uint partWidth, uint partHeight) const;

    /*!	\brief copies a part of this image into another, the other's size
     * 	\param	extractPosX	the part's left column in this image; may be negative
     * 	\param	extractPosY	the part's first row in this image; may be negative
     * 	\param	retval		receives the pixels that lie inside this image; the others keep their values
     * 	\return	true
     */
    bool extractSubimage(int extractPosX, int extractPosY, hcImage<T> &retval) const;

    /*!	\brief moves every column right by numPixels, around the edge: what leaves on the right comes in on the left
     * 	\param	numPixels	the shift; negative moves left, a shift beyond the width wraps; an empty image stays
     */
    void shiftXdirection(int numPixels);

    /*!	\brief reads the image from a file; the kinds without file I/O return false
     * 	\return	false here
     */
    virtual bool load(const std::string & /*filename*/){return false;}

    /*!	\brief writes the image to a file; the kinds without file I/O return false
     * 	\return	false here
     */
    virtual bool save(const std::string & /*filename*/){return false;}

    /*!	\brief a copy of the pixels
     * 	\return	width * height values, row-major; empty for an empty image
     */
    [[nodiscard]] std::vector<T> pixels() const;

    /*!	\brief the pixels, for code that hands them on as an array (textures, the menus)
     * 	\return	width * height values, row-major, or null for an empty image; valid until the image is resized,
     * 			assigned or destroyed
     */
    [[nodiscard]] T *getData(){return data.get();}

    /*!	\brief the pixels, to read
     * 	\return	as getData()
     */
    [[nodiscard]] const T *getData() const {return data.get();}

    void dump() const;					/*!< \brief prints the size to stdout	*/

private:

    [[nodiscard]] uint index(uint x, uint y) const;   /*!< \brief y * width + x; throws std::out_of_range outside the image	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageRGBA
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a colour image: each pixel a packed RGBA8 colour (char2RGBA8(), engine/hcTools.h), the first row at
 * 		   the bottom, as OpenGL textures take them
 *
 * 	What the menus, overlays and textures are drawn from. A value type, as hcImage.
 */
class hcImageRGBA : public hcImage<uint>{
public:

    using hcImage<uint>::hcImage;
    using hcImage<uint>::init;

    hcImageRGBA() = default;                /*!< \brief an empty image, 0 × 0         */

    /*!	\brief an image of the size, in one colour
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\param	color		the colour, packed RGBA8
     */
    hcImageRGBA(uint newWidth, uint newHeight, uint color);

    /*!	\brief makes the image this size, in one colour
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\param	color		the colour, packed RGBA8
     */
    void init(uint newWidth, uint newHeight, uint color);

    /*!	\brief writes a 32-bit BMP, alpha included, the image's first row at the bitmap's bottom
     * 	\param	filename	the file
     * 	\return	whether FreeImage wrote it
     */
    bool save(const std::string &filename) override;

#ifdef GUI
    /*!	\brief reads an image with SOIL — PNG, BMP, JPEG, TGA …, 3 or 4 channels, 3 made opaque
     * 	\param	filename	the file
     * 	\return	false, the image unchanged, when the file is missing, is not an image, or has another channel count
     * 	\todo	load through FreeImage, as save() writes, and drop SOIL
     */
    bool load(const std::string &filename) override;
#endif

    /*!	\brief counts the pixels with any red, green or blue — alpha does not count
     * 	\return	the count
     */
    [[nodiscard]] uint numNotBlackPixels() const;

    /*!	\brief makes this image a map of where two images differ: opaque black where they agree in colour, the
     * 		   first image's colour, opaque, where they do not
     * 	\param	img1	one image
     * 	\param	img2	the other, the same size; a different size is reported and nothing changes
     */
    void magDiff(const hcImage &img1, const hcImage &img2);

    /*!	\brief paints a rectangle, or the whole image, in one colour
     * 	\param	bgColor		the colour, packed RGBA8
     * 	\param	insertPosX	the rectangle's left column; may be negative
     * 	\param	insertPosY	its first row; may be negative
     * 	\param	subWidth	its width; 0 for the image's
     * 	\param	subHeight	its height; 0 for the image's
     *
     * 	The part outside the image is ignored.
     */
    void setBackgroundColor(uint bgColor, int insertPosX=0, int insertPosY=0, uint subWidth=0, uint subHeight=0);

    /*!	\brief draws another image over this one, blending by the other's alpha
     * 	\param	src			the image drawn
     * 	\param	insertPosX	where its left column goes; may be negative
     * 	\param	insertPosY	where its first row goes; may be negative
     * 	\return	true
     *
     * 	Each colour channel becomes (1 - a) * this + a * src with a = src's alpha / 255, rounded; the alpha the
     * 	larger of the two. What falls outside this image is skipped.
     */
    bool insertSubimage(const hcImage &src, int insertPosX, int insertPosY);

    /*!	\brief takes its pixels from an array
     * 	\param	array		newWidth * newHeight colours, row-major
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\return	true
     */
    bool loadFromArray(const uint *array, uint newWidth, uint newHeight);

    /*!	\brief resizes the image, bilinearly (interpolateRectangularImage_orig())
     * 	\param	width_out	the new width
     * 	\param	height_out	the new height
     * 	\return	false, the image unchanged, when it is empty
     */
    bool interpolateRectangularImage(uint width_out, uint height_out);

    void dump() const;						/*!< \brief prints the size to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageFloat
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a floating-point image — a magnetogram's field values, a map computed from them
 *
 * 	The pixels are hcFloat; the colour and noise parameters, and absMean(), are float. The filters treat x as
 * 	longitude when asked (circular) and clamp y. Random noise is reproducible: GSL's taus2 generator, seeded by
 * 	the caller. A value type, as hcImage; engine/hcImageFITS.h adds FITS I/O.
 */
class hcImageFloat : public hcImage<hcFloat>{
public:

    using hcImage<hcFloat>::hcImage;
    using hcImage<hcFloat>::init;

    hcImageFloat() = default;                   /*!< \brief an empty image, 0 × 0         */

    /*!	\brief an image of the size, every pixel the value
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\param	color		the value
     */
    hcImageFloat(uint newWidth, uint newHeight, float color);

    /*!	\brief makes the image this size, every pixel the value
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\param	color		the value
     */
    void init(uint newWidth, uint newHeight, float color);

    /*!	\brief not implemented: reports it and returns false (engine/hcImageFITS.h reads FITS files)
     * 	\param	filename	ignored
     * 	\return	false
     */
    bool load(const std::string &filename) override;

    /*!	\brief not implemented: reports it and returns false (engine/hcImageFITS.h writes FITS files)
     * 	\param	filename	ignored
     * 	\return	false
     */
    bool save(const std::string &filename) override;

    /*!	\brief makes this image |img0 - img1| / |img0|, pixel by pixel — infinite or NaN where img0 is 0
     * 	\param	img0	the reference
     * 	\param	img1	the other, the same size; a different size is reported and nothing changes
     */
    void reldiffImage(const hcImageFloat &img0, const hcImageFloat &img1);

    /*!	\brief makes this image img0 - img1, pixel by pixel
     * 	\param	img0	one image
     * 	\param	img1	the other, the same size; a different size is reported and nothing changes
     */
    void diffImage(const hcImageFloat &img0, const hcImageFloat &img1);

    /*!	\brief the mean of the pixels' absolute values
     * 	\return	the mean; NaN for an empty image
     */
    [[nodiscard]] float absMean() const;

    /*!	\brief sets a rectangle, or the whole image, to one value
     * 	\param	bgColor		the value
     * 	\param	insertPosX	the rectangle's left column; may be negative
     * 	\param	insertPosY	its first row; may be negative
     * 	\param	subWidth	its width; 0 for the image's
     * 	\param	subHeight	its height; 0 for the image's
     */
    void setBackgroundColor(float bgColor, int insertPosX=0, int insertPosY=0, uint subWidth=0, uint subHeight=0);

    /*!	\brief copies another image into this one, replacing the pixels it covers
     * 	\param	src			the image copied
     * 	\param	insertPosX	where its left column goes; may be negative
     * 	\param	insertPosY	where its first row goes; may be negative
     * 	\return	true; what falls outside this image is skipped
     */
    bool insertSubimage(const hcImageFloat &src, int insertPosX, int insertPosY);

    /*!	\brief takes its pixels from an array
     * 	\param	array		newWidth * newHeight values, row-major
     * 	\param	newWidth	pixels per row
     * 	\param	newHeight	rows
     * 	\return	true
     */
    bool loadFromArray(const float *array, uint newWidth, uint newHeight);

    /*!	\brief adds Gaussian noise of one width to every pixel
     * 	\param	sigma	its standard deviation
     * 	\param	seed	the generator's seed: the same seed, the same noise
     */
    virtual void addHomWhiteNoise(float sigma, uint seed);

    /*!	\brief adds Gaussian noise proportional to each pixel: standard deviation fraction * |pixel|
     * 	\param	fraction	the proportion
     * 	\param	seed		the generator's seed
     */
    virtual void addPixelNoise(float fraction, uint seed);

    /*!	\brief moves each pixel by fraction of itself, up or down at random: p (1 ± fraction)
     * 	\param	fraction	the proportion
     * 	\param	seed		the generator's seed
     */
    virtual void addSignedFractionNoise(float fraction, uint seed);

    /*!	\brief the mean of the squared differences to another image
     * 	\param	other	at least this image's size
     * 	\return	the mean
     * 	\throws	std::out_of_range	when other is smaller
     */
    [[nodiscard]] hcFloat meanSquaredDiff(const hcImage &other) const;

    /*!	\brief replaces each pixel by the mean of the square around it
     * 	\param	windowWidth	the square's side is 2 * (windowWidth / 2) + 1 pixels: 3 for 2 or 3, 5 for 4 or 5
     * 	\param	circular	x wraps around the edge (longitude); otherwise the edge pixel repeats. y always repeats
     */
    void meanFilter(uint windowWidth, bool circular);

    /*!	\brief replaces each pixel by the median of the square around it
     * 	\param	windowWidth	as meanFilter()
     * 	\param	circular	as meanFilter()
     */
    void medianFilter(uint windowWidth, bool circular);

private:

    [[nodiscard]] uint neighbour(uint x, uint y, int dx, int dy, bool circular) const;
    	/*!< \brief the index of the pixel (x+dx, y+dy): x wraps if circular and is clamped otherwise, y is clamped	*/

public:

    void dump() const;							/*!< \brief prints the size to stdout	*/
};


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageVec3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a vector per pixel: the template with its pixel type, and a name. No caller yet	*/
class hcImageVec3D : public hcImage<Vec3D>{
public:

    using hcImage<Vec3D>::hcImage;

    void dump() const;			/*!< \brief prints the size to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageInt
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief an integer per pixel: the template with its pixel type, and a name. No caller yet	*/
class hcImageInt : public hcImage<int>{
public:

    using hcImage<int>::hcImage;

    void dump() const;			/*!< \brief prints the size to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImageBool
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a flag per pixel: the template with its pixel type, and a name. No caller yet	*/
class hcImageBool : public hcImage<bool>{
public:

    using hcImage<bool>::hcImage;

    void dump() const;			/*!< \brief prints the size to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcImage
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template <class T>
hcImage<T>::hcImage(uint newWidth, uint newHeight)
{
    init(newWidth, newHeight);
}

template <class T>
hcImage<T>::hcImage(const hcImage &other) :
    data(other.data ? std::make_unique<T[]>(other.width * other.height) : nullptr),
    width(other.width),
    height(other.height)
{
    std::copy_n(other.data.get(), data ? width * height : 0, data.get());
}

template <class T>
hcImage<T>::hcImage(hcImage &&other) noexcept :
    data(std::move(other.data)),
    width(std::exchange(other.width, 0)),
    height(std::exchange(other.height, 0))
{}

template <class T>
hcImage<T> &hcImage<T>::operator=(hcImage other) noexcept
{
    swap(*this, other);
    return *this;
}

template <class T>
T &hcImage<T>::operator()(uint x, uint y)
{
    return data[index(x, y)];
}

template <class T>
T hcImage<T>::content(uint x, uint y) const
{
    return data[index(x, y)];
}

template <class T>
uint hcImage<T>::index(uint x, uint y) const
{
    if(x >= width || y >= height)
        throw std::out_of_range("hcImage: pixel (" + std::to_string(x) + ", " + std::to_string(y) + ") outside "
                                + std::to_string(width) + " x " + std::to_string(height));
    return y * width + x;
}

template <class T>
void hcImage<T>::clear()
{
    data.reset();
    width   = 0;
    height  = 0;
}

template <class T>
void hcImage<T>::init(uint newWidth, uint newHeight)
{
    const uint numElements  = newWidth * newHeight;
    data                    = numElements > 0 ? std::make_unique<T[]>(numElements) : nullptr;     // value-initialised: zero
    width                   = newWidth;
    height                  = newHeight;
}

template <class T>
hcImage<T> hcImage<T>::extractSubimage(int extractPosX, int extractPosY, uint partWidth, uint partHeight) const
{
    hcImage<T> retval(partWidth, partHeight);
    extractSubimage(extractPosX, extractPosY, retval);
    return retval;
}

template <class T>
bool hcImage<T>::extractSubimage(int extractPosX, int extractPosY, hcImage<T> &retval) const
{
    // signed: the region may start outside
    const int fromX = std::max(extractPosX, 0);
    const int toX   = std::min(extractPosX + static_cast<int>(retval.width),  static_cast<int>(width));
    const int toY   = std::min(extractPosY + static_cast<int>(retval.height), static_cast<int>(height));

    // row by row through the raw buffers: the scribbles save what they cover here every time they move
    for(int y = std::max(extractPosY, 0); y < toY && fromX < toX; ++y)
        std::copy_n(data.get() + static_cast<uint>(y) * width + static_cast<uint>(fromX), toX - fromX,
                    retval.data.get() + static_cast<uint>(y - extractPosY) * retval.width + static_cast<uint>(fromX - extractPosX));

    return true;
}

template <class T>
void hcImage<T>::shiftXdirection(int numPixels)
{
	if(width == 0)
		return;

	const int w		= static_cast<int>(width);
	const int shift	= numPixels % w;					// a shift by more than a width wraps around
	auto newData	= std::make_unique<T[]>(width*height);

	for(uint x=0; x<width; ++x)
	{
		const auto oldX = static_cast<uint>(((static_cast<int>(x) - shift) % w + w) % w);
		for(uint y=0; y<height; ++y)
			newData[y * width + x] = data[y * width + oldX];
	}

	data = std::move(newData);
}

template <class T>
std::vector<T> hcImage<T>::pixels() const
{
    return std::vector<T>(data.get(), data.get() + (data ? width * height : 0));
}

template <class T>
void hcImage<T>::dump() const
{
    printf("--- Dumping hcImage<T>:\n");
    printf("Width:\t%u\n", width);
    printf("Height:\t%u\n", height);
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

/*!	\brief a mark — a dot, a line — drawn into another RGBA image, its canvas, and taken out again
 *
 * 	The scribble is its own image scaled from \c original to relWidth of the canvas's half width, at a position
 * 	given from -1 to 1 across the canvas (the overlay's coordinates). It saves what it covers (canvasOrig) and
 * 	puts it back when it moves or is erased (redrawOrig()). The canvas is not owned and must outlive the
 * 	scribble; a copy draws into the same canvas. Not thread-safe.
 *
 * 	\todo canvasOrig holds whatever was under the scribble — another scribble included: two overlapping
 * 		  scribbles restore each other's marks.
 */
class hcScribble : public hcImageRGBA{
public:

    hcImageRGBA *canvas = nullptr;  /*!< \brief not-owning pointer to the image to be scribbled in                      */
    hcImageRGBA canvasOrig;     /*!< \brief canvas content that has been overdrawn by this scribble                  */
    hcImageRGBA original;       /*!< \brief not scaled image to be scribbled in canvas                              */

    int insertPosX = 0;         /*!< \brief x-pos of this in canvas                                                 */
    int insertPosY = 0;         /*!< \brief y-pos of this in canvas                                                 */

    double relPosX = 0.0;       /*!< \brief relative (-1 < x < 1) x-pos of this in canvas                           */
    double relPosY = 0.0;       /*!< \brief relative (-1 < x < 1) y-pos of this in canvas                           */

    double newRelPosX = 0.0;    /*!< \brief where to draw when draw-function is called next time                    */
    double newRelPosY = 0.0;    /*!< \brief where to draw when draw-function is called next time                    */

    double relWidth = 0.0;      /*!< \brief relative width of this scribble in canvas                               */

    hcScribble() = default;			/*!< \brief a scribble with no canvas, nothing to draw	*/

    /*!	\brief a scribble for a canvas, not drawn yet
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 (left) to 1 (right)
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned; may be null for now (setCanvas())
     */
    hcScribble(double relativeWidth, double x, double y, hcImageRGBA *target);

    /*!	\brief starts the scribble over, as the constructor with the same arguments
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 to 1
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned
     */
    void init(double relativeWidth, double x, double y, hcImageRGBA *target);

    /*!	\brief sets the canvas to draw into
     * 	\param	target	the canvas, not owned
     */
    void setCanvas(hcImageRGBA *target);

    void reinit();					/*!< \brief forgets what it covered, for a new canvas: the next draw() puts nothing back	*/

    /*!	\brief scales the original to its size on the canvas, and places it (updatePosition())
     * 	\return	false without a canvas
     */
    bool updateScaledScribble();

    /*!	\brief computes where on the canvas it goes, from its relative position
     * 	\return	false without a canvas
     */
    bool updatePosition();

    /*!	\brief draws the scribble at newRelPosX/Y, putting back what it covered where it was
     * 	\return	false without a canvas, or when it is drawn already and has not moved
     */
    bool draw();

    /*!	\brief puts back what the scribble covered
     * 	\return	false when it has not been drawn, or reinit() made it forget
     */
    bool redrawOrig();

private:

    [[nodiscard]] std::pair<uint, uint> scaledSize() const;
        /*!< \brief the pixel size on the canvas: relWidth of its half width, the original's aspect ratio            */

public:

    void dump() const;				/*!< \brief prints the positions and width to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcScribbleVertLine
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


/*!	\brief a vertical line: its original is 1 × 100 pixels, so it is a hundred times as tall as wide	*/
class hcScribbleVertLine : public hcScribble{
public:

    hcScribbleVertLine();					/*!< \brief black, 0.1 wide, in the middle, no canvas yet	*/

    /*!	\brief a line in one colour, for a canvas
     * 	\param	color			the colour, packed RGBA8
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 to 1
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned; may be null for now
     */
    hcScribbleVertLine(uint color, double relativeWidth, double x, double y, hcImageRGBA *target);

    /*!	\brief starts it over, as the constructor with the same arguments
     * 	\param	color			the colour, packed RGBA8
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 to 1
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned
     */
    void init(uint color, double relativeWidth, double x, double y, hcImageRGBA *target);

    void dump() const;		/*!< \brief prints the positions and width to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcScribbleDot
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


/*!	\brief a dot: its original is one pixel, so it is square	*/
class hcScribbleDot : public hcScribble{
public:

    hcScribbleDot();					/*!< \brief black, 0.1 wide, in the middle, no canvas yet	*/

    /*!	\brief a dot in one colour, for a canvas
     * 	\param	color			the colour, packed RGBA8
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 to 1
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned; may be null for now
     */
    hcScribbleDot(uint color, double relativeWidth, double x, double y, hcImageRGBA *target);

    /*!	\brief starts it over, as the constructor with the same arguments
     * 	\param	color			the colour, packed RGBA8
     * 	\param	relativeWidth	its width: this fraction of the canvas's half width
     * 	\param	x				where it goes, -1 to 1
     * 	\param	y				where it goes, -1 to 1
     * 	\param	target			the canvas, not owned
     */
    void init(uint color, double relativeWidth, double x, double y, hcImageRGBA *target);

    void dump() const;		/*!< \brief prints the positions and width to stdout	*/
};


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          other functions
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


/*!	\brief the sin(latitude) of a sine-latitude map's northernmost pixel centre, when that pixel's border is to be
 * 		   northPixelBorder
 * 	\param	numPixels			the map's rows
 * 	\param	northPixelBorder	the sin(latitude) of the northern border (1: the pole)
 * 	\return	northPixelBorder * (numPixels - 1) / numPixels
 */
[[nodiscard]] hcFloat getMaxSinLat(uint numPixels, hcFloat northPixelBorder);

/*!	\brief prints, for a sine-latitude map, its pixels' centres, sizes, resolution and spacing under two
 * 		   conventions — the outermost pixel centres at ±maxSinLat, or their borders there — to compare them
 * 	\param	numPixels	the map's rows
 * 	\param	minSinLat	the southern limit (sin of latitude)
 * 	\param	maxSinLat	the northern limit (sin of latitude)
 */
void bordertest(uint numPixels, hcFloat minSinLat, hcFloat maxSinLat);

/*!	\brief paints the whole image in one colour, as img.setBackgroundColor(bgColor)
 * 	\param	img		the image
 * 	\param	bgColor	the colour, packed RGBA8
 */
void setBackgroundColor(hcImageRGBA &img, uint bgColor);

/*!	\brief draws an RGBA array over another, blending by the source's alpha, as hcImageRGBA::insertSubimage()
 * 	\param	dest		destWidth * destHeight colours, row-major, written
 * 	\param	destWidth	its width
 * 	\param	destHeight	its height
 * 	\param	src			srcWidth * srcHeight colours, row-major
 * 	\param	srcWidth	its width
 * 	\param	srcHeight	its height
 * 	\param	insertPosX	where src's left column goes
 * 	\param	insertPosY	where its first row goes
 * 	\return	1; 0, nothing drawn, when src does not fit inside dest there
 */
uint insertSubimage(
        uint *dest, uint destWidth, uint destHeight,
        const uint *src,  uint srcWidth,  uint srcHeight,
        uint insertPosX, uint insertPosY);

/*!	\brief resizes an RGBA array bilinearly
 * 	\param	image_in	width_in * height_in colours, row-major
 * 	\param	image_out	receives width_out * height_out colours
 * 	\param	width_in	the input's width
 * 	\param	height_in	its height
 * 	\param	width_out	the output's width
 * 	\param	height_out	its height
 *
 * 	Downscaling by 2 or more first resamples the input to the nearest powers of two, then halves it in each
 * 	direction still 2 or more too large — each pixel pair averaged, alpha the larger of the two — so that no
 * 	input pixel is skipped; then it samples bilinearly. The colour channels are rounded; alpha is interpolated
 * 	between the larger alphas of the horizontal pairs; beyond the last row and column the edge repeats.
 */
void interpolateRectangularImage_orig(const uint *image_in, uint *image_out, uint width_in, uint height_in, uint width_out, uint height_out);

/*!	\brief colours a signed field map on a logarithmic scale: positive towards red, negative towards blue,
 * 		   grey at zero
 * 	\param	image_in	width * height values, row-major
 * 	\param	width		its width
 * 	\param	height		its height
 * 	\param	image_out	receives width * height opaque colours
 *
 * 	|v| is mapped by log10(|v| * 10^2 + 1) / 6, capped at 1: the scale runs from 10^-2 to 10^4.
 */
void createLogPlot(const float *image_in, uint width, uint height, uint *image_out);

/*!	\brief colours the positive part of a map on a logarithmic scale in red, the rest black
 * 	\param	image_in	width * height values, row-major
 * 	\param	width		its width
 * 	\param	height		its height
 * 	\param	image_out	receives width * height opaque colours
 *
 * 	v is mapped by log10(v * 10^4 + 1) / 6, capped at 1: the scale runs from 10^-4 to 10^2.
 */
void createOneSidedLogPlot(const float *image_in, uint width, uint height, uint *image_out);

#endif // HCIMAGE_H
