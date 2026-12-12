#include "engine/textureContainer.h"
#include "GL/glew.h"
#include <GL/glew.h>
#include "engine/glDebug.h"
#include "engine/hcTools.h"
#include "engine/hcImageFITS.h"
#include "extern/soil/SOIL.h"
#include "engine/hcConstants.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

// SOIL's images are C memory
struct SoilImageDeleter
{
	void operator()(unsigned char *image) const { SOIL_free_image_data(image); }
};

// hands a texture to the container, which owns it from then on: the slot, or -1 with the texture deleted
int adopt(TextureContainer &container, std::unique_ptr<hcTextureStruct> texture)
{
	const int slot = container.appendElement(*texture);
	if(slot != -1)
		static_cast<void>(texture.release());		// the container deletes it when it is removed
	return slot;
}

}	// namespace

std::vector<uint> getTextureFromGPU(int glID, int &width, int &height){

    if(glID <= 0)
    {
        PRINTERR("texture id " + std::to_string(glID) + ": no texture to read back");
        return {};
    }

    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(glID));

    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
    std::vector<uint> textureData(static_cast<size_t>(width) * static_cast<size_t>(height));

    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, textureData.data());

    glBindTexture(GL_TEXTURE_2D, 0);
    checkOGLError("getTextureFromGPU");
    return textureData;
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcTextureStruct
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcTextureStruct::hcTextureStruct(const hcTextureStruct &other)
{
	// a GL texture of its own with the same texels
	if(init(other.dimension, other.width, other.height, other.depth, other.mipmap, other.scienceData))
		texture_data	= other.texture_data;
	else
		glID = -1;

    pushToGPU();
}

hcTextureStruct::hcTextureStruct(hcTextureStruct &&other) noexcept
{
	swap(*this, other);				// takes the GL texture and the texels; the other is left empty
}

hcTextureStruct::~hcTextureStruct(){

	rmFromGPU();
}

hcTextureStruct &hcTextureStruct::operator=(hcTextureStruct other) noexcept
{
	swap(*this, other);
	return *this;
}

void hcTextureStruct::clear(){

	*this	= hcTextureStruct();	// the texels and the GL texture go with the temporary this is swapped with
}

bool hcTextureStruct::init(uint dim, uint texWidth, uint texHeight, uint texDepth, bool mipmapped, bool science)
{
    clear();

    GLuint id = 0;
    glGenTextures(1, &id);
    checkOGLError("ERROR! hcTextureStruct::init()");
    if(id == 0)
    {
        PRINTERR("GL returned texture id 0: most probably no GL context has been created");
        glID        = -1;
        return false;
    }

	glID 				= static_cast<int>(id);

	dimension			= dim;
	width				= texWidth;
	height				= texHeight;
	depth				= texDepth;
	numTexels			= width * height * depth;

	mipmap				= mipmapped;
	scienceData 		= science;

	texture_data.assign(numTexels, 0);

	return true;
}

int hcTextureStruct::load(const char *filename, bool isFITS, bool convertFITS, bool mipmapped)
{
	if(!doesFileExist(filename))
	{
		PRINTERR("'" + std::string(filename) + "' not found");
		return -1;
	}

	int retval = -1;

	if(!isFITS)
	{
		int imgWidth = 0, imgHeight = 0, channels = 0;
		const std::unique_ptr<unsigned char[], SoilImageDeleter> image(SOIL_load_image(filename, &imgWidth, &imgHeight, &channels, SOIL_LOAD_AUTO));
		if(!image)				// SOIL could not decode it: its sizes are not set either
		{
			PRINTERR("'" + std::string(filename) + "' could not be read as an image: " + SOIL_last_result());
			return -1;
		}

		if(channels != 3 && channels != 4)
		{
			PRINTERR("'" + std::string(filename) + "' has " + std::to_string(channels) + " channels: only 3 and 4 are supported");
			return -1;
		}

		const auto w		= static_cast<uint>(imgWidth);
		const auto h		= static_cast<uint>(imgHeight);
		const auto stride	= static_cast<uint>(channels);
		hcImageRGBA data(w, h);
		for(uint i=0;i<h;++i)					// SOIL's rows run top down, the image's bottom up
			for(uint j=0;j<w;++j)
			{
				const unsigned char *pixel	= &image[static_cast<size_t>(i*w+j) * stride];
				data(j, h - i - 1) 			= char2RGBA8(pixel[0], pixel[1], pixel[2], stride == 4 ? pixel[3] : 255);
			}

		retval = initTexture2D(data, mipmapped);
	}
	else
	{
		const hcImageFITS img(filename);
		retval = initFITSTexture2D(img, convertFITS);
	}

	return retval;
}

int hcTextureStruct::initMonoTexture2D(uint color)
{
    if(!init(2, 1, 1, 1, false, false))
    {
        PRINTERR("the texture could not be created");
        glID	= -1;
        return glID;
    }

    texture_data[0] = color;

    if(!pushToGPU())
    {
        PRINTERR("texture " + std::to_string(glID) + " could not be pushed to the GPU");
        glID	= -1;
    }

    return glID;
}

int hcTextureStruct::initTexture2D(const hcImageRGBA &img, bool mipmapped)
{
	if(!init(2, img.width, img.height, 1, mipmapped, false))
	{
		PRINTERR("the texture could not be created");
		glID	= -1;
		return glID;
	}

	std::copy_n(img.getData(), numTexels, texture_data.begin());	// both row by row: texel (x, y) is pixel (x, y)

    if(!pushToGPU())
	{
		PRINTERR("texture " + std::to_string(glID) + " could not be pushed to the GPU");
		glID	= -1;
	}

    return glID;
}

bool hcTextureStruct::updateTexture2D(const hcImageRGBA &img)
{
	if(glID == -1 || scienceData || img.width != width || img.height != height)
		return false;

	std::copy_n(img.getData(), numTexels, texture_data.begin());

	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(glID));
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
					GL_RGBA, GL_UNSIGNED_BYTE, texture_data.data());
	if(mipmap)
		glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);

	const GLenum error = glGetError();
	if(error)
	{
		PRINTERR("updating texture " + std::to_string(glID) + " failed (GL error " + std::to_string(error) + ")");
		return false;
	}
	return true;
}

bool hcTextureStruct::transformGreyscale2color(uint color)
{
	if(scienceData)
	{
		PRINTERR("a science texture cannot be coloured");
		return false;
	}

	unsigned char r = 0, g = 0, b = 0, a = 0, rm = 0, gm = 0, bm = 0, am = 0;
	RGBA82char(color, rm, gm, bm, am);

	for(uint i=0; i<numTexels; ++i)
	{
		const uint colorIn 	= texture_data[i];
		RGBA82char(colorIn, r, g, b, a);
		const hcFloat fac		= r/255.0;
		const uint colorOut	= char2RGBA8(static_cast<unsigned char>(fac * rm), static_cast<unsigned char>(fac * gm),
									 static_cast<unsigned char>(fac * bm), a);
		texture_data[i]	= colorOut;
	}

	if(!pushToGPU())
	{
		PRINTERR("texture " + std::to_string(glID) + " could not be pushed to the GPU");
		glID	= -1;
		return false;
	}

	return true;
}

int hcTextureStruct::initTextureRange(uint colorLow, uint colorHigh)
{
    hcImageRGBA data(2,1);
    data(0,0) = colorLow;
    data(1,0) = colorHigh;

    return(initTexture2D(data, false));
}

bool hcTextureStruct::sphericalPadding(uint num)
{
	if(texture_data.empty())
	{
		PRINTERR("the texture is empty: nothing to pad");
		return false;
	}

	hcImageRGBA newdata(width, height+2*num);
	hcImageFITS	img(width, height+2*num);

	hcFloat *fColor = new hcFloat();	// TC2, kept as decided: never deleted (refactor/BUGS.md)
	*fColor = 0.0;
	uint color		= char2RGBA8(0,0,0,255);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<num; ++y)
		{
			newdata(x,y)						= color;
			newdata(x,num+height+y)				= color;
			img(x,y)							= *reinterpret_cast<hcFloat*>(&color);
			img(x,num+height+y)					= *reinterpret_cast<hcFloat*>(&color);
		}

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			newdata(x,y+num)	= texture_data[y*width+x];
			img(x,y+num) 		= *reinterpret_cast<hcFloat*>(&texture_data[y*width+x]);
		}

	int retval		= -1;

	if(!scienceData)
		retval = initTexture2D(newdata, mipmap);
	else
		retval = initFITSTexture2D(img, false);

	return retval != -1;
}

bool hcTextureStruct::sphericalPadding(hcFloat thetaMin, hcFloat thetaMax)
{
	const hcFloat d		= (thetaMax - thetaMin) / height;
	const uint n			= static_cast<uint>(std::ceil((PI / d - height) / 2.0)) + 1;

	return sphericalPadding(n);
}

bool hcTextureStruct::setAlpha(unsigned char alpha)
{
	if(texture_data.empty())
	{
		PRINTERR("the texture is empty: no alpha to set");
		return false;
	}

	if(scienceData)
	{
		PRINTERR("a science texture has no alpha");
		return false;
	}

	for(uint i=0; i<numTexels; ++i)
		{
			unsigned char r = 0, g = 0, b = 0, a = 0;
			const uint ind 		= i;
			const uint color_i	= texture_data[ind];
			RGBA82char(color_i, r, g, b, a);
			const uint color_f	= char2RGBA8(r,g,b,a!=0?alpha:a);
			texture_data[ind] = color_f;
		}

	hcImageRGBA img(width, height);
	for(uint x=0;x<width; ++x)
		for(uint y=0;y<height; ++y)
			img(x,y) = texture_data[y*width+x];

	initTexture2D(img, false);

	return true;
}

bool hcTextureStruct::pushToGPU(){

	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(glID));
	GLenum error = glGetError();
	if(error)
	{
		PRINTERR("binding texture " + std::to_string(glID) + " failed (GL error " + std::to_string(error) + ")");
		return false;
	}

	if(scienceData)
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, \
			GL_RED, GL_FLOAT, texture_data.data());				// the texels' bits, read as floats (TC1)
	}
	else
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, \
			GL_RGBA, GL_UNSIGNED_BYTE, texture_data.data());
	}

	if(mipmap)
	{
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);	// trilinear
	}
	else
	{
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	}

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);

	error = glGetError();
	if(error)
	{
		PRINTERR("setting the parameters of texture " + std::to_string(glID) + " failed (GL error " + std::to_string(error) + ")");
		return false;
	}

	return true;
}

bool hcTextureStruct::rmFromGPU(){

	if(glID >= 0)
	{
		const auto id = static_cast<GLuint>(glID);
		glDeleteTextures(1, &id);
        checkOGLError("hcTextureStruct::rmFromGPU");
		glID = -1;
	}
	return true;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcTextureContainer
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

TextureContainer::TextureContainer(uint num) :
		hcSetStorage<hcTextureStruct>(num)
{}

int TextureContainer::getTextureFrom(const TextureContainer &other, uint texID){

    if(!other.isSlotOccupied(texID))
    {
    	PRINTERR("slot " + std::to_string(texID) + " of the other container is empty");
		return -1;
    }

    const hcTextureStruct &oldStruct = other[texID];
    if(oldStruct.glID == -1)

    {
    	PRINTERR("the texture in slot " + std::to_string(texID) + " of the other container is not on the GPU");
    	return -1;
    }
    const int retval = adopt(*this, std::make_unique<hcTextureStruct>(oldStruct));
    if(retval == -1)
        PRINTERR("the copied texture could not be appended to this container");

    return retval;
}

int TextureContainer::addMonoTexture(uint color)
{
    auto newStruct = std::make_unique<hcTextureStruct>();
    newStruct->initMonoTexture2D(color);
    return adopt(*this, std::move(newStruct));
}

int TextureContainer::addTexture2D(const hcImageRGBA &img, bool mipmapped)
{
	auto newStruct = std::make_unique<hcTextureStruct>();
	newStruct->initTexture2D(img, mipmapped);
	return adopt(*this, std::move(newStruct));
}

int TextureContainer::addTexture2D(hcTextureStruct &texture)
{
	return appendElement(texture);
}

int TextureContainer::addTextureRange(uint colorLow, uint colorHigh)
{
	auto newStruct = std::make_unique<hcTextureStruct>();
	newStruct->initTextureRange(colorLow, colorHigh);
	return adopt(*this, std::move(newStruct));
}

int TextureContainer::addTexFromFile(const char *filename, [[maybe_unused]] bool mipmap)	// TC7: not passed on
{
	auto texture = std::make_unique<hcTextureStruct>();
	if(texture->load(filename)==-1)
		return -1;						// not the container's: it was never appended

	return adopt(*this, std::move(texture));
}

int TextureContainer::addFITSTexFromFile(const char *filename)
{
    auto texture = std::make_unique<hcTextureStruct>();
    if(texture->load(filename, true, false, false) == -1)
    	return -1;

    return adopt(*this, std::move(texture));
}

int TextureContainer::addFITSTexFromFileConverted(const char *filename)
{
	auto texture = std::make_unique<hcTextureStruct>();
	if(texture->load(filename, true, false, false) == -1)
		return -1;

	return adopt(*this, std::move(texture));
}


uint TextureContainer::rmTexture(uint n)
{
	if(!isSlotOccupied(n))
        return 0;

	removeElement(*elements[n]);
    return 1;
}

void TextureContainer::loadStdTex(int id)
{
	hcImageRGBA data(1,1);

    switch (id) {
    case HC_SPHERE3D_DRAW:
        data(0,0) = char2RGBA8(0, 0, 255, 255);
        break;
    case HC_CUBE3D_DRAW:
        data(0,0) = char2RGBA8(255, 0, 0, 255);
        break;
    case HC_CUBESIMPLE3D_DRAW:
        data(0,0) = char2RGBA8(255, 50, 0, 255);
        break;
    case HC_CYLINDER3D_DRAW:
        data(0,0) = char2RGBA8(0, 255, 0, 255);
        break;
    case POINT_2D:
        data(0,0) = char2RGBA8(255, 0, 0, 255);
        break;
    case LINESEG_2D:
        data(0,0) = char2RGBA8(255, 255, 0, 255);
        break;
    case HLINESEG_2D:
        data(0,0) = char2RGBA8(200, 255, 100, 255);
        break;
    case CIRCLE_2D:
        data(0,0) = char2RGBA8(0, 155, 0, 255);
        break;
    case HC_CUBE4D_DRAW:
        data(0,0) = char2RGBA8(128, 50, 80, 30);
        break;
    case HC_CUBESIMPLE4D_DRAW:
        data(0,0) = char2RGBA8(50, 99, 80, 30);
        break;
    default:
        data(0,0) = char2RGBA8(255, 0, 0, 255);
        break;
    }

    addTexture2D(data, false);
}
