// Characterization tests for engine/skeleton — skeletal animation built from Assimp's data: a tree of
// transformation nodes, bones with their vertex weights, animations of keyframes, and the skeletal animator
// that collects per-vertex bone data for the shaders (engine/hcDObject3D, engine/hcDFragmentND). They pin
// today's behaviour before the refactoring; the unit had no tests.
//
// The model is built in memory: root -> arm -> hand, the arm translated by (0, 1, 0); a bone on the arm;
// an animation "walk" of 10 ticks at 25 ticks a second that moves the arm from (0, 0, 0) to (2, 0, 0).

#include <gtest/gtest.h>

#include <assimp/scene.h>

#include <cmath>
#include <string>
#include <type_traits>
#include <utility>

#include "engine/skeleton.h"
#include "engine/hcConstants.h"

namespace {

// Assimp's destructors free what they point to, so the parts are made with new, as the importer does
struct Model
{
	aiNode *root = new aiNode("root");
	aiNode *arm = new aiNode("arm");
	aiNode *hand = new aiNode("hand");

	Model()
	{
		root->mNumChildren = 1;
		root->mChildren = new aiNode *[1]{arm};
		arm->mParent = root;
		arm->mNumChildren = 1;
		arm->mChildren = new aiNode *[1]{hand};
		hand->mParent = arm;
		aiMatrix4x4::Translation(aiVector3D(0, 1, 0), arm->mTransformation);
	}
	~Model() { delete root; }
};

void setBone(aiBone &b, const char *name, std::initializer_list<aiVertexWeight> weights)
{
	b.mName = aiString(name);
	b.mNumWeights = static_cast<unsigned>(weights.size());
	b.mWeights = new aiVertexWeight[weights.size()];
	unsigned i = 0;
	for (const auto &w : weights)
		b.mWeights[i++] = w;
}

// a channel for `node` whose translation goes through the given keys; rotation identity, scale 1
aiNodeAnim *channel(const char *node, std::initializer_list<aiVectorKey> positions)
{
	auto *c = new aiNodeAnim;
	c->mNodeName = aiString(node);
	c->mNumPositionKeys = static_cast<unsigned>(positions.size());
	c->mPositionKeys = new aiVectorKey[positions.size()];
	unsigned i = 0;
	for (const auto &k : positions)
		c->mPositionKeys[i++] = k;
	c->mNumRotationKeys = 1;
	c->mRotationKeys = new aiQuatKey[1]{aiQuatKey(0.0, aiQuaternion(1, 0, 0, 0))};
	c->mNumScalingKeys = 1;
	c->mScalingKeys = new aiVectorKey[1]{aiVectorKey(0.0, aiVector3D(1, 1, 1))};
	return c;
}

void setWalk(aiAnimation &a)
{
	a.mName = aiString("walk");
	a.mDuration = 10.0;
	a.mTicksPerSecond = 25.0;
	a.mNumChannels = 1;
	a.mChannels = new aiNodeAnim *[1]{channel("arm", {aiVectorKey(0.0, aiVector3D(0, 0, 0)), aiVectorKey(10.0, aiVector3D(2, 0, 0))})};
}

template<class F>
std::string stdoutOf(F &&f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double eps = 1E-12)
{
	for (uint i = 0; i < 3; ++i)
		if (!(std::fabs(a[i] - b[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i];
	return ::testing::AssertionSuccess();
}

}	// namespace

//____the node tree_______________________________________________________________________

TEST(skeleton, TheTreeFollowsAssimps)
{
	Model m;
	const hcTransformationNode tree(*m.root, 1, nullptr);
	EXPECT_EQ(tree.name, "root");
	ASSERT_EQ(tree.children.size(), 1u);
	const auto &arm = *static_cast<hcTransformationNode *>(tree.children[0].get());
	EXPECT_EQ(arm.name, "arm");
	EXPECT_EQ(arm.parent, &tree);
	EXPECT_EQ(arm.transform.content[7], 1.0)	<< "the translation's y, row-major";
	EXPECT_EQ(arm.bonePtr, nullptr);
	std::string hand = "hand";
	EXPECT_EQ(tree.findNodeByName(hand)->name, "hand");
}

//____bones______________________________________________________________________________

TEST(skeleton, ABone)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f), aiVertexWeight(2, 0.5f)});
	const hcBone bone(b, 10, &tree);
	EXPECT_EQ(bone.name, "arm");
	ASSERT_EQ(bone.numWeights(), 2u);
	EXPECT_EQ(bone.vertexIDs[1], 12u)	<< "offset by the mesh's first vertex";
	EXPECT_EQ(bone.weights[1], 0.5f);
	std::string arm = "arm";
	EXPECT_EQ(bone.tfNode, tree.findNodeByName(arm));
	EXPECT_EQ(bone.tfNode->bonePtr, &bone)	<< "the node points back at it";
}

TEST(skeleton, NamesOfAnyLength)
{
	// B6: names were strncpy'd into char[100] with Assimp's length, which goes to 1023
	const std::string longName(300, 'n');
	aiNode *root = new aiNode(longName);
	hcTransformationNode tree(*root, 1, nullptr);
	aiBone b;
	setBone(b, longName.c_str(), {aiVertexWeight(0, 1.0f)});
	const hcBone bone(b, 0, &tree);
	EXPECT_EQ(bone.name, longName);
	EXPECT_EQ(bone.tfNode, &tree)	<< "found by its whole name";
	aiAnimation a;
	setWalk(a);
	a.mName = aiString(longName);
	a.mChannels[0]->mNodeName = aiString(longName);
	const hcAnimation anim(a, &tree);
	EXPECT_EQ(anim.name, longName);
	EXPECT_EQ(anim.channels[0]->name, longName);
	testing::internal::CaptureStdout();
	anim.channels[0]->dump();		// B10: printed the node's std::string through %s
	EXPECT_NE(testing::internal::GetCapturedStdout().find("Transformation name:\t" + longName), std::string::npos);
	delete root;
}

TEST(skeleton, BonesMergeByName)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b, more, other;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	setBone(more, "arm", {aiVertexWeight(3, 0.25f)});
	setBone(other, "hand", {aiVertexWeight(4, 1.0f)});
	hcBone bone(b, 0, &tree);
	bone.mergeWithBone(more, 100);
	ASSERT_EQ(bone.numWeights(), 2u);
	EXPECT_EQ(bone.vertexIDs[1], 103u);
	testing::internal::CaptureStderr();
	bone.mergeWithBone(other, 0);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("the names differ"), std::string::npos);
	EXPECT_EQ(bone.numWeights(), 2u);
}

TEST(skeleton, ABoneBeyondVertex9977)
{
	// B5: a debugging limit left in the constructor called exit(1) for any vertex ID above 9977
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(9978, 1.0f)});
	const hcBone bone(b, 0, &tree);
	EXPECT_EQ(bone.vertexIDs[0], 9978u)	<< "was exit(1)";
}

TEST(skeleton, ABoneWithoutANodeIsReported)
{
	// B5: the node was looked up by name and dereferenced unchecked — a crash
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "tail", {aiVertexWeight(0, 1.0f)});
	testing::internal::CaptureStderr();
	const hcBone bone(b, 0, &tree);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no node of that name"), std::string::npos);
	EXPECT_EQ(bone.tfNode, nullptr);
}

TEST(skeleton, AChannelWithoutANodeIsIgnored)
{
	// B5: the animation registered the channel in its node unchecked
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	a.mChannels[0]->mNodeName = aiString("tail");
	testing::internal::CaptureStderr();
	hcAnimation anim(a, &tree);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("it is ignored"), std::string::npos);
	EXPECT_EQ(anim.channels[0]->tfNode, nullptr);
	Matrix4x4 identity;
	identity.loadIdentity();
	anim.boneTransform(0.2, identity);		// nothing to animate, nothing to crash
}

TEST(skeleton, AVertexBeyondTheSkeletonIsRefused)
{
	// B5: the slots were written unchecked, past the arrays
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	hcSkeletalAnimator skeleton;
	skeleton.init(1, 2, &tree);
	testing::internal::CaptureStderr();
	EXPECT_EQ(skeleton.appendVertexBoneData(2, 0, 1.0f), -1);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("beyond the skeleton's 2 vertices"), std::string::npos);
}

//____animation_________________________________________________________________________

TEST(skeleton, AnAnimation)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	const hcAnimation anim(a, &tree);
	EXPECT_EQ(anim.name, "walk");
	EXPECT_EQ(anim.duration, 10.0);
	EXPECT_EQ(anim.ticksPerSecond, 25.0);
	ASSERT_EQ(anim.channels.size(), 1u);
	std::string arm = "arm";
	auto *armNode = static_cast<hcTransformationNode *>(tree.findNodeByName(arm));
	EXPECT_EQ(anim.channels[0]->tfNode, armNode);
	EXPECT_EQ(armNode->animationMap.getOtherObject(anim), anim.channels[0].get())	<< "registered in its node";
}

TEST(skeleton, AnAnimationWithMeshChannels)
{
	// B1: the loop meant to fill the mesh channels tested the count instead of `i <` it, so with any mesh
	// channel it wrote past its array until it crashed. Mesh animation is not supported: they are counted
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	a.mNumMeshChannels = 2;
	a.mMeshChannels = new aiMeshAnim *[2]{new aiMeshAnim, new aiMeshAnim};
	const hcAnimation anim(a, &tree);
	EXPECT_EQ(anim.numMeshChannels, 2u);
	EXPECT_EQ(anim.channels.size(), 1u);
}

TEST(skeleton, KeyframesInterpolateLinearly)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	hcAnimation anim(a, &tree);
	hcAnimNode &arm = *anim.channels[0];
	Vec3D t, s;
	arm.compInterpTranslation(5.0, t);
	EXPECT_TRUE(near(t, Vec3D(1.0, 0.0, 0.0)));
	arm.compInterpTranslation(2.5, t);
	EXPECT_TRUE(near(t, Vec3D(0.5, 0.0, 0.0)));
	arm.compInterpScaling(5.0, s);
	EXPECT_TRUE(near(s, Vec3D(1.0, 1.0, 1.0)))	<< "one key: held";
	hcQuaternion q(0, 0, 0, 0);
	arm.compInterpRotation(5.0, q);
	EXPECT_EQ(q[3], 1.0);
}

TEST(skeleton, OutsideItsKeysAChannelHoldsTheEndKeys)
{
	// B9: findIndex found no segment at or past the last key, reported "Index not found" and answered 0,
	// so the first segment was extrapolated: keys (5: 0), (10: 2), (20: 2) gave 5 at 25. The end keys hold
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	a.mName = aiString("hold");
	a.mDuration = 30.0;
	a.mTicksPerSecond = 1.0;
	a.mNumChannels = 1;
	a.mChannels = new aiNodeAnim *[1]{channel("arm", {aiVectorKey(5.0, aiVector3D(0, 0, 0)), aiVectorKey(10.0, aiVector3D(2, 0, 0)),
												   aiVectorKey(20.0, aiVector3D(2, 0, 0))})};
	hcAnimation anim(a, &tree);
	Vec3D t;
	const std::string out = stdoutOf([&] { anim.channels[0]->compInterpTranslation(25.0, t); });
	EXPECT_EQ(out, "")								<< "was 'Index not found'";
	EXPECT_TRUE(near(t, Vec3D(2.0, 0.0, 0.0)))		<< "was 5";
	anim.channels[0]->compInterpTranslation(20.0, t);
	EXPECT_TRUE(near(t, Vec3D(2.0, 0.0, 0.0)))		<< "exactly at the last key";
	anim.channels[0]->compInterpTranslation(2.0, t);
	EXPECT_TRUE(near(t, Vec3D(0.0, 0.0, 0.0)))		<< "before the first: was extrapolated backwards, -1.2";
	anim.channels[0]->compInterpTranslation(7.5, t);
	EXPECT_TRUE(near(t, Vec3D(1.0, 0.0, 0.0)))		<< "inside, unchanged";
}

TEST(skeleton, BoneTransformOfAnAnimatedBone)
{
	// at 0.2 s, 5 ticks, the arm is translated by (1, 0, 0) — the animation replaces its own (0, 1, 0);
	// the bone's final transformation is globalInverse * (root * arm) * offset, here the translation
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	hcBone bone(b, 0, &tree);
	aiAnimation a;
	setWalk(a);
	hcAnimation anim(a, &tree);
	Matrix4x4 identity;
	identity.loadIdentity();
	anim.boneTransform(0.2, identity);
	const Vec4D moved = bone.finalAnimTF * Vec4D(0.0, 0.0, 0.0, 1.0);
	EXPECT_NEAR(moved[0], 1.0, 1E-12);
	EXPECT_NEAR(moved[1], 0.0, 1E-12);

	anim.boneTransform(0.6, identity);	// 15 ticks: 5 into the second loop
	EXPECT_NEAR((bone.finalAnimTF * Vec4D(0.0, 0.0, 0.0, 1.0))[0], 1.0, 1E-12)	<< "the animation loops";
}

//____the skeletal animator______________________________________________________________

TEST(skeleton, TheAnimatorCollectsVertexBoneData)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone arm, armAgain, hand;
	setBone(arm, "arm", {aiVertexWeight(0, 1.0f), aiVertexWeight(2, 0.5f)});
	setBone(armAgain, "arm", {aiVertexWeight(1, 0.25f)});
	setBone(hand, "hand", {aiVertexWeight(2, 0.5f)});
	hcSkeletalAnimator skeleton;
	EXPECT_FALSE(skeleton.active);
	skeleton.init(4, 8, &tree);
	EXPECT_TRUE(skeleton.active);
	EXPECT_EQ(skeleton.appendBone(arm, 0), 0);
	EXPECT_EQ(skeleton.appendBone(hand, 0), 1);
	EXPECT_EQ(skeleton.appendBone(armAgain, 4), 0)		<< "merged into the bone of the same name";
	skeleton.loadVertexBoneData();

	EXPECT_EQ(skeleton.vertexBoneID[0 * 4], 0u);
	EXPECT_EQ(skeleton.vertexBoneWeight[0 * 4], 1.0f);
	EXPECT_EQ(skeleton.vertexBoneWeight[5 * 4], 0.25f)	<< "vertex 1 of the second mesh";
	EXPECT_EQ(skeleton.vertexBoneID[2 * 4 + 1], 1u)		<< "vertex 2's second bone";
	EXPECT_EQ(skeleton.vertexBoneWeight[3 * 4], 0.0f);
}

TEST(skeleton, AtMostFourBonesAVertex)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	hcSkeletalAnimator skeleton;
	skeleton.init(1, 2, &tree);
	for (uint b = 0; b < 4; ++b)
		EXPECT_EQ(skeleton.appendVertexBoneData(1, b, 0.25f), static_cast<int>(b));
	testing::internal::CaptureStderr();
	EXPECT_EQ(skeleton.appendVertexBoneData(1, 4, 0.25f), -1);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("more than 4 bones"), std::string::npos);
}

//____the rest__________________________________________________________________________

TEST(skeleton, VertexBoneDataStartsEmpty)
{
	const hcVertexBoneData d;
	for (uint i = 0; i < NUM_BONES_PER_VERTEX; ++i)
	{
		EXPECT_EQ(d.IDs[i], 0u);
		EXPECT_EQ(d.weights[i], 0.0f);
	}
}

TEST(skeleton, TheShaderBoneStructureKeepsItsMatricesApart)
{
	// pinned: meant to lay the matrices out in one array for the GPU (tfContentData); its own TODO says
	// that is not working — each matrix keeps its own storage, and ptrContentOriginal points at it
	const hcShaderBoneStructure s(3);
	EXPECT_EQ(s.numBones, 3u);
	for (uint i = 0; i < 3; ++i)
		EXPECT_EQ(s.ptrContentOriginal[i], s.finalTFs[i].content);
	EXPECT_NE(s.finalTFs[0].content, s.tfContentData.data());
}

//____copies (decided: re-registering)____________________________________________________

static_assert(!std::is_trivially_copyable_v<hcBone>, "a bone registers itself in its node");

TEST(skeleton, ACopiedTreeIsATreeOfTransformationNodes)
{
	// B12: the copy went through hcNode's, which cloned the children as plain hcNodes (and loses the
	// subtrees: refactor/BUGS.md, hcNode)
	Model m;
	const hcTransformationNode tree(*m.root, 1, nullptr);
	const hcTransformationNode copy(tree);
	EXPECT_EQ(copy.name, "root")	<< "names kept: bones and channels find their nodes by them";
	ASSERT_EQ(copy.children.size(), 1u);
	const auto *arm = dynamic_cast<const hcTransformationNode *>(copy.children[0].get());
	ASSERT_NE(arm, nullptr)			<< "a transformation node, not a plain hcNode";
	EXPECT_EQ(arm->parent, &copy);
	EXPECT_EQ(arm->transform.content[7], 1.0);
	ASSERT_EQ(arm->children.size(), 1u)	<< "the subtree is there";
	EXPECT_EQ(arm->children[0]->name, "hand");
	EXPECT_NE(arm, tree.children[0].get());
	EXPECT_EQ(arm->bonePtr, nullptr)	<< "bones and animations are not copied with the tree";
}

TEST(skeleton, ABoneCopyDoesNotTakeTheNodeFromItsOriginal)
{
	// a node holds one bone: a copy registers only where the node is free, so copying never changes what
	// the original model animates
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	const hcBone bone(b, 0, &tree);
	hcTransformationNode *arm = bone.tfNode;
	{
		const hcBone copy(bone);		// B4: the copy constructor only printed 'not implemented'
		EXPECT_EQ(copy.numWeights(), 1u);
		EXPECT_EQ(copy.tfNode, arm);
		EXPECT_EQ(arm->bonePtr, &bone)	<< "still the original's";
	}
	EXPECT_EQ(arm->bonePtr, &bone)		<< "the copy did not hold it, and did not clear it";
	const hcBone none;					// the default constructor was a stub too
	EXPECT_EQ(none.tfNode, nullptr);
}

TEST(skeleton, ADestroyedBoneLeavesItsNode)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	hcTransformationNode *arm = nullptr;
	{
		const hcBone bone(b, 0, &tree);
		arm = bone.tfNode;
		ASSERT_EQ(arm->bonePtr, &bone);
		const hcBone copy(bone);
	}
	EXPECT_EQ(arm->bonePtr, nullptr)	<< "it used to stay, dangling, for the next animation to write through";
}

TEST(skeleton, ACopiedAnimationRegistersItsChannels)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	const hcAnimation anim(a, &tree);
	hcTransformationNode *arm = anim.channels[0]->tfNode;
	{
		const hcAnimation copy(anim);
		EXPECT_EQ(arm->animationMap.getOtherObject(copy), copy.channels[0].get());
		EXPECT_NE(copy.channels[0].get(), anim.channels[0].get())	<< "the channels are copied";
		EXPECT_EQ(arm->animationMap.getOtherObject(anim), anim.channels[0].get())	<< "both are registered";
	}
	EXPECT_EQ(arm->animationMap.numOccupiedSlots, 1u)	<< "the destroyed copy left; entries used to stay, dangling";
}

TEST(skeleton, AttachingToACopiedTree)
{
	// copying a model: copy the tree, copy the bone and the animation, attach them to the copy
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	hcBone bone(b, 0, &tree);
	aiAnimation a;
	setWalk(a);
	hcAnimation anim(a, &tree);

	hcTransformationNode treeCopy(tree);
	hcBone boneCopy(bone);
	hcAnimation animCopy(anim);
	boneCopy.attachTo(treeCopy);
	animCopy.attachTo(treeCopy);
	EXPECT_EQ(bone.tfNode->bonePtr, &bone)			<< "the original model is untouched";
	EXPECT_EQ(boneCopy.tfNode->bonePtr, &boneCopy);
	EXPECT_EQ(boneCopy.tfNode->parent, &treeCopy);

	Matrix4x4 identity;
	identity.loadIdentity();
	animCopy.boneTransform(0.2, identity);
	EXPECT_NEAR((boneCopy.finalAnimTF * Vec4D(0.0, 0.0, 0.0, 1.0))[0], 1.0, 1E-12)	<< "the copied model moves";
}

TEST(skeleton, ACopiedAnimatorBringsItsBones)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	hcSkeletalAnimator skeleton;
	skeleton.init(2, 4, &tree);
	skeleton.appendBone(b, 0);
	skeleton.loadVertexBoneData();

	hcTransformationNode treeCopy(tree);						// first: a tree outlives the animator using it
	hcSkeletalAnimator copy(skeleton);
	EXPECT_EQ(copy.vertexBoneWeight, skeleton.vertexBoneWeight);
	EXPECT_NE(&copy.boneStructure[0], &skeleton.boneStructure[0])				<< "the bones are copied";
	EXPECT_EQ(skeleton.boneStructure[0].tfNode->bonePtr, &skeleton.boneStructure[0])	<< "the original keeps its node";

	copy.attachTo(treeCopy);
	EXPECT_EQ(copy.rootNode, &treeCopy);
	EXPECT_EQ(copy.boneStructure[0].tfNode->bonePtr, &copy.boneStructure[0])	<< "attached to the copied tree";
}

TEST(skeleton, TheShaderBoneStructurePointsAtItsOwnMatrices)
{
	const hcShaderBoneStructure s(2);
	const hcShaderBoneStructure copy(s);
	EXPECT_EQ(copy.ptrContentOriginal[1], copy.finalTFs[1].content)	<< "not at the original's";
	EXPECT_EQ(copy.tfContentData.size(), 32u);
	hcShaderBoneStructure moved(std::move(const_cast<hcShaderBoneStructure &>(copy)));
	EXPECT_EQ(moved.ptrContentOriginal[0], moved.finalTFs[0].content)		<< "a move keeps the elements";
}

//____the documented contract______________________________________________________________

static_assert(NUM_BONES_PER_VERTEX == 4, "a constant now, not a macro");

TEST(skeleton, RotationIsInterpolatedSpherically)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	auto &c = *a.mChannels[0];
	delete[] c.mRotationKeys;
	c.mNumRotationKeys = 2;
	const double s45 = std::sqrt(0.5);
	c.mRotationKeys = new aiQuatKey[2]{aiQuatKey(0.0, aiQuaternion(1, 0, 0, 0)), aiQuatKey(10.0, aiQuaternion(s45, 0, 0, s45))};
	const hcAnimation anim(a, &tree);
	hcQuaternion q;
	anim.channels[0]->compInterpRotation(5.0, q);
	EXPECT_NEAR(q[2], std::sin(PI / 8), 1E-6)		<< "halfway to 90 degrees about z: 45";
	EXPECT_NEAR(q[3], std::cos(PI / 8), 1E-6);
	anim.channels[0]->compInterpRotation(12.0, q);
	EXPECT_NEAR(q[2], s45, 1E-6)					<< "the last key holds";
}

TEST(skeleton, WithoutARateTimeStandsStill)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone b;
	setBone(b, "arm", {aiVertexWeight(0, 1.0f)});
	const hcBone bone(b, 0, &tree);
	aiAnimation a;
	setWalk(a);
	a.mTicksPerSecond = 0.0;			// Assimp's "not given"
	const hcAnimation anim(a, &tree);
	Matrix4x4 identity;
	identity.loadIdentity();
	anim.boneTransform(3.7, identity);
	EXPECT_NEAR((bone.finalAnimTF * Vec4D(0.0, 0.0, 0.0, 1.0))[0], 0.0, 1E-12)	<< "the first pose";
}

TEST(skeleton, AChannelWithoutKeysOfAKindLeavesTheValue)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiAnimation a;
	setWalk(a);
	auto &c = *a.mChannels[0];
	delete[] c.mScalingKeys;
	c.mScalingKeys = nullptr;
	c.mNumScalingKeys = 0;
	const hcAnimation anim(a, &tree);
	Vec3D s(7.0, 7.0, 7.0);
	testing::internal::CaptureStderr();
	anim.channels[0]->compInterpScaling(1.0, s);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no scaling keys"), std::string::npos);
	EXPECT_TRUE(near(s, Vec3D(7.0, 7.0, 7.0)));
}

TEST(skeleton, AssigningATreeKeepsItsParent)
{
	Model m;
	const hcTransformationNode source(*m.root, 1, nullptr);
	hcTransformationNode parent;
	hcTransformationNode target;
	target.parent = &parent;
	target = source;
	EXPECT_EQ(target.parent, &parent);
	EXPECT_EQ(target.name, "root");
	ASSERT_EQ(target.children.size(), 1u);
	EXPECT_EQ(target.children[0]->parent, &target);
	const std::unique_ptr<hcNode> clone(source.clone());
	EXPECT_NE(dynamic_cast<hcTransformationNode *>(clone.get()), nullptr);
}

TEST(skeleton, AssigningABoneOrAnAnimation)
{
	Model m;
	hcTransformationNode tree(*m.root, 1, nullptr);
	aiBone ba, bh;
	setBone(ba, "arm", {aiVertexWeight(0, 1.0f)});
	setBone(bh, "hand", {aiVertexWeight(1, 1.0f)});
	const hcBone arm(ba, 0, &tree);
	hcBone hand(bh, 0, &tree);
	hcTransformationNode *handNode = hand.tfNode;
	hand = arm;
	EXPECT_EQ(hand.name, "arm");
	EXPECT_EQ(handNode->bonePtr, nullptr)		<< "it left the hand";
	EXPECT_EQ(arm.tfNode->bonePtr, &arm)		<< "and did not take the arm";

	aiAnimation a;
	setWalk(a);
	const hcAnimation walk(a, &tree);
	hcAnimation other;
	other = walk;
	EXPECT_EQ(arm.tfNode->animationMap.getOtherObject(other), other.channels[0].get());
	EXPECT_EQ(arm.tfNode->animationMap.numOccupiedSlots, 2u);
}
