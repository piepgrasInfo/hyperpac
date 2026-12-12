#ifndef HCDFRAGMENTND_H
#define HCDFRAGMENTND_H

#include "engine/math/hcMatrix.h"
#include "engine/hcDrawOptions.h"
#include "engine/glDebug.h"
#include "engine/hcVecVertexData.h"
#include "engine/hcTools.h"

#include <GL/glew.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFragmentND
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\file
 * 	\brief hcDFragmentND: a mesh of vertices and indices and, in 2D and 3D, its vertex array on the GPU
 */

/*!	\brief the vertex type of a dim-dimensional fragment: VecVertexData2D, VecVertexData3D, VecVertexData4D or
 * 		   VecVertexData5D
 * 	\tparam	dim	2, 3, 4 or 5 — no other dimension has a fragment
 */
template<uint dim> struct hcFragmentVertex;
/*!	\brief the vertex type of a 2D fragment		*/
template<> struct hcFragmentVertex<2> { using type = VecVertexData2D; /*!< \brief VecVertexData2D	*/ };
/*!	\brief the vertex type of a 3D fragment		*/
template<> struct hcFragmentVertex<3> { using type = VecVertexData3D; /*!< \brief VecVertexData3D	*/ };
/*!	\brief the vertex type of a 4D fragment		*/
template<> struct hcFragmentVertex<4> { using type = VecVertexData4D; /*!< \brief VecVertexData4D	*/ };
/*!	\brief the vertex type of a 5D fragment		*/
template<> struct hcFragmentVertex<5> { using type = VecVertexData5D; /*!< \brief VecVertexData5D	*/ };

/*!	\brief a fragment of a drawable object: a mesh of vertices and indices, and — in 2D and 3D — its vertex array and
 * 		   buffers on the GPU
 *
 * 	The base of hcDFragment2D/3D/4D/5D, whose makers build the vertices and indices of a point, a sphere, a cube … and
 * 	hand them over with createFragmentByArrayTF(). The renderers bind \c vao and draw \c numIndices indices with
 * 	\c drawOptions, every frame.
 *
 * 	**Ownership.** The fragment owns three arrays — the vertices as its dimension's own type, a copy of their floats
 * 	in one array as they are uploaded, the indices — and, once on the GPU, a vertex array and two buffers (0 while
 * 	it has none). createFragmentByArrayTF() adopts the caller's `new[]` arrays; the fragment frees them. A copy is
 * 	deep, and a copy of a fragment on the GPU gets GL objects of its own; a move takes everything and leaves an
 * 	empty fragment. Everything that touches the GPU — making, copying, clearing or destroying a fragment on it —
 * 	needs the GL context current in the calling thread. Not thread-safe.
 *
 * 	**Dimensions.** 2D and 3D fragments are uploaded (initGL(), pushToGPU()); 4D fragments stay in memory and
 * 	hcDProjected4DObject projects them into 3D ones on the CPU, as hcDProjected5DObject projects 5D fragments into
 * 	4D ones. createFragment() makes 3D fragments only.
 *
 * 	The fields are public: the fragment makers, the objects and the renderers read and write them. The float copy
 * 	\c vbo_GPU_data is redundant since the vertices are plain floats; replacing the arrays by vectors and uploading
 * 	the vertices as they are is open, decided for a later pass (refactor/units/engine/hcDFragmentND/
 * 	storage-proposal.pdf).
 *
 * 	\tparam	dim		2, 3 or 4
 * 	\tparam	vboDim	the floats of a vertex: 5, 9 or 7
 */
template <unsigned int dim, unsigned int vboDim>
class hcDFragmentND{
public:

    using Vertex = typename hcFragmentVertex<dim>::type;   /*!< \brief the vertex type of this dimension				*/
    static constexpr uint numFloatsPerVertex = vboDim;      /*!< \brief the floats of a vertex						*/

    GLuint vao = 0;                     /*!< \brief the vertex array on the GPU, 0 while there is none			*/
    GLuint vbo = 0;                     /*!< \brief the vertex buffer on the GPU, 0 while there is none			*/
    GLuint ibo = 0;                     /*!< \brief the index buffer on the GPU, 0 while there is none			*/

    Vertex *vbo_frag_data = nullptr;    /*!< \brief the numVertices vertices; owned							*/
    float *vbo_GPU_data = nullptr;      /*!< \brief the vertices' floats in one array, as uploaded; owned		*/
    uint *ibo_frag_data = nullptr;      /*!< \brief the numIndices indices into the vertices; owned			*/
    uint numVertices = 0;               /*!< \brief the vertices											*/
    uint numIndices = 0;                /*!< \brief the indices											*/

    hcDrawOptions drawOptions;          /*!< \brief how the renderers draw it								*/
    uint texturePointer = 0;            /*!< \brief the slot of its texture in its object's TextureContainer	*/
    MatrixNxN<dim+1, float> TFfrag = identity();    /*!< \brief its transformation within its object, homogeneous	*/

    hcDFragmentND() = default;          /*!< \brief an empty fragment, not on the GPU						*/

    /*!	\brief a deep copy; GL objects of its own when the other has them
     * 	\param	other	the fragment copied
     */
    hcDFragmentND(const hcDFragmentND<dim, vboDim> &other);

    /*!	\brief takes the other's arrays and GL objects
     * 	\param	other	left empty
     */
    hcDFragmentND(hcDFragmentND<dim, vboDim> &&other) noexcept;

    /*!	\brief a fragment with room for vertices and indices, as init()
     * 	\param	vertexCount	the vertices
     * 	\param	indexCount	the indices
     */
    hcDFragmentND(uint vertexCount, uint indexCount);

    virtual ~hcDFragmentND();           /*!< \brief frees the arrays and deletes the GL objects				*/

    /*!	\brief becomes a copy of the other (GL objects of its own) or takes it: copy-and-swap
     * 	\param	other	the fragment to become
     * 	\return	this fragment
     */
    hcDFragmentND &operator=(hcDFragmentND<dim, vboDim> other) noexcept;

    /*!	\brief exchanges two fragments, GL objects included
     * 	\param	a	one fragment
     * 	\param	b	the other
     */
    friend void swap(hcDFragmentND<dim, vboDim> &a, hcDFragmentND<dim, vboDim> &b) noexcept
    {
        using std::swap;
        swap(a.vao, b.vao);
        swap(a.vbo, b.vbo);
        swap(a.ibo, b.ibo);
        swap(a.vbo_frag_data, b.vbo_frag_data);
        swap(a.vbo_GPU_data, b.vbo_GPU_data);
        swap(a.ibo_frag_data, b.ibo_frag_data);
        swap(a.numVertices, b.numVertices);
        swap(a.numIndices, b.numIndices);
        swap(a.drawOptions, b.drawOptions);
        swap(a.texturePointer, b.texturePointer);
        swap(a.TFfrag, b.TFfrag);
    }

    /*!	\brief frees the arrays and deletes the GL objects: an empty fragment, its texture slot 0 and its transformation
     * 		   the identity; its draw options stay
     */
    void clear();

    /*!	\brief clear(), then arrays for vertices and indices: the vertices zero, the rest unset; not on the GPU
     * 	\param	vertexCount	the vertices
     * 	\param	indexCount	the indices
     */
    void init(uint vertexCount, uint indexCount);

    /*!	\brief makes the vertex array and the two buffers, with the dimension's attribute layout (hcVecVertexData.h)
     * 	\return	false (reported) in 4D and 5D, which are not drawn as such
     */
    bool initGL();

    /*!	\brief makes a 3D fragment from copies of the caller's arrays, and uploads it
     * 	\param	vbo_data	numVert vertices; still the caller's
     * 	\param	ibo_data	numInd indices; still the caller's
     * 	\param	numVert		the vertices
     * 	\param	numInd		the indices
     * 	\param	draw		its draw options
     * 	\return	true; false (reported) in 2D, 4D and 5D
     */
    bool createFragment         (const Vertex *vbo_data, const uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw);

    /*!	\brief makes the fragment from the caller's arrays, which it takes over, and uploads it (2D and 3D)
     * 	\param	vbo_data	numVert vertices from `new Vertex[]`; the fragment's from now on
     * 	\param	ibo_data	numInd indices from `new uint[]`; the fragment's from now on
     * 	\param	numVert		the vertices
     * 	\param	numInd		the indices
     * 	\param	draw		its draw options
     * 	\return	true; false without vertices — the arrays are not taken then
     */
    bool createFragmentByArrayTF(Vertex *vbo_data, uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw);

    /*!	\brief fills vbo_GPU_data with the vertices' floats, vertex by vertex
     * 	\return	false (reported) when the fragment has no vertices or no indices
     */
    bool createVBOGPUdata();

    /*!	\brief colours every vertex and sets the draw options' colour; uploads the vertices when on the GPU
     * 	\param	color	RGBA8, as char2RGBA8 packs it
     */
    void setColor(uint color);

    /*!	\brief uploads vbo_GPU_data and the indices into its buffers
     * 	\return	false (reported) when it has no GL objects; in 4D and 5D, reported and true
     */
    bool pushToGPU();

    /*!	\brief deletes the vertex array and the buffers; the arrays stay
     * 	\return	false (reported) when it has none
     */
    bool removeFromGPU();

    void dump() const;                  /*!< \brief prints its sizes, texture slot and transformation to stdout	*/

private:

    // the stride and the attribute offsets of the vertex array: in bytes, where glVertexAttribPointer wants a pointer
    static GLsizei stride()                         { return static_cast<GLsizei>(numFloatsPerVertex * sizeof(float)); }
    static const void *slotOffset(std::size_t slot) { return reinterpret_cast<const void *>(slot * sizeof(float)); }

    static MatrixNxN<dim+1, float> identity()
    {
        MatrixNxN<dim+1, float> m;
        m.loadIdentity();
        return m;
    }
};

template <unsigned int dim, unsigned int vboDim>
hcDFragmentND<dim, vboDim>::hcDFragmentND(const hcDFragmentND<dim, vboDim> &other)
{
    init(other.numVertices, other.numIndices);  // resets the transformation, so the rest is copied after it

    drawOptions     = other.drawOptions;
    texturePointer  = other.texturePointer;
    TFfrag          = other.TFfrag;

    std::copy_n(other.vbo_frag_data, numVertices, vbo_frag_data);
    std::copy_n(other.vbo_GPU_data, numVertices * numFloatsPerVertex, vbo_GPU_data);
    std::copy_n(other.ibo_frag_data, numIndices, ibo_frag_data);

    if(other.vao)                       // a fragment on the GPU is copied with GL objects of its own
    {
        initGL();
        pushToGPU();
    }
}

template <unsigned int dim, unsigned int vboDim>
hcDFragmentND<dim, vboDim>::hcDFragmentND(hcDFragmentND<dim, vboDim> &&other) noexcept
{
    swap(*this, other);                 // takes the arrays and the GL objects; the other is left empty
}

template <unsigned int dim, unsigned int vboDim>
hcDFragmentND<dim, vboDim>::hcDFragmentND(uint vertexCount, uint indexCount)
{
    init(vertexCount, indexCount);
}

template <unsigned int dim, unsigned int vboDim>
hcDFragmentND<dim, vboDim>::~hcDFragmentND()
{
    clear();
}

template <unsigned int dim, unsigned int vboDim>
hcDFragmentND<dim, vboDim> &hcDFragmentND<dim, vboDim>::operator=(hcDFragmentND<dim, vboDim> other) noexcept
{
    swap(*this, other);
    return *this;
}

template <unsigned int dim, unsigned int vboDim>
void hcDFragmentND<dim, vboDim>::clear()
{
    if(vao)	removeFromGPU();

    delete [] vbo_frag_data;
    delete [] vbo_GPU_data;
    delete [] ibo_frag_data;
    vbo_frag_data       = nullptr;
    vbo_GPU_data        = nullptr;
    ibo_frag_data       = nullptr;
    numVertices         = 0;
    numIndices          = 0;
    texturePointer      = 0;
    TFfrag              = identity();
}

template <unsigned int dim, unsigned int vboDim>
void hcDFragmentND<dim, vboDim>::init(uint vertexCount, uint indexCount)
{
    clear();    
    this->numVertices   = vertexCount;
    this->numIndices    = indexCount;

    ibo_frag_data       = new uint[indexCount];
    vbo_GPU_data        = new float[static_cast<std::size_t>(vertexCount) * numFloatsPerVertex];
    vbo_frag_data		= new Vertex[vertexCount];
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::initGL()
{
    PRINTERR("dimension " + std::to_string(dim) + ": no vertex array on the GPU");
    return false;
}

/*!	\brief initGL() for 2D: attributes 0, the position (slots 0–1), and 1, the texture coordinates (2–3); sets the
 * 		   global line width
 * 	\return	true
 */
template <> inline
bool hcDFragmentND<2, 5>::initGL()
{
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glGenBuffers(1, &ibo);
#ifdef PRESENTATION
	glLineWidth(2);                     // global GL state, for all drawn after it (refactor/BUGS.md, for the scenes)
#else
	glLineWidth(1);
#endif

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo); // this has to be bound so that glVertexAttribPointer knows into
										// wich buffer the pointers have to point
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); // bound while the vertex array is: the vertex array keeps it
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(
	   0,                   // attribute 0. Position.
	   2,                   // size
	   GL_FLOAT,            // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(0)        // array buffer offset: the position
	);
	glVertexAttribPointer(
	   1,                   // attribute 1. Texture.
	   2,                   // size
	   GL_FLOAT,            // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(2)        // array buffer offset: u, v
	);

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	checkOGLError("hcDFragment<2>::initGL");
	return true;
}

/*!	\brief initGL() for 3D: attributes 0, the position (slots 0–2), 1, the texture coordinates (3–4), 2, the normal
 * 		   (5–7), and 3, the colour (slot 8 as four unsigned bytes)
 * 	\return	true
 */
template <> inline
bool hcDFragmentND<3, 9>::initGL()
{
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo); // this has to be bound so that glVertexAttribPointer knows into
										// wich buffer the pointers have to point
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); // bound while the vertex array is: the vertex array keeps it
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);

	glVertexAttribPointer(
	   0,                   // attribute 0 - Position.
	   3,                   // size
	   GL_FLOAT,            // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(0)        // array buffer offset: the position
	);
	glVertexAttribPointer(
	   1,                   // attribute 1 - Texture.
	   2,                   // size
	   GL_FLOAT,            // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(3)        // array buffer offset: u, v
	);
	glVertexAttribPointer(
	   2,                   // attribute 2 - Normal.
	   3,                   // size
	   GL_FLOAT,            // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(5)        // array buffer offset: the normal
	);
	glVertexAttribPointer(
	   3,                   // attribute 3 - Color.
	   4,                   // size
	   GL_UNSIGNED_BYTE,    // type
	   GL_FALSE,            // normalized?
	   stride(),            // stride: a whole vertex
	   slotOffset(8)        // array buffer offset: the colour's four bytes
	);
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	checkOGLError("hcDFragment<3>::initGL");
	return true;
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::createFragment(const Vertex *, const uint *, uint, uint, const hcDrawOptions &)
{
    PRINTERR("dimension " + std::to_string(dim) + ": createFragment makes 3D fragments only");
    return false;
}

/*!	\brief createFragment() for 3D, the only dimension it makes: see the declaration
 * 	\param	vbo_data	numVert vertices; still the caller's
 * 	\param	ibo_data	numInd indices; still the caller's
 * 	\param	numVert		the vertices
 * 	\param	numInd		the indices
 * 	\param	draw		its draw options
 * 	\return	true
 */
template <> inline
bool hcDFragmentND<3, 9>::createFragment(const Vertex *vbo_data, const uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw)
{
	init(numVert, numInd);

	for(uint i=0; i<numVert; ++i)	vbo_frag_data[i] = vbo_data[i];
	createVBOGPUdata();

	for(uint i=0; i<numInd; ++i)	ibo_frag_data[i] = ibo_data[i];

	drawOptions         = draw;
	texturePointer      = 0;

	initGL();
	pushToGPU();

	return true;
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::createFragmentByArrayTF(Vertex *vbo_data, uint *ibo_data, uint numVert, uint numInd, const hcDrawOptions &draw)
{
	if(numVert == 0)	return false;

    clear();
    vbo_GPU_data    = new float[static_cast<std::size_t>(numVert) * numFloatsPerVertex];
    numVertices     = numVert;
    numIndices      = numInd;
   	vbo_frag_data   = vbo_data;
   	ibo_frag_data   = ibo_data;
    drawOptions     = draw;
    texturePointer  = 0;
    createVBOGPUdata();
    initGL();
    pushToGPU();

    checkOGLError("hcDFragmentND<dim>::createFragmentByArrayTF");
    return true;
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::createVBOGPUdata()
{
    if(numVertices == 0)
    {
    	PRINTERR("the fragment has no vertices");
        return false;
    }

    if(numIndices == 0)
    {
    	PRINTERR("the fragment has no indices");
        return false;
    }

    for(uint i=0; i<numVertices; ++i)
        for(uint k=0; k<numFloatsPerVertex; ++k)
            vbo_GPU_data[i * numFloatsPerVertex + k] = vbo_frag_data[i].content[k];

    return true;
}

template <unsigned int dim, unsigned int vboDim>
void hcDFragmentND<dim, vboDim>::setColor(uint color)
{
	drawOptions.color   = color;
	for(uint i=0; i<numVertices;++i)
		vbo_frag_data[i].setColor(color);           // each dimension's vertex knows its colour slot

	if(vao == 0)                                    // not on the GPU: a 4D or 5D fragment, or not made yet
		return;
	createVBOGPUdata();
	pushToGPU();
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::pushToGPU()
{
    if(vao == 0 || vbo == 0 || ibo == 0)
    {
        PRINTERR("not on the GPU: vertex array " + std::to_string(vao) + ", buffers " + std::to_string(vbo) + " and " + std::to_string(ibo));
        return false;
    }

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, 			vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 	ibo);
    glBufferData(GL_ARRAY_BUFFER, 			numVertices * sizeof(GLfloat) * numFloatsPerVertex, &vbo_GPU_data[0],  GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 	numIndices  * sizeof(GLuint), 						&ibo_frag_data[0], GL_STATIC_DRAW);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    checkOGLError("hcDFragment<dim>::pushToGPU");
    return true;
}

/*!	\brief pushToGPU() for 4D: nothing to upload — its fragments are projected into 3D ones
 * 	\return	true, reported
 */
template <> inline
bool hcDFragmentND<4, 7>::pushToGPU()
{
	PRINTERR("dimension 4: projected into 3D fragments, not uploaded");
	return true;
}

/*!	\brief pushToGPU() for 5D: nothing to upload — its fragments are projected into 4D ones, those into 3D ones
 * 	\return	true, reported
 */
template <> inline
bool hcDFragmentND<5, 8>::pushToGPU()
{
	PRINTERR("dimension 5: projected into 4D fragments, not uploaded");
	return true;
}

template <unsigned int dim, unsigned int vboDim>
bool hcDFragmentND<dim, vboDim>::removeFromGPU()
{
    if(vao == 0 || vbo == 0 || ibo == 0)
    {
        PRINTERR("not on the GPU: vertex array " + std::to_string(vao) + ", buffers " + std::to_string(vbo) + " and " + std::to_string(ibo));
        return false;
    }

    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
    glDeleteVertexArrays(1, &vao);

    vao = 0;
    vbo = 0;
    ibo = 0;

    checkOGLError("hcDFragmentND<dim>::removeFromGPU");
    return true;
}

template <unsigned int dim, unsigned int vboDim>
void hcDFragmentND<dim, vboDim>::dump() const
{
    printf("--- Dumping hcDFragmentND<%u> (%p):\n", dim, static_cast<const void *>(this));
    printf("vboLength:\t\t%u\niboLength:\t\t%u\n", numVertices, numIndices);
    printf("TexturePointer:\t%u\n", texturePointer);
    printf("TFfrag:\n");
    TFfrag.dump();
}

#endif // HCDFRAGMENTND_H
