#ifndef HCSCENEND_T_H
#define HCSCENEND_T_H

#include "engine/hcDObjectND.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcLightSource.h"
#include "engine/hcSet.h"
#include "engine/hcTools.h"

#include <GL/glew.h>

#include <cstdio>
#include <vector>

/*!	\file
 * 	\brief the base of the 2D and 3D scenes: the objects drawn, where each is drawn, the light
 */

/*!	\brief a scene: objects, each drawn at one or more world transformations (its instances), and light sources
 *
 * 	**The objects** are the hcSet base's: addresses, not owned; appendObject() records the scene in the object
 * 	(\c containingScene, \c myIDInScene). **The instances** of the object in slot i are \c instances[i], each a
 * 	world transformation, drawn when occupied; \c numFreeInstances[i] of them are free and the first is
 * 	\c firstFreeInstance[i]. appendObject() puts the object's first instance in place; appendInstance() adds more,
 * 	making room ten at a time. The vectors grow with the set, a new or emptied slot holding one free instance (the
 * 	zero matrix until an object is put there).
 *
 * 	The derived scenes draw (draw(), prepareDraw()). Not copyable. hcScene2D and hcScene3D derive privately.
 */
template<uint dim, uint vboDim>
class hcSceneND : public hcSet<hcDObjectND<dim, vboDim> >{
public:

    /*!	\brief one placement of an object: where it is drawn, and whether it is		*/
    struct Instance{
        MatrixNxN<dim+1, float> transformation; /*!< \brief its world transformation						*/
        bool occupied = false;                  /*!< \brief whether it is drawn; a free one is not			*/
    };

    std::vector<std::vector<Instance>> instances;   /*!< \brief per slot, its instances: the room for them	*/
    std::vector<uint> firstFreeInstance;            /*!< \brief per slot, its first free instance; the number of instances when none is free	*/
    std::vector<uint> numFreeInstances;             /*!< \brief per slot, how many of its instances are free	*/

    uint numLightsources = 0;           /*!< \brief how many of \c lightsources are set; the derived scenes set them	*/
    std::vector<hcDirectionalLS *> lightsources;    /*!< \brief one light source, not owned; null until a scene sets it	*/

    hcSceneND();                        /*!< \brief an empty scene: 256 object slots, one free instance each			*/

    hcSceneND(const hcSceneND<dim, vboDim> &other) = delete;
    virtual ~hcSceneND() = default;     /*!< \brief the objects are not the scene's: they stay						*/

    hcSceneND<dim, vboDim> &operator=(const hcSceneND<dim, vboDim> &other) = delete;

    /*!	\brief the object in a slot
     * 	\param	num	the slot
     * 	\return	the object
     */
    hcDObjectND<dim, vboDim> &operator[](uint num) const;

    void init();                        /*!< \brief empties the scene: 256 slots, one free instance each, no light		*/

    /*!	\brief adds an object, drawn at a world transformation: its first instance
     * 	\param	object	the object; held by address, not owned
     * 	\param	worldTF	where it is drawn; the identity by default
     * 	\return	its slot; -1 (reported) when the set refused it
     */
    int appendObject(hcDObjectND<dim, vboDim> &object, const MatrixNxN<dim+1, float> &worldTF=identityTF());

    /*!	\brief whether an object is in the scene
     * 	\param	object	the object, by address
     * 	\return	whether the scene holds it
     */
    bool isAppended(const hcDObjectND<dim, vboDim> &object) const;

    /*!	\brief takes an object out; its slot's instances start afresh for the next object there
     * 	\param	object	the object, by address
     * 	\return	its slot; -1 when the scene does not hold it
     */
    int removeElement(hcDObjectND<dim, vboDim> &object) override;

    /*!	\brief draws the scene with a shader program
     * 	\param	programID	the program
     */
    virtual void draw(GLuint programID) = 0;

    virtual void dump() const;          /*!< \brief prints its numbers of slots and free slots to stdout				*/

    /*!	\brief more instances for the object in a slot: the new ones free, at the identity
     * 	\param	slotNumber		the slot
     * 	\param	numNewInstances	how many more
     */
    virtual void createNewInstanceSlots(uint slotNumber, uint numNewInstances);

    /*!	\brief another instance of the object in a slot, in its first free instance (room made if there is none)
     * 	\param	slot	the object's slot
     * 	\param	worldTF	where it is drawn
     * 	\return	the instance's number
     */
    int appendInstance(uint slot, const MatrixNxN<dim+1, float> &worldTF);

private:

    void clear();                       // empties the instances and the light
    virtual void prepareDraw() = 0;     // brings the objects up to date before drawing

    static constexpr uint instancesAddedAtATime = 10;  // the room appendInstance() makes when an object has none

    static MatrixNxN<dim+1, float> identityTF()
    {
        MatrixNxN<dim+1, float> tf;
        tf.loadIdentity();
        return tf;
    }

    void expand(uint numNewElements) override;  // the set grows: the instances with it
    void makeInstances(uint slot);              // one free instance, the zero matrix, in place of the slot's
};

template<uint dim, uint vboDim>
hcSceneND<dim, vboDim>::hcSceneND()
{
    init();
}

template<uint dim, uint vboDim>
hcDObjectND<dim, vboDim> &hcSceneND<dim, vboDim>::operator[](uint num) const
{
    return hcSet<hcDObjectND<dim, vboDim> >::operator[](num);
}

template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::clear(){

    instances.clear();
    firstFreeInstance.clear();
    numFreeInstances.clear();
    lightsources.clear();
    numLightsources = 0;
}

template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::init(){

    const uint n = 256;
    clear();
    hcSet<hcDObjectND<dim, vboDim> >::init(n);

    lightsources.assign(1, nullptr);

    instances.resize(n);
    firstFreeInstance.resize(n);
    numFreeInstances.resize(n);
    for(uint i=0;i<this->numMaxSlots;++i)
        makeInstances(i);
}

template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::makeInstances(uint slot){

    instances[slot].assign(1, Instance{});
    numFreeInstances[slot]  = 1;
    firstFreeInstance[slot] = 0;
}

template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::expand(uint numNewElements){

    const uint oldSlots = this->numMaxSlots;
    hcSet<hcDObjectND<dim, vboDim> >::expand(numNewElements);
    const uint newSlots = this->numMaxSlots;

    instances.resize(newSlots);
    firstFreeInstance.resize(newSlots);
    numFreeInstances.resize(newSlots);
    for(uint i=oldSlots; i<newSlots; ++i)
        makeInstances(i);
}

/*! \brief makes room for numNewInstances instances of object with number slot
 */
template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::createNewInstanceSlots(uint slotNumber, uint numNewInstances){

    Instance fresh;                                 // free, at the identity
    fresh.transformation.loadIdentity();
    instances[slotNumber].resize(instances[slotNumber].size() + numNewInstances, fresh);
    numFreeInstances[slotNumber] += numNewInstances;
}

/*! \brief appends an instance of an already in scene existing object
 *
 *  returns the number of the slot, in which this new instance is stored
 */
template<uint dim, uint vboDim>
int hcSceneND<dim, vboDim>::appendInstance(uint slot, const MatrixNxN<dim+1, float> &worldTF){

    if (firstFreeInstance[slot] == instances[slot].size())
        createNewInstanceSlots(slot, instancesAddedAtATime);

    const uint retval = firstFreeInstance[slot];

    instances[slot][retval].transformation  = worldTF;
    instances[slot][retval].occupied        = true;
    --numFreeInstances[slot];

    // the next free instance, or the number of instances when there is none
    while(firstFreeInstance[slot] < instances[slot].size() && instances[slot][firstFreeInstance[slot]].occupied)
        ++firstFreeInstance[slot];

    return static_cast<int>(retval);
}

template<uint dim, uint vboDim>
int hcSceneND<dim, vboDim>::appendObject(hcDObjectND<dim, vboDim> &object, const MatrixNxN<dim+1, float> &worldTF){

    const int retval = hcSet<hcDObjectND<dim, vboDim> >::appendElement(object);

    if(retval == -1)
    {
        PRINTERR("the object could not be added to the scene");
        return -1;
    }
    const auto slot = static_cast<uint>(retval);

    instances[slot][0].transformation   = worldTF;

    object.containingScene  			= this;
    object.myIDInScene      			= slot;

    instances[slot][0].occupied         = true;
    --numFreeInstances[slot];
    ++firstFreeInstance[slot];

    return retval;
}

template<uint dim, uint vboDim>
int hcSceneND<dim, vboDim>::removeElement(hcDObjectND<dim, vboDim> &object){

    const int slot = hcSet<hcDObjectND<dim, vboDim> >::removeElement(object);
    if(slot >= 0 && static_cast<uint>(slot) < instances.size())   // init() empties the set after the instances
        makeInstances(static_cast<uint>(slot));
    return slot;
}

template<uint dim, uint vboDim>
bool hcSceneND<dim, vboDim>::isAppended(const hcDObjectND<dim, vboDim> &object) const{

    return hcSet<hcDObjectND<dim, vboDim> >::hasElement(object);
}

template<uint dim, uint vboDim>
void hcSceneND<dim, vboDim>::dump() const{

    printf("SceneND::dump:\n");
    printf("numMaxSlots: %u, numFreeSlots: %u\n",this->numMaxSlots, this->numFreeSlots);
}

#endif // HCSCENEND_T_H
