#ifndef OVERLAY_H
#define OVERLAY_H

/*!	\file
 * 	\brief the overlay: a 2D scene in front of the view, of frames, canvases and text screens
 *
 * 	hcMenu2D (engine/hcMenu.h) derives from it: scene 2's menu. PFSS_visualization and VisMagfield (src/) show
 * 	animation and text screens. The unit's plan and report are under refactor/units/engine/overlay/.
 */

#include "engine/math/hcVec.h"
#include "engine/hcScene2D.h"
#include "engine/hcDObject2D.h"
#include "engine/fonthandler.h"
#include "engine/hcImage.h"
#include "engine/hcSet.h"

#include <memory>
#include <string>

/*!	\brief a 2D scene drawn in front of the view, owning what it shows: frames, canvases, text and animation screens
 *
 * 	**The objects.** Each create… makes one object of one fragment, drawn without depth test so that it lies over
 * 	the 3D scene, about its position. Positions and sizes are relative: the window is 2 across and 2 high, the
 * 	origin at its centre (the window state's pixel scale). The overlay owns the objects; its scene holds them by address,
 * 	and a create… returns the scene's slot, by which objectAt() finds the object. init() empties the overlay.
 *
 * 	**The textures.** A canvas shows one image, painted by paintCanvas(). A text screen shows one text, an animation
 * 	screen one per frame: each shows the texture its fragment's \c texturePointer names, the first at first. Texts
 * 	are white on transparent, in the project's font (\c ../data/Roboto-Regular.ttf, relative to bin/), on an image
 * 	the size of the screen in pixels.
 *
 * 	**Drawing.** draw() draws with \c gl_programID, the program main() sets, while \c visible. hcMenu2D derives
 * 	from it: scene 2's menu, a frame and a canvas. The public data is what the program sets, the program and
 * 	\c visible, and an unused font. Neither copied nor moved: the scene holds its objects by address. GL calls: the
 * 	thread of the GL context only.
 */
class Overlay : public hcScene2D{
public:

    inline static GLuint gl_programID = 0;	/*!< \brief what every overlay draws with: main() sets TextureShader	*/
    bool visible = true;					/*!< \brief whether draw() draws; F2 toggles the frame rate's and scene 2's	*/

    Fonthandler font;						/*!< \brief unused: hcMenu2D declares a font of its own				*/

    Overlay() = default;					/*!< \brief an empty overlay, visible									*/
    Overlay(const Overlay &other) = delete;	/*!< \brief one overlay, its scene holding its objects by address		*/
    Overlay(Overlay &&other) = delete;		/*!< \brief one overlay, its scene holding its objects by address		*/

    ~Overlay() override = default;			/*!< \brief the objects go with it										*/

    Overlay &operator=(const Overlay &other) = delete;	/*!< \brief one overlay, its objects held by address	*/
    Overlay &operator=(Overlay &&other) = delete;		/*!< \brief one overlay, its objects held by address	*/

    void init();	/*!< \brief empties the overlay: the scene forgets the objects, and they are destroyed			*/

    /*!	\brief a screen for one text, empty
     * 	\param	pos		its centre
     * 	\param	width	its width
     * 	\param	height	its height
     * 	\return	its slot; -1, reported, if the scene took no more
     */
    int createTextScreen(const Vec2D &pos, float width, float height);

    /*!	\brief a screen for an animation's texts, one per frame, empty
     * 	\param	pos			its centre
     * 	\param	width		its width
     * 	\param	height		its height
     * 	\param	numFrames	the texture slots it starts with; more are made as texts are added
     * 	\return	its slot; -1, reported, if the scene took no more
     */
    int createAnimationScreen(const Vec2D &pos, float width, float height, uint numFrames);

    /*!	\brief adds a frame's text to an animation screen, at 20 points; a text too large is reported and drawn clipped
     * 	\param	screenID	the screen's slot; std::out_of_range if it holds nothing
     * 	\param	relWidth	the image's width: the screen's
     * 	\param	relHeight	the image's height: the screen's
     * 	\param	text		the text
     * 	\return	its texture slot; -1 if the texture could not be made
     */
    int addTextToAnimationScreen(uint screenID, float relWidth, float relHeight, const std::string &text);

    /*!	\brief adds a text to a screen's textures, at 14 points: the screen shows its first
     * 	\param	text			the text
     * 	\param	relHeight		the image's height: the screen's
     * 	\param	relWidth		the image's width: the screen's
     * 	\param	overlayItemID	the screen's slot; std::out_of_range if it holds nothing
     * 	\return	1; 0, reported and nothing added, for a text higher or wider than the image
     */
    int addTextTexture(const std::string &text, float relHeight, float relWidth, uint overlayItemID);

    /*!	\brief a canvas: a rectangle to paint images on, empty
     * 	\param	pos			its centre
     * 	\param	relWidth	its width
     * 	\param	relHeight	its height
     * 	\return	its slot; -1, reported, if the scene took no more
     */
    int createCanvas(const Vec2D &pos, float relWidth, float relHeight);

    /*!	\brief shows an image on a canvas, stretched to it; one of the same size updates the texture in place
     * 	\param	canvasID	the canvas's slot
     * 	\param	image		the image, uploaded
     * 	\return	1; -1, reported, if the slot holds nothing
     */
    int paintCanvas(uint canvasID, const hcImageRGBA &image);

    /*!	\brief a frame: a rectangle's border, 0.01 of its size, in dark red
     * 	\param	pos		its centre
     * 	\param	width	its width
     * 	\param	height	its height
     * 	\return	its slot; -1, reported, if the scene took no more
     */
    int createFrame(const Vec2D &pos, float width, float height);

    /*!	\brief draws the overlay with \c gl_programID, if it is visible
     * 	\param	programID	unused: every overlay draws with \c gl_programID
     */
    void draw(GLuint programID = 0) override;

private:

    static constexpr uint initialSlots = 128;		// the objects' set grows beyond them

    hcSetStorage<hcDObject2D> objects{initialSlots};	// what the overlay shows, owned

    // hands an object made by inFront() to the set and the scene, placed at a position; returns the scene's slot
    int appendInFront(std::unique_ptr<hcDObject2D> object, const Vec2D &pos);
};

#endif // OVERLAY_H
