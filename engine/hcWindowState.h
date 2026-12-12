#ifndef HCWINDOWSTATE_H
#define HCWINDOWSTATE_H

/*!	\file
 * 	\brief the window's state that everything drawn reads: its size, its shape, its framebuffer, the pixel scales
 *
 * 	One hcWindowState is current, reached through windowState(): the engine's (hcEngine) while one runs, otherwise one
 * 	holding the program's defaults - the 1024 x 1024 window main() asks for. Code that runs before the engine starts,
 * 	and the tests, which start none, therefore read the same consistent values the program starts with. No GL.
 */

using uint = unsigned int;	/*!< \brief the project's spelling of unsigned int									*/

/*!	\brief the window's size and shape, and the scales between relative screen lengths and pixels
 *
 * 	**Two sizes:** the window's, in screen coordinates (the cursor's), and its framebuffer's, in pixels (the
 * 	viewport's); without HiDPI they are equal. **Two shapes:** \c aspectRatio, width / height as the window was made,
 * 	the shape every projection is built for, and \c viewAspectRatio, the framebuffer's shape now; hcScene3D fits its
 * 	view by their ratio (fittedToWindow()). **The pixel scales** are half the window's size as it was made: a relative
 * 	length of 1 is half the window, as in normalised device coordinates. They do not follow a resize - the overlays'
 * 	textures keep the resolution they were made with.
 *
 * 	A plain value type: the engine sets it (hcEngine::ignite(), hcEngine::resized()), everything else reads it. Not
 * 	thread-safe: GL's thread only.
 */
class hcWindowState{
public:

    int width               = 1024;         /*!< \brief the window's width, screen coordinates					*/
    int height              = 1024;         /*!< \brief its height, screen coordinates							*/
    int framebufferWidth    = 1024;         /*!< \brief the framebuffer's width: the viewport's, pixels			*/
    int framebufferHeight   = 1024;         /*!< \brief its height, pixels										*/
    float aspectRatio       = 1.0f;         /*!< \brief width / height as the window was made: the projections'	*/
    float viewAspectRatio   = 1.0f;         /*!< \brief the framebuffer's width / height now						*/
    float widthPixelScale   = 512.0f;       /*!< \brief pixels per relative width: half the window's width as made	*/
    float heightPixelScale  = 512.0f;       /*!< \brief pixels per relative height: half its height as made		*/

    /*!	\brief a relative width in pixels, truncated
     * 	\param	relWidth	the width, relative: 1 is half the window
     * 	\return	the pixels
     */
    [[nodiscard]] uint pixelWidth(float relWidth) const;

    /*!	\brief a relative height in pixels, truncated
     * 	\param	relHeight	the height, relative: 1 is half the window
     * 	\return	the pixels
     */
    [[nodiscard]] uint pixelHeight(float relHeight) const;

    /*!	\brief a relative length in pixels: the fewer of the width's and the height's
     * 	\param	relLength	the length, relative
     * 	\return	the pixels
     */
    [[nodiscard]] uint pixelLength(float relLength) const;

    /*!	\brief a width in pixels, relative
     * 	\param	pixWidth	the pixels
     * 	\return	the width, relative: 1 is half the window
     */
    [[nodiscard]] float relWidth(uint pixWidth) const;

    /*!	\brief a height in pixels, relative
     * 	\param	pixHeight	the pixels
     * 	\return	the height, relative: 1 is half the window
     */
    [[nodiscard]] float relHeight(uint pixHeight) const;

    /*!	\brief a length in pixels, relative: the smaller of the two fractions, the larger scale's
     * 	\param	pixLength	the pixels
     * 	\return	the length, relative
     */
    [[nodiscard]] float relLength(uint pixLength) const;
};

/*!	\brief the current window state: the running engine's, or the program's defaults
 * 	\return	it, to read - and, for the engine and the tests, to set
 */
[[nodiscard]] hcWindowState &windowState();

/*!	\brief makes a state the current one, or the defaults again
 * 	\param	state	the engine's state, which must outlive its being current; nullptr for the defaults
 */
void makeWindowStateCurrent(hcWindowState *state);

/*!	\brief a pixel position in [-1, 1], as normalised device coordinates
 * 	\param	pixPos		the position, pixels
 * 	\param	maxPixPos	the last position, which maps to 1
 * 	\return	the position, relative
 */
[[nodiscard]] float pixPosToRelPos(uint pixPos, uint maxPixPos);

#endif // HCWINDOWSTATE_H
