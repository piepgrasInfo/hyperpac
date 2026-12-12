#ifndef HCDOBJECTND_T_H
#define HCDOBJECTND_T_H

#include "engine/textureContainer.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcSet.h"
#include "engine/hcDFragmentND.h"
#include "engine/hcDrawOptions.h"
#include "engine/hcVecVertexData.h"
#include "engine/math/hcVec.h"
#include "engine/hcTools.h"

#include <cstdio>
#include <memory>
#include <string>

/*!	\file
 * 	\brief a drawable object — the fragments it is made of, the textures that colour them, its model transformation
 * 		   and its place in a scene — and the unit n-cube hcDFragment3D's cube and hcDFragment4D's hypercube are made of
 */

using uint = unsigned int;              /*!< \brief the unsigned int of the engine's counts and indices			*/

/*!	\brief whether a number has an even number of 1 bits
 * 	\param	n	the number
 * 	\return	true for 0, 3, 5, 6 …; false for 1, 2, 4, 7 …
 */
bool numberOf1sEven(uint n);

/*!	\brief the colour of an n-cube's corner, telling where it is: red, green and blue for the first three coordinates'
 * 		   upper end (bits 0–2 of its number), darkened by a third for each of the fourth's and fifth's (bits 3, 4);
 * 		   alpha 30, mostly transparent — the cubes, tesseracts and penteracts of scene 1
 * 	\param	corner	the corner's number, as createSimpleNCubeVertices() numbers them
 * 	\return	its RGBA8 colour, as char2RGBA8 packs it
 */
uint nCubeCornerColour(uint corner);

/*!	\brief the vertices of the unit n-cube between 0 and 1: vertex i's coordinate k is bit k of i
 * 	\param	vbo_obj_data	receives the 2^dim vertices
 */
template<uint dim>
void createSimpleNCubeVertices(Vec<dim, hcFloat> *vbo_obj_data){

    for(uint i=0; i<(1u << dim); ++i)
        for(uint k=0; k<dim; ++k)
            vbo_obj_data[i](k) = static_cast<hcFloat>((i >> k) & 1u);  // vertex i: coordinate k is bit k of i
}

/*!	\brief the n-cube's triangles, as indices of createSimpleNCubeVertices()' vertices
 *
 * 	From each vertex with an even number of 1 bits, one triangle to each pair of its neighbours — the vertices one
 * 	bit away: 3 · dim (dim - 1) / 2 · 2^(dim - 1) indices. For a cube these are the twelve triangles of its six
 * 	faces.
 * 	\param	ibo_obj_data	receives the indices
 */
template<uint dim>
void createSimpleNCubeIndices(uint *ibo_obj_data){

    static_assert(dim >= 2, "the faces are triangles");

    uint wrtptr = 0;
    for(uint i=0; i<(1u << dim); ++i)
        if(numberOf1sEven(i))
            for(uint j=0; j<dim-1; ++j)
                for(uint k=j+1; k<dim; ++k)
                {
                    ibo_obj_data[wrtptr++] = i;
                    ibo_obj_data[wrtptr++] = i ^ (1u << j);                 // the neighbour across axis j
                    ibo_obj_data[wrtptr++] = i ^ (1u << k);
                }
}

/*!	\brief the unit n-cube about the origin, from -0.5 to 0.5, into the caller's arrays
 * 	\param	vbo_obj_data	receives the 2^dim vertices
 * 	\param	ibo_obj_data	receives the indices, as createSimpleNCubeIndices()
 */
template<uint dim>
void createSimpleNCube(Vec<dim, hcFloat> *vbo_obj_data, uint *ibo_obj_data){

    createSimpleNCubeVertices<dim>(vbo_obj_data);
    createSimpleNCubeIndices<dim> (ibo_obj_data);

    for(uint i=0; i<(1u << dim); ++i)
        for(uint k=0; k<dim; ++k)
            vbo_obj_data[i](k) -= 0.5;
}

/*!	\brief the unit n-cube about the origin, as createSimpleNCube(), in arrays it makes
 * 	\param	vboTmpArray	receives the vertices, from \c new[]: the caller's to free
 * 	\param	iboArray	receives the indices, from \c new[]: the caller's to free
 * 	\param	numVert		receives their number, 2^dim
 * 	\param	numInd		receives theirs
 */
template<uint dim>
void createSimpleNCube_new(Vec<dim, hcFloat> **vboTmpArray, uint **iboArray, uint &numVert, uint &numInd){

	numVert     = 1u << dim;
	numInd      = 3 * (dim * (dim - 1) / 2) * (1u << (dim - 1));   // a triangle per pair of axes at each vertex
	                                                                // with an even number of 1 bits
	*vboTmpArray   	= new Vec<dim, hcFloat>[numVert];
	*iboArray   	= new uint[numInd];

	createSimpleNCube<dim>(*vboTmpArray, *iboArray);
}

template<uint dim, uint vboDim> class hcSceneND;

/*!	\brief a drawable object: fragments, the textures that colour them, a model transformation, a place in a scene
 *
 * 	**Ownership.** The object is the hcSetStorage of its fragments: a fragment appended by reference is taken over
 * 	— it must come from \c new — and every fragment is destroyed with the object or when removed. A fragment's
 * 	\c texturePointer is a slot of \c texContainer, which owns the textures. Both hold GL objects: a GL context
 * 	must be current wherever fragments or textures are made, copied or destroyed.
 *
 * 	**In a scene.** hcSceneND::appendObject() records itself in \c containingScene and the object's slot in
 * 	\c myIDInScene; the scene does not own the object and the object not the scene. Before drawing, a scene calls
 * 	update() on each object whose \c actual is false and sets it true: a derived object sets it false to be
 * 	updated. A scene draws only a \c visible object, each fragment transformed by \c TFmodel.
 *
 * 	**Copies** copy the fragments — each as an hcDFragmentND, the mesh without the shape it was made as (a copied
 * 	hcDRectangle2D is its mesh: read a fragment as its shape only where it was appended as one) — with GL objects of
 * 	their own, the textures, the transformation and \c visible. Not the scene: a copy is in none, and still to be
 * 	updated. **No moves**: the copies are declared, so \c std::move copies. They were left out because
 * 	hcSetStorage's moves crashed (refactor/BUGS.md, hcSet), which hcCore 1.2.1 fixed; moves of its own are open.
 *
 * 	The public data are the scenes' and the derived objects' to read and write.
 */
template<uint dim, uint vboDim>
class  hcDObjectND : public hcSetStorage<hcDFragmentND<dim, vboDim> >
{
public:

    uint myIDInScene = 0;               /*!< \brief its slot in \c containingScene, set by the scene; 0 in none	*/
    hcSceneND<dim, vboDim> *containingScene = nullptr;
                                        /*!< \brief the scene it is in, or nullptr; not owned					*/

    bool actual = false;                /*!< \brief whether its scene has updated it: false asks for update()		*/
    bool visible = true;                /*!< \brief whether its scene draws it									*/

    TextureContainer texContainer;      /*!< \brief the textures its fragments' \c texturePointer name			*/
    MatrixNxN<dim+1, float> TFmodel = identity();
                                        /*!< \brief its model transformation, homogeneous						*/

    /*!	\brief an object without fragments or textures, in no scene, visible */
    hcDObjectND() = default;

    /*!	\brief a copy: fragments and textures of its own, the transformation and the visibility; in no scene
     * 	\param	other	the object copied
     */
    hcDObjectND(const hcDObjectND<dim, vboDim> &other);

    /*!	\brief an object of one fragment, which it takes over, coloured by a texture made of its draw options' colour
     * 	\param	fragment	a fragment from \c new
     */
    explicit hcDObjectND(hcDFragmentND<dim, vboDim> &fragment);

    /*!	\brief a copy, as the copy constructor: out of its scene, its fragments and textures replaced
     * 	\param	other	the object copied
     * 	\return	this object
     */
    hcDObjectND &operator=(const hcDObjectND<dim, vboDim> &other);

    static constexpr uint defaultSlots = 16;    /*!< \brief the fragment and texture slots init() makes			*/

    void init();                        /*!< \brief init(defaultSlots)												*/

    /*!	\brief empties the object: no fragments, room for some, \c defaultSlots empty texture slots, the identity
     * 		   transformation, visible, in no scene
     * 	\param	numSlots	the fragment slots to start with
     */
    void init(uint numSlots);

    /*!	\brief init(), then the fragment taken over, coloured by a texture made of its draw options' colour
     * 	\param	fragment	a fragment from \c new
     */
    void init(hcDFragmentND<dim, vboDim> &fragment);

    virtual void update(){}             /*!< \brief brings the object up to date for its scene: nothing here		*/

    /*!	\brief makes a fragment from copies of the caller's arrays, uploads it and appends it — in 3D, where
     * 		   hcDFragmentND::createFragment() makes one
     * 	\param	vbo_data	numVert vertices; still the caller's
     * 	\param	ibo_data	numInd indices; still the caller's
     * 	\param	numVert		the vertices
     * 	\param	numInd		the indices
     * 	\param	draw		its draw options
     * 	\return	its slot; -1 in 2D and 4D, nothing appended
     */
    int appendFragment(typename hcDFragmentND<dim, vboDim>::Vertex *vbo_data, uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw);

    /*!	\brief appends a copy of another object's fragment with a copy of its texture
     * 	\param	obj			the other object
     * 	\param	fragNumber	the fragment's slot there
     * 	\return	the copy's slot; -1 (reported) for an empty slot. A texture that cannot be copied is reported, and
     * 			the copy is coloured by texture 0
     */
    int appendFragment(const hcDObjectND<dim, vboDim> &obj, uint fragNumber);

    /*!	\brief takes a fragment over
     * 	\param	fragment	a fragment from \c new
     * 	\return	its slot
     */
    int appendFragment(hcDFragmentND<dim, vboDim> &fragment);

    /*!	\brief appends a copy of another object's fragment without its texture: the copy keeps its texture slot
     * 		   number, which then names a slot of this object's textures — meaningful when they are laid out as the
     * 		   other's
     * 	\param	obj			the other object
     * 	\param	fragNumber	the fragment's slot there
     * 	\return	the copy's slot; -1 (reported) for an empty slot
     */
    int appendFragmentWithoutTexture(const hcDObjectND<dim, vboDim> &obj, uint fragNumber);

    /*!	\brief takes a fragment out and destroys it
     * 	\param	fragment	one of this object's, found by address
     * 	\return	the slot it was in; -1 when this object does not hold it
     */
    int removeFragment(hcDFragmentND<dim, vboDim> &fragment);

    /*!	\brief a fragment, as operator[]
     * 	\param	num	its slot
     * 	\return	the fragment; \c std::out_of_range for an empty slot or none
     */
    hcDFragmentND<dim, vboDim> &fragmentAt(uint num);

    /*!	\brief whether its scene draws it
     * 	\return	\c visible
     */
    [[nodiscard]] bool isVisible() const;

    virtual void dump() const;          /*!< \brief prints the numbers of fragments and textures, then each fragment	*/

private:

    /*!	\brief destroys the fragments and resets the object: in no scene, to be updated, visible, the identity
     * 		   transformation; the textures stay
     */
    void clear();

    /*!	\brief the identity transformation
     * 	\return	it
     */
    static MatrixNxN<dim+1, float> identity()
    {
        MatrixNxN<dim+1, float> m;
        m.loadIdentity();
        return m;
    }
};

template<uint dim, uint vboDim>
hcDObjectND<dim, vboDim>::hcDObjectND(const hcDObjectND<dim, vboDim> &other) :
        hcSetStorage<hcDFragmentND<dim, vboDim> >(other),
        visible(other.visible),
        texContainer(other.texContainer),
        TFmodel(other.TFmodel)
{}                                          // a copy is in no scene, and still to be uploaded

template<uint dim, uint vboDim>
hcDObjectND<dim, vboDim>::hcDObjectND(hcDFragmentND<dim, vboDim> &fragment)
{
    init(fragment);
}

template<uint dim, uint vboDim>
hcDObjectND<dim, vboDim> &hcDObjectND<dim, vboDim>::operator=(const hcDObjectND<dim, vboDim> &other)
{
    if(this == &other)
        return *this;

    clear();                                // out of its scene, to be uploaded
    hcSetStorage<hcDFragmentND<dim, vboDim> >::operator=(other);
    texContainer		= other.texContainer;
    TFmodel             = other.TFmodel;
    visible             = other.visible;

    return *this;
}

template<uint dim, uint vboDim>
void hcDObjectND<dim, vboDim>::clear()
{
	hcSetStorage<hcDFragmentND<dim, vboDim> >::clear();
    myIDInScene         = 0;
    containingScene     = nullptr;
    actual              = false;
    visible             = true;
    TFmodel             = identity();
}

template<uint dim, uint vboDim>
void hcDObjectND<dim, vboDim>::init(hcDFragmentND<dim, vboDim> &fragment)
{
    init();
    texContainer.addMonoTexture(fragment.drawOptions.color);
    appendFragment(fragment);
}

template<uint dim, uint vboDim>
void hcDObjectND<dim, vboDim>::init()
{
    init(defaultSlots);
}

template<uint dim, uint vboDim>
void hcDObjectND<dim, vboDim>::init(uint numSlots){

    clear();
    hcSetStorage<hcDFragmentND<dim, vboDim> >::init(numSlots);
    texContainer.init(defaultSlots);
}

template<uint dim, uint vboDim>
int hcDObjectND<dim, vboDim>::appendFragment(typename hcDFragmentND<dim, vboDim>::Vertex *vbo_data, uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw){

    auto newFrag = std::make_unique<hcDFragmentND<dim, vboDim> >();
    if(!newFrag->createFragment(vbo_data, ibo_data, numVert, numInd, draw))     // 3D only: nothing made
        return -1;

    return this->appendElement(*newFrag.release());                             // the set takes it over
}

template<uint dim, uint vboDim>
int hcDObjectND<dim, vboDim>::appendFragment(const hcDObjectND<dim, vboDim> &obj, uint fragNumber){

    if(!obj.isSlotOccupied(fragNumber))
    {
        PRINTERR("slot " + std::to_string(fragNumber) + " of the other object is empty");
        return -1;
    }

    // the fragment's texture copied along - for each fragment, even when another brought the same one already
    const int newTexID = texContainer.getTextureFrom(obj.texContainer, obj[fragNumber].texturePointer);

    auto newFrag = std::make_unique<hcDFragmentND<dim, vboDim> >(obj[fragNumber]);

    if(newTexID != -1)
        newFrag->texturePointer = static_cast<uint>(newTexID);
    else
    {
        newFrag->texturePointer = 0;
        PRINTERR("the fragment's texture could not be copied: it is coloured by texture 0");
    }

    return this->appendElement(*newFrag.release());
}

template<uint dim, uint vboDim>
int hcDObjectND<dim, vboDim>::appendFragment(hcDFragmentND<dim, vboDim> &fragment)
{
    return this->appendElement(fragment);
}


template<uint dim, uint vboDim>
int hcDObjectND<dim, vboDim>::removeFragment(hcDFragmentND<dim, vboDim> &fragment)
{
    return this->removeElement(fragment);
}

template<uint dim, uint vboDim>
hcDFragmentND<dim, vboDim> &hcDObjectND<dim, vboDim>::fragmentAt(uint num){

    return this->operator[](num);
}

template<uint dim, uint vboDim>
int hcDObjectND<dim, vboDim>::appendFragmentWithoutTexture(const hcDObjectND<dim, vboDim> &obj, uint fragNumber){

    if(!obj.isSlotOccupied(fragNumber))
    {
        PRINTERR("slot " + std::to_string(fragNumber) + " of the other object is empty");
        return -1;
    }

    auto newFrag = std::make_unique<hcDFragmentND<dim, vboDim> >(obj[fragNumber]);
    return this->appendElement(*newFrag.release());
}

template<uint dim, uint vboDim>
bool hcDObjectND<dim, vboDim>::isVisible() const
{
	return visible;
}

template<uint dim, uint vboDim>
void hcDObjectND<dim, vboDim>::dump() const{

    printf("# of fragments in hcSetStorage: %u\n", this->numOccupiedSlots);
    printf("# of textures in texContainer: %u\n", texContainer.numOccupiedSlots);
    printf("\nDumping fragments:\n");
    if(this->numOccupiedSlots > 0)
    	for(uint i=0;i<=this->lastOccSlot;++i)
    		if(this->isSlotOccupied(i))
            {
                printf("Dumping slot %u:\n", i);
                this->elements[i]->dump();
                printf("********************************************\n");
            }
}

#endif // HCDOBJECTND_T_H
