#ifndef HCSKELETON_H
#define HCSKELETON_H

/*!	\file
 * 	\brief skeletal animation, built from Assimp's scene data
 *
 * 	**The model.** hcTransformationNode mirrors the scene's node tree. An hcBone names a node and lists the
 * 	vertices it moves, with weights. An hcAnimation holds one hcAnimNode channel of keyframes per animated
 * 	node. hcAnimation::boneTransform() walks the tree at a time — each node's keyframes, where it has any,
 * 	replace its own transformation — and leaves every bone's hcBone::finalAnimTF, the matrix that takes its
 * 	vertices from their rest pose to the animated one. hcSkeletalAnimator collects the bones of a model and
 * 	turns their weights into NUM_BONES_PER_VERTEX (bone, weight) slots per vertex for the shaders.
 *
 * 	**Registration.** A node points at the bone it moves (\c bonePtr) and at each animation's channel for it
 * 	(\c animationMap), by address. Bones and animations register themselves and unregister when destroyed, so
 * 	they must not outlive the tree they are registered in. A node holds one bone: a bone's constructor and
 * 	attachTo() take the node, a copy registers only where the node has none — copying never changes what the
 * 	original animates. A node holds any number of animations.
 *
 * 	**Copying a model** is copying the tree (a deep copy without bones or animations), copying the bones and
 * 	animations, and attaching them to the copied tree with attachTo().
 *
 * 	**Units.** Animation times are Assimp's ticks; boneTransform() takes seconds and loops over the duration.
 * 	Matrices are Matrix4x4, row-major, acting on column vectors.
 */

#include "engine/hcNode.h"
#include "engine/hcQuaternion.h"
#include "engine/hcSet.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

class hcAnimation;
class hcAnimNode;
class hcBone;

/*!	\brief a node of a model's transformation tree: its transformation relative to its parent
 *
 * 	An hcNode, which owns its children; in a transformation tree they are all hcTransformationNodes. Nodes
 * 	are found by name (hcNode::findNodeByName()), which is how bones and channels find theirs.
 *
 * 	A copy is deep: the children are copied as transformation nodes, the names kept, but no bone and no
 * 	animation is registered in it, and the copied node has no parent. Assigning or re-initialising a tree
 * 	deletes its old nodes: bones and animations registered there must be attached elsewhere or destroyed
 * 	first. Not moved: a move is a copy (hcNode has no moves).
 */
class hcTransformationNode : public hcNode{
public:

    Matrix4x4 transform;                                /*!< \brief the node's own transformation, relative to its parent	*/
    hcDualSet<hcAnimation, hcAnimNode> animationMap;    /*!< \brief each animation's channel for this node; not owned		*/
    hcBone *bonePtr = nullptr;                          /*!< \brief the bone this node moves, if any; not owned			*/

    hcTransformationNode() = default;	/*!< \brief a node named "noName", without children	*/

    /*!	\brief the tree below an Assimp node
     * 	\param	node			the Assimp node
     * 	\param	numAnimations	the animations expected: the initial size of each node's \c animationMap
     * 	\param	parentNode		the parent, or null for the root
     */
    hcTransformationNode(const aiNode &node, uint numAnimations, hcNode *parentNode);

    /*!	\brief a deep copy of a tree, without its bones and animations
     * 	\param	other	the tree to copy
     */
    hcTransformationNode(const hcTransformationNode &other);

    ~hcTransformationNode() override = default;	/*!< \brief deletes the children	*/

    /*!	\brief replaces this tree by a deep copy of another, keeping this node's parent
     * 	\param	other	the tree to copy
     * 	\return	this node
     */
    hcTransformationNode &operator=(const hcTransformationNode &other);

    /*!	\brief a copy, as hcNode's copies are made
     * 	\return	a new hcTransformationNode, owned by the caller
     */
    [[nodiscard]] std::unique_ptr<hcNode> clone() const override;

    /*!	\brief replaces this tree by the one below an Assimp node
     * 	\param	node			the Assimp node
     * 	\param	numAnimations	the animations expected
     * 	\param	parentNode		the parent, or null for the root
     */
    void initTreeFromAssimp(const aiNode &node, uint numAnimations, hcNode *parentNode);

    /*!	\brief computes the animated transformations of this subtree and the final ones of its bones
     * 	\param	animationTime	the time, in ticks
     * 	\param	animation		the animation whose channels move the nodes
     * 	\param	parentTF		the parent's animated transformation
     * 	\param	globalInverseTF	the inverse of the root's transformation, applied last
     * 	A bone's final transformation is globalInverseTF * (the node's animated transformation) * its offset.
     */
    void computeAnimationTF(
            double animationTime, const hcAnimation &animation, const Matrix4x4 &parentTF, const Matrix4x4 &globalInverseTF) const;

private:

    /*!	\brief takes another tree's name and children, the children copied as transformation nodes
     * 	\param	other	the tree to copy
     */
    void copyTree(const hcTransformationNode &other);
};

inline constexpr uint NUM_BONES_PER_VERTEX = 4;	/*!< \brief the bone slots a vertex has for the shaders	*/

/*!	\brief a vertex's bones and weights, with two matrices
 *
 * 	A plain record; nothing in the engine uses it — the per-vertex data lives in hcSkeletalAnimator's arrays.
 * 	A value type.
 * 	\todo The original's own notes ask what it should become, and what \c finalTransformation is.
 */
class hcVertexBoneData{
public:

    std::array<uint, NUM_BONES_PER_VERTEX> IDs{};		/*!< \brief the bones' IDs	*/
    std::array<float, NUM_BONES_PER_VERTEX> weights{};	/*!< \brief their weights	*/

    Matrix4x4 boneOffset;				/*!< \brief as hcBone::boneOffset		*/
    Matrix4x4 finalTransformation;		/*!< \brief undocumented in the original	*/
};

/*!	\brief a bone: the node that moves it and the vertices it moves, with weights
 *
 * 	\c vertexIDs and \c weights run in parallel; the IDs count across the model's meshes (a mesh's first
 * 	vertex plus Assimp's index). The bone registers in its node (see the file's notes): the constructor and
 * 	attachTo() take the node, a copy registers only where the node has no bone, destruction unregisters. It
 * 	must not outlive its tree. Not moved: a move is a copy.
 */
class hcBone{
public:

    std::string name;                           /*!< \brief the bone's name, which is its node's						*/
    hcTransformationNode *tfNode = nullptr;     /*!< \brief the node that moves it; null if the tree has none of the name	*/

    std::vector<uint> vertexIDs;                /*!< \brief the vertices it moves									*/
    std::vector<float> weights;                 /*!< \brief how much it moves each									*/
    Matrix4x4 boneOffset;                       /*!< \brief from the mesh's space to the bone's, in the rest pose		*/
    Matrix4x4 finalAnimTF;                      /*!< \brief set by hcAnimation::boneTransform() for the current time	*/

    hcBone() = default;	/*!< \brief a bone without a node or vertices	*/

    /*!	\brief a copy, registered in the same node if that node has no bone
     * 	\param	other	the bone to copy
     */
    hcBone(const hcBone &other);

    /*!	\brief a bone from Assimp's, registered in its node
     * 	\param	bone			Assimp's bone
     * 	\param	baseVertexNo	the model-wide ID of the bone's mesh's first vertex
     * 	\param	rootTFNode		the tree to find the node in; a bone whose node is missing is reported and does
     * 							not move
     */
    hcBone(const aiBone &bone, uint baseVertexNo, hcTransformationNode *rootTFNode);

    ~hcBone();	/*!< \brief leaves its node	*/

    /*!	\brief takes another bone's data; leaves its node, and registers in the new one if it has no bone
     * 	\param	other	the bone to copy
     * 	\return	this bone
     */
    hcBone &operator=(const hcBone &other);

    /*!	\brief the number of vertices it moves
     * 	\return	vertexIDs.size()
     */
    [[nodiscard]] uint numWeights() const;

    /*!	\brief moves the bone to the node of its name in another tree, taking that node
     * 	\param	root	the tree
     */
    void attachTo(hcTransformationNode &root);

    /*!	\brief adds another mesh's weights for the same bone
     * 	\param	other			Assimp's bone of the same name; another name is reported and ignored
     * 	\param	baseVertexNo	the model-wide ID of that mesh's first vertex
     */
    void mergeWithBone(const aiBone &other, uint baseVertexNo);

private:

    /*!	\brief registers in \c tfNode
     * 	\param	takeOver	whether to take the node from another bone, or only a free node
     */
    void attach(bool takeOver);

    /*!	\brief leaves \c tfNode, if it is registered there	*/
    void detach();
};

/*!	\brief the bone matrices of a skeleton, meant to be laid out as one array for the GPU
 *
 * 	\warning It does not do what it was meant to: the matrices were to share \c tfContentData, but each keeps
 * 			 its own storage; \c tfContentData is zeros, and \c ptrContentOriginal points at each matrix's own.
 * 			 Nothing in the engine uses it. Copies point at their own matrices.
 * 	\todo Fill \c tfContentData from \c finalTFs when they change, or let the matrices view it.
 */
class hcShaderBoneStructure{
public:

    uint numBones = 0;                              /*!< \brief the number of bones							*/
    std::vector<float> tfContentData;               /*!< \brief one line of 16 floats per bone, for the GPU		*/
    std::vector<float *> ptrContentOriginal;        /*!< \brief each matrix's own storage						*/
    std::vector<MatrixNxN<4, float>> finalTFs;      /*!< \brief the bones' matrices								*/

    /*!	\brief room for a number of bones: zero matrices, a zero line
     * 	\param	count	the number of bones
     */
    explicit hcShaderBoneStructure(uint count);

    /*!	\brief a copy that points at its own matrices
     * 	\param	other	the structure to copy
     */
    hcShaderBoneStructure(const hcShaderBoneStructure &other);

    /*!	\brief a move; the matrices move with their storage
     * 	\param	other	the structure to move from
     */
    hcShaderBoneStructure(hcShaderBoneStructure &&other) noexcept = default;

    ~hcShaderBoneStructure() = default;	/*!< \brief frees the storage	*/

    /*!	\brief copy assignment, pointing at its own matrices
     * 	\param	other	the structure to copy
     * 	\return	this structure
     */
    hcShaderBoneStructure &operator=(const hcShaderBoneStructure &other);

    /*!	\brief move assignment
     * 	\param	other	the structure to move from
     * 	\return	this structure
     */
    hcShaderBoneStructure &operator=(hcShaderBoneStructure &&other) noexcept = default;

private:

    /*!	\brief sets \c ptrContentOriginal to this structure's own matrices	*/
    void pointAtMatrices();
};

/*!	\brief one node's keyframes in an animation: translation, rotation and scaling over time
 *
 * 	Each kind has its own keys, times in ticks, ascending. Translation and scaling are interpolated linearly,
 * 	rotation spherically (hcQuaternion::interpolate(), then normalised). Before the first key the first holds,
 * 	from the last key on the last; a single key holds throughout. A value type: copies share the node.
 */
class hcAnimNode{
public:

    std::string name;                           /*!< \brief the animated node's name					*/
    hcTransformationNode *tfNode = nullptr;     /*!< \brief that node; null if the tree has none of the name	*/

    std::vector<double> timeTransKeys;          /*!< \brief translation key times, ticks			*/
    std::vector<Vec3D> valueTransKeys;          /*!< \brief translations							*/

    std::vector<double> timeRotKeys;            /*!< \brief rotation key times, ticks				*/
    std::vector<hcQuaternion> valueRotKeys;     /*!< \brief rotations, unit quaternions			*/

    std::vector<double> timeScaleKeys;          /*!< \brief scaling key times, ticks				*/
    std::vector<Vec3D> valueScaleKeys;          /*!< \brief scalings, per axis					*/

    aiAnimBehaviour mPreState = aiAnimBehaviour_DEFAULT;    /*!< \brief Assimp's behaviour before the keys; not used	*/
    aiAnimBehaviour mPostState = aiAnimBehaviour_DEFAULT;   /*!< \brief Assimp's behaviour after them; not used		*/

    /*!	\brief a channel from Assimp's
     * 	\param	node		Assimp's channel
     * 	\param	rootTFNode	the tree to find the node in, which the channel then moves; a missing node is reported
     * 						and the channel ignored
     */
    hcAnimNode(const aiNodeAnim &node, hcTransformationNode &rootTFNode);

    /*!	\brief the key segment a time falls in
     * 	\param	animTime	the time, ticks
     * 	\param	times		ascending key times
     * 	\return	the i with times[i] <= animTime < times[i+1]; 0, with an error reported, when there is none
     */
    [[nodiscard]] static uint findIndex(double animTime, std::span<const double> times);

    /*!	\brief the scaling at a time
     * 	\param	animTime	the time, ticks
     * 	\param	scaling		set to it; left as it was, with an error, when there are no scaling keys
     */
    void compInterpScaling(double animTime, Vec3D &scaling) const;

    /*!	\brief the rotation at a time
     * 	\param	animTime	the time, ticks
     * 	\param	rot			set to it; left as it was, with an error, when there are no rotation keys
     */
    void compInterpRotation(double animTime, hcQuaternion &rot) const;

    /*!	\brief the translation at a time
     * 	\param	animTime	the time, ticks
     * 	\param	trans		set to it; left as it was, with an error, when there are no translation keys
     */
    void compInterpTranslation(double animTime, Vec3D &trans) const;

    /*!	\brief prints the name, the node and the key counts to stdout
     * 	\param	complete	also every key
     */
    void dump(bool complete=false) const;
};

/*!	\brief an animation: one channel of keyframes per animated node
 *
 * 	It owns its channels and registers each in its node's \c animationMap under its own address; a copy copies
 * 	the channels and registers them under its own; destruction unregisters. It must not outlive its tree. Not
 * 	moved: a move is a copy.
 */
class hcAnimation{
public:

    std::string name;                                       /*!< \brief the animation's name						*/
    hcTransformationNode *rootNode = nullptr;               /*!< \brief the tree it animates; not owned			*/
    double duration = 0.0;                                  /*!< \brief its length, ticks							*/
    double ticksPerSecond = 0.0;                            /*!< \brief Assimp's rate; 0 where the file gives none	*/
    std::vector<std::unique_ptr<hcAnimNode>> channels;      /*!< \brief one per animated node; owned					*/
    uint numMeshChannels = 0;                               /*!< \brief counted, not loaded: mesh animation is not supported	*/

    hcAnimation() = default;	/*!< \brief an animation of nothing	*/

    /*!	\brief an animation from Assimp's, its channels registered in the tree
     * 	\param	anim		Assimp's animation
     * 	\param	rootTFNode	the tree it animates
     */
    hcAnimation(const aiAnimation &anim, hcTransformationNode *rootTFNode);

    /*!	\brief a copy, its channels copied and registered in the same nodes
     * 	\param	other	the animation to copy
     */
    hcAnimation(const hcAnimation &other);

    ~hcAnimation();	/*!< \brief leaves its nodes	*/

    /*!	\brief takes another animation's data and channels; leaves its nodes and registers in the new ones
     * 	\param	other	the animation to copy
     * 	\return	this animation
     */
    hcAnimation &operator=(const hcAnimation &other);

    /*!	\brief moves the channels to the nodes of their names in another tree
     * 	\param	root	the tree; a channel whose node is missing there is reported and ignored
     */
    void attachTo(hcTransformationNode &root);

    /*!	\brief poses the tree at a time and sets every bone's final transformation
     * 	\param	timeInSec		the time, seconds: converted to ticks and looped over the duration
     * 	\param	globalInverseTF	the inverse of the root's transformation
     */
    void boneTransform(double timeInSec, const Matrix4x4 &globalInverseTF) const;

    /*!	\brief prints the name, duration, rate and channel counts to stdout
     * 	\param	complete	also each channel
     */
    void dump(bool complete=false) const;

private:

    /*!	\brief registers every channel that has a node in that node's \c animationMap, under this animation	*/
    void registerChannels();

    /*!	\brief removes this animation from its channels' nodes	*/
    void unregisterChannels();
};

/*!	\brief a model's skeleton for the shaders: its bones, and per vertex the bones that move it
 *
 * 	It owns its bones; a bone's slot is its ID in the vertex data. \c vertexBoneID and \c vertexBoneWeight hold
 * 	NUM_BONES_PER_VERTEX slots per vertex, a weight of 0 marking a free one. A copy copies the bones, which
 * 	register only where their nodes are free: attachTo() a copied tree. It has no move, so a move is a copy - left
 * 	out because hcSet's moves crashed (refactor/BUGS.md), which hcCore 1.2.1 fixed; a move of its own is open.
 *
 * 	The tree must outlive the animator: a bone, destroyed, unregisters itself from its node. hcDObject3D declares
 * 	its rootNode before its skeleton for this reason.
 */
class hcSkeletalAnimator{
public:

    bool active = false;                        /*!< \brief whether init() has set it up; the renderer asks	*/

    hcTransformationNode *rootNode = nullptr;   /*!< \brief the tree its bones are found in; not owned, outlives it	*/
    hcSetStorage<hcBone> boneStructure;         /*!< \brief the bones, owned; a bone's slot is its ID				*/

    uint numVertices = 0;                       /*!< \brief the model's vertices, across its meshes				*/
    std::vector<uint> vertexBoneID;             /*!< \brief per vertex, NUM_BONES_PER_VERTEX bone IDs				*/
    std::vector<float> vertexBoneWeight;        /*!< \brief per vertex, their weights; 0 marks a free slot		*/

    hcSkeletalAnimator() = default;	/*!< \brief inactive, without bones	*/

    /*!	\brief declared, **not implemented**: a call fails to link (refactor/BUGS.md, B13)
     * 	\param	numMaxBones	unused
     * 	\param	rootNode	unused
     */
    hcSkeletalAnimator(uint numMaxBones, hcTransformationNode *rootNode);

    /*!	\brief a copy: the bones copied, the vertex data too
     * 	\param	other	the animator to copy
     */
    hcSkeletalAnimator(const hcSkeletalAnimator &other) = default;

    ~hcSkeletalAnimator() = default;	/*!< \brief deletes the bones, which leave their nodes	*/

    /*!	\brief copy assignment
     * 	\param	other	the animator to copy
     * 	\return	this animator
     */
    hcSkeletalAnimator &operator=(const hcSkeletalAnimator &other) = default;

    /*!	\brief adds a bone, or a mesh's weights to the bone of the same name
     * 	\param	bone			Assimp's bone
     * 	\param	baseVertexNo	the model-wide ID of the bone's mesh's first vertex
     * 	\return	the bone's slot
     */
    int appendBone(const aiBone &bone, uint baseVertexNo);

    /*!	\brief fills the vertex slots from every bone's weights	*/
    void loadVertexBoneData();

    /*!	\brief puts a bone and its weight in a vertex's first free slot
     * 	\param	vertexID	the vertex
     * 	\param	boneID		the bone's slot
     * 	\param	weight		its weight
     * 	\return	the slot used; -1, with an error, when all are taken or the vertex is beyond numVertices
     */
    int appendVertexBoneData(uint vertexID, uint boneID, float weight);

    /*!	\brief sets it up: activates it, deletes the bones held so far, and zeroes the vertex slots
     * 	\param	numMaxBones	the initial room for bones
     * 	\param	vertexCount	the model's vertices
     * 	\param	root		the tree its bones are found in
     */
    void init(uint numMaxBones, uint vertexCount, hcTransformationNode *root);

    /*!	\brief moves every bone to the node of its name in another tree
     * 	\param	root	the tree
     */
    void attachTo(hcTransformationNode &root);
};

#endif
