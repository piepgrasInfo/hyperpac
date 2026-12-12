#include "engine/hcDObject3D.h"

#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <assimp/Importer.hpp>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDObject3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDObject3D::hcDObject3D()
{
    init();                                     // the base's default has no slots: this one makes the default number
}

hcDObject3D::hcDObject3D(const hcDObject3D &other) :
    hcDObjectND<3, 9>(other),
    globalInverseTransformation(other.globalInverseTransformation)
{}

hcDObject3D::hcDObject3D(hcDFragmentND<3, 9> &fragment) :
    hcDObjectND<3, 9>(fragment)
{}

hcDObject3D &hcDObject3D::operator=(const hcDObject3D &other)
{
    if(this == &other)
        return *this;

    hcDObjectND<3, 9>::operator=(other);
    globalInverseTransformation = other.globalInverseTransformation;

    return *this;
}


bool hcDObject3D::loadMesh(const char *filename, bool forceTriangulate){

    Assimp::Importer Importer;
    const aiScene *scene = Importer.ReadFile(filename, forceTriangulate ? static_cast<unsigned>(aiProcess_Triangulate) : 0u);

    if(!scene)
    {
        PRINTERR(std::string("cannot read '") + filename + "': " + Importer.GetErrorString());
        return false;
    }

    Matrix4x4 rootTransformation;
    rootTransformation.set(scene->mRootNode->mTransformation);
    globalInverseTransformation = rootTransformation;
    globalInverseTransformation.invert();
    return initFromScene(scene, filename);
}

std::vector<uint> hcDObject3D::loadMaterials(const aiScene *scene, const char *filename){

    const uint numMaterials = scene->mNumMaterials;
    std::vector<uint> textureSlots;             // each material's texture

    for(uint k=0;k<numMaterials;++k)
    {
        const aiMaterial* pMaterial = scene->mMaterials[k];

        int slot = -1;
        if (pMaterial->GetTextureCount(aiTextureType_DIFFUSE) > 0)
        {
            aiString Path;
            if (pMaterial->GetTexture(aiTextureType_DIFFUSE, 0, &Path, nullptr, nullptr, nullptr, nullptr, nullptr) == AI_SUCCESS)
            {
                // the map's path is relative to the model's directory: the model's path up to its last '/', if any
                const std::string model(filename);
                const std::string directory = model.substr(0, model.find_last_of('/') + 1);
                slot = texContainer.addTexFromFile((directory + Path.data).c_str());
            }
        }
        if(slot == -1)                          // no map, or one that could not be read: grey
            slot = texContainer.addMonoTexture(char2RGBA8(155, 155, 155, 155));
        textureSlots.push_back(static_cast<uint>(slot));
    }

    return textureSlots;
}

bool hcDObject3D::loadFragmentFromMesh(const aiMesh *paiMesh, uint textureSlot){

    const uint numVert = paiMesh->mNumVertices;
    uint numInd = 0;

    for(uint i=0;i<paiMesh->mNumFaces;++i)
        numInd += paiMesh->mFaces[i].mNumIndices;

    const Vec3D zero(0.0, 0.0, 0.0);

    VecVertexData3D *vbo_temp_data  = new VecVertexData3D[numVert];
    uint *ibo_temp_data             = new uint[numInd];
    auto newFrag                    = std::make_unique<hcDFragmentND<3, 9> >();
    hcDrawOptions draw;

    for(uint i=0; i<numVert; ++i)
    {
    	const Vec3D posVec(paiMesh->mVertices[i].x, paiMesh->mVertices[i].y, paiMesh->mVertices[i].z);
    	vbo_temp_data[i].setPos(posVec);

        if(paiMesh->HasNormals())
            vbo_temp_data[i].setNorm(paiMesh->mNormals[i]);
        else
            vbo_temp_data[i].setNorm(zero);

        if(paiMesh->HasTextureCoords(0))
            vbo_temp_data[i].setTex(paiMesh->mTextureCoords[0][i]);
        else
            vbo_temp_data[i].setTex(zero);

        vbo_temp_data[i].setColor(200, 255, 200, 255);
    }

    // one rendering mode a fragment: a mesh of mixed faces is drawn in its last face's - a line strip unless that is
    // a triangle
    uint wp = 0;
    for(uint i=0;i<paiMesh->mNumFaces;++i)
    {
        const aiFace &face = paiMesh->mFaces[i];
        if(face.mNumIndices != 3)
            draw.renderingMode = GL_LINE_STRIP;
        else
            draw.renderingMode = GL_TRIANGLES;

        for(uint k=0;k<face.mNumIndices;++k)
            ibo_temp_data[wp++] = face.mIndices[k];
    }

    if(!newFrag->createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw))
    {
    	PRINTERR("a mesh without vertices: no fragment");
    	delete [] vbo_temp_data;
    	delete [] ibo_temp_data;
    	return false;
    }

    newFrag->texturePointer = textureSlot;
    hcSetStorage<hcDFragmentND<3, 9> >::appendElement(*newFrag.release());   // the object's now

    return true;
}

bool hcDObject3D::initFromScene(const aiScene *scene, const char *filename){

    const uint numEntries = scene->mNumMeshes;
    numAnimations = scene->mNumAnimations;
    PRINTMSG(2, std::string(filename) + ": " + std::to_string(numEntries) + " meshes, "
             + std::to_string(scene->mNumMaterials) + " materials, " + std::to_string(numAnimations) + " animations");

    //-----------------------------------------------------
    //------------------------------ load node structure --
    //-----------------------------------------------------

    rootNode.initTreeFromAssimp(*scene->mRootNode, numAnimations, nullptr);

    //-----------------------------------------------------
    //------------------------------------ init skeleton --
    //-----------------------------------------------------

    uint numMaxBones = 0;
    uint numVertices = 0;
    for(uint i=0;i<numEntries;++i)
    {
        numMaxBones += scene->mMeshes[i]->mNumBones;
        numVertices += scene->mMeshes[i]->mNumVertices;
    }

    skeleton.init(numMaxBones, numVertices, &rootNode);

    //-----------------------------------------------------
    //---------------------------------- load animations --
    //-----------------------------------------------------

    animations.clear();                         // a model loaded before: its animations go
    for(uint i=0;i<numAnimations;++i)
        animations.push_back(std::make_unique<hcAnimation>(*scene->mAnimations[i], &rootNode));

    //-----------------------------------------------------
    //------------------------------ init hcObject3D ------
    //-----------------------------------------------------
    init();

    //-----------------------------------------------------
    //------------------- load vertex data from mesh ------
    //-----------------------------------------------------

    const std::vector<uint> materialTextures = loadMaterials(scene, filename);

    for(uint i=0;i<numEntries;++i)
    {
        const aiMesh *paiMesh = scene->mMeshes[i];
        loadFragmentFromMesh(paiMesh, materialTextures.at(paiMesh->mMaterialIndex));
    }

    //-----------------------------------------------------
    //------------------------ load vertex bone data ------
    //-----------------------------------------------------

    skeleton.loadVertexBoneData();

    return true;
}

int hcDObject3D::exportObj(const char *filename){

    // every rendering mode first: nothing is written for an object that cannot be exported whole
    for(uint i=0; i<=lastOccSlot(); ++i)
        if(isSlotOccupied(i) && elements[i]->drawOptions.renderingMode != GL_TRIANGLES
                             && elements[i]->drawOptions.renderingMode != GL_LINE_STRIP)
        {
            PRINTERR("fragment " + std::to_string(i) + ": rendering mode " + std::to_string(elements[i]->drawOptions.renderingMode)
                     + " is not exported");
            return 0;
        }

    createFolderStructureTo(filename);
    FILE *output = fopen(filename, "w");
    if(!output)
    {
        PRINTERR(std::string("cannot write ") + filename);
        return 0;
    }

    // each fragment as the object places it: its own transformation, then the object's - the order bakeTF() uses
    auto placed = [this](const hcDFragmentND<3, 9> &frag){ return TFmodel * frag.TFfrag; };

    fprintf(output, "# hyperpac hcDObject3D: %u fragment(s)\n", numOccupiedSlots);
    for(uint i=0; i<=lastOccSlot(); ++i)
        if(isSlotOccupied(i))
        {
            const hcDFragmentND<3, 9> &frag     = *elements[i];
            const MatrixNxN<4, float> tf        = placed(frag);
            for(uint k=0; k<frag.numVertices; ++k)
            {
                const VecVertexData3D &vertex   = frag.vbo_frag_data[k];
                const Vec4D p                   = tf * Vec4D(vertex[0], vertex[1], vertex[2], 1.0f);
                fprintf(output, "v %g %g %g\n", p[0] / p[3], p[1] / p[3], p[2] / p[3]);
            }
        }
    for(uint i=0; i<=lastOccSlot(); ++i)
        if(isSlotOccupied(i))
        {
            const hcDFragmentND<3, 9> &frag = *elements[i];
            for(uint k=0; k<frag.numVertices; ++k)
                fprintf(output, "vt %g %g\n", frag.vbo_frag_data[k][3], frag.vbo_frag_data[k][4]);
        }
    for(uint i=0; i<=lastOccSlot(); ++i)
        if(isSlotOccupied(i))
        {
            const hcDFragmentND<3, 9> &frag     = *elements[i];
            const MatrixNxN<4, float> tf        = placed(frag);
            for(uint k=0; k<frag.numVertices; ++k)
            {
                // a direction: turned and scaled, not moved (w = 0), then of length 1 again
                const VecVertexData3D &vertex   = frag.vbo_frag_data[k];
                const Vec4D n                   = tf * Vec4D(vertex[5], vertex[6], vertex[7], 0.0f);
                const double length             = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                const double scale              = length > 0.0 ? 1.0 / length : 0.0;
                fprintf(output, "vn %g %g %g\n", n[0] * scale, n[1] * scale, n[2] * scale);
            }
        }

    // OBJ numbers the vertices of the whole file from 1: each fragment's indices shifted by the vertices before it
    uint offset = 1;
    for(uint i=0; i<=lastOccSlot(); ++i)
        if(isSlotOccupied(i))
        {
            const hcDFragmentND<3, 9> &frag = *elements[i];
            fprintf(output, "\ng fragment%u\n", i);
            if(frag.drawOptions.renderingMode == GL_TRIANGLES)
                for(uint k=0; k+2<frag.numIndices; k+=3)
                {
                    const uint a = frag.ibo_frag_data[k] + offset;
                    const uint b = frag.ibo_frag_data[k+1] + offset;
                    const uint c = frag.ibo_frag_data[k+2] + offset;
                    fprintf(output, "f %u/%u/%u %u/%u/%u %u/%u/%u\n", a, a, a, b, b, b, c, c, c);
                }
            else                                                        // a line strip: one polyline
            {
                fprintf(output, "l");
                for(uint k=0; k<frag.numIndices; ++k)
                    fprintf(output, " %u", frag.ibo_frag_data[k] + offset);
                fprintf(output, "\n");
            }
            offset += frag.numVertices;
        }

    fclose(output);
    return 1;
}

uint hcDObject3D::lastOccSlot() const{

    return hcDObjectND<3, 9>::lastOccSlot;
}

bool hcDObject3D::isOccupied(uint num) const{

    return hcDObjectND<3, 9>::isSlotOccupied(num);
}

void hcDObject3D::dump() const{

    printf("--- Dumping hcDObject3D:\n");
    hcDObjectND<3, 9>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDCompoundFragment3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCompoundFragment3D::hcDCompoundFragment3D(const hcDCompoundFragment3D &other)
{
    *this = other;
}

hcDCompoundFragment3D::hcDCompoundFragment3D(hcDObject3D &part, hcDCompoundObject3D &target)
{
    init(part, target);
}

hcDCompoundFragment3D::~hcDCompoundFragment3D()
{
    clear();
}

hcDCompoundFragment3D &hcDCompoundFragment3D::operator=(const hcDCompoundFragment3D &other)
{
    if(this == &other)
        return *this;

    clear();
    this->object        = new hcDObject3D(*other.object);

    // while appended, the other's fragments name the compound's copies of their textures: the copy's name its own
    for(uint i=0; i<=object->lastOccSlot(); ++i)
        if(object->isOccupied(i))
            for(const auto &[own, inCompound] : other.textureSlots)
                if((*object)[i].texturePointer == inCompound)
                {
                    (*object)[i].texturePointer = own;
                    break;
                }

    return *this;
}

void hcDCompoundFragment3D::clear()
{
    removeFromCompound();
    delete object;
    object          = nullptr;
    numFragments    = 0;
    isAppended      = false;
    mapping.clear();
    TFfrag_bu.clear();
}

void hcDCompoundFragment3D::init(hcDObject3D &part, hcDCompoundObject3D &target)
{
    clear();
    object = &part;
    appendToCompound(target);
}

bool hcDCompoundFragment3D::appendToCompound(hcDCompoundObject3D &target)
{
    if(isAppended)
        removeFromCompound();

    compound = &target;

    for(uint i=0; i<=object->lastOccSlot(); ++i)
        if(object->isOccupied(i))
            ++numFragments;

    if(numFragments == 0)
    {
    	PRINTERR("the part has no fragments: not appended");
    	return false;
    }

    uint counter    = 0;

    mapping.assign(2 * numFragments, 0);
    TFfrag_bu.assign(numFragments, MatrixNxN<4, float>());

    // the part's textures copied into the compound, which draws its fragments: removeFromCompound() takes the
    // copies out again
    textureSlots.clear();
    for(uint i=0; i<=object->texContainer.lastOccSlot; ++i)
        if(object->texContainer.isSlotOccupied(i))
        {
            const int newPos = target.texContainer.getTextureFrom(object->texContainer, i);
            if(newPos == -1)                // not on the GPU: the copies made so far go, the part is not appended
            {
                PRINTERR("texture " + std::to_string(i) + " of the part could not be copied: not appended");
                for(const auto &[own, inCompound] : textureSlots)
                    target.texContainer.rmTexture(inCompound);
                textureSlots.clear();
                mapping.clear();
                TFfrag_bu.clear();
                numFragments = 0;
                return false;
            }
            textureSlots.emplace_back(i, static_cast<uint>(newPos));   // the part's slot, which its fragments name
        }

    for(uint i=0; i<=object->lastOccSlot(); ++i)
        if(object->isOccupied(i))
        {
            hcDFragmentND<3, 9> &frag = object->fragmentAt(i);

            for(const auto &[own, inCompound] : textureSlots)
                if(frag.texturePointer == own)
                {
                    frag.texturePointer = inCompound;
                    break;
                }

            const int pos           = target.appendFragment(frag);  // held by both now: removeFromCompound() takes it out
            mapping[2*counter]      = i;
            mapping[2*counter+1]    = static_cast<uint>(pos);
            TFfrag_bu[counter]      = frag.TFfrag;
            ++counter;
        }

    isAppended = true;
    return true;
}

bool hcDCompoundFragment3D::removeFromCompound()
{
    if(!isAppended)
        return false;

    for(uint i=0; i<numFragments; ++i)
    {
        hcDFragmentND<3, 9> &frag = object->fragmentAt(mapping[2*i]);
        const bool retval = compound->extractElement(frag);  // now only one object (this->object) claims ownership of fragment

        if(!retval)
        {
            PRINTERR("a fragment of the part is not in the compound: not removed");
            return false;
        }

        for(const auto &[own, inCompound] : textureSlots)
            if(frag.texturePointer == inCompound)
            {
                frag.texturePointer = own;          // the part's own texture again
                break;
            }
    }

    for(const auto &[own, inCompound] : textureSlots)
        compound->texContainer.rmTexture(inCompound);
    textureSlots.clear();

    mapping.clear();
    TFfrag_bu.clear();                      // read only through the mapping: gone with it
    this->compound      = nullptr;
    this->numFragments  = 0;
    this->isAppended    = false;
    return true;
}

void hcDCompoundFragment3D::restoreTFfrag()
{
    for(uint i=0; i<numFragments; ++i)
        (*object)[mapping[2*i]].TFfrag = TFfrag_bu[i];
}

void hcDCompoundFragment3D::bakeTF()
{
	for(uint i=0; i<numFragments; ++i)
	{
		const uint posInCompoundObject		= mapping[2*i] ;
		MatrixNxN<4, float> &TFfrag		= (*object)[posInCompoundObject].TFfrag;
        TFfrag							= object->TFmodel * TFfrag_bu[i];
	}
}

void hcDCompoundFragment3D::setVisible(bool visible)
{
    for(uint i=0; i<numFragments; ++i)
    {
        hcDFragmentND<3, 9> &frag   = object->fragmentAt(mapping[2*i]);
        frag.drawOptions.visible    = visible;
    }
}

bool hcDCompoundFragment3D::isVisible()
{
    if(!isAppended)                         // not in a compound: no mapping, and not drawn
        return false;

    const hcDFragmentND<3, 9> &frag   = object->fragmentAt(mapping[0]);
    return frag.drawOptions.visible;
}

void hcDCompoundFragment3D::dump() const
{
    printf("---Dumping hcDCompoundFragment3D: (%p)\n", static_cast<const void *>(this));
    printf("# of fragments: %u\n", numFragments);
    printf("object:\t%p\n", static_cast<const void *>(object));
    printf("Mapping:\n");
    for(uint i=0; i<numFragments; ++i)
        printf("%u -> %u\n", mapping[2 * i], mapping[2 * i + 1]);
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDCompoundObject3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCompoundObject3D::hcDCompoundObject3D(){

    init();
}

hcDCompoundObject3D::hcDCompoundObject3D(const hcDCompoundObject3D &other) :
    hcDCompoundObject3D()
{
    *this = other;
}

hcDCompoundObject3D::~hcDCompoundObject3D(){

    clear();
}

hcDCompoundObject3D &hcDCompoundObject3D::operator=(const hcDCompoundObject3D &other){

    if(this == &other)
        return *this;

    init();
    hcDObject3D::init();
    TFmodel                     = other.TFmodel;
    globalInverseTransformation = other.globalInverseTransformation;
    this->compoundFragments     = other.compoundFragments;

    for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
        if(compoundFragments.isSlotOccupied(i))
            compoundFragments[i].appendToCompound(*this);

    return *this;
}

void hcDCompoundObject3D::clear(){

    for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
        if(compoundFragments.isSlotOccupied(i))
        {
        	hcDCompoundFragment3D &frag = compoundFragments.elementAt(i);
        	frag.removeFromCompound();
        	compoundFragments.removeElement(frag);
        }
}

void hcDCompoundObject3D::init(){

    clear();
    compoundFragments.init(32);
}

void hcDCompoundObject3D::bakeTF()
{
    for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
        if(compoundFragments.isSlotOccupied(i) && compoundFragments[i].isVisible())
			compoundFragments[i].bakeTF();
}

/*! this transfers ownership of fragment to this.
 *
 */
int hcDCompoundObject3D::appendCompoundFrag(hcDObject3D &fragment)
{
    auto frag = std::make_unique<hcDCompoundFragment3D>(fragment, *this);
    const int retval = compoundFragments.appendElement(*frag);
    if(retval != -1)
        (void)frag.release();                   // the set's now

    return retval;
}

bool hcDCompoundObject3D::removeCompoundFrag(hcDObject3D &fragment){

    for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
    {
        if(compoundFragments.isSlotOccupied(i))
        {
            hcDCompoundFragment3D &frag = compoundFragments.elementAt(i);
            if(frag.object == &fragment)
            {
                frag.removeFromCompound();
                compoundFragments.removeElement(frag);
                return true;
            }
        }
    }

    return false;
}

bool hcDCompoundObject3D::extractCompoundFrag(hcDObject3D &fragment){

    for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
        if(compoundFragments.isSlotOccupied(i))
        {
            hcDCompoundFragment3D &frag = compoundFragments.elementAt(i);
            if(frag.object == &fragment)
            {
                frag.removeFromCompound();
                compoundFragments.extractElement(frag);
                frag.object = nullptr;                 // the part is the caller's again; its wrapper goes
                delete &frag;
                return true;
            }
        }

    return false;
}

bool hcDCompoundObject3D::appendCompoundFragAtPos(hcDObject3D &fragment, uint pos)
{
    if(compoundFragments.isSlotOccupied(pos))
        removeCompoundFragFromPos(pos);
    auto frag = std::make_unique<hcDCompoundFragment3D>(fragment, *this);
    if(!compoundFragments.appendElementAtPos(*frag, pos))
    	return false;
    (void)frag.release();                       // the set's now
    return true;
}

bool hcDCompoundObject3D::appendCompoundFragAtPos(hcDCompoundFragment3D &fragment, uint pos)
{
    if(compoundFragments.isSlotOccupied(pos))
    {
    	if(&fragment == &compoundFragments.elementAt(pos))
    		extractCompoundFragFromPos(pos);
    	else
    		removeCompoundFragFromPos(pos);
    }

    fragment.removeFromCompound();              // out of the compound it is in, then into this one
    fragment.appendToCompound(*this);

    if(!compoundFragments.appendElementAtPos(fragment, pos))
    {
    	delete &fragment;
    	return false;
    }
    return true;
}

/*!
 * 	this destroys the fragment stored at compoundFragments[pos]
 */
bool hcDCompoundObject3D::removeCompoundFragFromPos(uint pos)
{
    if(compoundFragments.isSlotOccupied(pos))
    {
        hcDCompoundFragment3D &frag = compoundFragments.elementAt(pos);
        frag.removeFromCompound();
        compoundFragments.removeElement(frag);
        return true;
    }

    return false;
}

/*!
 * 	this extracts the fragment stored at compoundFragments[pos] without destroying it
 */
hcDCompoundFragment3D *hcDCompoundObject3D::extractCompoundFragFromPos(uint pos){

    if(compoundFragments.isSlotOccupied(pos))
    {
        hcDCompoundFragment3D &frag = compoundFragments.elementAt(pos);
        frag.removeFromCompound();
        compoundFragments.extractElement(frag);
        return &frag;
    }

    return nullptr;
}

void hcDCompoundObject3D::dump() const{

    printf("--- Dumping hcDCompoundObject3D: (%p)\n", static_cast<const void *>(this));
    printf("# of fragments: %u\n", numOccupiedSlots);
}

