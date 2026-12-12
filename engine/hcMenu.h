#ifndef HCMENU_H
#define HCMENU_H

/*!	\file
 * 	\brief the menus: payloads - labels, images, checkboxes - arranged by loose collections and tables, and shown by
 * 		   hcMenu2D as an overlay
 *
 * 	drawfunc's F1 application menu is an hcTable of labels and checkboxes; scene 2's F2 overlay (interpMagField) an
 * 	hcMenuLooseCollection of two scribble images and eight labels. Both are drawn by an hcMenu2D.
 *
 * 	**Coordinates.** "Relative" sizes and positions are in units of half the thing they are relative to, from -1 to 1
 * 	across it: the window for a size (the window state's pixel scale, hcWindowState::pixelWidth()), the parent's image for a position.
 * 	Images, as everywhere in the project, have their first row at the bottom. The unit's plan and report are under
 * 	refactor/units/engine/hcMenu/.
 */

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/overlay.h"

#include "engine/hcImage.h"
#include "engine/fonthandler.h"
#include "engine/hcSet.h"
#include "engine/math/hcVec.h"
#include "engine/hcTools.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>


/*!	\brief how large a payload wants to be: its least and largest width, relative to the window, and its aspect ratio
 *
 * 	A plain value. The heights follow from the widths over the aspect ratio. A largest width of 0 means no limit; an
 * 	aspect ratio that gives no height (0/0, an element that requires no size) gives the height 0.
 */
class hcMenuSizeStruct{
public:

    double aspectRatio = 1.0;               /*!< \brief width / height                                              */
    double maxRelWidth = 1.0;               /*!< \brief largest relative width (0 to 2): 0, no limit                */
    double minRelWidth = 1.0;               /*!< \brief least relative width (0 to 2)                               */

    hcMenuSizeStruct() = default;           /*!< \brief half the window wide, at most and at least, and square         */

    /*!	\brief a size
     * 	\param	minWidth	the least relative width
     * 	\param	maxWidth	the largest; 0, no limit
     * 	\param	ratio		width / height
     */
    hcMenuSizeStruct(double minWidth, double maxWidth, double ratio);

    /*!	\brief the least width
     * 	\return	pixels
     */
    [[nodiscard]] uint getMinPixWidth() const;

    /*!	\brief the least height
     * 	\return	pixels: the least width over the aspect ratio; 0 when that is not a number
     */
    [[nodiscard]] uint getMinPixHeight() const;

    /*!	\brief the largest width
     * 	\return	pixels; the largest uint without a limit
     */
    [[nodiscard]] uint getMaxPixWidth() const;

    /*!	\brief the largest height
     * 	\return	pixels; the largest uint without a limit
     */
    [[nodiscard]] uint getMaxPixHeight() const;
};

/*!	\brief an element of a menu: something drawn into an image of the size its parent gives it, and clicked
 *
 * 	**Drawing.** A parent asks a payload what it requires (reqPixelWidth(), reqPixelHeight(), after
 * 	determineRequiredSize()), then has it draw at the size it has room for: draw() returns the image, \c imgDraw's
 * 	pixels, or nullptr when the payload draws nothing - this base draws nothing, and a label or checkbox asked to
 * 	draw smaller than it requires neither. hasToBeRedrawn() brings the image up to date and says whether it changed.
 *
 * 	**Clicks.** clickHitPayload() finds the payload under a click; hcMenu2D calls its action() when the button is
 * 	released on it.
 *
 * 	**Public data:** its place and size, the two functions a checkbox calls around its action, its image - what the
 * 	parents and the program set and read. Polymorphic, held by pointer in the parents' sets: neither copied nor moved.
 * 	Not synchronised.
 */
class hcMenuPayload{
public:

    Vec2D position;                         /*!< \brief its centre in its parent, relative: a loose collection's
                                                        payloads are placed by it, a table sets its cells'          */
    hcMenuSizeStruct size;                  /*!< \brief the size it requires                                        */
    std::function<void()> externPrepare;    /*!< \brief what hcCheckbox::action() calls before it flips the flag    */
    std::function<void()> externUpdate;     /*!< \brief what hcCheckbox::action() calls after it                    */
    hcImageRGBA imgDraw;                    /*!< \brief what it drew last                                           */

    hcMenuPayload() = default;              /*!< \brief at the parent's centre, half the window wide and square      */
    hcMenuPayload(const hcMenuPayload &other) = delete;         /*!< \brief held by pointer: not copied             */
    hcMenuPayload(hcMenuPayload &&other) = delete;              /*!< \brief held by pointer: not moved              */
    virtual ~hcMenuPayload() = default;                         /*!< \brief its image goes with it                  */

    hcMenuPayload &operator=(const hcMenuPayload &other) = delete;  /*!< \brief held by pointer: not copied         */
    hcMenuPayload &operator=(hcMenuPayload &&other) = delete;       /*!< \brief held by pointer: not moved          */

    virtual void action();                  /*!< \brief what a click on it does: nothing here                       */

    virtual void determineRequiredSize();   /*!< \brief brings \c size up to date with what it holds: nothing here   */

    /*!	\brief brings the image up to date for a size: drawn anew when the size or what it shows changed
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether the image changed; false here
     */
    virtual bool hasToBeRedrawn(uint width, uint height);

    /*!	\brief the payload drawn at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	\c imgDraw's pixels, width by height, valid until the next drawing; nullptr when it draws nothing, as
     * 			here
     */
    virtual uint *draw(uint width, uint height);

    /*!	\brief the payload under a click
     * 	\param	relClickPos					the click, relative to this payload's image
     * 	\param	relPosPayloadHit			set to the click relative to the payload hit
     * 	\param	clickHitVerticalScrollbar	set to whether the click is on a vertical scroll bar
     * 	\param	clickHitHorizontalScrollbar	set to whether the click is on a horizontal one
     * 	\return	the payload hit, here this one; nullptr when none is
     */
    virtual hcMenuPayload *clickHitPayload(const Vec2D &relClickPos, Vec2D &relPosPayloadHit,
                                           bool &clickHitVerticalScrollbar, bool &clickHitHorizontalScrollbar);

    /*!	\brief scrolls vertically: reported here, a payload of its own does not scroll
     * 	\param	pixDelta	the mouse's move, pixels down
     */
    virtual void incrementVerticallScroll(int pixDelta);

    /*!	\brief scrolls horizontally: reported here, a payload of its own does not scroll
     * 	\param	pixDelta	the mouse's move, pixels to the right
     */
    virtual void incrementHorizontalScroll(int pixDelta);

    /*!	\brief whether a size holds what the payload requires
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether both are at least what it requires; false is reported
     */
    [[nodiscard]] bool checkSizes(uint width, uint height) const;

    /*!	\brief the width it requires
     * 	\return	pixels, its size's least
     */
    [[nodiscard]] uint reqPixelWidth() const;

    /*!	\brief the height it requires
     * 	\return	pixels, its size's least
     */
    [[nodiscard]] uint reqPixelHeight() const;

    /*!	\brief a width in its image, relative
     * 	\param	pixels	the width
     * 	\return	as a share of the image's width, times 2; 0, reported, before it is drawn
     */
    [[nodiscard]] float getRelWidth_act(uint pixels) const;

    /*!	\brief a height in its image, relative
     * 	\param	pixels	the height
     * 	\return	as a share of the image's height, times 2; 0, reported, before it is drawn
     */
    [[nodiscard]] float getRelHeight_act(uint pixels) const;

    void clearIMG();                        /*!< \brief empties the image: the next drawing draws it anew            */

    virtual void dump() const;              /*!< \brief prints its place and sizes to stdout                          */
};

/*!	\brief a slider, never written: it requires a size, draws nothing and does nothing
 *
 * 	Parked: nothing uses it. A parent leaves it out, reported, as any payload that draws nothing.
 */
class hcSlider : public hcMenuPayload{
public:

    float pos = 0.0f;                       /*!< \brief where the slider would stand, 0 to 1                         */

    /*!	\brief a slider 0.1 to 0.5 wide, relative to the window, 3.33 times as wide as high
     * 	\param	sliderPos	where it stands
     */
    explicit hcSlider(float sliderPos=0.0f);

    void action() override;                 /*!< \brief nothing                                                     */

    /*!	\brief draws nothing
     * 	\param	width	unused
     * 	\param	height	unused
     * 	\return	nullptr
     */
    uint *draw(uint width, uint height) override;

    void dump() const override;             /*!< \brief prints where it stands, then as the payload                   */
};

/*!	\brief a line of text in its colours
 *
 * 	It requires the text's size in the labels' font (\c font, loaded by initLabelFont()), and draws it at a whole
 * 	multiple of that size which fits, on its background. A text measured before the font is loaded measures 1 x 1.
 * 	A click does nothing.
 */
class hcMenuLabel : public hcMenuPayload{
public:

    static Fonthandler font;                /*!< \brief every label's font: initLabelFont()                         */
    uint bgColor = 0;                       /*!< \brief the background, packed RGBA8                                */
    uint textColor = 0;                     /*!< \brief the text's colour, packed RGBA8                             */

    std::string text;                       /*!< \brief what it shows: setText() changes it                         */

    /*!	\brief an empty label
     * 	\param	background	the background, packed RGBA8: transparent by default
     * 	\param	foreground	the text's colour: white by default
     */
    explicit hcMenuLabel(uint background=char2RGBA8(0, 0, 0, 0),
                         uint foreground=char2RGBA8(255, 255, 255, 255));

    /*!	\brief a label of a text
     * 	\param	labelText	the text
     * 	\param	background	the background, packed RGBA8: transparent by default
     * 	\param	foreground	the text's colour: white by default
     */
    explicit hcMenuLabel(const std::string &labelText, uint background=char2RGBA8(0, 0, 0, 0),
                         uint foreground=char2RGBA8(255, 255, 255, 255));

    void action() override;                 /*!< \brief nothing                                                     */

    /*!	\brief draws the text anew at another size: at the largest whole multiple of the font's size that fits
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether it was drawn anew
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the label at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels; nullptr, reported, when the size is smaller than the text's
     */
    uint *draw(uint width, uint height) override;

    /*!	\brief changes the text: its size measured anew, the image to be drawn anew
     * 	\param	newText	the text
     * 	\return	whether it changed; an unchanged text keeps its image
     */
    bool setText(const std::string &newText);

    void dump() const override;             /*!< \brief prints its place, image size and text to stdout             */

private:

    void assign(const std::string &newText);    // the text, the size it requires, and an empty image to draw anew
};

/*!	\brief loads every label's font: main() does, before the menus are made
 * 	\param	filename	the font file
 * 	\param	size		its size, points
 */
void initLabelFont(const std::string &filename, uint size);

/*!	\brief an image, scaled to the size it is drawn at
 *
 * 	It requires no least size and has no limit, its aspect ratio the image's. Loading another image has it drawn
 * 	anew.
 */
class hcMenuImage : public hcMenuPayload{
public:

    hcImageRGBA original;                   /*!< \brief the image as loaded                                         */
    bool actual = false;                    /*!< \brief whether \c imgDraw shows \c original as it is               */

    hcMenuImage();                          /*!< \brief no image yet, square                                         */

    /*!	\brief scales the image to a size when it or the size changed
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether it was drawn anew
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the image at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels
     */
    uint *draw(uint width, uint height) override;

    /*!	\brief loads the image from a file, its aspect ratio the size's
     * 	\param	filename	any format hcImageRGBA loads
     * 	\return	false, reported, for a file that is not there
     */
    virtual bool loadFromFile(const std::string &filename);

    /*!	\brief an image of one colour
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\param	color	packed RGBA8
     */
    virtual void loadSingleColor(uint width, uint height, uint color);

    void dump() const override;             /*!< \brief prints its place and both images' sizes to stdout           */
};

/*!	\brief an image with marks drawn onto it: scene 2's maps of the source surface and the photosphere
 *
 * 	The scribbles (hcScribble: dots, lines) draw themselves onto \c original, and are owned here. Loading another
 * 	image has them drawn onto it anew; one that changed has the image drawn anew.
 */
class hcMenuScribbleImage : public hcMenuImage{
public:

    hcSetStorage<hcScribble> scribbles;     /*!< \brief the marks, owned                                            */

    hcMenuScribbleImage() = default;        /*!< \brief no image and no marks yet                                    */

    /*!	\brief loads the image from a file, the marks drawn onto it anew
     * 	\param	filename	any format hcImageRGBA loads
     * 	\return	false, reported, for a file that is not there
     */
    bool loadFromFile(const std::string &filename) override;

    /*!	\brief an image of one colour, the marks drawn onto it anew
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\param	color	packed RGBA8
     */
    void loadSingleColor(uint width, uint height, uint color) override;

    /*!	\brief adds a mark
     * 	\param	scribble	made with new and drawing onto \c original: the image owns it from then on
     * 	\return	its slot
     */
    int appendScribble(hcScribble &scribble);

    /*!	\brief takes a mark off, the pixels under it restored, and destroys it
     * 	\param	scribble	the mark
     * 	\return	false, reported, when it is not this image's
     */
    bool removeScribble(hcScribble &scribble);

    /*!	\brief takes a mark off, the pixels under it restored, and hands it back
     * 	\param	scribble	the mark: the caller's again
     * 	\return	false when it is not this image's
     */
    bool extractScribble(hcScribble &scribble);

    /*!	\brief draws the marks that changed, then the image anew when it or the size changed
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether it was drawn anew
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the image with its marks at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels
     */
    uint *draw(uint width, uint height) override;

    void dump() const override;             /*!< \brief prints as the image                                          */
};

/*!	\brief a box showing whether a flag is set, and flipping it on a click
 *
 * 	The flag is someone else's (the application manager's "shown"), and outlives the box. The two images every
 * 	checkbox shows are statics: loaded by initCheckboxImages(), sized by hcTable::determineCommonCheckboxSize(). The
 * 	box is drawn anew when the flag changes, by a click or elsewhere, or the images' size does. It requires 0.01 to
 * 	0.1 relative to the window, square.
 */
class hcCheckbox : public hcMenuPayload{
public:

    static hcImageRGBA imageUnchecked;      /*!< \brief the unchecked image as loaded                               */
    static hcImageRGBA imageChecked;        /*!< \brief the checked image as loaded                                 */
    static hcImageRGBA drawImageUnchecked;  /*!< \brief the unchecked image at the size drawn                       */
    static hcImageRGBA drawImageChecked;    /*!< \brief the checked image at the size drawn                         */

    static uint imageOutputWidthUnchecked;  /*!< \brief the width the unchecked image is drawn at                  */
    static uint imageOutputHeightUnchecked; /*!< \brief its height                                                  */
    static uint imageOutputWidthChecked;    /*!< \brief the width the checked image is drawn at                    */
    static uint imageOutputHeightChecked;   /*!< \brief its height                                                  */
    static bool sizeChange;                 /*!< \brief whether those sizes changed since the images were scaled    */

    bool active = true;                     /*!< \brief whether a click flips the flag                              */
    bool *checked = nullptr;                /*!< \brief the flag shown, not owned: never null                       */
    bool checked_last = false;              /*!< \brief the flag when the box was drawn last                        */

    hcCheckbox() = delete;					/*!< \brief a checkbox needs its flag									*/

    /*!	\brief a box for a flag
     * 	\param	flag		the flag: it must outlive the box
     * 	\param	prepare		called before a click flips it
     * 	\param	update		called after
     * 	\param	isActive	whether a click flips it
     */
    hcCheckbox(bool &flag, const std::function<void()> &prepare, const std::function<void()> &update,
               bool isActive = true);

    void action() override;                 /*!< \brief when active: prepare, the flag flipped, update              */

    static void redrawImages();             /*!< \brief scales the two images to their sizes                        */

    /*!	\brief draws the box anew when the flag, the images' size or its own size changed
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether it was drawn anew
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the box at a size: the image for the flag in the middle, transparent around it
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels; nullptr, reported, when the size is smaller than it requires
     */
    uint *draw(uint width, uint height) override;

    void dump() const override;             /*!< \brief prints the flag and whether it is active, then as the payload */
};

void initCheckboxImages();                  /*!< \brief loads the checkbox images from ../textures/menu/, sized 0   */
void freeCheckboxImages();                  /*!< \brief nothing: the images are statics                             */

/*!	\brief a payload that holds payloads, and scrolls when drawn smaller than they require
 *
 * 	The payloads are owned. **Scrolling:** drawn smaller than required, the entry shows part of its content
 * 	(\c imgReal, all of it) beside scroll bars of \c pixWidthSBVert and \c pixHeightSBHor pixels, at the right and
 * 	the bottom of the drawing; the scroll positions run from 0, the first columns and the top rows shown, to 1.
 * 	hcMenuLooseCollection and hcTable arrange the payloads; only a table scrolls.
 */
class hcMenuEntry : public hcMenuPayload{
public:

    hcSetStorage<hcMenuPayload> payloads;   /*!< \brief what it holds, owned                                         */
    hcMenuPayload *activeCursor = nullptr;  /*!< \brief where keyboard input would go: never set                    */

    bool scrollVert = false;                /*!< \brief whether it has a vertical scroll bar                        */
    bool scrollHorz = false;                /*!< \brief whether it has a horizontal one                             */
    float relPosSBVert = 0.0f;              /*!< \brief the vertical scroll position, 0 (top) to 1                  */
    float relPosSBHor = 0.0f;               /*!< \brief the horizontal one, 0 (left) to 1                           */
    float relPosSBVertLast = 0.0f;          /*!< \brief the vertical scroll position when drawn last                */
    float relPosSBHorLast = 0.0f;           /*!< \brief the horizontal one when drawn last                          */
    uint pixWidthSBVert = 50;               /*!< \brief the vertical scroll bar's width, pixels                     */
    uint pixHeightSBHor = 50;               /*!< \brief the horizontal one's height, pixels                         */
    hcImageRGBA imgSBVert;                  /*!< \brief the vertical scroll bar as drawn                            */
    hcImageRGBA imgSBHor;                   /*!< \brief the horizontal one as drawn                                 */

    hcImageRGBA imgReal;                    /*!< \brief all of the content, without scroll bars                     */

    hcMenuEntry() = default;                /*!< \brief empty, room for one payload, half the window and square      */

    /*!	\brief empty, room for some payloads, requiring no size
     * 	\param	numPayloads	the room
     */
    explicit hcMenuEntry(uint numPayloads);

    /*!	\brief a width in the content, relative
     * 	\param	pixWidth	pixels
     * 	\return	as a share of \c imgReal's width, times 2; 0, reported, before it is drawn
     */
    [[nodiscard]] float getRelWidth_real(uint pixWidth) const;

    /*!	\brief a height in the content, relative
     * 	\param	pixHeight	pixels
     * 	\return	as a share of \c imgReal's height, times 2; 0, reported, before it is drawn
     */
    [[nodiscard]] float getRelHeight_real(uint pixHeight) const;

    /*!	\brief sets \c scrollVert and \c scrollHorz for the drawing's size: a bar where the content does not fit,
     * 		   the other one too when its strip leaves too little room
     */
    void determineScrollability();

    /*!	\brief a height in the drawing, relative
     * 	\param	pixels	pixels
     * 	\return	as getRelHeight_act()
     */
    [[nodiscard]] float getRelHeight_scroll(uint pixels) const;

    /*!	\brief a width in the drawing beside a vertical scroll bar, relative
     * 	\param	pixels	pixels
     * 	\return	as a share of the drawing's width less the bar's, times 2; 0, reported, before it is drawn
     */
    [[nodiscard]] float getRelWidth_scroll(uint pixels) const;

    /*!	\brief moves the vertical scroller with the mouse, as far as the bar lets it
     * 	\param	pixDelta	the mouse's move, pixels down
     */
    void incrementVerticallScroll(int pixDelta) override;

    /*!	\brief moves the horizontal scroller with the mouse, as far as the bar lets it
     * 	\param	pixDelta	the mouse's move, pixels to the right
     */
    void incrementHorizontalScroll(int pixDelta) override;

    void printVerticalScrollbar();          /*!< \brief draws \c imgSBVert: the bar, the scroller at its position   */
    void printHorizontalScrollbar();        /*!< \brief draws \c imgSBHor likewise                                  */

    /*!	\brief the drawing's width left of the vertical scroll bar
     * 	\return	pixels: all of it when it has none
     */
    [[nodiscard]] uint visibleDrawWidth() const;

    /*!	\brief the drawing's height above the horizontal scroll bar
     * 	\return	pixels: all of it when it has none
     */
    [[nodiscard]] uint visibleDrawHeight() const;

    /*!	\brief the content's first column shown, as the horizontal scroll position has it
     * 	\return	pixels from the content's left
     */
    [[nodiscard]] uint scrollStartX() const;

    /*!	\brief the content's lowest row shown, as the vertical scroll position has it
     * 	\return	pixels from the content's bottom
     */
    [[nodiscard]] uint scrollStartY() const;

    /*!	\brief the vertical scroller's length
     * 	\return	pixels: the share of the bar that the content shown is of the content
     */
    [[nodiscard]] uint verticalScrollerLength() const;

    /*!	\brief the horizontal scroller's length
     * 	\return	pixels, likewise
     */
    [[nodiscard]] uint horizontalScrollerLength() const;

    void dump() const override;             /*!< \brief prints its payloads' number and scroll bars, then as the payload */
};

/*!	\brief payloads placed freely: each about its position, as large as its room allows
 *
 * 	A payload's room is the largest box centred on its position inside the collection, up to the payload's largest
 * 	size; a label is drawn \c relLabelHeight high. The collection requires room for every payload's least size about
 * 	its position. A payload on the edge, or without its least size in its room, is left out, reported, as is one that
 * 	draws nothing. A click hits the collection itself: its payloads are not hit-tested. scene 2's F2 overlay.
 */
class hcMenuLooseCollection : public hcMenuEntry{
public:

    double relLabelHeight = 0.07;           /*!< \brief every label's height, relative to the collection's         */

    hcMenuLooseCollection() = default;      /*!< \brief empty, room for one payload                                  */

    /*!	\brief empty, room for some payloads, requiring no size
     * 	\param	numPayloads	the room
     */
    explicit hcMenuLooseCollection(uint numPayloads);

    void action() override;                 /*!< \brief nothing                                                     */

    void determineRequiredSize() override;  /*!< \brief the room every payload's least size needs about its position */

    /*!	\brief draws the payloads that changed into the image, all of them at another size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether anything was drawn
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the collection at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels
     */
    uint *draw(uint width, uint height) override;

    /*!	\brief adds a payload, placed by its position
     * 	\param	payload	made with new: the collection owns it from then on
     * 	\return	its slot
     */
    int appendPayload(hcMenuPayload &payload);

    /*!	\brief takes a payload out and destroys it
     * 	\param	payload	the payload
     * 	\return	its slot; -1 when the collection does not hold it
     */
    int removePayload(hcMenuPayload &payload);

    void dump() const override;             /*!< \brief prints its size and every payload to stdout                 */
};

/*!	\brief payloads in a grid of rows and columns, the first row at the top
 *
 * 	**Cells.** The payload of row i, column j is in slot i * numCols + j of \c payloads. A cell may span columns and
 * 	rows (\c colspan, \c rowspan: 1 by default, n for n, 0 for a cell another spans). Each payload has \c padding
 * 	(relative to the window, as getPixelLength()) on every side.
 *
 * 	**Size.** A column is as wide as its widest cell, a row as high as its highest; the table requires their sums.
 * 	Drawn larger, the room is shared out equally among the columns and among the rows; drawn smaller, it scrolls
 * 	(hcMenuEntry). determinePayloadPositions() places the payloads at their cells' centres, where clicks find them.
 *
 * 	**Public data:** the spans are set after construction, before determineRequiredSize(); the sizes are what it
 * 	computes, read by the tests. drawfunc's F1 application menu.
 */
class hcTable : public hcMenuEntry{
public:

    float padding = 0.0f;                   /*!< \brief around each payload, relative to the window                 */
    uint numRows = 0;                       /*!< \brief the rows                                                    */
    uint numCols = 0;                       /*!< \brief the columns                                                 */
    std::vector<std::vector<uint>> pixWidthCellsReq;    /*!< \brief each cell's required width with its padding, pixels  */
    std::vector<std::vector<uint>> pixHeightCellsReq;   /*!< \brief each cell's required height with its padding        */
    std::vector<uint> pixWidthColsReq;      /*!< \brief each column's required width, pixels                        */
    std::vector<uint> pixHeightRowsReq;     /*!< \brief each row's required height, pixels                          */
    std::vector<uint> pixWidthColsActual;   /*!< \brief each column's width as drawn                                */
    std::vector<uint> pixHeightRowsActual;  /*!< \brief each row's height as drawn                                  */
    std::vector<std::vector<uint>> colspan; /*!< \brief the columns each cell spans: 1, n, or 0 for a spanned one   */
    std::vector<std::vector<uint>> rowspan; /*!< \brief the rows each cell spans, likewise                          */

    uint commonCheckboxSize = 0;            /*!< \brief what determineCommonCheckboxSize() found, pixels            */
    uint background = char2RGBA8(255, 255, 255, 155);  /*!< \brief behind the cells, packed RGBA8: a translucent white	*/

    /*!	\brief an empty table, every cell spanning itself, requiring no size
     * 	\param	tablePadding	around each payload, relative to the window
     * 	\param	rows			the rows
     * 	\param	columns			the columns
     */
    hcTable(float tablePadding, uint rows, uint columns);
    //hcTable(float padding, ApplicationContainer &appCont);

    /*!	\brief the demo table: 10 rows of 9 labels, a label spanning three columns and two rows, an inactive checkbox
     * 		   spanning two rows; drawn, its payloads placed. Parked: nothing uses it
     * 	\param	tester	what the checkbox shows
     */
    explicit hcTable(bool tester);

    void action() override;                 /*!< \brief nothing                                                     */

    /*!	\brief draws the table anew at another size, or when a payload or the scroll position changed
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	whether it was drawn anew
     */
    bool hasToBeRedrawn(uint width, uint height) override;

    /*!	\brief the table at a size
     * 	\param	width	pixels
     * 	\param	height	pixels
     * 	\return	its pixels
     */
    uint *draw(uint width, uint height) override;

    void determineRequiredSize() override;  /*!< \brief the cells', columns' and rows' sizes, and the table's       */
    void determinePayloadPositions();       /*!< \brief each payload at its cell's centre in the content            */

    /*!	\brief what a click hits: a scroll bar, or the payload in the cell under it
     * 	\param	relClickPos					the click, relative to the table's drawing
     * 	\param	relPosPayloadHit			set to the click relative to the payload hit
     * 	\param	clickHitVerticalScrollbar	set to whether it is on the vertical scroll bar
     * 	\param	clickHitHorizontalScrollbar	set to whether it is on the horizontal one
     * 	\return	the table for a scroll bar; the payload hit, given the click relative to its cell, padding included;
     * 			nullptr where no cell is, or before the table is drawn
     */
    hcMenuPayload* clickHitPayload(const Vec2D &relClickPos, Vec2D &relPosPayloadHit,
                                   bool &clickHitVerticalScrollbar, bool &clickHitHorizontalScrollbar) override;

    /*!	\brief sizes every checkbox's images to about the table's smallest row or column, less the padding: the
     * 		   images are shared by all checkboxes, of every table
     */
    void determineCommonCheckboxSize();

    void dump() const override;             /*!< \brief prints its rows, columns and padding, then as the entry      */

private:

    bool demoFlag = false;                  // what the demo table's checkbox shows: hcTable(bool)
};

/*!	\brief a menu: the entry at its root, owned
 *
 * 	Neither copied nor moved: hcMenu2D draws the root into its overlay.
 */
class hcMenu{
public:

    std::unique_ptr<hcMenuEntry> root;      /*!< \brief the menu's root entry, owned                                 */
    hcMenuEntry *activeCursor = nullptr;    /*!< \brief where keyboard input would go: the root, unused             */

    /*!	\brief a menu of a root
     * 	\param	menuRoot	the root; none by default
     */
    explicit hcMenu(std::unique_ptr<hcMenuEntry> menuRoot=nullptr);
    hcMenu(const hcMenu &other) = delete;   /*!< \brief not copied: one menu owns its root                           */
    hcMenu(hcMenu &&other) = delete;        /*!< \brief not moved: hcMenu2D's overlay shows it                       */
    virtual ~hcMenu() = default;            /*!< \brief the root goes with it                                        */

    hcMenu &operator=(const hcMenu &other) = delete;    /*!< \brief not assigned: one menu owns its root             */
    hcMenu &operator=(hcMenu &&other) = delete;         /*!< \brief not assigned by a move either                    */
};

/*!	\brief a menu shown as an overlay: its root drawn into a canvas in a frame, in the middle of the window, and
 * 		   clicked with the mouse
 *
 * 	**Size.** As large as asked, at least what the root requires: asked smaller, it takes the root's size, reported;
 * 	asked 0, too. **Drawing.** draw() paints the canvas only when the root has changed (the star system draws its
 * 	overlay every frame), then draws the overlay. **Clicks.** userInput(), every frame: a press and a release on the
 * 	same payload call its action(); dragging a table's scroll bar scrolls it; a hidden menu takes no clicks. Each menu
 * 	has its click of its own. \c relPosition places the menu for clicks only: the frame and the canvas are made in
 * 	the middle. Neither copied nor moved.
 */
class hcMenu2D : public Overlay, public hcMenu{
public:

    uint pixWidthReq = 0;                   /*!< \brief unused: 0                                                    */
    uint pixHeightReq = 0;                  /*!< \brief unused: 0                                                    */
    uint pixWidthActual = 0;                /*!< \brief the menu's width, pixels                                    */
    uint pixHeightActual = 0;               /*!< \brief the menu's height, pixels                                   */
    Vec2D relPosition;                      /*!< \brief the menu's centre in the window, relative, for clicks: (0, 0) */
    Fonthandler font;                       /*!< \brief the font given, loaded and never drawn with                 */
    GLFWwindow *window = nullptr;           /*!< \brief the window the mouse is in, not owned                       */

    uint frameID = 0;                       /*!< \brief the frame's slot in the overlay                             */
    uint canvasID = 0;                      /*!< \brief the canvas's slot, the root drawn into it                   */

    hcMenu2D() = delete;                    /*!< \brief a menu needs its root                                       */

    /*!	\brief a menu of a root in the middle of the window, its root drawn and painted
     * 	\param	menuRoot	the root
     * 	\param	menuFont	a font, loaded again: unused
     * 	\param	menuWindow	the window, for the mouse
     * 	\param	relWidth	the width asked, relative to the window; 0, the root's
     * 	\param	relHeight	the height asked; 0, the root's
     */
    hcMenu2D(std::unique_ptr<hcMenuEntry> menuRoot, const Fonthandler &menuFont, GLFWwindow *menuWindow,
             double relWidth=0.0, double relHeight=0.0);

    void draw();                            /*!< \brief paints the canvas when the root changed, then draws the overlay */

    /*!	\brief disabled: a menu is drawn with draw()
     * 	\param	programID	unused: it throws std::runtime_error
     */
    void draw(GLuint programID) override;

    /*!	\brief where the mouse is
     * 	\param	relPosMouse	set to the mouse relative to the menu: -1 to 1 across it
     */
    void getRelPosMouse(Vec2D &relPosMouse) const;

    /*!	\brief where the mouse is
     * 	\param	absPosMouse	set to the mouse in the window's pixels, from the top left
     */
    void getAbsPosMouse(Vec2D &absPosMouse) const;

    void userInput();                       /*!< \brief the mouse for this frame, as the class describes            */

private:

    // the click in progress, this menu's own: pressed, where, on what, on which scroll bar
    bool mouseLeftHold                  = false;
    Vec2D absPosMouseClick;
    Vec2D relPosPayloadHit;
    hcMenuPayload *clickedPayload       = nullptr;
    bool clickHitVerticalScrollbar      = false;
    bool clickHitHorizontalScrollbar    = false;
};

#endif // HCMENU_H
