#include "src/wrTriangle.h"
#include "src/delaunayTriangulationUtils.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <memory>
#include <vector>

hcWrapTriangle::hcWrapTriangle(){

    initNULL();
}

hcWrapTriangle::~hcWrapTriangle(){

    clear();
}

void hcWrapTriangle::initNULL(triangulateio &triIO){

    triIO.numberofpoints            = 0;
    triIO.numberofpointattributes   = 0;
    triIO.pointlist                 = nullptr;
    triIO.pointattributelist        = nullptr;
    triIO.pointmarkerlist           = nullptr;

    triIO.numberoftriangles         = 0;
    triIO.numberoftriangleattributes = 0;
    triIO.numberofcorners           = 0;
    triIO.trianglelist              = nullptr;
    triIO.triangleattributelist     = nullptr;
    triIO.trianglearealist          = nullptr;
    triIO.neighborlist              = nullptr;

    triIO.numberofsegments          = 0;
    triIO.segmentlist               = nullptr;
    triIO.segmentmarkerlist         = nullptr;

    triIO.numberofholes             = 0;
    triIO.holelist                  = nullptr;

    triIO.numberofregions           = 0;
    triIO.regionlist                = nullptr;

    triIO.numberofedges             = 0;
    triIO.edgelist                  = nullptr;
    triIO.edgemarkerlist            = nullptr;
    triIO.normlist                  = nullptr;
}

void hcWrapTriangle::initNULL(){

    initNULL(in);
    initNULL(out);
    initNULL(vorout);

    delPointArray.clear();
}

void hcWrapTriangle::clear(triangulateio &triIO){

    if(triIO.pointlist != nullptr)
        free(triIO.pointlist);

    if(triIO.pointattributelist != nullptr)
        free(triIO.pointattributelist);

    if(triIO.pointmarkerlist != nullptr)
        free(triIO.pointmarkerlist);

    if(triIO.trianglelist != nullptr)
        free(triIO.trianglelist);

    if(triIO.triangleattributelist != nullptr)
        free(triIO.triangleattributelist);

    if(triIO.trianglearealist != nullptr)
        free(triIO.trianglearealist);

    if(triIO.neighborlist != nullptr)
        free(triIO.neighborlist);

    if(triIO.segmentlist != nullptr)
        free(triIO.segmentlist);

    if(triIO.segmentmarkerlist != nullptr)
        free(triIO.segmentmarkerlist);

    if(triIO.holelist != nullptr)
        free(triIO.holelist);

    if(triIO.regionlist != nullptr)
        free(triIO.regionlist);

    if(triIO.edgelist != nullptr)
        free(triIO.edgelist);

    if(triIO.edgemarkerlist != nullptr)
        free(triIO.edgemarkerlist);

    if(triIO.normlist != nullptr)
        free(triIO.normlist);
}

void hcWrapTriangle::clear(){

    clear(in);
    clear(out);
    clear(vorout);
    initNULL();					// WT5: the point array emptied once - clear(triangulateio &) freed it, three times
}

void hcWrapTriangle::init(const hcSetStorage<DelPointPr> &pointStorage){

    clear();

    in.numberofpoints           = static_cast<int>(pointStorage.numOccupiedSlots);
    in.pointlist                = static_cast<double *>(malloc(sizeof(double) * static_cast<size_t>(in.numberofpoints) * 2));

    delPointArray.resize(static_cast<size_t>(in.numberofpoints));

    uint pointCnt = 0;
    for(uint i=0;i<=pointStorage.lastOccSlot;++i)
        if(pointStorage.occupied[i])
        {
            in.pointlist[2*pointCnt]    = pointStorage[i].planarPos[0];
            in.pointlist[2*pointCnt+1]  = pointStorage[i].planarPos[1];
            delPointArray[pointCnt]     = pointStorage[i].parent;
            ++pointCnt;
        }
}

void hcWrapTriangle::triang(){

    char switches[sizeof(triangleSwitches)];		// Triangle takes them non-const
    std::copy_n(triangleSwitches, sizeof(triangleSwitches), switches);
    triangulate(switches, &in, &out, &vorout);
}

void hcWrapTriangle::createDelVertices(hcSetStorage<DelVert> &vertStorage, uint triangulationID) const{

    PRINTMSG(2, "Export triangles to DelVertices");

    if(out.numberoftriangles == 0)
    {
        PRINTERR("Number of triangles = 0: no triangles made");
        return;
    }

    const auto numTriangles = static_cast<uint>(out.numberoftriangles);
    vertStorage.init(numTriangles);

    std::vector<std::unique_ptr<DelVert>> vertArray(numTriangles);

    PRINTMSG(2, "Create vertices: " + std::to_string(out.numberoftriangles));
    for(uint i=0;i<numTriangles;++i)
    {
        // parked (kept at the gate): the debug prints
        //printf("i: %u\n", i);
        const int ind0 = out.trianglelist[i*3 + 0];
        const int ind1 = out.trianglelist[i*3 + 1];
        const int ind2 = out.trianglelist[i*3 + 2];

        //printf("ind0: %i, ind1: %i, ind2: %i\n", ind0, ind1, ind2);

        DelPoint *p0 = delPointArray[static_cast<size_t>(ind0)];
        DelPoint *p1 = delPointArray[static_cast<size_t>(ind1)];
        DelPoint *p2 = delPointArray[static_cast<size_t>(ind2)];

        vertArray[i]        = std::make_unique<DelVert>(p0, p1, p2, triangulationID);	// WT3: it was 1, whatever the triangulation
    }

    PRINTMSG(2, "Setting neighbors");
    for(uint i=0;i<numTriangles;++i)
    {
        const int ind0 = out.neighborlist[i*3 + 0];
        const int ind1 = out.neighborlist[i*3 + 1];
        const int ind2 = out.neighborlist[i*3 + 2];

        // parked (kept at the gate): the debug prints of the neighbours - a /* //*/ toggle before
        //printf("i: %u\n",i);
        //fflush(stdout);
        //printf("neighbor0: %i\n", ind0);
        //fflush(stdout);
        //printf("neighbor1: %i\n", ind1);
        //fflush(stdout);
        //printf("neighbor2: %i\n", ind2);
        //fflush(stdout);

        if(ind0 != -1)
            vertArray[i]->setNeighbor(vertArray[static_cast<size_t>(ind0)].get(), false);

        if(ind1 != -1)
            vertArray[i]->setNeighbor(vertArray[static_cast<size_t>(ind1)].get(), false);

        if(ind2 != -1)
            vertArray[i]->setNeighbor(vertArray[static_cast<size_t>(ind2)].get(), false);
    }

    for(std::unique_ptr<DelVert> &vert : vertArray)
        vertStorage.appendElement(*vert.release());		// the storage takes them over
}

void hcWrapTriangle::dump(const triangulateio &triIO){

    printf("Dumping triangulateIO:\n");
    printf("# points:\t\t%i\n", triIO.numberofpoints);
    printf("# point attr:\t\t%i\n", triIO.numberofpointattributes);
    printf("# triangles:\t\t%i\n", triIO.numberoftriangles);
    printf("# triangle attr:\t%i\n", triIO.numberoftriangleattributes);
    printf("# corners:\t\t%i\n", triIO.numberofcorners);
    printf("# segments:\t\t%i\n", triIO.numberofsegments);
    printf("# holes:\t\t%i\n", triIO.numberofholes);
    printf("# regions:\t\t%i\n", triIO.numberofregions);
    printf("# edges:\t\t%i\n", triIO.numberofedges);
}
