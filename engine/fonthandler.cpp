#include "engine/fonthandler.h"
#include "engine/hcTools.h"

#include <string>

using namespace std;

namespace {

// the glyphs' transformation: none (what cos and sin of an angle of 0 gave, in 16.16 fixed point)
FT_Matrix noTransform()
{
    return FT_Matrix{0x10000L, 0, 0, 0x10000L};
}

// the pen's position within its pixel, in 1/64 pixel: what a glyph is rendered at. The whole pixels are added when it
// is drawn - handed to FreeType, they overflowed its rasterizer some 500 pixels into a line (FreeType 2.14: error 98,
// Raster_Overflow), and the glyph was neither measured nor drawn
FT_Vector fractionOf(const FT_Vector &pen)
{
    return FT_Vector{pen.x & 63, pen.y & 63};
}

}	// namespace

Fonthandler::Fonthandler(const char *fontFile, uint charSize)
{
    init(fontFile, charSize);
}

Fonthandler::Fonthandler(const Fonthandler &font) :
    size(font.size)
{
    if(font.face)						// a face of its own, from the same file: two cannot share one. An
        init(font.filename, font.size);	// unloaded font's copy is unloaded: there is no file to load
}

Fonthandler &Fonthandler::operator=(Fonthandler other) noexcept
{
    swap(*this, other);
    return *this;
}

void Fonthandler::init(const string &fontFile, uint charSize)
{
    FT_Error error = 0;
    clear();

    size 		= charSize;
    filename	= fontFile;

    FT_Library newLibrary = nullptr;
    error = FT_Init_FreeType(&newLibrary);
    if(!error)
    {
        library.reset(newLibrary);
        FT_Face newFace = nullptr;
        error = FT_New_Face(library.get(), fontFile.data(), 0, &newFace);
        if(!error)
            face.reset(newFace);
    }
    if(!error)
        error = FT_Set_Char_Size(face.get(), charSize*64, 0, 100, 0);

    if(error)							// unloaded: every text measures as the empty one, nothing is drawn
    {
        PRINTERR("the font '" + fontFile + "' could not be loaded (FreeType error " + to_string(error) + ")");
        clear();
        filename.clear();
        return;
    }
}

void Fonthandler::clear(){

    face.reset();						// the face first: it belongs to the library
    library.reset();
}

void Fonthandler::drawBitmap(FT_Bitmap* bitmap, \
                             FT_Int xStart,   FT_Int yStart, uint color, \
                             FT_Int imgWidth, FT_Int imgHeight, hcImageRGBA &img)
{
  FT_Int  i = 0, j = 0, p = 0, q = 0;
  const FT_Int  x_max = xStart + static_cast<FT_Int>(bitmap->width);
  const FT_Int  y_max = yStart + static_cast<FT_Int>(bitmap->rows);
  bool outside = false;					// reported once per glyph: the pixels outside are skipped

  for ( i = xStart, p = 0; i < x_max; i++, p++ )
    for ( j = yStart, q = 0; j < y_max; j++, q++ )
      if ( i < 0 || j < 0  || i >= imgWidth || j >= imgHeight )
        outside = true;
      else
        if(bitmap->buffer[static_cast<unsigned>(q) * bitmap->width + static_cast<unsigned>(p)])
        	img(static_cast<uint>(i), static_cast<uint>(imgHeight-j-1))	= color;

  if(outside)
      PRINTERR("a glyph at (" + to_string(xStart) + ", " + to_string(yStart) + "), " + to_string(bitmap->width) + " x "
               + to_string(bitmap->rows) + ", reaches outside the " + to_string(imgWidth) + " x " + to_string(imgHeight)
               + " image: the pixels outside are skipped");
}

void Fonthandler::setCharSize(uint charSize)
{
    size = charSize;
    if(!face)
        return;
    FT_Error error = 0;
    error = FT_Set_Char_Size(face.get(), charSize * 64, 0, 100, 0);
    if(error)
        PRINTERR("the character size " + to_string(charSize) + " could not be set (FreeType error " + to_string(error) + ")");
}

void Fonthandler::getImgDim(const string &text, uint startPosX, uint startPosY, uint &width, uint &height) const
{
    FT_Error error = 0;
    uint i=0;
    FT_Matrix matrix = noTransform();
    FT_Vector pen{};

    pen.x = startPosX * 64;
    pen.y = startPosY * 64;
    uint yMax = 0;

    if(!face)							// unloaded: the empty text's size
    {
        width  = startPosX + 1;
        height = 1;
        return;
    }

    while(text[i] != '\0')
    {
        FT_Vector subpixel = fractionOf(pen);
        FT_Set_Transform(face.get(), &matrix, &subpixel);
        error = FT_Load_Char(face.get(), static_cast<FT_ULong>(text[i]), FT_LOAD_RENDER);	// as a char converts

        if(error)
        {
            PRINTERR("the character '" + string(1, text[i]) + "' could not be loaded (FreeType error " + to_string(error) + ")");
            ++i;										// the glyph slot holds no glyph of it: nothing to measure
            continue;
        }

        const auto top = (pen.y >> 6) + face->glyph->bitmap.rows - ((face->bbox.yMin)>>6);		// the pen in 1/64 pixel
        if(top > yMax)
            yMax = static_cast<uint>(top);

        pen.x += face->glyph->advance.x;
        pen.y += face->glyph->advance.y;
        ++i;
    }

    width  = static_cast<uint>((pen.x >> 6)+1); // TODO: +1 might be wrong, but printing an f would otherwise throw an error
    height = yMax+1;

}

void Fonthandler::printTextToImage(const string &text, uint color, uint startPosX, uint startPosY, \
                                   uint width, uint height, hcImageRGBA &img) const
{
    FT_Error error = 0;
    uint i = 0;
    FT_Matrix matrix = noTransform();
    FT_Vector pen{};

    pen.x 		= startPosX * 64;
    pen.y 		= startPosY * 64;

    if(!face)							// unloaded: nothing to draw
        return;

    i=0;
    while(text[i] != '\0')
    {
        FT_Vector subpixel = fractionOf(pen);
        FT_Set_Transform(face.get(), &matrix, &subpixel);
        error = FT_Load_Char(face.get(), static_cast<FT_ULong>(text.data()[i]), FT_LOAD_RENDER);

        if(error)
        {
            PRINTERR("the character '" + string(1, text[i]) + "' could not be loaded (FreeType error " + to_string(error) + ")");
            ++i;										// the glyph slot holds no glyph of it: nothing to draw
            continue;
        }

        // the glyph was rendered at the pen's fraction of a pixel: its whole pixels are added here
        const auto penX = static_cast<FT_Int>(pen.x >> 6);
        const auto penY = static_cast<FT_Int>(pen.y >> 6);
        drawBitmap(&face->glyph->bitmap, penX + face->glyph->bitmap_left,
                   static_cast<FT_Int>(static_cast<FT_Int>(height) - (penY + face->glyph->bitmap_top) + ((face->bbox.yMin)>>6)),
                   color, static_cast<FT_Int>(width), static_cast<FT_Int>(height), img);

        pen.x += face->glyph->advance.x;
        pen.y += face->glyph->advance.y;
        ++i;
    }
}


