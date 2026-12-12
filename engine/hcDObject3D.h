#ifndef HCDOBJECT3D_H
#define HCDOBJECT3D_H

#include "engine/physicsWrapper.h"
#include "engine/skeleton.h"
#include "engine/hcDObjectND.h"
#include "engine/hcDFragment3D.h"
#include "engine/hcSet.h"
#include "engine/math/hcMatrix.h"

#include <memory>
#include <utility>
#include <vector>

/*!	\file
 * 	\brief the 3D object, and the compound objects the star system is made of
 *
 * 	An hcDObject3D is hcDObjectND<3, 9> — fragments, the textures that colour them, a model transformation, a place
 * 	in a scene — with what 3D adds: a mesh loaded from a file with assimp and exported as OBJ, a skeleton and
 * 	animations for a loaded model, physical properties. The loading, the export, the skeleton and the physics are
 * 	parked: only apps that are commented out use them (refactor/NOTES.md); they are kept working and tested.
 *
 * 	An hcDCompoundObject3D is an object made of objects, its parts: every planet, spacecraft and field view. A part
 * 	(hcDCompoundFragment3D) owns its object and lends its fragments to the compound, which draws them as its own.
 */

/*!	\brief a drawable 3D object: 3D fragments, their textures, a 4 x 4 model transformation
 *
 * 	**Made** empty with hcDObjectND's default number of fragment and texture slots (the base's default has none),
 * 	or from one fragment, which it takes over (from \c new). hcScene3D draws each fragment transformed by the
 * 	instance's transformation, the fragment's \c TFfrag and \c TFmodel, and asks \c skeleton whether it is animated.
 *
 * 	**Loaded** (loadMesh(), initFromScene()): a fragment a mesh — positions, normals, texture coordinates, colour
 * 	(200, 255, 200), a line strip when its last face is no triangle — coloured by a texture a material: the
 * 	material's diffuse map, looked for next to the model, or grey (155, 155, 155, 155); the node tree, a skeleton
 * 	sized to the meshes' bones and vertices (the bones themselves are not attached) and the animations, which the
 * 	object owns. \c globalInverseTransformation is the inverse of the model's root transformation.
 *
 * 	**Copies** copy the fragments (as hcDObjectND does: each as a base fragment), the textures, the transformations
 * 	and \c globalInverseTransformation — not the node tree, the skeleton, the animations or \c physObj, which point
 * 	into their own object: a copy is not animated. No moves while hcDObjectND has none.
 *
 * 	The public data are the scene's, the physics wrapper's and the derived objects' to read and write.
 */
class hcDObject3D : public hcDObjectND<3, 9>{
public:

    PhysicalObject physObj;             /*!< \brief mass, restitution, friction … for the physics wrapper (bulletWorld's) */
	MatrixNxN<4, float> globalInverseTransformation;
                                        /*!< \brief a loaded model's root transformation, inverted						*/

    hcTransformationNode rootNode;      /*!< \brief a loaded model's node tree, which its animations move					*/
    hcSkeletalAnimator skeleton;        /*!< \brief the skeleton hcScene3D animates it by; active once a model is loaded	*/
    uint numBones = 0;                  /*!< \brief not used: the skeleton counts its bones								*/
    hcSetStorage<hcBone> boneStorage;   /*!< \brief not used: the skeleton holds its bones								*/
    uint numAnimations = 0;             /*!< \brief the number of animations, as \c animations.size()					*/
    std::vector<std::unique_ptr<hcAnimation> > animations;     /*!< \brief a loaded model's animations, its own	*/

    hcDObject3D();                      /*!< \brief an empty object with the default number of slots					*/

    /*!	\brief a copy: fragments and textures of its own, the transformations; not the skeleton data (class doc)
     * 	\param	other	the object copied
     */
    hcDObject3D(const hcDObject3D &other);

    /*!	\brief an object of one fragment, which it takes over, coloured by a texture made of the fragment's colour
     * 	\param	fragment	a fragment from \c new
     */
    explicit hcDObject3D(hcDFragmentND<3, 9> &fragment);

    /*!	\brief becomes a copy of another object, as the copy constructor
     * 	\param	other	the object copied
     * 	\return	this object
     */
    hcDObject3D &operator=(const hcDObject3D &other);

    /*!	\brief loads a model with assimp: the root's inverse transformation, then initFromScene()
     * 	\param	filename			the model's file
     * 	\param	forceTriangulate	whether assimp splits polygons into triangles
     * 	\return	false (reported) when assimp cannot read the file
     */
    bool loadMesh(const char *filename, bool forceTriangulate = false);

    /*!	\brief makes the object from a scene assimp has read (class doc): its fragments and textures replaced
     * 	\param	scene		the scene
     * 	\param	filename	the model's file, whose directory the materials' maps are looked for in
     * 	\return	true
     */
    bool initFromScene(const aiScene *scene, const char *filename);

    /*!	\brief writes the object as a Wavefront OBJ file: every vertex placed by \c TFmodel times its fragment's
     * 		   \c TFfrag — the order bakeTF() uses; hcScene3D multiplies the other way round (refactor/BUGS.md) —,
     * 		   normals turned, not moved, and of length 1, the faces numbered across the file, a line strip as a
     * 		   polyline. The object is not changed; missing directories are made.
     * 	\param	filename	the file
     * 	\return	1; 0 (reported, nothing written) for a fragment neither triangles nor a line strip, or a file that
     * 			cannot be written
     */
    int exportObj(const char *filename);

    /*!	\brief the highest occupied fragment slot
     * 	\return	the base's \c lastOccSlot, which this function's name hides
     */
    uint lastOccSlot() const;

    /*!	\brief whether a fragment slot is occupied, as the base's isSlotOccupied()
     * 	\param	num	the slot
     * 	\return	whether it holds a fragment
     */
    bool isOccupied(uint num) const;

    void dump() const override;         /*!< \brief prints its name, then as hcDObjectND::dump()						*/

private:

    /*!	\brief appends a fragment made of a mesh
     * 	\param	paiMesh		the mesh
     * 	\param	textureSlot	the texture of the mesh's material
     * 	\return	false (reported) for a mesh without vertices
     */
    bool loadFragmentFromMesh(const aiMesh *paiMesh, uint textureSlot);

    /*!	\brief adds a texture a material: its diffuse map, looked for next to the model, or grey
     * 	\param	scene		the scene
     * 	\param	filename	the model's file
     * 	\return	each material's texture slot, in the materials' order
     */
    std::vector<uint> loadMaterials(const aiScene *scene, const char *filename);
};

class hcDCompoundObject3D;

/*!	\brief a part of a compound: an object the compound draws as some of its own fragments
 *
 * 	**Ownership.** The part owns its \c object (from \c new) and destroys it with itself. While appended, the
 * 	object's fragments are also in the compound's own storage — held by both; the compound draws them — and
 * 	\c mapping pairs each fragment's slot in the object (even entries) with its slot in the compound (odd entries).
 * 	The object's textures are copied into the compound and its fragments pointed at the copies (\c textureSlots);
 * 	removeFromCompound() takes fragments and copies out again and points the fragments at their own textures.
 * 	A fragment's draw options are the compound's too: changing one changes what the compound draws.
 *
 * 	**Transformations.** The scene knows only the compound's model transformation, so the part's is baked into its
 * 	fragments: \c TFfrag_bu keeps each fragment's own \c TFfrag, bakeTF() sets it to the part's \c TFmodel times
 * 	the backup, restoreTFfrag() puts the backup back.
 *
 * 	**Copies** copy the object (its fragments and textures its own) but are appended nowhere; hcDCompoundObject3D's
 * 	assignment appends them. The destructor is virtual: FlareContainer (src/flares.h) derives from it behind
 * 	another base, and compounds delete their parts as hcDCompoundFragment3D.
 */
class hcDCompoundFragment3D{
public:

    hcDObject3D *object = nullptr;            /*!< \brief the part's object, owned									*/
    hcDCompoundObject3D *compound = nullptr;  /*!< \brief the compound it is appended to, or was last; not owned		*/
    uint numFragments = 0;                    /*!< \brief the object's fragments while appended; 0 otherwise		*/
    std::vector<uint> mapping;                /*!< \brief while appended: the object's slot and the compound's slot of each fragment, in pairs */
    std::vector<MatrixNxN<4, float> > TFfrag_bu;  /*!< \brief while appended: each fragment's own \c TFfrag, as appended	*/
    bool isAppended = false;                  /*!< \brief whether its fragments are in \c compound					*/
    std::vector<std::pair<uint, uint> > textureSlots;
                                    /*!< \brief while appended: each texture's slot in the object and of its copy in the compound */

    /*!	\brief a copy of the other's object, appended nowhere, its fragments pointing at their own textures
     * 	\param	other	the part copied
     */
    hcDCompoundFragment3D(const hcDCompoundFragment3D &other);

    /*!	\brief a part that takes an object over and appends it
     * 	\param	part	the object, from \c new
     * 	\param	target	the compound
     */
    hcDCompoundFragment3D(hcDObject3D &part, hcDCompoundObject3D &target);

    virtual ~hcDCompoundFragment3D();   /*!< \brief takes the fragments out of the compound, then destroys the object	*/

    /*!	\brief becomes a copy of another part, as the copy constructor; its own object destroyed first
     * 	\param	other	the part copied
     * 	\return	this part
     */
    hcDCompoundFragment3D &operator=(const hcDCompoundFragment3D &other);

    void clear();                       /*!< \brief takes the fragments out of the compound and destroys the object		*/

    /*!	\brief clear(), then takes an object over and appends it
     * 	\param	part	the object, from \c new
     * 	\param	target	the compound
     */
    void init(hcDObject3D &part, hcDCompoundObject3D &target);

    void restoreTFfrag();               /*!< \brief puts each fragment's own \c TFfrag back							*/

    void bakeTF();                      /*!< \brief sets each fragment's \c TFfrag to the object's \c TFmodel times its own	*/

    /*!	\brief shows or hides every fragment of the part
     * 	\param	visible	whether they are drawn
     */
    void setVisible(bool visible);

    /*!	\brief whether the part is drawn
     * 	\return	its first fragment's visibility; false when not appended
     */
    bool isVisible();

    /*!	\brief appends the part (removed first if appended): its fragments into the compound, its textures copied
     * 	\param	target	the compound
     * 	\return	false (reported) for an object without fragments, or a texture that cannot be copied — nothing
     * 			appended
     */
    bool appendToCompound(hcDCompoundObject3D &target);

    /*!	\brief takes the fragments and the texture copies out of the compound; the part keeps its object
     * 	\return	false when not appended, or (reported) when a fragment is not in the compound
     */
    bool removeFromCompound();

    void dump() const;                  /*!< \brief prints its address, its object's and the mapping					*/
};

/*!	\brief an object made of objects: its parts' fragments, drawn as its own
 *
 * 	The planets, spacecraft and field views of the star system. Each part is an hcDCompoundFragment3D in
 * 	\c compoundFragments, which owns it; its fragments are in the compound's own storage too (hcDCompoundFragment3D).
 * 	After changing a part's model transformation, bakeTF() puts it into the part's fragments. Removing a part
 * 	destroys it; extracting leaves the object to the caller. The destructor takes every part's fragments out
 * 	before the storage destroys its own. **Copies** copy the parts' objects and append them anew, each copied
 * 	fragment a base fragment.
 */
class hcDCompoundObject3D : public hcDObject3D{
public:

    hcSetStorage<hcDCompoundFragment3D> compoundFragments;     /*!< \brief the parts, owned						*/

    hcDCompoundObject3D();              /*!< \brief an empty compound: 32 part slots									*/

    /*!	\brief a copy: the parts' objects copied and appended to it
     * 	\param	other	the compound copied
     */
    hcDCompoundObject3D(const hcDCompoundObject3D &other);

    ~hcDCompoundObject3D() override;    /*!< \brief takes the parts' fragments out, then destroys the parts		*/

    /*!	\brief becomes a copy of another compound: its parts destroyed, the other's copied and appended, its model
     * 		   transformations copied
     * 	\param	other	the compound copied
     * 	\return	this compound
     */
    hcDCompoundObject3D &operator=(const hcDCompoundObject3D &other);

    void bakeTF();                      /*!< \brief bakes every visible part's model transformation into its fragments	*/

    /*!	\brief takes an object over as a new part, in the first free slot
     * 	\param	fragment	the object, from \c new
     * 	\return	its part's slot; -1 when it could not be stored, and the object is destroyed
     */
    int appendCompoundFrag(hcDObject3D &fragment);

    /*!	\brief removes the part holding an object and destroys it, the object with it
     * 	\param	fragment	the object
     * 	\return	whether a part held it
     */
    bool removeCompoundFrag(hcDObject3D &fragment);

    /*!	\brief takes the part holding an object out; the object is the caller's again
     * 	\param	fragment	the object
     * 	\return	whether a part held it
     */
    bool extractCompoundFrag(hcDObject3D &fragment);

    /*!	\brief takes an object over as a new part in a given slot, replacing (destroying) the part there
     * 	\param	fragment	the object, from \c new
     * 	\param	pos			the slot
     * 	\return	whether it could be stored there; if not, the object is destroyed
     */
    bool appendCompoundFragAtPos(hcDObject3D &fragment, uint pos);

    /*!	\brief takes a part over — one extracted before — in a given slot, replacing the part there
     * 	\param	fragment	the part, from \c new
     * 	\param	pos			the slot
     * 	\return	whether it could be stored there; if not, the part is destroyed
     */
    bool appendCompoundFragAtPos(hcDCompoundFragment3D &fragment, uint pos);

    /*!	\brief removes the part in a slot and destroys it
     * 	\param	pos	the slot
     * 	\return	whether the slot held a part
     */
    bool removeCompoundFragFromPos(uint pos);

    /*!	\brief takes the part in a slot out, not destroying it
     * 	\param	pos	the slot
     * 	\return	the part, now the caller's; nullptr for an empty slot
     */
    hcDCompoundFragment3D *extractCompoundFragFromPos(uint pos);

    void clear();                       /*!< \brief removes and destroys every part									*/
    void init();                        /*!< \brief clear(), then 32 empty part slots									*/

    void dump() const override;         /*!< \brief prints its address and number of fragments						*/
};


#endif // HCDOBJECT3D_H
