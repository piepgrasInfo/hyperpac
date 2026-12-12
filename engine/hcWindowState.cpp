#include "engine/hcWindowState.h"
#include "engine/hcTools.h"

#include <algorithm>

namespace {

hcWindowState defaults;                         // the program's window before an engine runs, and the tests'
hcWindowState *current = &defaults;

}   // namespace

uint hcWindowState::pixelWidth(float relWidth) const
{
    return static_cast<uint>(relWidth * widthPixelScale);
}

uint hcWindowState::pixelHeight(float relHeight) const
{
    return static_cast<uint>(relHeight * heightPixelScale);
}

uint hcWindowState::pixelLength(float relLength) const
{
    return std::min(pixelWidth(relLength), pixelHeight(relLength));
}

float hcWindowState::relWidth(uint pixWidth) const
{
    return static_cast<float>(pixWidth) / widthPixelScale;
}

float hcWindowState::relHeight(uint pixHeight) const
{
    return static_cast<float>(pixHeight) / heightPixelScale;
}

float hcWindowState::relLength(uint pixLength) const
{
    return std::min(relWidth(pixLength), relHeight(pixLength));
}

hcWindowState &windowState()
{
    return *current;
}

void makeWindowStateCurrent(hcWindowState *state)
{
    current = state != nullptr ? state : &defaults;
}

float pixPosToRelPos(uint pixPos, uint maxPixPos)
{
    return posTransform(0, static_cast<float>(maxPixPos), -1.0f, 1.0f, static_cast<float>(pixPos));
}
