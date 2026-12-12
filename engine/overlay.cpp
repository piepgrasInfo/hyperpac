#include "engine/overlay.h"
#include <GL/glew.h>
#include "engine/hcWindowState.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"
#include "engine/hcTools.h"

#include <memory>
#include <string>

namespace {

// the font the texts are printed in, as drawfunc and interpMagField load it: relative to bin/
constexpr const char *textFont = "../data/Roboto-Regular.ttf";

// an object of one fragment, made to be drawn in front: no depth test, its textures in their own colours, room for a
// number of them. The object takes the fragment over
std::unique_ptr<hcDObject2D> inFront(std::unique_ptr<hcDFragment2D> fragment, uint numTextureSlots)
{
    auto object = std::make_unique<hcDObject2D>(*fragment.release());
    object->texContainer.init(numTextureSlots);
    hcDrawOptions &options  = object->fragmentAt(0).drawOptions;
    options.depthTest           = false;
    options.monoColorTexture    = false;
    options.seamlessTextures    = false;
    return object;
}

// a text in white on a transparent image of a size, printed at its origin
hcImageRGBA printed(const Fonthandler &font, const std::string &text, uint width, uint height)
{
    hcImageRGBA image(width, height, char2RGBA8(0, 0, 0, 0));
    font.printTextToImage(text, char2RGBA8(255, 255, 255, 255), 0, 0, width, height, image);
    return image;
}

}   // namespace

void Overlay::init(){

    hcScene2D::init();                  // the scene forgets the objects first, then they go
    objects.init(initialSlots);
}

int Overlay::createTextScreen(const Vec2D &pos, float width, float height)
{
    return appendInFront(inFront(std::make_unique<hcDRectangle2D>(width, height), 1), pos);
}

int Overlay::createAnimationScreen(const Vec2D &pos, float width, float height, uint numFrames)
{
    return appendInFront(inFront(std::make_unique<hcDRectangle2D>(width, height), numFrames), pos);
}

int Overlay::addTextToAnimationScreen(uint screenID, float relWidth, float relHeight, const std::string &text){

    const Fonthandler ftHandler(textFont, 20);
    uint reqWidth = 0, reqHeight = 0;
    ftHandler.getImgDim(text, 0, 0, reqWidth, reqHeight);

    const float reqRelHeight    = windowState().relHeight(reqHeight);
    const float reqRelWidth     = windowState().relWidth(reqWidth);

    if(reqRelHeight > relHeight)
        PRINTERR("the text needs a screen " + std::to_string(reqRelHeight) + " high, the screen is "
                 + std::to_string(relHeight) + ": drawn clipped");
    if(reqRelWidth > relWidth)
        PRINTERR("the text needs a screen " + std::to_string(reqRelWidth) + " wide, the screen is "
                 + std::to_string(relWidth) + ": drawn clipped");

    const hcImageRGBA image = printed(ftHandler, text, windowState().pixelWidth(relWidth), windowState().pixelHeight(relHeight));
    return objectAt(screenID).texContainer.addTexture2D(image, false);
}

int Overlay::addTextTexture(const std::string &text, float relHeight, float relWidth, uint overlayItemID)
{
    const Fonthandler ftHandler(textFont, 14);
    uint reqWidth = 0, reqHeight = 0;
    ftHandler.getImgDim(text, 0, 0, reqWidth, reqHeight);

    const float reqRelHeight    = windowState().relHeight(reqHeight);
    const float reqRelWidth     = windowState().relWidth(reqWidth);

    if(reqRelHeight > relHeight)
    {
        PRINTERR("the text needs a screen " + std::to_string(reqRelHeight) + " high, the screen is "
                 + std::to_string(relHeight) + ": not drawn");
        return 0;
    }
    if(reqRelWidth > relWidth)
    {
        PRINTERR("the text needs a screen " + std::to_string(reqRelWidth) + " wide, the screen is "
                 + std::to_string(relWidth) + ": not drawn");
        return 0;
    }

    const hcImageRGBA image = printed(ftHandler, text, windowState().pixelWidth(relWidth), windowState().pixelHeight(relHeight));
    objectAt(overlayItemID).texContainer.addTexture2D(image, false);

    return 1;
}

int Overlay::createCanvas(const Vec2D &pos, float relWidth, float relHeight)
{
    return appendInFront(inFront(std::make_unique<hcDRectangle2D>(relWidth, relHeight), 1), pos);
}

int Overlay::paintCanvas(uint canvasID, const hcImageRGBA &image)
{
    if(canvasID > lastOccSlot() || !isOccupied(canvasID))
    {
        PRINTERR("there is no canvas in slot " + std::to_string(canvasID));
        return -1;
    }

    // a canvas of the same size keeps its texture and only uploads the new texels: menus paint every change
    TextureContainer &textures = objectAt(canvasID).texContainer;
    if(textures.isSlotOccupied(0) && textures[0].updateTexture2D(image))
        return 1;

    textures.rmTexture();
    textures.addTexture2D(image, false);

    return 1;
}

int Overlay::createFrame(const Vec2D &pos, float width, float height)
{
    // hcDFrame2D's own border, 0.01 of the size, in a dark red
    std::unique_ptr<hcDObject2D> frame = inFront(std::make_unique<hcDFrame2D>(width, height), 1);
    frame->texContainer.addMonoTexture(char2RGBA8(50, 0, 20, 255));
    return appendInFront(std::move(frame), pos);
}

int Overlay::appendInFront(std::unique_ptr<hcDObject2D> object, const Vec2D &pos)
{
    Matrix3x3 tf;
    tf.loadIdentity();
    tf.translate(pos);

    hcDObject2D &taken = *object.release();
    objects.appendElement(taken);                       // the set owns it from here, and grows to take it
    return appendObject(taken, tf);
}

void Overlay::draw(GLuint /*programID*/){

    if(visible)
        hcScene2D::draw(gl_programID);
}
