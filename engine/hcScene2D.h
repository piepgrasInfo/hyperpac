#ifndef HCSCENE2D_T_H
#define HCSCENE2D_T_H

#include "engine/hcDObject2D.h"
#include "engine/hcSceneND.h"
#include <GL/glew.h>
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief the 2D scene: the overlays, the menus and scene 0
 */

/*!	\brief a 2D scene: 2D objects drawn with the 2D shader
 *
 * 	hcSceneND for hcDObject2D, inherited privately: the objects are held by address, each with its instances. draw()
 * 	draws every visible fragment of every visible object at each occupied instance, through the program's
 * 	"transformation" — <tt>instance * TFmodel * TFfrag</tt>, the fragment's own transformation first, the object's
 * 	model after it, as bakeTF() — coloured by its texture when its draw options ask for one. Overlay derives from it.
 * 	Not copyable.
 */
class hcScene2D : hcSceneND<2, 5>{
public:

    hcScene2D();                        /*!< \brief an empty scene: 256 object slots							*/

    hcScene2D(const hcScene2D &other) 				= delete;
    hcScene2D &operator=(const hcScene2D &other)	= delete;

    /*!	\brief the object in a slot
     * 	\param	num	the slot
     * 	\return	the object; appendObject() takes 2D objects only
     */
    hcDObject2D &operator[](uint num) const;

    using hcSceneND<2, 5>::init;

    /*!	\brief adds an object, drawn at a world transformation
     * 	\param	object	the object; held by address, not owned
     * 	\param	worldTF	where it is drawn; the identity by default
     * 	\return	its slot; -1 (reported) when the set refused it
     */
    int appendObject(hcDObject2D &object, const MatrixNxN<3, float> &worldTF = identity());

    /*!	\brief which object and instance a point lies on: the topmost — drawn last — whose visible triangles hold it,
     * 		   placed as draw() places them; lines and points have no area and are never hit
     * 	\param	pos			the point, in the coordinates the scene draws in
     * 	\param	objectHit	the object hit; nullptr when none is
     * 	\param	hitSlot		its slot, when one is hit
     * 	\param	hitInstance	its instance, when one is hit
     * 	\return	whether an object is hit
     */
    bool objectClicked(const Vec2D &pos, hcDObject2D *&objectHit, uint &hitSlot, uint &hitInstance);

    /*!	\brief whether a slot holds an object
     * 	\param	num	the slot
     * 	\return	whether it is occupied
     */
    bool isOccupied(uint num) const;

    /*!	\brief the highest occupied slot
     * 	\return	the base's \c lastOccSlot
     */
    uint lastOccSlot() const;

    /*!	\brief the object in a slot, as operator[]
     * 	\param	num	the slot
     * 	\return	the object
     */
    hcDObject2D &objectAt(uint num) const;

    /*!	\brief draws the scene (class doc); the program must have the 2D shader's uniforms
     * 	\param	programID	the program
     */
    void draw(GLuint programID) override;

    void dump() const override;         /*!< \brief prints its name, then as hcSceneND::dump()						*/

private:

    static MatrixNxN<3, float> identity()
    {
        MatrixNxN<3, float> tf;
        tf.loadIdentity();
        return tf;
    }

    void prepareDraw() override;        // brings each object not up to date (\c actual) up to date
};

#endif // HCSCENE2D_T_H
