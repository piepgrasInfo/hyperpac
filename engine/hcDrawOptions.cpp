#include "engine/hcDrawOptions.h"

#include "engine/hcTools.h"

#include <cstdio>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                         hcDrawOptions
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDrawOptions::hcDrawOptions(bool depth, bool culling, bool texColor, bool monoColor, bool lighting,
                             bool blending, bool seamless, bool shown, uint colour, GLuint mode) :
    depthTest(depth), backfaceCulling(culling), useTexColor(texColor), monoColorTexture(monoColor),
    computeLighting(lighting), useBlending(blending), seamlessTextures(seamless), visible(shown),
    color(colour), renderingMode(mode)
{}

void hcDrawOptions::dump() const{

    printf("depthTest:\t\t%u\n", depthTest);
    printf("backfaceCulling:\t%u\n", backfaceCulling);
    printf("useTexColor:\t\t%u\n", useTexColor);
    printf("monoColorTexture:\t%u\n", monoColorTexture);
    printf("computeLighting:\t%u\n", computeLighting);
    printf("useBlending:\t\t%u\n", useBlending);
    printf("seamlessTextures:\t%u\n", seamlessTextures);
    printf("visible:\t\t%u\n", visible);
    printf("color:\t\t\t");
    printHexCodedInt(color);
    printf("renderingMode:\t\t%u\n", renderingMode);
}
