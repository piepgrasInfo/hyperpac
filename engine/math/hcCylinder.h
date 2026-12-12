#ifndef HCCYLINDER_H
#define HCCYLINDER_H

/*!	\file
 * 	\brief the extent of a cylinder
 */

/*!	\brief a radius and a height: the extent of a cylinder, with no position or axis
 *
 * 	hcDCylinder3D derives from it and scales its unit fragment by it — the radius along x and y, the height
 * 	along z. Nothing is checked: zero and negative extents are stored as given. A value type: rule of zero,
 * 	trivially copyable. hcRectangleFlat is its flat twin.
 */
class hcCylinder{
public:

    hcFloat radius = 1.0;	/*!< \brief the radius of the base	*/
    hcFloat height = 1.0;	/*!< \brief the extent along the axis	*/

    hcCylinder() = default;	/*!< \brief radius and height 1	*/

    /*!	\brief a cylinder of the given extent
     * 	\param	r	the radius
     * 	\param	h	the height
     */
    explicit hcCylinder(hcFloat r, hcFloat h = 1.0);

    /*!	\brief sets both extents
     * 	\param	r	the radius
     * 	\param	h	the height
     */
    void init(hcFloat r, hcFloat h);

    /*!	\brief prints radius and height to stdout	*/
    void dump() const;
};

#endif
