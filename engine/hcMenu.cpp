#include "engine/hcMenu.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"
#include "engine/hcImage.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

using namespace std;

hcImageRGBA hcCheckbox::imageUnchecked;
hcImageRGBA hcCheckbox::imageChecked;
hcImageRGBA hcCheckbox::drawImageUnchecked;
hcImageRGBA hcCheckbox::drawImageChecked;
uint hcCheckbox::imageOutputWidthUnchecked	= 0;
uint hcCheckbox::imageOutputHeightUnchecked	= 0;
uint hcCheckbox::imageOutputWidthChecked	= 0;
uint hcCheckbox::imageOutputHeightChecked	= 0;
bool hcCheckbox::sizeChange					= false;

Fonthandler hcMenuLabel::font;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuSizeStruct
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenuSizeStruct::hcMenuSizeStruct(double minWidth, double maxWidth, double ratio) :
    aspectRatio(ratio),
    maxRelWidth(maxWidth),
    minRelWidth(minWidth)
{}

uint hcMenuSizeStruct::getMinPixWidth() const{

    return windowState().pixelWidth(static_cast<float>(minRelWidth));
}

namespace {

// a width over an aspect ratio, as pixels. An element that requires no size has the aspect ratio 0/0: no height
uint heightOf(uint width, double aspectRatio){

    const double height = width / aspectRatio;
    if(!std::isfinite(height))
        return 0;
    return height < std::numeric_limits<uint>::max() ? static_cast<uint>(height) : std::numeric_limits<uint>::max();
}

}   // namespace

uint hcMenuSizeStruct::getMinPixHeight() const{

    return heightOf(windowState().pixelWidth(static_cast<float>(minRelWidth)), aspectRatio);
}

uint hcMenuSizeStruct::getMaxPixWidth() const{

    if(maxRelWidth == 0.0)
        return std::numeric_limits<uint>::max();

    return windowState().pixelWidth(static_cast<float>(maxRelWidth));
}

uint hcMenuSizeStruct::getMaxPixHeight() const{

    if(maxRelWidth == 0.0)
        return std::numeric_limits<uint>::max();

    return heightOf(windowState().pixelWidth(static_cast<float>(maxRelWidth)), aspectRatio);
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuPayload
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcMenuPayload::action(){

}

uint hcMenuPayload::reqPixelWidth() const
{
    return size.getMinPixWidth();
}

uint hcMenuPayload::reqPixelHeight() const
{
    return size.getMinPixHeight();
}

float hcMenuPayload::getRelWidth_act(uint pixels) const
{
    if(imgDraw.width == 0)
    {
        PRINTERR("not drawn yet: no relative width");
        return 0.0;
    }

    return static_cast<float>(pixels * 2.0 / imgDraw.width);
}

float hcMenuPayload::getRelHeight_act(uint pixels) const
{
    if(imgDraw.height == 0)
    {
        PRINTERR("not drawn yet: no relative height");
        return 0.0;
    }

    return static_cast<float>(pixels * 2.0 / imgDraw.height);
}

void hcMenuPayload::clearIMG()
{
	imgDraw.clear();
}

void hcMenuPayload::determineRequiredSize(){}

bool hcMenuPayload::hasToBeRedrawn(uint /*width*/, uint /*height*/)
{
    return false;
}

bool hcMenuPayload::checkSizes(uint width, uint height) const
{
    if(width < reqPixelWidth() || height < reqPixelHeight())
    {
        PRINTERR("asked to draw at " + to_string(width) + " x " + to_string(height) + ", it needs "
                 + to_string(reqPixelWidth()) + " x " + to_string(reqPixelHeight()));
        return false;
    }
    return true;
}

hcMenuPayload *hcMenuPayload::clickHitPayload(const Vec2D &relClickPos, Vec2D &relPosPayloadHit,
		bool &clickHitVerticalScrollbar, bool &clickHitHorizontalScrollbar)
{
	relPosPayloadHit 			= relClickPos;
    clickHitVerticalScrollbar   = false;
    clickHitHorizontalScrollbar = false;
    return this;
}

void hcMenuPayload::incrementVerticallScroll(int /*pixDelta*/)
{
    PRINTERR("a payload of its own does not scroll");
}

void hcMenuPayload::incrementHorizontalScroll(int /*pixDelta*/)
{
    PRINTERR("a payload of its own does not scroll");
}


uint *hcMenuPayload::draw(uint /*width*/, uint /*height*/)
{
    return nullptr;
}

void hcMenuPayload::dump() const{

    printf("--- Dumping hcMenuPayload:\n");
    printf("Position:");
    position.dump();
    printf("required: %u x %u, drawn: %u x %u\n", reqPixelWidth(), reqPixelHeight(), imgDraw.width, imgDraw.height);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuLabel
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void initLabelFont(const std::string &filename, uint size){

    hcMenuLabel::font.init(filename, size);
}

hcMenuLabel::hcMenuLabel(uint background, uint foreground) :
    hcMenuLabel("", background, foreground)
{}

hcMenuLabel::hcMenuLabel(const std::string &labelText, uint background, uint foreground) :
    bgColor(background),
    textColor(foreground)
{
    assign(labelText);
}

void hcMenuLabel::assign(const std::string &newText){

    text = newText;

    uint pixWidth  = 0;
    uint pixHeight = 0;
    font.getImgDim(text, 0, 0, pixWidth, pixHeight);
    const double ratio        = static_cast<double>(pixWidth) / pixHeight;
    const double minRelWidth  = windowState().relWidth(pixWidth);
    size = hcMenuSizeStruct(minRelWidth, 0.0, ratio);
    imgDraw.init(0, 0, bgColor);
}

void hcMenuLabel::action()
{
}

bool hcMenuLabel::hasToBeRedrawn(uint width, uint height)
{
    if(imgDraw.width != width || imgDraw.height != height)
    {
        const uint oldsize            = font.size;

        const uint scaleFactorWidth   = width  / reqPixelWidth();
        const uint scaleFactorHeight  = height / reqPixelHeight();

        if(scaleFactorWidth < scaleFactorHeight)
        {
            font.setCharSize(oldsize * scaleFactorWidth);
        }
        else
            font.setCharSize(oldsize * scaleFactorHeight);

        imgDraw.init(width, height, bgColor);
        font.printTextToImage(text, textColor, 0, 0, width, height, imgDraw);
        font.setCharSize(oldsize);
        return true;
    }
    return false;
}

uint *hcMenuLabel::draw(uint width, uint height){

    if(!hcMenuPayload::checkSizes(width, height))
        return nullptr;

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}

bool hcMenuLabel::setText(const std::string &newText){

    if(text == newText)
        return false;                           // an unchanged text keeps its image as it is
    assign(newText);
    return true;
}

void hcMenuLabel::dump() const{

    printf("--- Dumping hcLabel:\n");
    printf("Position:");
    position.dump();
    printf("draw-Width: %u, draw-Height: %u\n", imgDraw.width, imgDraw.height);
    printf("Text: '%s'\n", text.c_str());
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSlider
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcSlider::hcSlider(float sliderPos) :
    pos(sliderPos)
{
    size = hcMenuSizeStruct(0.1, 0.5, 3.33);
    imgDraw.init(reqPixelWidth(), reqPixelHeight());
}

void hcSlider::action(){

}

uint *hcSlider::draw(uint /*width*/, uint /*height*/)
{
	return nullptr;
}

void hcSlider::dump() const{

    printf("--- Dumping hcSlider: at %f\n", static_cast<double>(pos));
    hcMenuPayload::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuImage
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenuImage::hcMenuImage()
{
    size = hcMenuSizeStruct(0.0, 0.0, 1.0);
}

bool hcMenuImage::loadFromFile(const std::string &filename){

	if(!checkFileEx(filename, "hcMenuImage::loadFromFile"))
		return false;

    original.load(filename);
    const double ratio = static_cast<double>(original.width) / original.height;
    size = hcMenuSizeStruct(0.0, 0.0, ratio);
    actual = false;

    return true;
}

void hcMenuImage::loadSingleColor(uint width, uint height, uint color){

    original.init(width, height, color);
    const double ratio = static_cast<double>(original.width) / original.height;
    size = hcMenuSizeStruct(0.0, 0.0, ratio);
    actual = false;
}

bool hcMenuImage::hasToBeRedrawn(uint width, uint height){

    if(width == imgDraw.width && height == imgDraw.height && actual)
        return false;

    imgDraw = original;
    imgDraw.interpolateRectangularImage(width, height);
    actual = true;

    return true;
}

uint *hcMenuImage::draw(uint width, uint height){

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}

void hcMenuImage::dump() const{

    printf("--- Dumping hcMenuImage:\n");
    printf("Position:");
    position.dump();
    printf("orig-width: %u, orig-height: %u\n", original.width, original.height);
    printf("draw-width: %u, draw-height: %u\n", imgDraw.width, imgDraw.height);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuScribbleImage
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

bool hcMenuScribbleImage::loadFromFile(const std::string &filename){

    for(uint i=0; i<=scribbles.lastOccSlot; ++i)
        if(scribbles.isSlotOccupied(i))
            scribbles[i].reinit();

    return hcMenuImage::loadFromFile(filename);
}

void hcMenuScribbleImage::loadSingleColor(uint width, uint height, uint color){

    for(uint i=0; i<=scribbles.lastOccSlot; ++i)
        if(scribbles.isSlotOccupied(i))
            scribbles[i].reinit();

    hcMenuImage::loadSingleColor(width, height, color);
}

int hcMenuScribbleImage::appendScribble(hcScribble &scribble)
{
	scribble.reinit();
    return scribbles.appendElement(scribble);
}

bool hcMenuScribbleImage::removeScribble(hcScribble &scribble)
{
	if(!extractScribble(scribble))
	{
		PRINTERR("the scribble is not this image's");
		return false;
	}

	const std::unique_ptr<hcScribble> extracted(&scribble);		// the image's no more: destroyed here

    return true;
}

bool hcMenuScribbleImage::extractScribble(hcScribble &scribble)
{
	const int pos = scribbles.findElement(scribble);

	if(pos == -1)
		return false;

	scribble.redrawOrig();
	scribble.canvasOrig.init(0,0);
	actual = false;								// the original has changed under the scribble: drawn anew

	return scribbles.extractElement(scribble);
}

bool hcMenuScribbleImage::hasToBeRedrawn(uint width, uint height){

    for(uint i=0; i<=scribbles.lastOccSlot; ++i)
        if(scribbles.isSlotOccupied(i))
            if(scribbles[i].draw())
                actual = false;

    if(width == imgDraw.width && height == imgDraw.height && actual)
        return false;

    imgDraw = original;
    imgDraw.interpolateRectangularImage(width, height);
    actual = true;

    return true;
}

uint *hcMenuScribbleImage::draw(uint width, uint height){

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}

void hcMenuScribbleImage::dump() const{

    printf("--- Dumping hcMenuScribbleImage:\n");
    hcMenuImage::dump();
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcCheckbox
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcCheckbox::hcCheckbox(bool &flag, const std::function<void()> &prepare, const std::function<void()> &update,
                       bool isActive) :
    active(isActive),
    checked(&flag),
    checked_last(flag)
{
    externPrepare   = prepare;
    externUpdate    = update;
    size            = hcMenuSizeStruct(0.01, 0.1, 1.0);
    imgDraw.init(reqPixelWidth(), reqPixelHeight());
    sizeChange      = true;
}

void hcCheckbox::action(){

    if(active)
    {
        const bool oldValue = *checked;
        externPrepare();
        *checked = !oldValue;
        externUpdate();
    }
}

void initCheckboxImages(){

    hcCheckbox::imageOutputWidthChecked     = 0;
    hcCheckbox::imageOutputHeightChecked    = 0;
    hcCheckbox::imageOutputWidthUnchecked   = 0;
    hcCheckbox::imageOutputHeightUnchecked  = 0;

    const std::string filenameUnchecked = "../textures/menu/checkbox_empty.png";
    const std::string filenameChecked   = "../textures/menu/checkbox_checked.png";

    hcCheckbox::imageChecked.load(filenameChecked);
    hcCheckbox::imageUnchecked.load(filenameUnchecked);
}

void freeCheckboxImages(){

    // nothing to free: the images are statics, freed with the program
}

void hcCheckbox::redrawImages(){

    drawImageChecked    = imageChecked;
    drawImageUnchecked  = imageUnchecked;
    drawImageChecked.interpolateRectangularImage(  imageOutputWidthChecked,   imageOutputHeightChecked);
    drawImageUnchecked.interpolateRectangularImage(imageOutputWidthUnchecked, imageOutputHeightUnchecked);

    sizeChange = false;
}

bool hcCheckbox::hasToBeRedrawn(uint width, uint height){

    if(*checked != checked_last)
    {
        checked_last = *checked;
        imgDraw.init(0, 0);
        hasToBeRedrawn(width, height);
        return true;
    }

    if(sizeChange)
    {
        redrawImages();
        imgDraw.init(0, 0);
        hasToBeRedrawn(width, height);
        return true;
    }

    if(imgDraw.width != width || imgDraw.height != height)
    {
        // the image of the state, in the middle
        const hcImageRGBA &state    = *checked ? drawImageChecked : drawImageUnchecked;
        const uint stateWidth       = *checked ? imageOutputWidthChecked  : imageOutputWidthUnchecked;
        const uint stateHeight      = *checked ? imageOutputHeightChecked : imageOutputHeightUnchecked;
        const auto insertPosX       = static_cast<uint>(floor((width  - stateWidth)  / 2.0));
        const auto insertPosY       = static_cast<uint>(floor((height - stateHeight) / 2.0));

        imgDraw.init(width, height);
        imgDraw.setBackgroundColor(char2RGBA8(0,0,0,0));
        imgDraw.insertSubimage(state, static_cast<int>(insertPosX), static_cast<int>(insertPosY));
        return true;
    }

    return false;
}

uint *hcCheckbox::draw(uint width, uint height){

    if(!hcMenuPayload::checkSizes(width, height))
        return nullptr;

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}

void hcCheckbox::dump() const{

    printf("--- Dumping hcCheckbox: %s, %s\n", *checked ? "checked" : "unchecked", active ? "active" : "inactive");
    hcMenuPayload::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          MenuEntry
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenuEntry::hcMenuEntry(uint numPayloads) :
    payloads(numPayloads)
{
    size = hcMenuSizeStruct(0.0, 0.0, 1.0);
}

float hcMenuEntry::getRelWidth_real(uint pixWidth) const{

    if(imgReal.width == 0)
    {
        PRINTERR("not drawn yet: no relative width");
        return 0.0;
    }
    return static_cast<float>(pixWidth * 2.0 / imgReal.width);
}

float hcMenuEntry::getRelHeight_real(uint pixHeight) const{

    if(imgReal.height == 0)
    {
        PRINTERR("not drawn yet: no relative height");
        return 0.0;
    }
    return static_cast<float>(pixHeight * 2.0 / imgReal.height);
}

void hcMenuEntry::determineScrollability(){

    // the height decides the vertical bar, the width beside it the horizontal one, whose strip may then need the
    // vertical bar after all
    scrollVert = reqPixelHeight() > imgDraw.height;
    scrollHorz = reqPixelWidth()  > imgDraw.width  - (scrollVert ? min(imgDraw.width,  pixWidthSBVert) : 0);
    if(scrollHorz && !scrollVert)
        scrollVert = reqPixelHeight() > imgDraw.height - min(imgDraw.height, pixHeightSBHor);
}

void hcMenuEntry::incrementVerticallScroll(int pixDelta){

    // the scroller travels the bar's length less its own: a pixel of that travel is its share of the scrolling
    const uint travel = imgDraw.height - verticalScrollerLength();
    if(travel == 0)
        return;

    relPosSBVert += static_cast<float>(pixDelta) / static_cast<float>(travel);

    if(relPosSBVert > 1.0)
        relPosSBVert = 1.0;

    if(relPosSBVert < 0.0)
        relPosSBVert = 0.0;
}

float hcMenuEntry::getRelHeight_scroll(uint pixels) const{

    return getRelHeight_act(pixels);
}

float hcMenuEntry::getRelWidth_scroll(uint pixels) const{

    if(imgDraw.width == 0)
    {
        PRINTERR("not drawn yet: no relative width");
        return 0.0;
    }
    return static_cast<float>(pixels * 2.0 / (imgDraw.width - pixWidthSBVert));
}

void hcMenuEntry::incrementHorizontalScroll(int pixDelta){

    const uint travel = visibleDrawWidth() - horizontalScrollerLength();
    if(travel == 0)
        return;

    relPosSBHor += static_cast<float>(pixDelta) / static_cast<float>(travel);

    if(relPosSBHor > 1.0)
        relPosSBHor = 1.0;

    if(relPosSBHor < 0.0)
        relPosSBHor = 0.0;
}

uint hcMenuEntry::verticalScrollerLength() const{

    // the bar is the drawing's height; the scroller its share of it that the content shown is of the content
    if(imgReal.height == 0)
        return imgDraw.height;
    const double length = static_cast<double>(imgDraw.height) * visibleDrawHeight() / imgReal.height;
    return min(imgDraw.height, static_cast<uint>(length));
}

uint hcMenuEntry::horizontalScrollerLength() const{

    // the bar is the drawing's width beside the vertical one; the scroller likewise its share
    if(imgReal.width == 0)
        return visibleDrawWidth();
    const double length = static_cast<double>(visibleDrawWidth()) * visibleDrawWidth() / imgReal.width;
    return min(visibleDrawWidth(), static_cast<uint>(length));
}

void hcMenuEntry::printVerticalScrollbar(){

    imgSBVert.init(pixWidthSBVert, imgDraw.height, char2RGBA8(0, 0, 0, 20));

    const uint scrollerVertHeight   = verticalScrollerLength();
    const auto travel               = static_cast<float>(imgDraw.height - scrollerVertHeight);
    const auto insertPosY           = static_cast<int>(travel * (1 - relPosSBVert));
    const hcImageRGBA scrollbarImage(pixWidthSBVert, scrollerVertHeight, char2RGBA8(155, 0, 0, 155));
    imgSBVert.insertSubimage(scrollbarImage, 0, insertPosY);
}

void hcMenuEntry::printHorizontalScrollbar(){

    imgSBHor.init(visibleDrawWidth(), pixHeightSBHor, char2RGBA8(0, 0, 0, 20));

    const uint scrollerHorWidth     = horizontalScrollerLength();
    const auto travel               = static_cast<float>(visibleDrawWidth() - scrollerHorWidth);
    const auto insertPosX           = static_cast<int>(travel * relPosSBHor);

    const hcImageRGBA scrollbarImage(scrollerHorWidth, pixHeightSBHor, char2RGBA8(155, 0, 0, 155));
    imgSBHor.insertSubimage(scrollbarImage, insertPosX, 0);
}

void hcMenuEntry::dump() const{

    printf("--- Dumping hcMenuEntry: %u payloads, scroll bars: vertical %s, horizontal %s\n", payloads.numOccupiedSlots,
           scrollVert ? "yes" : "no", scrollHorz ? "yes" : "no");
    hcMenuPayload::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcMenuLooseCollection
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenuLooseCollection::hcMenuLooseCollection(uint numPayloads) :
    hcMenuEntry(numPayloads)
{}

void hcMenuLooseCollection::action(){

}

void hcMenuLooseCollection::determineRequiredSize(){

    uint pixWidthReq    = 0;
    uint pixHeightReq   = 0;

    for(uint i=0; i<=payloads.lastOccSlot; ++i)
        if(payloads.isSlotOccupied(i))
        {
            hcMenuPayload &payload = payloads.elementAt(i);
            payload.determineRequiredSize();
            const double posX = payload.position[0];
            const double posY = payload.position[1];

            if(posX == -1 || posX == 1 || posY == -1 || posY == 1)    // no room on the edge
            {
                PRINTERR("payload " + to_string(i) + " lies on the edge, at (" + to_string(posX) + ", "
                         + to_string(posY) + "): left out");
                continue;
            }

            const uint leftBound   = static_cast<uint>(payload.reqPixelWidth()  / (posX + 1) + 1);
            const uint rightBound  = static_cast<uint>(payload.reqPixelWidth()  / (1 - posX) + 1);

            const uint lowerBound  = static_cast<uint>(payload.reqPixelHeight() / (posY + 1) + 1);
            const uint upperBound  = static_cast<uint>(payload.reqPixelHeight() / (1 - posY) + 1);

            if(leftBound > pixWidthReq)
                pixWidthReq = leftBound;

            if(rightBound > pixWidthReq)
                pixWidthReq = rightBound;

            if(lowerBound > pixHeightReq)
                pixHeightReq = lowerBound;

            if(upperBound > pixHeightReq)
                pixHeightReq = upperBound;
        }

    const double relWidth     = windowState().relWidth(pixWidthReq);
    const double ratio        = static_cast<double>(pixWidthReq) / pixHeightReq;
    size = hcMenuSizeStruct(relWidth, 0.0, ratio);
}

bool hcMenuLooseCollection::hasToBeRedrawn(uint width, uint height)
{
    bool retval = false;
    bool redraw = false;

    if(width != imgDraw.width || height != imgDraw.height) // entire element has to be redrawn
    {
        retval = true;
        redraw = true;
        imgDraw.init(width, height, char2RGBA8(0, 0, 0, 0));
    }

    for(uint i=0; i<=payloads.lastOccSlot;++i)
        if(payloads.isSlotOccupied(i))
        {
            hcMenuPayload &payload = payloads[i];
            const uint leftBound      = static_cast<uint>(width  * (payload.position[0] + 1));
            const uint rightBound     = static_cast<uint>(width  * (1 - payload.position[0]));
            const uint widthMaxBound  = min(min(leftBound, rightBound), payload.size.getMaxPixWidth());
            const uint widthMinBound  = payload.size.getMinPixWidth();

            const uint lowerBound     = static_cast<uint>(height * (payload.position[1] + 1));
            const uint upperBound     = static_cast<uint>(height * (1 - payload.position[1]));
            const uint heightMaxBound = min(min(lowerBound, upperBound), payload.size.getMaxPixHeight());
            const uint heightMinBound = payload.size.getMinPixHeight();

            uint widthNext      = widthMaxBound;
            uint heightNext     = heightMaxBound;

            if(widthMaxBound < widthMinBound || heightMaxBound < heightMinBound)
            {
                PRINTERR("payload " + to_string(i) + " needs " + to_string(widthMinBound) + " x "
                         + to_string(heightMinBound) + " pixels, its room is " + to_string(widthMaxBound) + " x "
                         + to_string(heightMaxBound) + ": left out");
                continue;
            }

            const auto *label = dynamic_cast<const hcMenuLabel *>(&payload);

            if(label != nullptr)
            {
                const uint pixLabelHeight = static_cast<uint>(relLabelHeight * height / 2.0);
                const uint pixLabelWidth  = static_cast<uint>(label->size.aspectRatio * pixLabelHeight);

                if(pixLabelHeight < heightMinBound || pixLabelHeight > heightMaxBound ||
                   pixLabelWidth  < widthMinBound  || pixLabelWidth  > widthMaxBound)
                {
                    PRINTERR("label " + to_string(i) + " at " + to_string(pixLabelWidth) + " x " + to_string(pixLabelHeight)
                             + " is not within its " + to_string(widthMinBound) + "-" + to_string(widthMaxBound) + " x "
                             + to_string(heightMinBound) + "-" + to_string(heightMaxBound) + " pixels: left out");
                    continue;
                }

                widthNext   = pixLabelWidth;
                heightNext  = pixLabelHeight;
            }

            if(payload.hasToBeRedrawn(widthNext, heightNext) || redraw)
            {
                retval = true;
                const auto insertPosX = static_cast<int>((payload.position[0] + 1) / 2 * width  - widthNext  / 2);
                const auto insertPosY = static_cast<int>((payload.position[1] + 1) / 2 * height - heightNext / 2);
                imgDraw.setBackgroundColor(char2RGBA8(0, 0, 0, 0), insertPosX, insertPosY, widthNext, heightNext);
                const uint *drawn = payload.draw(widthNext, heightNext);
                if(drawn == nullptr)                    // a payload that draws nothing leaves its room empty
                {
                    PRINTERR("payload " + to_string(i) + " drew nothing at " + to_string(widthNext) + " x "
                             + to_string(heightNext));
                    continue;
                }
                hcImageRGBA subImage;
                subImage.loadFromArray(drawn, widthNext, heightNext);
                imgDraw.insertSubimage(subImage, insertPosX, insertPosY);
            }

        }

    return retval;
}

uint *hcMenuLooseCollection::draw(uint width, uint height){

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}


int hcMenuLooseCollection::appendPayload(hcMenuPayload &payload){

    return payloads.appendElement(payload);
}

int hcMenuLooseCollection::removePayload(hcMenuPayload &payload){

    return payloads.removeElement(payload);
}

void hcMenuLooseCollection::dump() const{

    printf("--- Dumping hcMenuLooseCollection:\n");
    printf("draw-width: %u, draw-height: %u\n", imgDraw.width, imgDraw.height);
    printf("Position:");
    position.dump();
    printf("Number of MenuEntries: %u\n", payloads.numOccupiedSlots);
    for(uint i=0; i<=payloads.lastOccSlot; ++i)
        if(payloads.isSlotOccupied(i))
        {
            printf("i: %u ", i);
            payloads[i].dump();
        }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcTable
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcTable::hcTable(float tablePadding, uint rows, uint columns) :
    hcMenuEntry(rows * columns),
    padding(tablePadding),
    numRows(rows),
    numCols(columns),
    pixWidthCellsReq(rows, std::vector<uint>(columns, 0)),
    pixHeightCellsReq(rows, std::vector<uint>(columns, 0)),
    pixWidthColsReq(columns, 0),
    pixHeightRowsReq(rows, 0),
    pixWidthColsActual(columns, 0),
    pixHeightRowsActual(rows, 0),
    colspan(rows, std::vector<uint>(columns, 1)),
    rowspan(rows, std::vector<uint>(columns, 1))
{}

namespace {

void doNothing(){}                                      // the demo table's checkbox's actions

}   // namespace

/*
hcTable::hcTable(float padding, ApplicationContainer &appCont){

    uint numPrograms = appCont.numMaxSlots - appCont.numFreeSlots;

    initnullptr();
    init(numPrograms, 3, padding);

    for(uint i=0;i<appCont.numMaxSlots;++i)
    {
        if(appCont.occupied[i])
        {
            Application *app = appCont.elements[i];
            std::function<void()> externPrepare = std::bind(std::mem_fn(&ApplicationContainer::drawNothing), &appCont);
            std::function<void()> doNull = std::bind(&doNothing);

            bool retval = true;
            retval &= payloads.appendElementAtPos(*(new hcLabel(app->title)), i * numCols + 0);
            retval &= payloads.appendElementAtPos(*(new hcCheckbox(&appCont.drawApp[i], externPrepare, doNull)), i * numCols + 1);
            retval &= payloads.appendElementAtPos(*(new hcCheckbox(&app->initialized, doNull, doNull, false)), i * numCols + 2);

            if(!retval)
                printf("ERROR! hcTable::hcable(float, ApplicationContainer): payloads could not be appended at the appropiate positions!\n");

        }
    }

    determineRequiredSize();
    determineCommonCheckboxSize();
    draw(reqPixelWidth(), reqPixelHeight());    // initial draw, so that the payload positions may be initialized for clicking
    determinePayloadPositions();
}//*/

hcTable::hcTable(bool tester) :
    hcTable(0.01f, 10, 9)
{
    demoFlag = tester;
    bool retval = true;

    /*
    hcMenuImage *image	= new hcMenuImage();
	if(!image->loadFromFile("../data/PFSS/laplaceSolver1/output/1881/1881_KPVT_50x180x360_invMap_180x360.bmp"))
		exit(1);

	retval &= payloads.appendElementAtPos(*image, 0);//*/

    // a payload in its cell: the table's when it takes it
    const auto put = [this, &retval](uint i, uint j, std::unique_ptr<hcMenuPayload> payload)
    {
        const bool taken = payloads.appendElementAtPos(*payload, i * numCols + j);
        if(taken)
            (void)payload.release();
        retval &= taken;
    };

    //*
    for(uint i=0;i<numRows;++i)
        for(uint j=0;j<numCols;++j)
        {
            std::string text;

            if(i == 0 && j == 2)
            {
                colspan[i][j] = 3;
                rowspan[i][j] = 2;
                text = "TestLabel";
            }
            else if((i == 0 && j == 3) || (i == 0 && j == 4) ||\
                    (i == 1 && j == 2) || (i == 1 && j == 3) || (i == 1 && j == 4))
            {
                colspan[i][j] = 0;
                rowspan[i][j] = 0;
            }
            else if(i == 1 && j == 1)
                rowspan[i][j] = 2;
            else if(i == 2 && j == 1)
                rowspan[i][j] = 0;
            else if(i==3 && j == 2)
            {
                colspan[i][j] = 2;
                text = "Label " + to_string(i) + " / " + to_string(j) + " + stuff";
            }
            else if(i==3 && j == 3)
            {
                colspan[i][j] = 0;
            }
            else
                text = "Label " + to_string(i) + " / " + to_string(j);

            if(i==1 && j == 1)
            {
                const std::function<void()> doNull = std::bind(&doNothing);
                put(i, j, std::make_unique<hcCheckbox>(demoFlag, doNull, doNull, false));
            }
            else if(i==0 && j==2)
            {
            	put(i, j, std::make_unique<hcMenuLabel>(text));

            	/*
                hcMenuImage *image	= new hcMenuImage();
                if(!image->loadFromFile("../data/PFSS/laplaceSolver1/output/1881/1881_KPVT_50x180x360_invMap_180x360.bmp"))
                	exit(1);

                retval &= payloads.appendElementAtPos(*image, i * numCols + j);//*/
            }
            else
            {
                put(i, j, std::make_unique<hcMenuLabel>(text));
            }
        }//*/

    if(!retval)
        PRINTERR("the demo table did not take all its payloads");

    determineRequiredSize();
    determineCommonCheckboxSize();
    draw(reqPixelWidth(), reqPixelHeight());    // initial draw, so that the payload positions may be initialized for clicking
    determinePayloadPositions();
}

void hcTable::determineRequiredSize(){

    for(uint i=0;i<numRows;++i)
    {
        uint heightMax = 0;
        for(uint j=0;j<numCols;++j)
        {
            if((colspan[i][j] != 0) && (rowspan[i][j] != 0) && (payloads.isSlotOccupied(i * numCols + j)))
            {
                hcMenuPayload &payload = payloads.elementAt(i * numCols + j);
                payload.determineRequiredSize();
                pixWidthCellsReq[i][j]  = payload.reqPixelWidth()  + 2 * windowState().pixelLength(padding);
                pixHeightCellsReq[i][j] = payload.reqPixelHeight() + 2 * windowState().pixelLength(padding);
                
                if(rowspan[i][j] == 1)
                    if(pixHeightCellsReq[i][j] > heightMax)
                        heightMax = pixHeightCellsReq[i][j];
            }
            else
            {
                pixWidthCellsReq[i][j]  = 0;
                pixHeightCellsReq[i][j] = 0;
            }
        }
        pixHeightRowsReq[i] = heightMax;
    }

    for(uint j=0;j<numCols;++j)
    {
        uint widthMax = 0;
        for(uint i=0;i<numRows;++i)
        {
            if(colspan[i][j] == 1)
            {
                if(pixWidthCellsReq[i][j] > widthMax)
                    widthMax = pixWidthCellsReq[i][j];
            }
        }
        pixWidthColsReq[j]  = widthMax;
    }

    for(uint i=0;i<numRows;++i)
    {       
        for(uint j=0;j<numCols;++j)
        {
            if(rowspan[i][j] > 1)
            {
                const uint rspan = rowspan[i][j];
                uint height = 0;
                for(uint k=0;k<rspan;++k)
                    height += pixHeightRowsReq[i+k];
                
                if(height < pixHeightCellsReq[i][j])
                {
                    const auto addHeight = static_cast<uint>(ceil(static_cast<float>(pixHeightCellsReq[i][j])
                                                                  / static_cast<float>(rspan)));
                    for(uint k=0;k<rspan;++k)
                        pixHeightRowsReq[i+k] += addHeight;
                }
            }
            
            if(colspan[i][j] > 1)
            {
                const uint cspan = colspan[i][j];
                uint width = 0;
                for(uint k=0;k<cspan;++k)
                    width += pixWidthColsReq[j+k];

                if(width < pixWidthCellsReq[i][j])
                {
                    const auto addWidth = static_cast<uint>(ceil(static_cast<float>(pixWidthCellsReq[i][j])
                                                                 / static_cast<float>(cspan)));
                    for(uint k=0;k<cspan;++k)
                        pixWidthColsReq[j+k] += addWidth;
                }
            }
        }
    }

    uint pixWidthReq  = 0;
    for(uint j=0;j<numCols;++j)
    {
        pixWidthReq             += pixWidthColsReq[j];
        pixWidthColsActual[j]   =  pixWidthColsReq[j];   // until the table is drawn: positions before the first draw
    }

    uint pixHeightReq = 0;
    for(uint i=0;i<numRows;++i)
    {
        pixHeightReq            += pixHeightRowsReq[i];
        pixHeightRowsActual[i]  =  pixHeightRowsReq[i];    // until the table is drawn: positions before the first draw
    }
    const double ratio       = static_cast<double>(pixWidthReq) / pixHeightReq;
    const double minRelWidth = windowState().relWidth(pixWidthReq);
    size = hcMenuSizeStruct(minRelWidth, 0.0, ratio);
}

void hcTable::determinePayloadPositions(){

    float relPosY = 1.0;
    for(uint i=0;i<numRows;++i)
    {
        float relPosX = -1.0;

        for(uint j=0;j<numCols;++j)
        {
            if((colspan[i][j] > 0) && (rowspan[i][j] > 0) && (payloads.isSlotOccupied(i * numCols + j)))
            {
                float relWidth  = 0;
                for(uint k=0;k<colspan[i][j];++k)
                    relWidth += getRelWidth_real(pixWidthColsActual[j+k]);

                float relHeight = 0;
                for(uint k=0;k<rowspan[i][j];++k)
                    relHeight += getRelHeight_real(pixHeightRowsActual[i+k]);

                const float posX = relPosX + relWidth  / 2;
                const float posY = relPosY - relHeight / 2;

                payloads.elementAt(i * numCols + j).position.set(posX, posY);
            }
            relPosX += getRelWidth_real(pixWidthColsActual[j]);
        }
        relPosY -= getRelHeight_real(pixHeightRowsActual[i]);
    }
}

void hcTable::action(){

}

bool hcTable::hasToBeRedrawn(uint width, uint height){

    // has any payload changed its size ?
    if((width == imgDraw.width) && (height == imgDraw.height))
    {
        bool result = false;
        for(uint i=0;i<numRows;++i)
        {
            for(uint j=0;j<numCols;++j)
            {
                if(colspan[i][j] > 0 && rowspan[i][j] > 0)
                {
                    uint widthNext = 0;
                    for(uint k=0;k<colspan[i][j];++k)
                        widthNext += pixWidthColsActual[j+k] - 2 * windowState().pixelLength(padding);

                    uint heightNext = 0;
                    for(uint k=0;k<rowspan[i][j];++k)
                        heightNext += pixHeightRowsActual[i+k] - 2 * windowState().pixelLength(padding);

                    if(payloads.isSlotOccupied(i * numCols +j)
                            && payloads.elementAt(i * numCols + j).hasToBeRedrawn(widthNext, heightNext))
                        result = true;
                }
            }
        }

        if(result)      // at least some payload requests to be redrawn
        {
            determineRequiredSize();
            determinePayloadPositions();
            imgDraw.init(0, 0);
            hasToBeRedrawn(width, height);
            return true;
        }
        else
        {
            if(relPosSBVert != relPosSBVertLast || relPosSBHor != relPosSBHorLast) // user changed position of scroll bar
            {
                relPosSBHorLast = relPosSBHor;
                relPosSBVertLast = relPosSBVert;
                imgDraw.init(0, 0);
                hasToBeRedrawn(width, height);
                return true;
            }
        }

        return false;   // nothing to be done as all elements are up to date
    }

    // instruction flow reaches this only if this table has to be redrawn: the drawing's size decides whether it
    // scrolls, the scroll bars taking their strips of it, and the room left beside them goes to the columns and rows

    imgDraw.init(width, height);
    determineScrollability();
    const uint visibleWidth     = visibleDrawWidth();
    const uint visibleHeight    = visibleDrawHeight();

    uint accHeight  = 0;
    for(uint i=0;i<numRows;++i)
        accHeight += pixHeightRowsReq[i];

    uint accWidth   = 0;
    for(uint j=0;j<numCols;++j)
        accWidth += pixWidthColsReq[j];

    uint addWidth  = 0;
    uint addHeight = 0;

    if(accWidth <= visibleWidth)
        addWidth   = static_cast<uint>(floor(static_cast<float>(visibleWidth  - accWidth)  / static_cast<float>(numCols)));

    if(accHeight <= visibleHeight)
        addHeight  = static_cast<uint>(floor(static_cast<float>(visibleHeight - accHeight) / static_cast<float>(numRows)));

    for(uint i=0;i<numRows;++i)
        pixHeightRowsActual[i] = pixHeightRowsReq[i] + addHeight;

    for(uint j=0;j<numCols;++j)
        pixWidthColsActual[j]  = pixWidthColsReq[j]  + addWidth;

    // the content: every cell, the first row at the top, as determinePayloadPositions() places them
    imgReal.init(max(visibleWidth,  accWidth  + addWidth  * numCols),
                 max(visibleHeight, accHeight + addHeight * numRows), char2RGBA8(255,255,255,155));
    determinePayloadPositions();

    const uint pad  = windowState().pixelLength(padding);
    uint rowTop     = imgReal.height;                   // the image's first row is its bottom

    for(uint i=0;i<numRows;++i)
    {
        uint insertPosX = pad;

        for(uint j=0;j<numCols;++j)
        {
            if(colspan[i][j] > 0 && rowspan[i][j] > 0)
            {
                uint subWidth = 0;
                for(uint k=0;k<colspan[i][j];++k)
                    subWidth += pixWidthColsActual[j+k];
                subWidth -= 2 * pad * colspan[i][j];

                uint spanHeight = 0;
                for(uint k=0;k<rowspan[i][j];++k)
                    spanHeight += pixHeightRowsActual[i+k];
                const uint subHeight    = spanHeight - 2 * pad * rowspan[i][j];
                const uint insertPosY   = rowTop - spanHeight + pad;

                const uint *drawn = payloads.elementAt(i * numCols + j).draw(subWidth, subHeight);
                if(drawn == nullptr)                    // a payload that draws nothing leaves its cell empty
                    PRINTERR("the payload in row " + to_string(i) + ", column " + to_string(j) + " drew nothing at "
                             + to_string(subWidth) + " x " + to_string(subHeight));
                else
                {
                    hcImageRGBA subImage;
                    subImage.loadFromArray(drawn, subWidth, subHeight);
                    imgReal.insertSubimage(subImage, static_cast<int>(insertPosX), static_cast<int>(insertPosY));
                }
            }
            insertPosX += pixWidthColsActual[j];
        }
        rowTop -= pixHeightRowsActual[i];
    }

    if(scrollVert || scrollHorz){

        // the part of the content the scroll bars point at, above the horizontal bar and left of the vertical one
        imgDraw.init(imgDraw.width, imgDraw.height, char2RGBA8(50,50,50,255));

        const uint startPosX    = scrollStartX();
        const uint startPosY    = scrollStartY();
        const uint bottom       = imgDraw.height - visibleHeight;

        for(uint i=0;i<visibleHeight;++i)
            for(uint j=0;j<visibleWidth;++j)
            	imgDraw(j, i + bottom) = imgReal(j + startPosX, i + startPosY);

        if(scrollVert)
        {
            const uint insertPosX = imgDraw.width - pixWidthSBVert;
            const uint insertPosY = 0;
            printVerticalScrollbar();
            imgDraw.insertSubimage(imgSBVert, static_cast<int>(insertPosX), static_cast<int>(insertPosY));
        }

        if(scrollHorz)
        {
            const uint insertPosX = 0;
            const uint insertPosY = 0;
            printHorizontalScrollbar();
            imgDraw.insertSubimage(imgSBHor, insertPosX, insertPosY);
        }
    }
    else
        imgDraw = imgReal;

    return true;
}

uint hcMenuEntry::visibleDrawWidth() const{

    return imgDraw.width - (scrollVert ? min(imgDraw.width, pixWidthSBVert) : 0);
}

uint hcMenuEntry::visibleDrawHeight() const{

    return imgDraw.height - (scrollHorz ? min(imgDraw.height, pixHeightSBHor) : 0);
}

uint hcMenuEntry::scrollStartX() const{

    return static_cast<uint>(relPosSBHor * static_cast<float>(imgReal.width - visibleDrawWidth()));
}

uint hcMenuEntry::scrollStartY() const{

    return static_cast<uint>((1 - relPosSBVert) * static_cast<float>(imgReal.height - visibleDrawHeight()));
}

uint *hcTable::draw(uint width, uint height){

    hasToBeRedrawn(width, height);
    return imgDraw.getData();
}

hcMenuPayload* hcTable::clickHitPayload(const Vec2D &relClickPos, Vec2D &relPosPayloadHit, bool &clickHitVerticalScrollbar, bool &clickHitHorizontalScrollbar){

    clickHitVerticalScrollbar   = false;
    clickHitHorizontalScrollbar = false;
    if(imgDraw.width == 0 || imgDraw.height == 0)       // not drawn yet: nothing to hit
        return nullptr;

    // the click in the drawing's pixels, the first row at the bottom; the scroll bars where the drawing has them
    const double pixX = (relClickPos[0] + 1.0) / 2.0 * imgDraw.width;
    const double pixY = (relClickPos[1] + 1.0) / 2.0 * imgDraw.height;
    const uint bottom = imgDraw.height - visibleDrawHeight();

    if(scrollVert && pixX >= visibleDrawWidth())
        clickHitVerticalScrollbar   = true;
    else if(scrollHorz && pixY < bottom)
        clickHitHorizontalScrollbar = true;

    if(clickHitVerticalScrollbar || clickHitHorizontalScrollbar)
    {
        relPosPayloadHit = relClickPos;
        return this;
    }

    // the content under it, shifted as the scroll bars shift the drawing
    Vec2D relPosCell;
    relPosCell(0) = (pixX + scrollStartX())          / imgReal.width  * 2.0 - 1.0;
    relPosCell(1) = (pixY - bottom + scrollStartY()) / imgReal.height * 2.0 - 1.0;

    for(uint i=0;i<numRows;++i)
        for(uint j=0;j<numCols;++j)
        {
            if(colspan[i][j] == 0 || rowspan[i][j] == 0 || !payloads.isSlotOccupied(i*numCols+j))
                continue;                               // a spanned cell, or an empty one: nothing to hit
            const hcMenuPayload &payload = payloads.elementAt(i*numCols+j);
            const auto cellPosX = static_cast<float>(payload.position[0]);
            const auto cellPosY = static_cast<float>(payload.position[1]);

            float cellWidthRel = 0;
            for(uint k=0;k<colspan[i][j];++k)
                cellWidthRel += getRelWidth_real(pixWidthColsActual[j+k]);

            float cellHeightRel = 0;
            for(uint k=0;k<rowspan[i][j];++k)
                cellHeightRel += getRelHeight_real(pixHeightRowsActual[i+k]);

            const float relPosLeft    = cellPosX - cellWidthRel  / 2;
            const float relPosRight   = cellPosX + cellWidthRel  / 2;
            const float relPosBottom  = cellPosY - cellHeightRel / 2;
            const float relPosTop     = cellPosY + cellHeightRel / 2;


            // the cell's area, padding included: the payload is given the click relative to it
            if((relPosCell[0] > relPosLeft) && (relPosCell[0] < relPosRight) \
                    && (relPosCell[1] > relPosBottom) && (relPosCell[1] < relPosTop))
            {                
                Vec2D relPosNextPayload;
                relPosNextPayload(0) = posTransform(relPosLeft,   relPosRight,  -1.0f, 1.0f, static_cast<float>(relPosCell[0]));
                relPosNextPayload(1) = posTransform(relPosBottom, relPosTop,    -1.0f, 1.0f, static_cast<float>(relPosCell[1]));

                hcMenuPayload *result = payloads.elementAt(i*numCols+j).clickHitPayload(
                            relPosNextPayload, relPosPayloadHit, clickHitVerticalScrollbar, clickHitHorizontalScrollbar);

                return result;
            }
        }
    return nullptr;
}

void hcTable::determineCommonCheckboxSize(){

    uint hwMin = pixHeightRowsReq[0];
    for(uint i=1;i<numRows;++i)
    {
        if(pixHeightRowsReq[i] - 2 * windowState().pixelLength(padding) < hwMin)
            hwMin = pixHeightRowsReq[i] - 2 * windowState().pixelLength(padding);
    }

    for(uint j=1;j<numCols;++j)
    {
        if(pixWidthColsReq[j]  - 2 * windowState().pixelLength(padding) < hwMin)
            hwMin = pixWidthColsReq[j] - 2 * windowState().pixelLength(padding);
    }

    commonCheckboxSize = hwMin;

    hcCheckbox::imageOutputHeightChecked   = hwMin;
    hcCheckbox::imageOutputHeightUnchecked = hwMin;
    hcCheckbox::imageOutputWidthChecked    = hwMin;
    hcCheckbox::imageOutputWidthUnchecked  = hwMin;
    hcCheckbox::sizeChange = true;
}

void hcTable::dump() const{

    printf("--- Dumping hcTable: %u x %u cells, padding %f\n", numRows, numCols, static_cast<double>(padding));
    hcMenuEntry::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Menu
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenu::hcMenu(std::unique_ptr<hcMenuEntry> menuRoot) :
    root(std::move(menuRoot)),
    activeCursor(root.get())
{}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Menu2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcMenu2D::hcMenu2D(std::unique_ptr<hcMenuEntry> menuRoot, const Fonthandler &menuFont, GLFWwindow *menuWindow,
                   double relWidth, double relHeight) :
    hcMenu(std::move(menuRoot)),
    window(menuWindow)
{
    font.init(menuFont.filename, menuFont.size);

    root->determineRequiredSize();
    if(relWidth == 0.0)
        pixWidthActual  = root->reqPixelWidth();
    else
    {
        pixWidthActual  = windowState().pixelWidth(static_cast<float>(relWidth));
        if(pixWidthActual < root->reqPixelWidth())
        {
            PRINTERR("the menu asked for is " + to_string(pixWidthActual) + " pixels wide, its root needs "
                     + to_string(root->reqPixelWidth()) + ": as wide as that");
            pixWidthActual = root->reqPixelWidth();
        }
    }
    if(relHeight == 0.0)
        pixHeightActual = root->reqPixelHeight();
    else
    {
        pixHeightActual = windowState().pixelHeight(static_cast<float>(relHeight));
        if(pixHeightActual < root->reqPixelHeight())
        {
            PRINTERR("the menu asked for is " + to_string(pixHeightActual) + " pixels high, its root needs "
                     + to_string(root->reqPixelHeight()) + ": as high as that");
            pixHeightActual = root->reqPixelHeight();
        }
    }

    const float relW  = windowState().relWidth(pixWidthActual);
    const float relH = windowState().relHeight(pixHeightActual);

    frameID     = static_cast<uint>(createFrame(Vec2D(0.0,0.0), relW, relH));
    canvasID    = static_cast<uint>(createCanvas(Vec2D(0.0,0.0), relW, relH));

    root->draw(pixWidthActual, pixHeightActual);        // the root's image is the canvas
    paintCanvas(canvasID, root->imgDraw);

    relPosition.set(0.0, 0.0);
}

void hcMenu2D::draw()
{
    // the root redraws what has changed into its image, and says so: only then is the canvas painted again.
    // An unchanged frame costs nothing - the star system draws its 1024 x 1024 overlay every frame
    if(root->hasToBeRedrawn(pixWidthActual, pixHeightActual))
        paintCanvas(canvasID, root->imgDraw);
    Overlay::draw();
}

void hcMenu2D::draw(GLuint /*programID*/)
{
	throw std::runtime_error("hcMenu2D::draw(GLuint programID) is disabled. Use draw(void) instead.");
}

namespace {

// whether a position lies on the menu: within its relative coordinates
bool relPosValid(const Vec2D &pos)
{
    if(pos[0] <= 1.0 && pos[0] >= -1.0)
        if(pos[1] <= 1.0 && pos[1] >= -1.0)
            return true;
    return false;
}

}   // namespace

void hcMenu2D::getRelPosMouse(Vec2D &relPosMouse) const
{
    double mouseAbsX = 0.0, mouseAbsY = 0.0;
    glfwGetCursorPos(window, &mouseAbsX, &mouseAbsY);

    const float mouseRelX = (static_cast<float>(mouseAbsX) / static_cast<float>(windowState().width)  - 0.5f) * 2.0f;
    const float mouseRelY = (1 - static_cast<float>(mouseAbsY) / static_cast<float>(windowState().height) - 0.5f) * 2.0f;

    const auto payloadPosX        = static_cast<float>(relPosition[0]);
    const auto payloadPosY        = static_cast<float>(relPosition[1]);
    const float payloadRelWidth   = windowState().relWidth(pixWidthActual);
    const float payloadRelHeight  = windowState().relHeight(pixHeightActual);

    const float relPosLeft    = payloadPosX - payloadRelWidth  / 2;
    const float relPosRight   = payloadPosX + payloadRelWidth  / 2;
    const float relPosBottom  = payloadPosY - payloadRelHeight / 2;
    const float relPosTop     = payloadPosY + payloadRelHeight / 2;

    relPosMouse(0) = posTransform(relPosLeft, relPosRight, -1.0, 1.0, mouseRelX);
    relPosMouse(1) = posTransform(relPosBottom, relPosTop, -1.0, 1.0, mouseRelY);
}

void hcMenu2D::getAbsPosMouse(Vec2D &absPosMouse) const
{
    double mouseAbsX = 0.0, mouseAbsY = 0.0;
    glfwGetCursorPos(window, &mouseAbsX, &mouseAbsY);

    absPosMouse(0) = mouseAbsX;
    absPosMouse(1) = mouseAbsY;
}


void hcMenu2D::userInput()
{
    Vec2D relPosMouseClick;
    Vec2D absPosMouseDrag;

    if(!visible)        // a hidden menu takes no clicks: the captured mouse is held in the window's middle, on it
        return;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        if(!mouseLeftHold)
        {
            clickedPayload              = nullptr;     // a press starts a click of its own
            clickHitVerticalScrollbar   = false;
            clickHitHorizontalScrollbar = false;
            getRelPosMouse(relPosMouseClick);
            getAbsPosMouse(absPosMouseClick);
            if(relPosValid(relPosMouseClick))
                clickedPayload = root->clickHitPayload(relPosMouseClick, relPosPayloadHit, \
                                                       clickHitVerticalScrollbar, clickHitHorizontalScrollbar);
            mouseLeftHold = true;
        }
        else
        {
            getAbsPosMouse(absPosMouseDrag);
            if(clickHitVerticalScrollbar)
            {                
                const auto relPosChangeY = static_cast<int>(absPosMouseDrag[1] - absPosMouseClick[1]);
                clickedPayload->incrementVerticallScroll(relPosChangeY);
                absPosMouseClick	= absPosMouseDrag;
            }

            if(clickHitHorizontalScrollbar)
            {
                const auto relPosChangeX = static_cast<int>(absPosMouseDrag[0] - absPosMouseClick[0]);
                clickedPayload->incrementHorizontalScroll(relPosChangeX);
                absPosMouseClick	= absPosMouseDrag;
            }
        }
    }
    else if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE && mouseLeftHold)
    {
        hcMenuPayload *result = nullptr;
        bool dummy0 = false, dummy1 = false;

        Vec2D relPosClick;
        getRelPosMouse(relPosClick);

        if(relPosValid(relPosClick))
            result = root->clickHitPayload(relPosClick, relPosPayloadHit, dummy0, dummy1);

        if(result != nullptr && clickedPayload != nullptr && result == clickedPayload)
            result->action();

        mouseLeftHold = false;
    }
}
