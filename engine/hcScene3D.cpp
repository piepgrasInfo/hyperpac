#include "engine/hcScene3D.h"
#include "engine/hcDObject3D.h"
#include <GL/glew.h>
#include "engine/hcWindowState.h"
#include "engine/glDebug.h"
#include "engine/hcCamera.h"
#include "engine/hcLightSource.h"
#include "engine/hcTools.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <string>


hcScene3D::hcScene3D(bool physics) :
    physicsEnabled(physics)
{
    init();
}
hcScene3D::~hcScene3D()
{
    clear();
}

hcDObject3D &hcScene3D::operator[](uint num) const
{
    return *(static_cast<hcDObject3D*>(&hcSceneND::operator[](num)));
}

void hcScene3D::clear()
{
    physicalWorld.clear();

    // the shadow map, if enableShadows() made one
    if(FramebufferName != 0)
        glDeleteFramebuffers(1, &FramebufferName);
    if(depthTexture != 0)
        glDeleteTextures(1, &depthTexture);
    FramebufferName     = 0;
    depthTexture        = 0;
    shadowsEnabled      = false;
}

void hcScene3D::init()
{
    clear();
    hcSceneND<3, 9>::init();

    if(physicsEnabled)
        physicalWorld.init();

    camera                  = hcCamera3D();
    ownLight                = hcDirectionalLS();            // its own: a shared one was reset by every scene's init
    ownLight.pos            = Vec3D(0.0, 0.0, 6.0);
    ownLight.setColor(0.5, 0.5, 0.5);
    this->lightsources[0]   = &ownLight;
    numLightsources         = 1;
}

bool hcScene3D::isOccupied(uint num) const
{
    return hcSceneND<3, 9>::isSlotOccupied(num);
}

hcDObject3D &hcScene3D::objectAt(uint num) const
{
    return operator[](num);
}

uint hcScene3D::lastOccSlot() const
{
    return hcSceneND<3, 9>::lastOccSlot;
}

void hcScene3D::setLight(hcDirectionalLS &ls)
{
    lightsources[0] = &ls;
    numLightsources = 1;
}

void hcScene3D::enableShadows(uint depthProgramID)
{
    this->shadowProgramID = depthProgramID;

    FramebufferName = 0;
    glGenFramebuffers(1, &FramebufferName);
    glBindFramebuffer(GL_FRAMEBUFFER, FramebufferName);

    depthTexture = 0;
    glGenTextures(1, &depthTexture);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0,GL_DEPTH_COMPONENT16, 1024, 1024, 0,GL_DEPTH_COMPONENT, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);

    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthTexture, 0);

    // No color output in the bound framebuffer, only depth.
    glDrawBuffer(GL_NONE);

    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if(!complete)                               // drawn without shadows, then
    {
        PRINTERR("the shadow map's framebuffer is incomplete: no shadows");
        glDeleteFramebuffers(1, &FramebufferName);
        glDeleteTextures(1, &depthTexture);
        FramebufferName = 0;
        depthTexture    = 0;
        return;
    }
    shadowsEnabled = true;
    checkOGLError("Scene3D::enableShadows(uint)");
}

void hcScene3D::stepPhysicalWorld(float timediff)
{
    physicalWorld.stepSimulation(timediff);     // nothing without physics: the world was never made
}

bool hcScene3D::isAppended(const hcDObject3D &object) const
{
    return hcSceneND<3, 9>::isAppended(object);
}

int hcScene3D::appendObject(hcDObject3D &object, const MatrixNxN<4, float> &worldTF)
{
    const int retval = hcSceneND<3, 9>::appendObject(object, worldTF);   // reports a failure itself

    if(physicsEnabled && retval >= 0)
    {
        const uint slot = static_cast<uint>(retval);
        for(uint j=0;j<instances[slot].size();++j)
            if(instances[slot][j].occupied)
                physicalWorld.appendRigidBodyInstance(slot, j, object.physObj, instances[slot][j].transformation);
    }

    return retval;
}

int hcScene3D::appendInstance(uint slot, const MatrixNxN<4, float> &worldTF)
{
    const int instance = hcSceneND<3, 9>::appendInstance(slot, worldTF);

    if(physicsEnabled && instance >= 0)
        physicalWorld.appendRigidBodyInstance(slot, static_cast<uint>(instance), objectAt(slot).physObj, worldTF);

    return instance;
}

int hcScene3D::removeObject(hcDObject3D &object)
{
    const int slot = hcSceneND<3, 9>::removeElement(object);    // the slot's instances reset with it

    if(physicsEnabled && slot >= 0)
        physicalWorld.removeRigidBodies(static_cast<uint>(slot));

    return slot;
}

void hcScene3D::prepareDraw()
{
    camera.update();

    for(uint i=0;i<numMaxSlots;++i)
    {
        if(occupied[i])
        {
            if(physicsEnabled)
                for(uint j=0;j<instances[i].size();++j)
                    if(instances[i][j].occupied)
                        physicalWorld.getWorldTransformation(i, j, instances[i][j].transformation);

            if(!elements[i]->actual) // only update objects if there is something new
            {
            	//cout << "prepareDraw(" << i << "): UPDATE!!!!\n";
                elements[i]->update();
                elements[i]->actual = true;
            }
        }
    }

    checkOGLError("hcScene3D::prepareDraw");
}

namespace {

// the GL state a fragment's draw options ask for: culling, depth test, blending
void applyDrawOptions(const hcDrawOptions &draw)
{
    if(draw.backfaceCulling)
    {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
    }
    else
        glDisable(GL_CULL_FACE);

    if(draw.depthTest)
    {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
    }
    else
        glDisable(GL_DEPTH_TEST);

    if(draw.useBlending)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
        glDisable(GL_BLEND);
}

// from the light's clip space, -1 to 1, to the shadow map's texture coordinates and depth, 0 to 1
MatrixNxN<4, float> shadowBias()
{
    MatrixNxN<4, float> bias;
    bias.content[0]  = 0.5f;
    bias.content[3]  = 0.5f;
    bias.content[5]  = 0.5f;
    bias.content[7]  = 0.5f;
    bias.content[10] = 0.5f;
    bias.content[11] = 0.5f;
    bias.content[15] = 1.0f;
    return bias;
}

}   // namespace

MatrixNxN<4, float> fittedToWindow(MatrixNxN<4, float> viewProjection)
{
    const hcWindowState &window = windowState();
    if(window.viewAspectRatio > 0.0f && window.viewAspectRatio != window.aspectRatio)
    {
        const float scale = window.aspectRatio / window.viewAspectRatio;
        for(uint j = 0; j < 4; ++j)
            viewProjection(0, j) *= scale;
    }
    return viewProjection;
}

void hcScene3D::drawShadowMap()
{
    glBindFramebuffer(GL_FRAMEBUFFER, FramebufferName);
    glViewport(0, 0, 1024, 1024);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shadowProgramID);

    const GLint uni_tf_DepthMVP = glGetUniformLocation(shadowProgramID, "tf_DepthMVP");
    const hcCamera3D &light     = lightsources[0]->shadowCam;

    for(uint i=0;i<=lastOccSlot();++i)
    {
        if(!isSlotOccupied(i) || !elements[i]->visible)
            continue;

        hcDObject3D &object = objectAt(i);
        for(uint k=0;k<=object.lastOccSlot();++k)
        {
            if(!object.isSlotOccupied(k) || !object[k].drawOptions.visible)
                continue;

            const hcDFragmentND<3, 9> &frag = object[k];
            for(const auto &instance : instances[i])
            {
                if(!instance.occupied)
                    continue;

                // the light's view of the fragment, placed as the main pass places it
                const MatrixNxN<4, float> tf_DepthMVP = light.projection * light
                                                        * instance.transformation * object.TFmodel * frag.TFfrag;
                glUniformMatrix4fv(uni_tf_DepthMVP, 1, GL_TRUE, tf_DepthMVP.content);
                glBindVertexArray(frag.vao);
                glDrawElements(frag.drawOptions.renderingMode, static_cast<GLsizei>(frag.numIndices), GL_UNSIGNED_INT, nullptr);
            }
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowState().framebufferWidth, windowState().framebufferHeight);
    glBindVertexArray(0);
}

void hcScene3D::draw(GLuint programID)
{
    prepareDraw();

    if(shadowsEnabled)
        drawShadowMap();

    glUseProgram(programID);

    // looked up at every draw: the program is the caller's
    const GLint uni_tf_ModelWorld         = glGetUniformLocation(programID, "tf_ModelWorld");
    const GLint uni_tf_MVP                = glGetUniformLocation(programID, "tf_MVP");
    const GLint uniformLSColor            = glGetUniformLocation(programID, "gDirectionalLight.color");
    const GLint uniformLSAmbientIntensity = glGetUniformLocation(programID, "gDirectionalLight.ambientIntensity");
    const GLint uniformLSDiffuseIntensity = glGetUniformLocation(programID, "gDirectionalLight.diffuseIntensity");
    const GLint uniformLSPos              = glGetUniformLocation(programID, "gDirectionalLight.direction");
    const GLint uni_texture               = glGetUniformLocation(programID, "tex");
    const GLint uni_useTexColor           = glGetUniformLocation(programID, "useTexColor");
    const GLint uni_monoColorTexture      = glGetUniformLocation(programID, "monoColorTexture");
    const GLint uni_computeLighting       = glGetUniformLocation(programID, "computeLighting");
    const GLint uni_seamlessTextures      = glGetUniformLocation(programID, "seamlessTextures");
    const GLint uni_skeletalAnimEnabled   = glGetUniformLocation(programID, "skeletalAnimEnabled");
    const GLint uni_tf_DepthBiasMVP       = glGetUniformLocation(programID, "tf_DepthBiasMVP");
    const GLint uni_shadowMap             = glGetUniformLocation(programID, "shadowMap");
    const GLint uni_shadowsEnabled        = glGetUniformLocation(programID, "shadowsEnabled");

    // skeletal animation off: no bone transformation is uploaded (hcSkeletalAnimator's are not wired to the shader)
    glUniform1f(uni_skeletalAnimEnabled, 0.0);

    const Vec<3, float> lightColour(lightsources[0]->color), lightPos(lightsources[0]->pos);
    glUniform3f(uniformLSColor, lightColour[0], lightColour[1], lightColour[2]);
    glUniform3f(uniformLSPos, lightPos[0], lightPos[1], lightPos[2]);
    glUniform1f(uniformLSAmbientIntensity, 100);
    glUniform1f(uniformLSDiffuseIntensity, 0.15f);

    const MatrixNxN<4, float> depthBias = shadowBias();
    const MatrixNxN<4, float> viewProjection = fittedToWindow(camera.projection * camera);

    for(uint i=0;i<=lastOccSlot();++i)
    {
        if(!occupied[i] || !elements[i]->visible)
            continue;

        hcDObject3D &object = objectAt(i);
        for(uint k=0;k<=object.lastOccSlot();++k)
        {
            if(!object.isSlotOccupied(k))
                continue;

            hcDFragmentND<3, 9> &frag = object.fragmentAt(k);
            if(!frag.drawOptions.visible)
                continue;

            for(const auto &instance : instances[i])
            {
                if(!instance.occupied)
                    continue;

                const MatrixNxN<4, float> tf_ModelWorld = instance.transformation * object.TFmodel * frag.TFfrag;
                const MatrixNxN<4, float> tf_MVP        = viewProjection * tf_ModelWorld;
                glUniformMatrix4fv(uni_tf_ModelWorld, 	1, GL_TRUE, tf_ModelWorld.content);
                glUniformMatrix4fv(uni_tf_MVP, 			1, GL_TRUE, tf_MVP.content);

                if(shadowsEnabled)
                {
                    // as the depth pass placed it
                    const MatrixNxN<4, float> tf_DepthBiasMVP = depthBias * lightsources[0]->shadowCam.projection
                                                                * lightsources[0]->shadowCam * tf_ModelWorld;
                    glUniformMatrix4fv(uni_tf_DepthBiasMVP, 1, GL_TRUE, tf_DepthBiasMVP.content);
                    glUniform1f(uni_shadowsEnabled, 1.0);
                }
                else
                    glUniform1f(uni_shadowsEnabled, 0.0);

                applyDrawOptions(frag.drawOptions);

                glActiveTexture(GL_TEXTURE0);    // the colour on unit 0: the shadow map's bind left unit 1 active
                if(frag.drawOptions.useTexColor)
                {
                    glUniform1f(uni_useTexColor, 1.0);
                    if(!object.texContainer.isSlotOccupied(frag.texturePointer))
                        PRINTERR("object " + std::to_string(i) + ": its texture slot "
                                 + std::to_string(frag.texturePointer) + " is empty");
                    else if(object.texContainer[frag.texturePointer].glID > 0)
                        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(object.texContainer[frag.texturePointer].glID));
                    else
                        PRINTERR("object " + std::to_string(i) + ": its texture "
                                 + std::to_string(frag.texturePointer) + " is not on the GPU");
                }
                else
                    glUniform1f(uni_useTexColor, 0.0);

                glUniform1f(uni_monoColorTexture, frag.drawOptions.monoColorTexture ? 1.0 : 0.0);
                glUniform1f(uni_computeLighting,  frag.drawOptions.computeLighting  ? 1.0 : 0.0);
                glUniform1f(uni_seamlessTextures, frag.drawOptions.seamlessTextures ? 1.0 : 0.0);

                glUniform1i(uni_texture, 0);
                glUniform1i(uni_shadowMap, 1);  // the shadow sampler on unit 1: sharing unit 0 with the colour sampler is an error
                if(shadowsEnabled)
                {
                    glActiveTexture(GL_TEXTURE1);
                    glBindTexture(GL_TEXTURE_2D, depthTexture);
                }
                glBindVertexArray(frag.vao);
                if(frag.numIndices > 0)
                    glDrawElements(frag.drawOptions.renderingMode, static_cast<GLsizei>(frag.numIndices), GL_UNSIGNED_INT, nullptr);
                glBindVertexArray(0);
            }
        }
    }

    glBindVertexArray(0);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glViewport(0,0,windowState().framebufferWidth,windowState().framebufferHeight);

    checkOGLError("hcScene3D::draw");
}

void hcScene3D::dump() const{

    printf("Dumping hcScene3D:\n");
    hcSceneND<3, 9>::dump();
}
