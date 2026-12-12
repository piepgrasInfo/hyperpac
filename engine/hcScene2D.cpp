#include "engine/hcScene2D.h"
#include "engine/math/hcVec.h"

#include <GL/glew.h>

#include <string>

hcScene2D::hcScene2D() :
    hcSceneND<2, 5>()
{}

hcDObject2D &hcScene2D::operator[](uint num) const
{
    return *(static_cast<hcDObject2D*>(&hcSceneND<2, 5>::operator[](num)));
}

bool hcScene2D::isOccupied(uint num) const
{
    return hcSceneND<2, 5>::isSlotOccupied(num);
}

hcDObject2D &hcScene2D::objectAt(uint num) const
{
    return operator[](num);
}

uint hcScene2D::lastOccSlot() const
{
    return hcSceneND<2, 5>::lastOccSlot;
}

int hcScene2D::appendObject(hcDObject2D &object, const MatrixNxN<3, float> &worldTF)
{
    return hcSceneND<2, 5>::appendObject(object, worldTF);     // reports a failure itself
}

void hcScene2D::prepareDraw()
{
    for(uint i=0; i<numMaxSlots; ++i)
        if(occupied[i] && !elements[i]->actual)
		{
			elements[i]->update();
			elements[i]->actual = true;
		}
}

void hcScene2D::draw(GLuint programID)
{
    glUseProgram(programID);

    prepareDraw();

    // looked up at every draw: the program is the caller's
    const GLint uni_transformation    = glGetUniformLocation(programID, "transformation");
    const GLint uni_texture           = glGetUniformLocation(programID, "tex");
    const GLint uni_monoColorTexture  = glGetUniformLocation(programID, "monoColorTexture");

    MatrixNxN<3, float> modelTF;
    MatrixNxN<3, float> worldTF;
    MatrixNxN<3, float> tf_Frag;

    for(uint i=0; i<=lastOccSlot(); ++i)
    {
        if(occupied[i] && elements[i]->visible)
        {
            hcDObject2D &object = *(static_cast<hcDObject2D*>(elements[i]));
            modelTF = object.TFmodel;

            for(uint k=0;k<=object.lastOccSlot; ++k)
            {
                if(object.isSlotOccupied(k) && object[k].drawOptions.visible)  // a hidden fragment is not drawn, as in 3D
                {
                    hcDFragmentND<2, 5> &frag = object[k];
                    tf_Frag = frag.TFfrag;

                    for(const auto &instance : instances[i])
                    {
                        if(!instance.occupied)
                            continue;

                    	worldTF = instance.transformation * modelTF * tf_Frag;   // the fragment's own first, then the object's

                        if(frag.drawOptions.backfaceCulling)
                            glEnable(GL_CULL_FACE);
                        else
                            glDisable(GL_CULL_FACE);

                        if(frag.drawOptions.depthTest)
                        {
                            glEnable(GL_DEPTH_TEST);
                            glDepthFunc(GL_LESS);
                            glDepthMask(GL_TRUE);
                        }
                        else
                            glDisable(GL_DEPTH_TEST);

                        if(frag.drawOptions.useBlending){
                            glEnable(GL_BLEND);
                            glBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
                        }
                        else
                            glDisable(GL_BLEND);

                        if(frag.drawOptions.monoColorTexture)
                            glUniform1f(uni_monoColorTexture, 1.0);
                        else
                            glUniform1f(uni_monoColorTexture, 0.0);

                        glUniformMatrix3fv(uni_transformation, 1, GL_TRUE, worldTF.content);

                        if(frag.drawOptions.useTexColor)
                        {
                            if(!object.texContainer.isSlotOccupied(frag.texturePointer))
                                PRINTERR("object " + std::to_string(i) + ": its texture slot "
                                         + std::to_string(frag.texturePointer) + " is empty");
                            else
                            {
                                hcTextureStruct	&texStruct	= object.texContainer[frag.texturePointer];
                                if(texStruct.glID > 0)
                                    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(texStruct.glID));
                                else
                                    PRINTERR("object " + std::to_string(i) + ": its texture "
                                             + std::to_string(frag.texturePointer) + " is not on the GPU");
                            }
                        }
                        glActiveTexture(GL_TEXTURE0);
                        // Set our "myTextureSampler" sampler to user Texture Unit 0
                        glUniform1i(uni_texture, 0);

                        glBindVertexArray(frag.vao);
                        checkOGLError("Scene2D vao bind");
                        glDrawElements(frag.drawOptions.renderingMode, static_cast<GLsizei>(frag.numIndices), GL_UNSIGNED_INT, nullptr);
                        checkOGLError("Scene2D realdraw");
                        glBindVertexArray(0);
                    }
                }

            }
        }
    }
    glDisable(GL_BLEND);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    checkOGLError("hcScene2D::draw");
}

namespace {

// whether a point lies in a triangle (or on its edges), in either orientation; a triangle without area holds none
bool inTriangle(const Vec2D &p, const Vec2D &a, const Vec2D &b, const Vec2D &c)
{
    const auto side = [](const Vec2D &o, const Vec2D &u, const Vec2D &v)
    {
        return (u[0] - o[0]) * (v[1] - o[1]) - (u[1] - o[1]) * (v[0] - o[0]);
    };
    if(side(a, b, c) == 0.0)
        return false;
    const double d1 = side(p, a, b), d2 = side(p, b, c), d3 = side(p, c, a);
    const bool negative = d1 < 0.0 || d2 < 0.0 || d3 < 0.0;
    const bool positive = d1 > 0.0 || d2 > 0.0 || d3 > 0.0;
    return !(negative && positive);
}

}   // namespace

bool hcScene2D::objectClicked(const Vec2D &pos, hcDObject2D *&objectHit, uint &hitSlot, uint &hitInstance){

    // the topmost first: what is drawn last lies on top
    objectHit = nullptr;
    for(uint i=lastOccSlot()+1; i-- > 0;)
    {
        if(!occupied[i] || !elements[i]->visible)
            continue;

        hcDObject2D &object = objectAt(i);
        for(auto j=static_cast<uint>(instances[i].size()); j-- > 0;)
        {
            if(!instances[i][j].occupied)
                continue;

            for(uint k=object.lastOccSlot+1; k-- > 0;)
            {
                if(!object.isSlotOccupied(k) || !object[k].drawOptions.visible
                        || object[k].drawOptions.renderingMode != GL_TRIANGLES)
                    continue;                   // only areas can be hit: lines and points have none

                const hcDFragmentND<2, 5> &frag     = object[k];
                const MatrixNxN<3, float> worldTF   = instances[i][j].transformation * object.TFmodel * frag.TFfrag;
                const auto placed = [&](uint index)
                {
                    // as the 2D shader places a vertex: (transformation * (x, y, 1)).xy
                    const float x = frag.vbo_frag_data[index][0];
                    const float y = frag.vbo_frag_data[index][1];
                    return Vec2D(worldTF(0, 0) * x + worldTF(0, 1) * y + worldTF(0, 2),
                                 worldTF(1, 0) * x + worldTF(1, 1) * y + worldTF(1, 2));
                };
                for(uint t=0; t+2<frag.numIndices; t+=3)
                    if(inTriangle(pos, placed(frag.ibo_frag_data[t]), placed(frag.ibo_frag_data[t+1]),
                                  placed(frag.ibo_frag_data[t+2])))
                    {
                        objectHit   = &object;
                        hitSlot     = i;
                        hitInstance = j;
                        return true;
                    }
            }
        }
    }
    return false;
}

void hcScene2D::dump() const{

    printf("Dumping hcScene2D:\n");
    hcSceneND<2, 5>::dump();
}

