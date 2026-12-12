#ifndef TEXTURECONTAINER_H
#define TEXTURECONTAINER_H

#include "engine/hcSet.h"
#include "engine/hcImage.h"
#include "engine/hcTools.h"

#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/*!	\file
 * 	\brief textures in memory and on the GPU: hcTextureStruct, one texture; TextureContainer, the textures of one
 * 		   drawable object
 */

/*!	\brief the kinds of drawable whose standard texture TextureContainer::loadStdTex() loads (moved from
 * 	engine/negotiator)	*/
enum objectIdentifier {
    CIRCLE_2D,              /*!< \brief a 2D circle                             */
    LINESEG_2D,             /*!< \brief a 2D line segment                       */
    HLINESEG_2D,            /*!< \brief a 2D hyperbolic line segment            */
    POINT_2D,               /*!< \brief a 2D point                              */
    RECTANGLE2D_DRAW,       /*!< \brief a 2D rectangle                          */
    HC_FRAME2D_DRAW,        /*!< \brief a 2D frame                              */
    HC_CUBE3D_DRAW,         /*!< \brief a cube                                  */
    HC_CUBESIMPLE3D_DRAW,   /*!< \brief a cube of one colour                    */
    HC_ORTHOTOPE3D_DRAW,    /*!< \brief a 3D box                                */
    HC_SPHERE3D_DRAW,       /*!< \brief a sphere                                */
    HC_CYLINDER3D_DRAW,     /*!< \brief a cylinder                              */
    HC_VECTOR3D_DRAW,       /*!< \brief a 3D vector                             */
    HC_Proj4D_DRAW,         /*!< \brief a 4D object projected to 3D             */
    HC_LINESEG3D_DRAW,      /*!< \brief a 3D line segment                       */
    HC_LINESTRIP3D_DRAW,    /*!< \brief a 3D line strip                         */
    HC_PLANE3D_DRAW,        /*!< \brief a plane                                 */
    HC_POINTCLOUD3D_DRAW,   /*!< \brief a 3D point cloud                        */
    HC_CUBE4D_DRAW,         /*!< \brief a tesseract                             */
    HC_CUBESIMPLE4D_DRAW,   /*!< \brief a tesseract of one colour               */
    HC_EMPTYOBJECT,         /*!< \brief no object                               */
    HC_SIGNAL_OBJECT        /*!< \brief a signal, no object                     */
};
using objectID = objectIdentifier;      /*!< \brief the kinds' old name				*/

/*!	\brief reads a texture back from the GPU
 * 	\param	glID	the GL texture
 * 	\param	width	set to its width in texels
 * 	\param	height	set to its height in texels
 * 	\return	its RGBA8 texels, row by row from row 0; empty (reported) when glID is not a texture id
 */
std::vector<uint> getTextureFromGPU(int glID, int &width, int &height);

/*!	\brief one 2D texture: its texels in memory and the GL texture made from them
 *
 * 	A texture is either a colour texture — one RGBA8 colour (char2RGBA8) per texel, uploaded as GL_RGBA8 — or a
 * 	science texture (scienceData), whose texels' bits are uploaded as GL_R32F floats for a shader to colour. The
 * 	texels run row by row, texel (x, y) at y · width + x, row 0 first: an hcImageRGBA's bottom row.
 *
 * 	Invariants: numTexels == width · height · depth == texture_data.size(); dimension is 2 and depth 1 for every
 * 	texture made so far. glID is the GL texture, or -1 when there is none — an empty struct, or no GL context.
 * 	The members are public to be read (the scenes bind glID); only the struct's own functions keep them
 * 	consistent with each other and with the GPU.
 *
 * 	The struct owns its texels and its GL texture. A copy makes a GL texture of its own with the same texels; a
 * 	move takes the texture and leaves the source empty; the destructor deletes the GL texture. Everything that
 * 	touches the GPU — making, copying and destroying a texture that has one — needs the GL context current in
 * 	the calling thread. Not thread-safe.
 *
 * 	Every init… function, load() and the functions that change the texels report their failures through
 * 	PRINTERR and return -1 or false.
 */
class hcTextureStruct{
public:

	int glID = -1;					/*!< \brief the GL texture, or -1 when there is none						*/

	uint dimension = 0;				/*!< \brief the texture's dimension: 2, or 0 when empty					*/
	uint width = 0;					/*!< \brief the width in texels											*/
	uint height = 0;				/*!< \brief the height in texels											*/
	uint depth = 0;					/*!< \brief the depth in texels: 1, or 0 when empty						*/
	uint numTexels = 0;				/*!< \brief width · height · depth											*/

	bool mipmap = false;			/*!< \brief mipmapped on the GPU, filtered trilinearly						*/
	bool scienceData = false;  		/*!< \brief a science texture (GL_R32F) rather than a colour one (GL_RGBA8)	*/

	std::vector<uint> texture_data;	/*!< \brief the texels, row by row: RGBA8 colours or a science texture's bits	*/

	hcTextureStruct() = default;	/*!< \brief an empty texture, nothing on the GPU							*/

	/*!	\brief a GL texture of its own with the other's texels; empty (reported) when GL gives no texture
	 * 	\param	other	the texture copied
	 */
	hcTextureStruct(const hcTextureStruct &other);

	/*!	\brief takes the other's texels and GL texture
	 * 	\param	other	left empty
	 */
	hcTextureStruct(hcTextureStruct &&other) noexcept;

	~hcTextureStruct();				/*!< \brief deletes the GL texture											*/

	/*!	\brief becomes a copy (a GL texture of its own) or takes the other's texture: copy-and-swap
	 * 	\param	other	the texture to become
	 * 	\return	this texture
	 */
	hcTextureStruct &operator=(hcTextureStruct other) noexcept;

	/*!	\brief exchanges two textures
	 * 	\param	a	one texture
	 * 	\param	b	the other
	 */
	friend void swap(hcTextureStruct &a, hcTextureStruct &b) noexcept
	{
		using std::swap;
		swap(a.glID, b.glID);
		swap(a.dimension, b.dimension);
		swap(a.width, b.width);
		swap(a.height, b.height);
		swap(a.depth, b.depth);
		swap(a.numTexels, b.numTexels);
		swap(a.mipmap, b.mipmap);
		swap(a.scienceData, b.scienceData);
		swap(a.texture_data, b.texture_data);
	}

	void clear();					/*!< \brief deletes the texels and the GL texture: empty, as a new struct	*/

	/*!	\brief replaces the texture with a new GL texture and zeroed texels, not yet pushed to the GPU
	 * 	\param	dim			the dimension, 2
	 * 	\param	texWidth	the width in texels
	 * 	\param	texHeight	the height in texels
	 * 	\param	texDepth	the depth in texels, 1
	 * 	\param	mipmapped	to be mipmapped on the GPU
	 * 	\param	science		a science texture rather than a colour one
	 * 	\return	false (reported) when GL gives no texture — most likely no GL context — leaving the struct empty
	 */
	bool init(uint dim, uint texWidth, uint texHeight, uint texDepth, bool mipmapped, bool science);

	/*!	\brief makes the texture from an image file
	 * 	\param	filename	the file: any image SOIL reads (PNG, JPEG, BMP, TGA …) with 3 or 4 channels, or a FITS file
	 * 	\param	isFITS		a FITS file: a science texture, as initFITSTexture2D()
	 * 	\param	convertFITS	a FITS file converted to a greyscale colour texture instead
	 * 	\param	mipmapped	an image mipmapped on the GPU
	 * 	\return	glID, or -1 (reported) when the file is missing, or an image file is not an image or has another
	 * 			number of channels — the texture unchanged then. A FITS file that cannot be read is reported by
	 * 			hcImageFITS and gives an empty (0 × 0) texture.
	 */
	int load(const char *filename, bool isFITS=false, bool convertFITS=false, bool mipmapped=false);

	/*!	\brief makes a 1 × 1 colour texture
	 * 	\param	color	its RGBA8 colour
	 * 	\return	glID, or -1
	 */
	int initMonoTexture2D(uint color);

	/*!	\brief makes a colour texture from an image, texel (x, y) its pixel (x, y)
	 * 	\param	img			the image
	 * 	\param	mipmapped	mipmapped on the GPU
	 * 	\return	glID, or -1
	 */
	int initTexture2D(const hcImageRGBA &img, bool mipmapped);

	/*!	\brief replaces the texels of a colour texture with an image of the same size, in the same GL texture
	 * 	\param	img		the image, texel (x, y) its pixel (x, y)
	 * 	\return	false, the texture unchanged, when it is a science texture, has no GL texture or another size —
	 * 			the caller makes a new one with initTexture2D() then; false (reported) when the upload fails
	 *
	 * 	Cheaper than initTexture2D() for a texture redrawn often, as the menus' canvas is: the GL texture and its
	 * 	storage stay, only the texels are uploaded (glTexSubImage2D); glID is unchanged.
	 */
	bool updateTexture2D(const hcImageRGBA &img);

	/*!	\brief makes a 2 × 1 colour texture of two colours, for the high/low-topology plots to sample between
	 * 	\param	colorLow	the RGBA8 colour of texel 0
	 * 	\param	colorHigh	the RGBA8 colour of texel 1
	 * 	\return	glID, or -1
	 */
	int initTextureRange(uint colorLow, uint colorHigh);

	/*!	\brief makes a texture from a FITS image: a science texture, or a greyscale colour texture
	 * 	\param	img				the image, one value per pixel
	 * 	\param	RGBA8convert	a greyscale colour texture: every value scaled from the image's minimum by ten times
	 * 							255 / (maximum − minimum), clamped to 0 … 255 and truncated; not mipmapped
	 * 	\return	glID, or -1
	 *
	 * 	A science texel is the first four bytes of its pixel, uploaded as a float: for an image of doubles, as
	 * 	hcImageFITS is, the low half of the double's bits, not its value (TC1 in refactor/BUGS.md, left as
	 * 	decided). A constant image divides by zero in the conversion.
	 */
	template<class T>
	int initFITSTexture2D(const hcImage<T> &img, bool RGBA8convert);

	/*!	\brief colours a greyscale colour texture: each texel becomes \p color scaled by the texel's red / 255, its
	 * 		   alpha kept; pushed to the GPU
	 * 	\param	color	the RGBA8 colour white becomes
	 * 	\return	false (reported) for a science texture or when the push fails
	 */
	bool transformGreyscale2color(uint color);

	/*!	\brief adds rows above and below, so that a map of part of a sphere keeps its row height when drawn onto the
	 * 		   whole sphere; a new GL texture
	 * 	\param	num		the rows added at each end: opaque black for a colour texture
	 * 	\return	false (reported) when the texture is empty or could not be made again
	 *
	 * 	A science texture is padded through a double per texel read from each four-byte texel and from the
	 * 	padding colour — beyond both, at the last texel and at the colour — and gets RGBA8 black's bits as its
	 * 	padding (TC2 in refactor/BUGS.md, left as decided).
	 */
	bool sphericalPadding(uint num);

	/*!	\brief adds the rows a map spanning an angle needs to span π at the same row height, and one more at each
	 * 		   end, as sphericalPadding(uint)
	 * 	\param	thetaMin	where the map's rows begin, in radians
	 * 	\param	thetaMax	where they end, in radians
	 * 	\return	as sphericalPadding(uint)
	 */
	bool sphericalPadding(hcFloat thetaMin, hcFloat thetaMax);

	/*!	\brief sets the alpha of every texel that is not fully transparent; a new GL texture, not mipmapped
	 * 	\param	alpha	the new alpha
	 * 	\return	false (reported) for an empty or a science texture
	 *
	 * 	\todo the author noted that every alpha above 2 renders opaque; not examined
	 */
	bool setAlpha(unsigned char alpha);

	/*!	\brief uploads the texels to the GL texture: GL_RGBA8 or GL_R32F, linear filtering (trilinear with
	 * 		   mipmaps, the only option so far), repeated at the edges
	 * 	\return	false (reported) on a GL error
	 */
	bool pushToGPU();

	/*!	\brief deletes the GL texture, if any; glID becomes -1, the texels stay
	 * 	\return	true
	 */
	bool rmFromGPU();

};

template<class T>
int hcTextureStruct::initFITSTexture2D(const hcImage<T> &img, bool RGBA8convert)
{
	static_assert(std::is_trivially_copyable_v<T> && sizeof(T) >= sizeof(uint), "a science texel is the first four bytes of a pixel");

	if(!init(2, img.width, img.height, 1, false, true))
	{
		PRINTERR("the texture could not be created");
		glID	= -1;
		return glID;
	}

	if(!RGBA8convert)	// a science texture
	{
		for(uint x=0; x<width; ++x)
			for(uint y=0; y<height; ++y)
			{
				const T pixel	= img.content(x, y);
				std::memcpy(&texture_data[y*width+x], &pixel, sizeof(uint));	// TC1: the pixel's first four bytes
			}
	}
	else				// a greyscale colour texture
	{
		scienceData			= false;
		std::vector<hcFloat> floatImg(numTexels);
		hcFloat maxValue 	= -1E10;
		hcFloat minValue 	= 1E10;

		for(uint x=0; x<width; ++x)
			for(uint y=0; y<height; ++y)
			{
				const hcFloat val					= img.content(x, y);
				if(val > maxValue) maxValue = val;
				if(val < minValue) minValue = val;
			}

		const hcFloat newMaxValue = 255;
		const hcFloat newMinValue = 0;
		const hcFloat scaleFactor	= (newMaxValue - newMinValue) / (maxValue - minValue) * 10;

		for(uint x=0; x<width; ++x)
			for(uint y=0; y<height; ++y)
			{
				const uint ind		= y * width + x;
				const hcFloat val		= img.content(x, y);
				const hcFloat scaled	= scaleFactor * (val - minValue);
				const hcFloat newval	= scaled + newMinValue;
				floatImg[ind] 	= newval < newMinValue ? newMinValue : (newval > newMaxValue ? newMaxValue : newval);
			}

		for(uint i=0; i<numTexels; ++i)
		{
			const unsigned char converter = static_cast<unsigned char>(floatImg[i]);
			texture_data[i] 		= char2RGBA8(converter, converter, converter, 255);
		}
	}

	if(!pushToGPU())
	{
		PRINTERR("texture " + std::to_string(glID) + " could not be pushed to the GPU");
		glID	= -1;
	}

	return glID;
}


/*!	\brief the textures of one drawable object, in slots
 *
 * 	Every drawable object keeps one (hcDObjectND::texContainer); its fragments name their texture by slot. The
 * 	container owns its textures (hcSetStorage): each add… returns the slot the new texture went into,
 * 	rmTexture() deletes one, init() (hcSet's) deletes them all. An add… that makes a texture adds it even when GL
 * 	gives no texture (glID -1); one that reads a file adds nothing when hcTextureStruct::load() fails. Copies are
 * 	hcSetStorage's: every texture copied, each a GL texture of its own. The GL context has to be current, as for
 * 	hcTextureStruct.
 */
class TextureContainer : public hcSetStorage<hcTextureStruct>{
public:

    /*!	\brief an empty container
     * 	\param	num		the slots to start with
     */
    explicit TextureContainer(uint num=8);

    /*!	\brief copies a texture of another container into this one: a GL texture of its own
     * 	\param	other	the container copied from
     * 	\param	texID	the slot there
     * 	\return	the slot here, or -1 (reported) when that slot is empty or its texture not on the GPU
     */
    int getTextureFrom(const TextureContainer &other, uint texID);

    /*!	\brief adds a 1 × 1 colour texture
     * 	\param	color	its RGBA8 colour
     * 	\return	the slot
     */
    int addMonoTexture(uint color);

    /*!	\brief adds a colour texture made from an image
     * 	\param	img			the image
     * 	\param	mipmapped	mipmapped on the GPU
     * 	\return	the slot
     */
    int addTexture2D(const hcImageRGBA &img, bool mipmapped);

    /*!	\brief adds a texture the caller made with new: the container owns it from then on and deletes it
     * 	\param	texture	the texture
     * 	\return	the slot
     */
    int addTexture2D(hcTextureStruct &texture);

    /*!	\brief adds a 2 × 1 texture of two colours, as hcTextureStruct::initTextureRange()
     * 	\param	colorLow	the RGBA8 colour of texel 0
     * 	\param	colorHigh	the RGBA8 colour of texel 1
     * 	\return	the slot
     */
    int addTextureRange(uint colorLow, uint colorHigh);

    /*!	\brief deletes the texture in a slot
     * 	\param	n		the slot
     * 	\return	1, or 0 when the slot is empty
     */
    uint rmTexture(uint n = 0);

    /*!	\brief adds a 1 × 1 texture in the standard colour of a kind of drawable object; red for the others
     * 	\param	id		the kind, an objectIdentifier
     */
    void loadStdTex(int id);

    /*!	\brief adds a colour texture read from an image file, as hcTextureStruct::load()
     * 	\param	filename	the file
     * 	\param	mipmap		not passed on: never mipmapped (TC7 in refactor/BUGS.md)
     * 	\return	the slot, or -1 when the file cannot be read — nothing added
     */
    int addTexFromFile(const char *filename, bool mipmap=false);

    /*!	\brief adds a science texture read from a FITS file, as hcTextureStruct::initFITSTexture2D()
     * 	\param	filename	the file
     * 	\return	the slot, or -1 when the file is missing — nothing added; a file that cannot be read as FITS
     * 			gives an empty texture
     */
    int addFITSTexFromFile(const char *filename);

    /*!	\brief meant to add a FITS file converted to a greyscale colour texture; adds it unconverted, as
     * 		   addFITSTexFromFile() (TC6 in refactor/BUGS.md)
     * 	\param	filename	the file
     * 	\return	as addFITSTexFromFile()
     */
    int addFITSTexFromFileConverted(const char *filename);

};

#endif // TEXTURECONTAINER_H
