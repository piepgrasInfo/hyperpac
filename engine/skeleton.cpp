#include "engine/skeleton.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace std;

namespace {

constexpr size_t floatsPerMatrix = 16;     // a 4x4 matrix

// the node of a tree with a given name, or null — also for no tree
hcTransformationNode *findNode(hcTransformationNode *root, const std::string &name)
{
    return root != nullptr ? static_cast<hcTransformationNode*>(root->findNodeByName(name)) : nullptr;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          TransformationNode
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcTransformationNode::hcTransformationNode(const aiNode &node, uint numAnimations, hcNode *parentNode)
{
    initTreeFromAssimp(node, numAnimations, parentNode);
}

hcTransformationNode::hcTransformationNode(const hcTransformationNode &other) :
    hcNode(),                       // the tree copied by copyTree(), as transformation nodes
    transform(other.transform)
{
    copyTree(other);
}

hcTransformationNode &hcTransformationNode::operator=(const hcTransformationNode &other){

    if(this == &other)
        return *this;

    hcNode *const keepParent = parent;
    hcNode::clear();
    parent      = keepParent;
    animationMap.clear();
    bonePtr     = nullptr;
    transform   = other.transform;
    copyTree(other);

    return *this;
}

std::unique_ptr<hcNode> hcTransformationNode::clone() const{

    return std::make_unique<hcTransformationNode>(*this);
}

void hcTransformationNode::copyTree(const hcTransformationNode &other){

    name        = other.name;
    children.reserve(other.children.size());

    for(const auto &otherChild : other.children)
    {
        auto child      = std::make_unique<hcTransformationNode>(*static_cast<const hcTransformationNode*>(otherChild.get()));
        child->parent   = this;
        children.push_back(std::move(child));
    }
}

void hcTransformationNode::initTreeFromAssimp(const aiNode &node, uint numAnimations, hcNode *parentNode){

    hcNode::clear();
    animationMap.clear();
    bonePtr = nullptr;

    this->name			= std::string(node.mName.data);
    this->parent        = parentNode;
    this->transform.set(node.mTransformation);
    this->children.reserve(node.mNumChildren);
    this->animationMap.init(numAnimations);

    for(uint i=0;i<node.mNumChildren;++i)
        children.push_back(std::make_unique<hcTransformationNode>(*node.mChildren[i], numAnimations, this));
}

void hcTransformationNode::computeAnimationTF(
        double animationTime, const hcAnimation &animation, const Matrix4x4 &parentTF, const Matrix4x4 &globalInverseTF) const{

    Matrix4x4 nodeTF(transform);
    const hcAnimNode *animNode = animationMap.getOtherObject(animation);

    if(animNode != nullptr)     // if there are keyframes for this node, they replace its own transformation
    {
        Vec3D scaling;
        Vec3D trans;
        hcQuaternion rot;

        animNode->compInterpScaling(animationTime, scaling);
        animNode->compInterpRotation(animationTime, rot);
        animNode->compInterpTranslation(animationTime, trans);

        nodeTF.scaleRotTrans(scaling, rot, trans);
    }

    nodeTF = parentTF * nodeTF;     // append the new orientation to the parent's

    if(bonePtr != nullptr)          // this node moves a bone: its final transformation, for the vertices it moves
    {
    	bonePtr->finalAnimTF = bonePtr->boneOffset;
    	bonePtr->finalAnimTF = nodeTF * bonePtr->finalAnimTF;
    	bonePtr->finalAnimTF = globalInverseTF * bonePtr->finalAnimTF;
    }

    for(const auto &child : children)
        static_cast<const hcTransformationNode &>(*child).computeAnimationTF(animationTime, animation, nodeTF, globalInverseTF);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcBone
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcBone::hcBone(const hcBone &other) :
    name(other.name),
    tfNode(other.tfNode),
    vertexIDs(other.vertexIDs),
    weights(other.weights),
    boneOffset(other.boneOffset),
    finalAnimTF(other.finalAnimTF)
{
    attach(false);          // a copy does not take the node from the original
}

hcBone::hcBone(const aiBone &bone, uint baseVertexNo, hcTransformationNode *rootTFNode) :
    name(bone.mName.data, bone.mName.length)
{
    boneOffset.set(bone.mOffsetMatrix);

    vertexIDs.reserve(bone.mNumWeights);
    weights.reserve(bone.mNumWeights);
    for(uint i=0;i<bone.mNumWeights;++i)
    {
        vertexIDs.push_back(bone.mWeights[i].mVertexId + baseVertexNo);
        weights.push_back(bone.mWeights[i].mWeight);
    }

    tfNode = findNode(rootTFNode, name);
    if(tfNode == nullptr)
    {
        PRINTERR("bone '" + name + "' has no node of that name in the tree: it will not move");
        return;
    }
    attach(true);
}

hcBone::~hcBone(){

    detach();
}

hcBone &hcBone::operator=(const hcBone &other){

    if(this == &other)
        return *this;

    detach();
    name        = other.name;
    tfNode      = other.tfNode;
    vertexIDs   = other.vertexIDs;
    weights     = other.weights;
    boneOffset  = other.boneOffset;
    finalAnimTF = other.finalAnimTF;
    attach(false);

    return *this;
}

uint hcBone::numWeights() const{

    return static_cast<uint>(vertexIDs.size());
}

void hcBone::attachTo(hcTransformationNode &root){

    detach();
    tfNode = findNode(&root, name);
    if(tfNode == nullptr)
    {
        PRINTERR("bone '" + name + "' has no node of that name in the tree: it will not move");
        return;
    }
    attach(true);
}

void hcBone::attach(bool takeOver){

    if(tfNode != nullptr && (takeOver || tfNode->bonePtr == nullptr))
        tfNode->bonePtr = this;
}

void hcBone::detach(){

    if(tfNode != nullptr && tfNode->bonePtr == this)
        tfNode->bonePtr = nullptr;
}

void hcBone::mergeWithBone(const aiBone &other, uint baseVertexNo){

    if(name != other.mName.C_Str())
    {
        PRINTERR("bone '" + name + "' cannot merge bone '" + other.mName.C_Str() + "': the names differ");
        return;
    }

    for(uint i=0;i<other.mNumWeights;++i)
    {
        vertexIDs.push_back(other.mWeights[i].mVertexId + baseVertexNo);
        weights.push_back(other.mWeights[i].mWeight);
    }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcShaderBoneStructure
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


hcShaderBoneStructure::hcShaderBoneStructure(uint count) :
    numBones(count),
    tfContentData(static_cast<size_t>(count) * floatsPerMatrix, 0.0f),
    finalTFs(count)
{
    pointAtMatrices();
}

hcShaderBoneStructure::hcShaderBoneStructure(const hcShaderBoneStructure &other) :
    numBones(other.numBones),
    tfContentData(other.tfContentData),
    finalTFs(other.finalTFs)
{
    pointAtMatrices();
}

hcShaderBoneStructure &hcShaderBoneStructure::operator=(const hcShaderBoneStructure &other){

    if(this == &other)
        return *this;

    numBones        = other.numBones;
    tfContentData   = other.tfContentData;
    finalTFs        = other.finalTFs;
    pointAtMatrices();

    return *this;
}

void hcShaderBoneStructure::pointAtMatrices(){

    ptrContentOriginal.resize(numBones);
    for(uint i=0;i<numBones;++i)
        ptrContentOriginal[i] = finalTFs[i].content;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAnimation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAnimation::hcAnimation(const aiAnimation &anim, hcTransformationNode *rootTFNode) :
    name(anim.mName.data, anim.mName.length),
    rootNode(rootTFNode),
    duration(anim.mDuration),
    ticksPerSecond(anim.mTicksPerSecond),
    numMeshChannels(anim.mNumMeshChannels)
{
    channels.reserve(anim.mNumChannels);
    for(uint i=0;i<anim.mNumChannels;++i)
        channels.push_back(std::make_unique<hcAnimNode>(*anim.mChannels[i], *rootTFNode));

    registerChannels();
}

hcAnimation::hcAnimation(const hcAnimation &other) :
    name(other.name),
    rootNode(other.rootNode),
    duration(other.duration),
    ticksPerSecond(other.ticksPerSecond),
    numMeshChannels(other.numMeshChannels)
{
    channels.reserve(other.channels.size());
    for(const auto &channel : other.channels)
        channels.push_back(std::make_unique<hcAnimNode>(*channel));

    registerChannels();
}

hcAnimation::~hcAnimation(){

    unregisterChannels();
}

hcAnimation &hcAnimation::operator=(const hcAnimation &other){

    if(this == &other)
        return *this;

    unregisterChannels();
    name            = other.name;
    rootNode        = other.rootNode;
    duration        = other.duration;
    ticksPerSecond  = other.ticksPerSecond;
    numMeshChannels = other.numMeshChannels;
    channels.clear();
    for(const auto &channel : other.channels)
        channels.push_back(std::make_unique<hcAnimNode>(*channel));
    registerChannels();

    return *this;
}

void hcAnimation::attachTo(hcTransformationNode &root){

    unregisterChannels();
    rootNode = &root;
    for(const auto &channel : channels)
    {
        channel->tfNode = findNode(&root, channel->name);
        if(channel->tfNode == nullptr)
            PRINTERR("animation channel '" + channel->name + "' has no node of that name in the tree: it is ignored");
    }
    registerChannels();
}

void hcAnimation::registerChannels(){

    for(const auto &channel : channels)
        if(channel->tfNode != nullptr)
            channel->tfNode->animationMap.appendElement(*this, *channel);
}

void hcAnimation::unregisterChannels(){

    for(const auto &channel : channels)
        if(channel->tfNode != nullptr)
            channel->tfNode->animationMap.removeElement(*this);
}

void hcAnimation::boneTransform(double timeInSec, const Matrix4x4 &globalInverseTF) const{

    if(rootNode == nullptr)
        return;

    Matrix4x4 identity;
    identity.loadIdentity();

    const double timeInTicks  = timeInSec * ticksPerSecond;
    const double animTime     = fmod(timeInTicks, duration);

    rootNode->computeAnimationTF(animTime, *this, identity, globalInverseTF);
}

void hcAnimation::dump(bool complete) const{

    printf("Dumping hcAnimation '%s':\n\n", name.c_str());
    printf("duration:\t%E\n", duration);
    printf("ticksPerSecond:\t%E\n", ticksPerSecond);
    printf("numChannels:\t%zu\n", channels.size());
    printf("numMeshChannels:\t%u\n\n", numMeshChannels);

    if(complete)
    {
        printf("Dumping nodes:\n-------------------------------------------------------\n");
        for(const auto &channel : channels)
            channel->dump(false);
    }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcAnimNode
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcAnimNode::hcAnimNode(const aiNodeAnim &node, hcTransformationNode &rootTFNode) :
    name(node.mNodeName.data, node.mNodeName.length),
    mPreState(node.mPreState),
    mPostState(node.mPostState)
{
    for(uint i=0;i<node.mNumPositionKeys;++i)
    {
        timeTransKeys.push_back(node.mPositionKeys[i].mTime);
        valueTransKeys.emplace_back(node.mPositionKeys[i].mValue.x, node.mPositionKeys[i].mValue.y, node.mPositionKeys[i].mValue.z);
    }

    for(uint i=0;i<node.mNumRotationKeys;++i)
    {
        timeRotKeys.push_back(node.mRotationKeys[i].mTime);
        valueRotKeys.emplace_back(node.mRotationKeys[i].mValue.x,
                                  node.mRotationKeys[i].mValue.y,
                                  node.mRotationKeys[i].mValue.z,
                                  node.mRotationKeys[i].mValue.w);
    }

    for(uint i=0;i<node.mNumScalingKeys;++i)
    {
        timeScaleKeys.push_back(node.mScalingKeys[i].mTime);
        valueScaleKeys.emplace_back(node.mScalingKeys[i].mValue.x, node.mScalingKeys[i].mValue.y, node.mScalingKeys[i].mValue.z);
    }

    tfNode = findNode(&rootTFNode, name);
    if(tfNode == nullptr)
        PRINTERR("animation channel '" + name + "' has no node of that name in the tree: it is ignored");
}

uint hcAnimNode::findIndex(double animTime, std::span<const double> times){

    for (uint i=0 ; i + 1 < times.size() ; ++i)
    {
        if (animTime < times[i+1])
            return i;
    }

    PRINTERR("no key segment contains time " + std::to_string(animTime) + ": are the keys in order?");
    return 0;
}

void hcAnimNode::compInterpScaling(double animTime, Vec3D &scaling) const{

    if(timeScaleKeys.empty())
    {
        PRINTERR("channel '" + name + "' has no scaling keys");
        return;
    }

    if (timeScaleKeys.size() == 1) {
        scaling = valueScaleKeys[0];
        return;
    }

    // outside the keyed time, the end keys hold
    if (animTime <= timeScaleKeys[0]) {
        scaling = valueScaleKeys[0];
        return;
    }
    if (animTime >= timeScaleKeys[timeScaleKeys.size()-1]) {
        scaling = valueScaleKeys[timeScaleKeys.size()-1];
        return;
    }

    const uint ind   = findIndex(animTime, timeScaleKeys);
    const uint ind_p = ind + 1;

    const double deltaT = timeScaleKeys[ind_p] - timeScaleKeys[ind];
    const double factor = (animTime - timeScaleKeys[ind]) / deltaT;

    const Vec3D& start = valueScaleKeys[ind];
    const Vec3D& end   = valueScaleKeys[ind_p];
    scaling = end - start;
    //scaling.minus(start);
    scaling.scale(factor);
    //scaling.plus(start);
    scaling += start;
}

void hcAnimNode::compInterpRotation(double animTime, hcQuaternion &rot) const{

    if(timeRotKeys.empty())
    {
        PRINTERR("channel '" + name + "' has no rotation keys");
        return;
    }

    if (timeRotKeys.size() == 1) {
        rot.set(valueRotKeys[0]);
        return;
    }

    if (animTime <= timeRotKeys[0]) {
        rot.set(valueRotKeys[0]);
        return;
    }
    if (animTime >= timeRotKeys[timeRotKeys.size()-1]) {
        rot.set(valueRotKeys[timeRotKeys.size()-1]);
        return;
    }

    const uint ind   = findIndex(animTime, timeRotKeys);
    const uint ind_p = ind + 1;

    const double deltaT = timeRotKeys[ind_p] - timeRotKeys[ind];
    const double factor = (animTime - timeRotKeys[ind]) / deltaT;

    const hcQuaternion& start = valueRotKeys[ind];
    const hcQuaternion& end   = valueRotKeys[ind_p];

    rot.interpolate(start, end, factor);
    rot.normalize();
}

void hcAnimNode::compInterpTranslation(double animTime, Vec3D &trans) const{

    if(timeTransKeys.empty())
    {
        PRINTERR("channel '" + name + "' has no translation keys");
        return;
    }

    if (timeTransKeys.size() == 1) {
        trans = valueTransKeys[0];
        return;
    }

    if (animTime <= timeTransKeys[0]) {
        trans = valueTransKeys[0];
        return;
    }
    if (animTime >= timeTransKeys[timeTransKeys.size()-1]) {
        trans = valueTransKeys[timeTransKeys.size()-1];
        return;
    }

    const uint ind   = findIndex(animTime, timeTransKeys);
    const uint ind_p = ind + 1;

    const double deltaT = timeTransKeys[ind_p] - timeTransKeys[ind];
    const double factor = (animTime - timeTransKeys[ind]) / deltaT;

    const Vec3D& start = valueTransKeys[ind];
    const Vec3D& end   = valueTransKeys[ind_p];

    trans = end - start;
    //trans.minus(start);
    trans.scale(factor);
    //trans.plus(start);
    trans += start;
}

void hcAnimNode::dump(bool complete) const{

    printf("Dumping hcAnimNode '%s':\n\n", name.c_str());
    printf("Transformation name:\t%s\n", tfNode != nullptr ? tfNode->name.c_str() : "(none)");
    printf("numTransKeys:\t%zu\n", timeTransKeys.size());
    printf("numRotKeys:\t%zu\n", timeRotKeys.size());
    printf("numScaleKeys:\t%zu\n\n", timeScaleKeys.size());

    if(complete)
    {
        printf("Dump translation data:\n\n");
        for(uint i=0;i<timeTransKeys.size();++i)
        {
            printf("timeTransKeys[%u]:\t%E\n", i, timeTransKeys[i]);
            valueTransKeys[i].dump();
        }

        for(uint i=0;i<timeRotKeys.size();++i)
        {
            printf("timeRotKeys[%u]:\t%E\n", i, timeRotKeys[i]);
            valueRotKeys[i].dump();
        }

        for(uint i=0;i<timeScaleKeys.size();++i)
        {
            printf("timeScaleKeys[%u]:\t%E\n", i, timeScaleKeys[i]);
            valueScaleKeys[i].dump();
        }
    }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSkeletalAnimator
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcSkeletalAnimator::init(uint numMaxBones, uint vertexCount, hcTransformationNode *root){

    active          = true;
    rootNode        = root;
    numVertices     = vertexCount;

    boneStructure.init(numMaxBones);        // deletes the bones held so far; they leave their nodes

    vertexBoneID.assign(static_cast<size_t>(numVertices) * NUM_BONES_PER_VERTEX, 0u);
    vertexBoneWeight.assign(static_cast<size_t>(numVertices) * NUM_BONES_PER_VERTEX, 0.0f);
}

void hcSkeletalAnimator::attachTo(hcTransformationNode &root){

    rootNode = &root;
    for(uint i=0;i<boneStructure.numMaxSlots;++i)
        if(boneStructure.occupied[i])
            boneStructure.elements[i]->attachTo(root);
}

int hcSkeletalAnimator::appendBone(const aiBone &bone, uint baseVertexNo){

    for(uint i=0;i<boneStructure.numMaxSlots;++i)
        if(boneStructure.occupied[i])
            if(boneStructure.elements[i]->name == bone.mName.C_Str())
            {
                boneStructure.elements[i]->mergeWithBone(bone, baseVertexNo);
                return static_cast<int>(i);
            }

    auto newBone = std::make_unique<hcBone>(bone, baseVertexNo, rootNode);
    return boneStructure.appendElement(*newBone.release());        // the hcSetStorage owns it from here
}

void hcSkeletalAnimator::loadVertexBoneData(){

    for(uint i=0;i<boneStructure.numMaxSlots;++i)
        if(boneStructure.occupied[i])
            for(uint j=0;j<boneStructure[i].numWeights();++j)
            {
                const uint vertexID   = boneStructure[i].vertexIDs[j];
                const float weight    = boneStructure[i].weights[j];

                appendVertexBoneData(vertexID, i, weight);
            }
}

int hcSkeletalAnimator::appendVertexBoneData(uint vertexID, uint boneID, float weight){

    if(vertexID >= numVertices)
    {
        PRINTERR("vertex " + std::to_string(vertexID) + " is beyond the skeleton's " + std::to_string(numVertices) + " vertices");
        return -1;
    }

    for(uint i=0;i<NUM_BONES_PER_VERTEX;++i)
    {
        const uint index = vertexID * NUM_BONES_PER_VERTEX + i;
        if(vertexBoneWeight[index] == 0.0)
        {
            vertexBoneID[index]     = boneID;
            vertexBoneWeight[index] = weight;
            return static_cast<int>(i);
        }
    }

    PRINTERR("vertex " + std::to_string(vertexID) + " is moved by more than " + std::to_string(NUM_BONES_PER_VERTEX)
             + " bones: the shaders take " + std::to_string(NUM_BONES_PER_VERTEX));
    return -1;
}
