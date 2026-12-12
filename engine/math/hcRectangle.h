#ifndef HCRECTANGLE_H
#define HCRECTANGLE_H

/*!	\file
 * 	\brief the extent of a flat rectangle
 */

/*!	\brief a width and a height: the extent of a flat rectangle, with no position
 *
 * 	hcDRectangle2D and hcDFrame2D derive from it and scale their unit fragment by it, along x and y. Nothing is
 * 	checked: zero and negative extents are stored as given. A value type: rule of zero, trivially copyable.
 */
class hcRectangleFlat{
public:

    float width		= 1.0f;		/*!< \brief the extent along x	*/
    float height	= 1.0f;		/*!< \brief the extent along y	*/

    hcRectangleFlat() = default;	/*!< \brief the unit square		*/

    /*!	\brief a rectangle of the given extent
     * 	\param	w	the width
     * 	\param	h	the height
     */
    explicit hcRectangleFlat(float w, float h = 1.0f);

    /*!	\brief sets both extents
     * 	\param	w	the width
     * 	\param	h	the height
     */
    void init(float w, float h);

    /*!	\brief prints width and height to stdout	*/
    void dump() const;
};

#endif
