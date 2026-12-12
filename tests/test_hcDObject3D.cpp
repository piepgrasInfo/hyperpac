// Characterization tests for engine/hcDObject3D — the 3D object (fragments, textures, a model transformation, and
// the parked mesh pipeline: loading with assimp, exporting as OBJ, a skeleton and animations) and the compound
// objects the star system is made of (hcDCompoundObject3D, whose parts are hcDObject3D wrapped in
// hcDCompoundFragment3D). Written before the refactoring, against the code as it was
// (refactor/units/engine/hcDObject3D/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (the plan and refactor/BUGS.md).
//
// Objects make textures and hold uploaded fragments: the tests run in a GL context without a display
// (tests/support/headlessGL.h), and are skipped where there is none. The copied compounds' tests are UBSan's watch
// on O3D1: a copied fragment, a base fragment, was read through fragmentAt as an hcDFragment3D
// (refactor/units/engine/hcDObject3D/fragmentAt-downcast.pdf).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDObject3D.h"
#include "engine/hcDFragment3D.h"
#include "engine/hcTools.h"

#include <assimp/scene.h>

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {

using Fragment = hcDFragmentND<3, 9>;

const uint orange	= char2RGBA8(255, 128, 0, 255);
const uint blue		= char2RGBA8(0, 0, 255, 255);

hcDSphere3D *sphere(uint colour, float radius = 0.5f)
{
	auto *fragment = new hcDSphere3D(Vec3D(0.0, 0.0, 0.0), radius);
	fragment->drawOptions.color = colour;
	return fragment;
}

std::vector<uint> vertexBits(const Fragment &frag)
{
	std::vector<uint> bits(frag.numVertices * 9);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * 9], frag.vbo_frag_data[i].content, 9 * sizeof(float));
	return bits;
}

uint colourOf(const TextureContainer &textures, uint slot)
{
	return textures[slot].texture_data.at(0);
}

void expectIdentity(const MatrixNxN<4, float> &m)
{
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			EXPECT_EQ(m(i, j), i == j ? 1.0f : 0.0f)												<< "(" << i << ", " << j << ")";
}

template<class F>
std::string printedBy(const F &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::fflush(stdout);
	const std::string err = testing::internal::GetCapturedStderr();
	return testing::internal::GetCapturedStdout() + err;
}

std::string firstLineOf(const std::string &text)
{
	return text.substr(0, text.find('\n'));
}

// a directory of the test's own for files written and read
std::filesystem::path scratch()
{
	const auto dir = std::filesystem::temp_directory_path() / "hyperpac_test_hcDObject3D";
	std::filesystem::create_directories(dir);
	return dir;
}

// a scene as assimp's importer makes it: one mesh per entry of `faces`, each a fan of triangles (or of faces of
// the given size) over its own vertices, one material a mesh, and optionally one animation of the root node.
// Assimp's destructors free what the parts point to, so they are made with new.
struct Scene
{
	aiScene scene;

	explicit Scene(const std::vector<uint> &facesSizes, bool animated = false, const char *texture = nullptr)
	{
		scene.mRootNode		= new aiNode("root");
		scene.mNumMeshes	= static_cast<unsigned>(facesSizes.size());
		scene.mMeshes		= new aiMesh *[facesSizes.size()];
		scene.mNumMaterials	= scene.mNumMeshes;
		scene.mMaterials	= new aiMaterial *[facesSizes.size()];
		for (unsigned m = 0; m < scene.mNumMeshes; ++m)
		{
			const unsigned n = facesSizes[m];
			auto *mesh				= new aiMesh;
			mesh->mNumVertices		= n;
			mesh->mVertices			= new aiVector3D[n];
			mesh->mNormals			= new aiVector3D[n];
			mesh->mTextureCoords[0]	= new aiVector3D[n];
			mesh->mNumUVComponents[0] = 2;
			for (unsigned i = 0; i < n; ++i)
			{
				mesh->mVertices[i]			= aiVector3D(static_cast<float>(i), static_cast<float>(m), 0.5f);
				mesh->mNormals[i]			= aiVector3D(0, 0, 1);
				mesh->mTextureCoords[0][i]	= aiVector3D(0.25f * static_cast<float>(i), 0.5f, 0);
			}
			mesh->mNumFaces		= 1;
			mesh->mFaces		= new aiFace[1];
			mesh->mFaces[0].mNumIndices	= n;
			mesh->mFaces[0].mIndices	= new unsigned[n];
			for (unsigned i = 0; i < n; ++i)
				mesh->mFaces[0].mIndices[i] = i;
			mesh->mMaterialIndex = m;
			scene.mMeshes[m] = mesh;

			auto *material = new aiMaterial;
			if (texture)
			{
				const aiString path(texture);
				material->AddProperty(&path, AI_MATKEY_TEXTURE_DIFFUSE(0));
			}
			scene.mMaterials[m] = material;
		}
		if (animated)
		{
			auto *animation				= new aiAnimation;
			animation->mName			= aiString("turn");
			animation->mDuration		= 10.0;
			animation->mTicksPerSecond	= 25.0;
			auto *channel				= new aiNodeAnim;
			channel->mNodeName			= aiString("root");
			channel->mNumPositionKeys	= 1;
			channel->mPositionKeys		= new aiVectorKey[1]{aiVectorKey(0.0, aiVector3D(0, 0, 0))};
			channel->mNumRotationKeys	= 1;
			channel->mRotationKeys		= new aiQuatKey[1]{aiQuatKey(0.0, aiQuaternion(1, 0, 0, 0))};
			channel->mNumScalingKeys	= 1;
			channel->mScalingKeys		= new aiVectorKey[1]{aiVectorKey(0.0, aiVector3D(1, 1, 1))};
			animation->mNumChannels		= 1;
			animation->mChannels		= new aiNodeAnim *[1]{channel};
			scene.mNumAnimations		= 1;
			scene.mAnimations			= new aiAnimation *[1]{animation};
		}
	}
};

// the lines of a file that start with a prefix
std::vector<std::string> linesOf(const std::filesystem::path &file, const std::string &prefix)
{
	std::ifstream in(file);
	std::vector<std::string> lines;
	for (std::string line; std::getline(in, line);)
		if (line.rfind(prefix, 0) == 0)
			lines.push_back(line);
	return lines;
}

std::vector<double> numbersIn(const std::string &line)
{
	std::istringstream in(line.substr(line.find(' ')));
	std::vector<double> values;
	for (double v; in >> v;)
		values.push_back(v);
	return values;
}

class hcDObject3D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the object

TEST_F(hcDObject3D_, ADefaultObjectHasSixteenEmptySlots)
{
	const hcDObject3D object;
	EXPECT_EQ(object.numMaxSlots, 16u)																<< "the base's default has none";
	EXPECT_EQ(object.numOccupiedSlots, 0u);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	EXPECT_FALSE(object.skeleton.active)															<< "the scene asks it every frame";
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObject3D_, TheModelTransformationIsTheBases)
{
	hcDObject3D object;
	object.TFmodel(0, 3) = 2.0f;
	const hcDObjectND<3, 9> &base = object;
	EXPECT_EQ(base.TFmodel(0, 3), 2.0f);
}

TEST_F(hcDObject3D_, AnObjectFromAFragmentOwnsIt)
{
	hcDSphere3D *fragment = sphere(orange);
	hcDObject3D object(*fragment);
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], fragment);
	EXPECT_EQ(&object.fragmentAt(0), fragment)														<< "appended as itself: a sphere";
	EXPECT_EQ(colourOf(object.texContainer, 0), orange);
	EXPECT_EQ(object.lastOccSlot(), 0u);
	EXPECT_TRUE(object.isOccupied(0));
	EXPECT_FALSE(object.isOccupied(1));
}

TEST_F(hcDObject3D_, ACopyHasItsOwnFragmentsAndTransformations)
{
	hcDObject3D original(*sphere(orange));
	original.TFmodel(1, 3)						= 3.0f;
	original.globalInverseTransformation(0, 0)	= 2.0f;
	const hcDObject3D copy(original);
	ASSERT_EQ(copy.numOccupiedSlots, 1u);
	EXPECT_NE(&copy[0], &original[0]);
	EXPECT_EQ(vertexBits(copy[0]), vertexBits(original[0]));
	EXPECT_NE(copy[0].vao, original[0].vao);
	EXPECT_EQ(copy.TFmodel(1, 3), 3.0f);
	EXPECT_EQ(copy.globalInverseTransformation(0, 0), 2.0f);
	EXPECT_FALSE(copy.skeleton.active);

	hcDObject3D assigned(*sphere(blue));
	assigned = original;
	ASSERT_EQ(assigned.numOccupiedSlots, 1u);
	EXPECT_EQ(vertexBits(assigned[0]), vertexBits(original[0]));
	EXPECT_EQ(assigned.TFmodel(1, 3), 3.0f);
	EXPECT_EQ(assigned.globalInverseTransformation(0, 0), 2.0f);
}

TEST_F(hcDObject3D_, DumpNamesTheClass)
{
	const hcDObject3D object(*sphere(orange));
	EXPECT_EQ(firstLineOf(printedBy([&] { object.dump(); })), "--- Dumping hcDObject3D:");
}

//------------------------------------------------------------------------------------------------------------
// the parked mesh pipeline: loading

TEST_F(hcDObject3D_, AMeshMakesAFragmentOfItsVertices)
{
	Scene model({3, 3});
	hcDObject3D object;
	printedBy([&] { EXPECT_TRUE(object.initFromScene(&model.scene, "models/two.dae")); });

	ASSERT_EQ(object.numOccupiedSlots, 2u);
	for (uint m = 0; m < 2; ++m)
	{
		const Fragment &frag = object[m];
		ASSERT_EQ(frag.numVertices, 3u)																<< "mesh " << m;
		ASSERT_EQ(frag.numIndices, 3u);
		for (uint i = 0; i < 3; ++i)
		{
			EXPECT_EQ(frag.vbo_frag_data[i][0], static_cast<float>(i))								<< "mesh " << m;
			EXPECT_EQ(frag.vbo_frag_data[i][1], static_cast<float>(m));
			EXPECT_EQ(frag.vbo_frag_data[i][3], 0.25f * static_cast<float>(i))						<< "the texture's u";
			EXPECT_EQ(frag.vbo_frag_data[i][7], 1.0f)												<< "the normal's z";
		}
		EXPECT_EQ(frag.drawOptions.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
	}
	ASSERT_EQ(object.texContainer.numOccupiedSlots, 2u)												<< "a texture a material";
	EXPECT_EQ(colourOf(object.texContainer, 0), char2RGBA8(155, 155, 155, 155))					<< "without a map, grey";
	EXPECT_TRUE(object.skeleton.active);
}

TEST_F(hcDObject3D_, AMeshOfOtherFacesIsALineStrip)
{
	Scene model({4});
	hcDObject3D object;
	printedBy([&] { object.initFromScene(&model.scene, "quad.dae"); });
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(object[0].numIndices, 4u);
	EXPECT_EQ(object[0].drawOptions.renderingMode, static_cast<GLuint>(GL_LINE_STRIP));
}

TEST_F(hcDObject3D_, AMaterialsMapIsLookedForNextToTheModel)
{
	Scene model({3}, false, "skin.png");
	hcDObject3D object;
	const std::string printed = printedBy([&] { object.initFromScene(&model.scene, "some/dir/model.dae"); });
	EXPECT_NE(printed.find("some/dir/skin.png"), std::string::npos)								<< printed;
}

TEST_F(hcDObject3D_, AnOBJFileIsLoaded)
{
	const auto file = scratch() / "triangle.obj";
	std::ofstream(file) << "v 0 0 0\nv 1 0 0\nv 0 1 0\nvn 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\nf 1/1/1 2/2/1 3/3/1\n";
	hcDObject3D object;
	printedBy([&] { EXPECT_TRUE(object.loadMesh(file.c_str())); });
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(object[0].numIndices, 3u);
	EXPECT_EQ(object[0].vbo_frag_data[1][0], 1.0f);
	EXPECT_EQ(object[0].vbo_frag_data[2][1], 1.0f);
}

//------------------------------------------------------------------------------------------------------------
// compounds

TEST_F(hcDObject3D_, APartsFragmentsAreTheCompoundsToo)
{
	hcDCompoundObject3D compound;
	auto *part = new hcDObject3D(*sphere(orange));
	part->appendFragment(*sphere(blue, 0.25f));
	ASSERT_GE(compound.appendCompoundFrag(*part), 0);

	ASSERT_EQ(compound.compoundFragments.numOccupiedSlots, 1u);
	const hcDCompoundFragment3D &wrapper = compound.compoundFragments[0];
	EXPECT_EQ(wrapper.object, part);
	EXPECT_EQ(wrapper.compound, &compound);
	EXPECT_TRUE(wrapper.isAppended);
	ASSERT_EQ(wrapper.numFragments, 2u);
	ASSERT_EQ(compound.numOccupiedSlots, 2u);
	for (uint i = 0; i < 2; ++i)
	{
		EXPECT_EQ(wrapper.mapping[2 * i], i);
		EXPECT_EQ(&compound[wrapper.mapping[2 * i + 1]], &(*part)[i])								<< "held by both";
	}
	ASSERT_EQ(compound.texContainer.numOccupiedSlots, 1u)											<< "the part's texture copied";
	EXPECT_EQ(colourOf(compound.texContainer, 0), orange);
	EXPECT_EQ((*part)[0].texturePointer, 0u);
}

TEST_F(hcDObject3D_, BakingPutsThePartsModelIntoItsFragments)
{
	hcDCompoundObject3D compound;
	auto *part = new hcDObject3D(*sphere(orange, 1.0f));											// no homogeneous scale
	compound.appendCompoundFragAtPos(*part, 3);
	(*part)[0].TFfrag(0, 0) = 2.0f;
	compound.compoundFragments[3].TFfrag_bu[0](0, 0) = 2.0f;										// as made
	part->TFmodel.translate(Vec3D(1.0, 0.0, 0.0));
	compound.bakeTF();
	EXPECT_EQ((*part)[0].TFfrag(0, 3), 1.0f);
	EXPECT_EQ((*part)[0].TFfrag(0, 0), 2.0f);
	compound.compoundFragments[3].restoreTFfrag();
	EXPECT_EQ((*part)[0].TFfrag(0, 3), 0.0f);
}

TEST_F(hcDObject3D_, APartIsShownAndHiddenByItsFragments)
{
	hcDCompoundObject3D compound;
	auto *part = new hcDObject3D(*sphere(orange));
	compound.appendCompoundFrag(*part);
	hcDCompoundFragment3D &wrapper = compound.compoundFragments[0];
	EXPECT_TRUE(wrapper.isVisible());
	wrapper.setVisible(false);
	EXPECT_FALSE((*part)[0].drawOptions.visible);
	EXPECT_FALSE(wrapper.isVisible());
}

TEST_F(hcDObject3D_, ARemovedPartIsDestroyedAndAnExtractedOneKept)
{
	hcDCompoundObject3D compound;
	auto *removed	= new hcDObject3D(*sphere(orange));
	auto *extracted	= new hcDObject3D(*sphere(blue));
	compound.appendCompoundFrag(*removed);
	compound.appendCompoundFrag(*extracted);
	ASSERT_EQ(compound.numOccupiedSlots, 2u);

	EXPECT_TRUE(compound.removeCompoundFrag(*removed));
	EXPECT_EQ(compound.compoundFragments.numOccupiedSlots, 1u);
	EXPECT_EQ(compound.numOccupiedSlots, 1u)														<< "its fragments taken out";

	EXPECT_TRUE(compound.extractCompoundFrag(*extracted));
	EXPECT_EQ(compound.numOccupiedSlots, 0u);
	EXPECT_EQ(extracted->numOccupiedSlots, 1u)														<< "kept, with its fragment";
	EXPECT_FALSE(compound.extractCompoundFrag(*extracted))											<< "not in it any more";
	delete extracted;
}

TEST_F(hcDObject3D_, ACompoundDestroysItsParts)
{
	// LeakSanitizer and ASan watch this one under check-asan: every part and fragment freed once
	auto *compound = new hcDCompoundObject3D;
	compound->appendCompoundFrag(*new hcDObject3D(*sphere(orange)));
	compound->appendCompoundFragAtPos(*new hcDObject3D(*sphere(blue)), 5);
	delete compound;
}

TEST_F(hcDObject3D_, ACopiedCompoundHasPartsOfItsOwn)
{
	hcDCompoundObject3D original;
	auto *part = new hcDObject3D(*sphere(orange));
	original.appendCompoundFrag(*part);
	const hcDCompoundObject3D copy(original);
	ASSERT_EQ(copy.compoundFragments.numOccupiedSlots, 1u);
	EXPECT_NE(copy.compoundFragments[0].object, part);
	EXPECT_EQ(copy.numOccupiedSlots, 1u);
	EXPECT_EQ(vertexBits(copy[0]), vertexBits(original[0]));
}

TEST_F(hcDObject3D_, ACompoundDumpNamesItsClass)
{
	const hcDCompoundObject3D compound;
	EXPECT_EQ(firstLineOf(printedBy([&] { compound.dump(); })).rfind("--- Dumping hcDCompoundObject3D:", 0), 0u);
}

//------------------------------------------------------------------------------------------------------------
// the bugs: compounds

TEST_F(hcDObject3D_, ATakenOutPartTakesItsTexturesAlong)
{
	// C1: the textures copied into the compound for a part stayed there, its fragments pointing at them
	hcDCompoundObject3D compound;
	auto *first		= new hcDObject3D(*sphere(orange));
	auto *second	= new hcDObject3D(*sphere(blue));
	compound.appendCompoundFrag(*first);
	compound.appendCompoundFrag(*second);
	ASSERT_EQ(compound.texContainer.numOccupiedSlots, 2u);
	EXPECT_EQ((*second)[0].texturePointer, 1u)														<< "the compound's copy";

	EXPECT_TRUE(compound.extractCompoundFrag(*second));
	EXPECT_EQ(compound.texContainer.numOccupiedSlots, 1u)											<< "its copy gone";
	EXPECT_EQ((*second)[0].texturePointer, 0u)														<< "its own texture again";
	EXPECT_EQ(colourOf(second->texContainer, (*second)[0].texturePointer), blue);
	EXPECT_TRUE(compound.removeCompoundFrag(*first));
	EXPECT_EQ(compound.texContainer.numOccupiedSlots, 0u);
	delete second;
}

TEST_F(hcDObject3D_, ACopiedCompoundHasEachTextureOnce)
{
	// C1: the assignment copied the other's textures, then each part's again
	hcDCompoundObject3D original;
	original.appendCompoundFrag(*new hcDObject3D(*sphere(orange)));
	const hcDCompoundObject3D copy(original);
	EXPECT_EQ(copy.texContainer.numOccupiedSlots, 1u);
	hcDCompoundObject3D assigned;
	assigned.appendCompoundFrag(*new hcDObject3D(*sphere(blue)));
	assigned = original;
	EXPECT_EQ(assigned.texContainer.numOccupiedSlots, 1u);
	EXPECT_EQ(colourOf(assigned.texContainer, assigned[0].texturePointer), orange);
}

TEST_F(hcDObject3D_, APartsTexturesAreMappedBySlot)
{
	// C2: the n-th occupied texture slot was mapped as if it were slot n
	auto *part = new hcDObject3D;
	part->texContainer.addMonoTexture(orange);
	part->texContainer.addMonoTexture(blue);
	part->texContainer.rmTexture(0);																// a hole: blue alone, at 1
	part->appendFragment(*sphere(blue));
	(*part)[0].texturePointer = 1;

	hcDCompoundObject3D compound;
	compound.appendCompoundFrag(*part);
	const uint slot = (*part)[0].texturePointer;
	ASSERT_TRUE(compound.texContainer.isSlotOccupied(slot))											<< "slot " << slot;
	EXPECT_EQ(colourOf(compound.texContainer, slot), blue);
}

TEST_F(hcDObject3D_, APartAppendedAgainLeaksNothing)
{
	// C3: appended again, a part leaked its backup transformations
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nothing leaked before";
	{
		hcDCompoundObject3D compound;
		compound.appendCompoundFrag(*new hcDObject3D(*sphere(orange)));
		hcDCompoundFragment3D &wrapper = compound.compoundFragments[0];
		EXPECT_TRUE(wrapper.appendToCompound(compound));
		EXPECT_EQ(compound.numOccupiedSlots, 1u)													<< "once in it";
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0);
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST_F(hcDObject3D_, APartNotAppendedIsNotVisible)
{
	// C4: isVisible read the mapping of a part that has none
	hcDCompoundObject3D compound;
	compound.appendCompoundFragAtPos(*new hcDObject3D(*sphere(orange)), 2);
	hcDCompoundFragment3D *wrapper = compound.extractCompoundFragFromPos(2);
	ASSERT_NE(wrapper, nullptr);
	EXPECT_FALSE(wrapper->isAppended);
	EXPECT_FALSE(wrapper->isVisible());
	delete wrapper;
}

TEST_F(hcDObject3D_, AnExtractedPartLeavesNothingBehind)
{
	// C5: extracting a part leaked the wrapper it was held in
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nothing leaked before";
	{
		hcDCompoundObject3D compound;
		auto *part = new hcDObject3D(*sphere(orange));
		compound.appendCompoundFrag(*part);
		EXPECT_TRUE(compound.extractCompoundFrag(*part));
		EXPECT_EQ(part->numOccupiedSlots, 1u);
		delete part;
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0);
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST_F(hcDObject3D_, AnAppendedPartIsTakenOverAtAPosition)
{
	// C6: appendCompoundFragAtPos(part, pos) cleared the part's object before taking its fragments out of the
	// compound - a null object for a part still appended, as a part is right after its constructor
	hcDCompoundObject3D compound;
	auto *part = new hcDCompoundFragment3D(*new hcDObject3D(*sphere(orange)), compound);
	ASSERT_TRUE(part->isAppended);
	ASSERT_TRUE(compound.appendCompoundFragAtPos(*part, 4));
	EXPECT_EQ(&compound.compoundFragments[4], part);
	EXPECT_TRUE(part->isAppended);
	EXPECT_EQ(compound.numOccupiedSlots, 1u)														<< "its fragment once";
	EXPECT_EQ(compound.texContainer.numOccupiedSlots, 1u)											<< "its texture once";
}

//------------------------------------------------------------------------------------------------------------
// the bugs: the mesh pipeline

TEST_F(hcDObject3D_, ALoadedObjectsAnimationsAreFreed)
{
	// L1: the animations (malloc and new) were never freed
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)												<< "nothing leaked before";
	{
		Scene model({3}, true);
		hcDObject3D object;
		printedBy([&] { object.initFromScene(&model.scene, "walker.dae"); });
		EXPECT_EQ(object.numAnimations, 1u);
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0);
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST_F(hcDObject3D_, AMaterialsMapIsFoundOnAPathOfAnyLength)
{
	// L2: the map's path was built in a char[1000] - a stack overflow beyond it; and a model named without a
	// directory lent the map its first character
	const std::string dir(1100, 'd');
	Scene model({3}, false, "skin.png");
	hcDObject3D object;
	std::string printed = printedBy([&] { object.initFromScene(&model.scene, (dir + "/model.dae").c_str()); });
	EXPECT_NE(printed.find(dir + "/skin.png"), std::string::npos);

	Scene here({3}, false, "skin.png");
	printed = printedBy([&] { object.initFromScene(&here.scene, "model.dae"); });
	EXPECT_NE(printed.find("skin.png"), std::string::npos)											<< printed;
	EXPECT_EQ(printed.find("mskin.png"), std::string::npos)											<< printed;
}

TEST_F(hcDObject3D_, EachMeshIsColouredByItsMaterial)
{
	// L6: every fragment was coloured by the first material's texture
	Scene model({3, 3});
	hcDObject3D object;
	printedBy([&] { object.initFromScene(&model.scene, "two.dae"); });
	ASSERT_EQ(object.numOccupiedSlots, 2u);
	EXPECT_EQ(object[0].texturePointer, 0u);
	EXPECT_EQ(object[1].texturePointer, 1u)															<< "material 1's";
}

TEST_F(hcDObject3D_, AnExportIsTheMeshAsDrawn)
{
	// E1, E2, E4, E7: read past its arrays (mNumVertices = numIndices), freed new[] with free(), translated the
	// normals, left out the fragment's transformation
	// exported as TFmodel * TFfrag, the order bakeTF() uses: the sphere's radius 0.5 (its homogeneous entry), then
	// the object's translation
	hcDObject3D object(*sphere(orange));
	object.TFmodel.translate(Vec3D(0.0, 2.0, 0.0));
	const auto file = scratch() / "sphere.obj";
	printedBy([&] { EXPECT_EQ(object.exportObj(file.c_str()), 1); });

	const Fragment &frag = object[0];
	const auto positions = linesOf(file, "v ");
	const auto normals = linesOf(file, "vn ");
	const auto faces = linesOf(file, "f ");
	ASSERT_EQ(positions.size(), frag.numVertices);
	ASSERT_EQ(normals.size(), frag.numVertices);
	ASSERT_EQ(faces.size(), frag.numIndices / 3);
	for (uint k = 0; k < frag.numVertices; k += 37)
	{
		const std::vector<double> p = numbersIn(positions[k]);
		const std::vector<double> n = numbersIn(normals[k]);
		ASSERT_EQ(p.size(), 3u);
		EXPECT_NEAR(p[0], 0.5 * frag.vbo_frag_data[k][0], 1e-5)										<< "vertex " << k;
		EXPECT_NEAR(p[1], 0.5 * frag.vbo_frag_data[k][1] + 2.0, 1e-5)								<< "then moved by the model";
		EXPECT_NEAR(n[1], frag.vbo_frag_data[k][6], 1e-5)											<< "a normal is not moved";
	}
	for (const std::string &face : faces)
		for (const double index : numbersIn(face))
			ASSERT_TRUE(index >= 1 && index <= frag.numVertices)									<< face;
}

TEST_F(hcDObject3D_, AnExportLeavesTheObjectAsItWas)
{
	// E3: the model transformation was written into the fragments' vertices
	hcDObject3D object(*sphere(orange));
	object.TFmodel.translate(Vec3D(0.0, 2.0, 0.0));
	const std::vector<uint> before = vertexBits(object[0]);
	printedBy([&] { object.exportObj((scratch() / "unchanged.obj").c_str()); });
	EXPECT_EQ(vertexBits(object[0]), before);
}

TEST_F(hcDObject3D_, AnExportNumbersTheVerticesOfEveryFragment)
{
	// E5, E6: each fragment's faces numbered from 1, and slots after a hole left out
	hcDObject3D object(*sphere(orange));
	object.appendElementAtPos(*sphere(blue, 0.25f), 2);											// slot 1 empty
	const auto file = scratch() / "two.obj";
	printedBy([&] { EXPECT_EQ(object.exportObj(file.c_str()), 1); });
	const uint numVertices = object[0].numVertices + object[2].numVertices;
	EXPECT_EQ(linesOf(file, "v ").size(), numVertices);
	const auto faces = linesOf(file, "f ");
	ASSERT_EQ(faces.size(), (object[0].numIndices + object[2].numIndices) / 3);
	const std::vector<double> last = numbersIn(faces.back());
	EXPECT_GT(last[0], object[0].numVertices)														<< "the second's after the first's";
	EXPECT_LE(last[0], numVertices);
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

namespace {

// a part derived behind another base, as FlareContainer (src/flares.h), which the sun's compound owns
struct Tag
{
	int tag = 7;
	virtual ~Tag() = default;
};

struct TaggedPart : Tag, hcDCompoundFragment3D
{
	TaggedPart(hcDObject3D &part, hcDCompoundObject3D &target) : hcDCompoundFragment3D(part, target) {}
};

}	// namespace

TEST_F(hcDObject3D_, ACompoundDestroysAPartDerivedBehindAnotherBase)
{
	// the compound deletes it as hcDCompoundFragment3D, at an offset in the object: the virtual destructor frees
	// the whole of it (a double free in test_flares when it was not virtual; ASan reports a bad free here)
	auto *compound = new hcDCompoundObject3D;
	auto *part = new TaggedPart(*new hcDObject3D(*sphere(orange)), *compound);
	ASSERT_TRUE(compound->appendCompoundFragAtPos(*part, 20));
	EXPECT_EQ(&compound->compoundFragments[20], static_cast<hcDCompoundFragment3D *>(part));
	EXPECT_EQ(compound->numOccupiedSlots, 1u);
	delete compound;
}

TEST_F(hcDObject3D_, AnExportReadsBackAsTheSameMesh)
{
	hcDObject3D object(*sphere(orange, 1.0f));
	const auto file = scratch() / "roundtrip.obj";
	printedBy([&] { ASSERT_EQ(object.exportObj(file.c_str()), 1); });

	hcDObject3D loaded;
	printedBy([&] { ASSERT_TRUE(loaded.loadMesh(file.c_str())); });
	ASSERT_EQ(loaded.numOccupiedSlots, 1u);
	const Fragment &original = object[0];
	const Fragment &read = loaded[0];
	ASSERT_EQ(read.numIndices, original.numIndices);
	for (uint k = 0; k < read.numIndices; k += 97)												// corner by corner
	{
		const uint o = original.ibo_frag_data[k], r = read.ibo_frag_data[k];
		for (uint c = 0; c < 3; ++c)
			EXPECT_NEAR(read.vbo_frag_data[r][c], original.vbo_frag_data[o][c], 1e-5)					<< "corner " << k;
	}
}

TEST_F(hcDObject3D_, AFileThatCannotBeReadIsReported)
{
	hcDObject3D object(*sphere(orange));
	const std::string printed = printedBy([&] { EXPECT_FALSE(object.loadMesh("no/such/model.dae")); });
	EXPECT_NE(printed.find("no/such/model.dae"), std::string::npos)								<< "said, the program not ended";
	EXPECT_EQ(object.numOccupiedSlots, 1u)															<< "and the object as it was";
}

TEST_F(hcDObject3D_, AnEmptyCompoundHasSlotsForThirtyTwoParts)
{
	const hcDCompoundObject3D compound;
	EXPECT_EQ(compound.compoundFragments.numMaxSlots, 32u);
	EXPECT_EQ(compound.numMaxSlots, 16u);
	EXPECT_EQ(compound.numOccupiedSlots, 0u);
}

// made from a fragment only on purpose; copies written out (the skeleton stays with its object); parts deleted as
// their base; the object's TFmodel the base's, no reference of its own
static_assert(!std::is_convertible_v<hcDFragmentND<3, 9> &, hcDObject3D>);
static_assert(std::is_constructible_v<hcDObject3D, hcDSphere3D &>);
static_assert(std::is_copy_constructible_v<hcDObject3D> && std::is_copy_assignable_v<hcDObject3D>);
static_assert(std::is_copy_constructible_v<hcDCompoundObject3D> && std::is_copy_assignable_v<hcDCompoundObject3D>);
static_assert(!std::is_default_constructible_v<hcDCompoundFragment3D>);
static_assert(std::has_virtual_destructor_v<hcDCompoundFragment3D>);
static_assert(std::has_virtual_destructor_v<hcDObject3D>);
static_assert(std::is_same_v<decltype(hcDObject3D::TFmodel), MatrixNxN<4, float>>);
