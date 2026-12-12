#ifndef TESTENV_H
#define TESTENV_H

/*!	\file
 * 	\brief manual demos of the engine's parts and a CUDA memory-layout prototype
 *
 * 	**Parked:** main.cpp calls the demos only from commented-out lines. Each prints what it computes to stdout and
 * 	checks nothing; the units' own tests (tests/) are what checks them. Two projects of their own live here: the
 * 	demos, and ComplexCudaClass (with engine/cuda_testEnv.cu), how one device allocation can mirror an object with
 * 	arrays. The loan schedule that lived here too is a repository of its own since 0.5, hcMortgage.
 */

#include "engine/math/hcVec.h"

#include <vector>

/*!	\brief fills a ComplexCudaClass on the host, then on the device if there is one, and dumps it	*/
void testCudaAlloc();

/*!	\brief the Sun's Carrington longitude phi0 at J2000, from the start of rotation 1957 and the Earth's orbit: it
 * 		   loads the list of Carrington rotations if nothing has
 */
void solarSystemStuff();

/*!	\brief the A* tree and graph searches on a five-node directed graph: each path and its cost (5)	*/
void testAstar();

/*!	\brief the map colouring of Australia in three colours (Russell & Norvig), solved by hcCSP_graph	*/
void testCSP();

/*!	\brief a point of the unit sphere's equator projected stereographically onto the plane touching the sphere at
 * 		   its south pole: (2, 0)
 */
void testStereoProj();

/*!	\brief dates around the leap seconds, their differences and Unix times, dumped	*/
void testTime();

/*!	\brief a line passing just above a unit sphere: no intersection, the points left at zero	*/
void testSphereIntersection();

/*!	\brief the Earth's orbit, dumped, and the Earth evaluated at J2000 and a year later	*/
void testSSObjects();

/*!	\brief a default plane, dumped	*/
void testPlanes();

/*!	\brief velocity and acceleration of a quarter circle sampled at 100 points, by differences: unit speed	*/
void testCurvature();

/*!	\brief what a kernel sees of a ComplexCudaClass: its element count and its arrays, in device memory
 *
 * 	Trivially copyable: it is copied between host and device as bytes, at the start of the object's one device
 * 	allocation, the arrays after it.
 */
struct ComplexCudaView{
    uint numElements = 0;                           /*!< \brief how many elements the arrays hold				*/
    Vec3D *array = nullptr;                         /*!< \brief the vectors, in device memory					*/
    float *fArray = nullptr;                        /*!< \brief the numbers, in device memory					*/
};

/*!	\brief a prototype (2015) of an object with runtime-sized arrays that a CUDA kernel fills: one device allocation
 * 		   mirrors it
 *
 * 	A kernel cannot allocate memory the host can read back, and many small device allocations fragment. So the
 * 	object reserves, before any kernel runs, one device allocation of fixed size: a ComplexCudaView, then room for
 * 	\c numMaxElements vectors and as many numbers, the view's pointers pointing into it. pushToGPU() copies the host
 * 	arrays there, a kernel works on the view, and pullFromGPU() copies them back. fillArray_GPU() is the example: a
 * 	kernel writes 2i and 2.3i.
 *
 * 	The host arrays are vectors; the device allocation is the object's, freed with it. A copy copies the host
 * 	arrays and is not on the device. Not synchronised.
 */
class ComplexCudaClass{
public:

    static constexpr uint numMaxElements = 500;     /*!< \brief the device room, in elements					*/

    std::vector<Vec3D> array;                       /*!< \brief the vectors, on the host						*/
    std::vector<float> fArray;                      /*!< \brief the numbers, on the host; as many as vectors	*/

    ComplexCudaClass() = default;                   /*!< \brief no elements, nothing on the device				*/

    /*!	\brief the host arrays copied; the copy is not on the device
     * 	\param	other	the object to copy
     */
    ComplexCudaClass(const ComplexCudaClass &other);

    /*!	\brief takes the arrays and the device allocation
     * 	\param	other	the object moved from, left empty
     */
    ComplexCudaClass(ComplexCudaClass &&other) noexcept;

    ~ComplexCudaClass();                            /*!< \brief frees the device allocation						*/

    /*!	\brief the host arrays copied; its own device allocation freed
     * 	\param	other	the object to copy
     * 	\return	this object
     */
    ComplexCudaClass &operator=(const ComplexCudaClass &other);

    /*!	\brief takes the arrays and the device allocation, freeing its own
     * 	\param	other	the object moved from, left empty
     * 	\return	this object
     */
    ComplexCudaClass &operator=(ComplexCudaClass &&other) noexcept;

    /*!	\brief how many elements the host arrays hold
     * 	\return	their number
     */
    [[nodiscard]] uint numElements() const;

    void clear();                                   /*!< \brief no elements, nothing on the device				*/

    /*!	\brief fills the host arrays: the vector (i, 0, 0) and the number 1.1 i at element i
     * 	\param	count	how many elements
     * 	\return	true
     */
    bool fillArray_CPU(uint count);

    /*!	\brief prints the addresses and, if asked, the elements to stdout
     * 	\param	withContent	whether to print the elements
     */
    void dump(bool withContent=false) const;

#ifdef CUDA

    ComplexCudaView *d_memStruct = nullptr;         /*!< \brief the device allocation: the view, then the arrays; owned	*/
    bool onDevice = false;                          /*!< \brief whether the device holds the elements					*/

    void clear_GPU();                               /*!< \brief frees the device allocation								*/

    /*!	\brief a new device allocation, its view's pointers set, no elements
     * 	\return	false, reported, if CUDA failed
     */
    [[nodiscard]] bool allocateGPUmem();

    /*!	\brief copies the host arrays to a new device allocation
     * 	\return	false, reported, for more than \c numMaxElements elements or if CUDA failed
     */
    [[nodiscard]] bool pushToGPU();

    /*!	\brief copies the device's elements into the host arrays
     * 	\return	false when nothing is on the device, or, reported, if CUDA failed
     */
    [[nodiscard]] bool pullFromGPU();

    /*!	\brief the example: a kernel fills the device's arrays with (2i, 0, 0) and 2.3 i, which are pulled back
     * 	\param	count	how many elements
     * 	\return	false, reported, for more than \c numMaxElements elements or if CUDA failed
     */
    [[nodiscard]] bool fillArray_GPU(uint count);

#endif
};

#endif
