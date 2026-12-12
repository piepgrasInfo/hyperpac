#ifndef FONTHANDLER_H
#define FONTHANDLER_H

#include "engine/hcImage.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <memory>
#include <string>
#include <utility>

/*!	\file
 * 	\brief a FreeType font for the menus', labels' and overlays' texts: measuring a text, printing it into an
 * 		   RGBA image
 */

/*!	\brief one font file at one size, loaded with FreeType
 *
 * 	The size is in points at 100 dpi (FT_Set_Char_Size). Texts are measured with getImgDim() and printed with
 * 	printTextToImage() into an hcImageRGBA of that size, whose first row is at the bottom. A font that could not
 * 	be loaded, or none was, is unloaded: it measures every text as the empty one and draws nothing.
 *
 * 	The object owns its FreeType library and face. A copy loads a face of its own from the same file — two
 * 	cannot share one — or is unloaded like its source; a move takes the face. Not thread-safe.
 */
class Fonthandler{
public:

    uint size = 0;						/*!< \brief the character size, in points at 100 dpi					*/
    std::string filename;				/*!< \brief the font's file; empty when none could be loaded			*/

    Fonthandler() = default;			/*!< \brief an unloaded font									*/

    /*!	\brief loads a font, as init()
     * 	\param	fontFile	the font file (TrueType, OpenType …)
     * 	\param	charSize	the character size in points at 100 dpi
     */
    Fonthandler(const char *fontFile, uint charSize);

    /*!	\brief loads the same file at the same size, or stays unloaded like the source
     * 	\param	font	the font copied
     */
    Fonthandler(const Fonthandler &font);

    /*!	\brief takes the other's face
     * 	\param	font	left unloaded
     */
    Fonthandler(Fonthandler &&font) noexcept = default;

    ~Fonthandler() = default;			/*!< \brief releases the face and the library					*/

    /*!	\brief becomes a copy (loading the file again) or takes the other's face: copy-and-swap
     * 	\param	other	the font to become
     * 	\return	this font
     */
    Fonthandler &operator=(Fonthandler other) noexcept;

    /*!	\brief exchanges two fonts
     * 	\param	a	one font
     * 	\param	b	the other
     */
    friend void swap(Fonthandler &a, Fonthandler &b) noexcept
    {
        using std::swap;
        swap(a.size, b.size);
        swap(a.filename, b.filename);
        swap(a.library, b.library);
        swap(a.face, b.face);
    }

    /*!	\brief loads a font file at a size, releasing the one loaded before
     * 	\param	fontFile	the font file
     * 	\param	charSize	the character size in points at 100 dpi
     *
     * 	When FreeType cannot load it — a missing file, not a font — the reason is reported through PRINTERR and
     * 	the font stays unloaded, its filename empty.
     */
    void init(const std::string &fontFile, uint charSize);

    void clear();						/*!< \brief releases the face and the library: unloaded; size and filename stay	*/

    /*!	\brief sets the character size; an unloaded font only records it
     * 	\param	charSize	in points at 100 dpi
     */
    void setCharSize(uint charSize);

    /*!	\brief the image a text needs
     * 	\param	text		the text, one byte per character
     * 	\param	startPosX	the pen's start column, in pixels
     * 	\param	startPosY	the pen's start row, in pixels
     * 	\param	width		receives startPosX + the text's advance + 1 (a glyph like f reaches past its advance)
     * 	\param	height		receives startPosY + the tallest glyph + the face's descent + 1
     *
     * 	The empty text, and any text of an unloaded font, measures startPosX + 1 by 1.
     */
    void getImgDim(const std::string &text, uint startPosX, uint startPosY, uint &width, uint &height) const;

    /*!	\brief prints a text into an image: every pixel a glyph covers at all is set to the colour
     * 	\param	text		the text, one byte per character
     * 	\param	color		the colour, packed RGBA8
     * 	\param	startPosX	the pen's start column, in pixels
     * 	\param	startPosY	the pen's start row, in pixels
     * 	\param	width		the image's width — getImgDim()'s for the text
     * 	\param	height		its height
     * 	\param	img			the image, width × height, its first row at the bottom; pixels outside are skipped
     * 						and reported
     *
     * 	An unloaded font draws nothing.
     */
    void printTextToImage(const std::string &text, uint color, uint startPosX, uint startPosY, \
                          uint width, uint height, hcImageRGBA &img) const;

private:

    /*!	\brief releases a FreeType library: the library handle's deleter */
    struct LibraryDeleter
    {
        void operator()(FT_Library library) const { FT_Done_FreeType(library); }	/*!< \brief FT_Done_FreeType	*/
    };

    /*!	\brief releases a FreeType face: the face handle's deleter */
    struct FaceDeleter
    {
        void operator()(FT_Face face) const { FT_Done_Face(face); }			/*!< \brief FT_Done_Face		*/
    };

    std::unique_ptr<FT_LibraryRec_, LibraryDeleter> library;	/*!< \brief FreeType; declared first: the face goes before it	*/
    std::unique_ptr<FT_FaceRec_, FaceDeleter> face;			/*!< \brief the loaded font, or null: unloaded				*/

    /*!	\brief sets the image's pixels a glyph's bitmap covers, reporting (once) a glyph that reaches outside
     * 	\param	bitmap		the glyph, rows top down
     * 	\param	xStart		its left column in the image
     * 	\param	yStart		its top row, counted from the image's top
     * 	\param	color		the colour, packed RGBA8
     * 	\param	imgWidth	the image's width
     * 	\param	imgHeight	its height
     * 	\param	img			the image, its first row at the bottom
     */
    static void drawBitmap(FT_Bitmap* bitmap, FT_Int xStart, FT_Int yStart, \
                    uint color, FT_Int imgWidth, FT_Int imgHeight, hcImageRGBA &img);
};

#endif // FONTHANDLER_H
