/*!	\file
 * 	\brief Fluxtube's triangulations, its inside tests, its area and flux, its growth and its drawing
 */

#include "src/fluxtube.h"
#include "src/DMagline.h"

#include "engine/hcConstants.h"
#include "src/delaunayTriangulationUtils.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcFunction.h"

#include <atomic>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Fluxtube
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Fluxtube::Fluxtube(SphericalGrid &gridIn) :
    grid(gridIn),
    numHeightLevels(gridIn.numR),
    numMaxMaglines(maglineContainer.numMaxSlots),
    numMaglines(maglineContainer.numOccupiedSlots){

    resetShells();
    create3DObjects(TEX_NONE, PRIM_WIRE, MAGLINE_DRAW);
}

Fluxtube::Fluxtube(Vec3D **poslines, Vec3D **maglines, uint *numSamples, uint numMaglinesIn, SphericalGrid &gridIn, \
                   uint lowerShell, uint upperShell)
    : grid(gridIn),
      numHeightLevels(gridIn.numR),
      numMaxMaglines(maglineContainer.numMaxSlots),
      numMaglines(maglineContainer.numOccupiedSlots){

    for(uint i=0;i<numMaglinesIn;++i)
    {
        PRINTMSG(3, "line " + std::to_string(i) + ": " + std::to_string(numSamples[i]) + " samples");
        auto newMagline = std::make_unique<Magline3D>(numSamples[i], maglines[i], poslines[i]);
        maglineContainer.appendElement(*newMagline.release());		// the container's
    }

    initFromContainer(lowerShell, upperShell);
}

void Fluxtube::resetShells(){

    triangulations.clear();				// before the points they are made of
    triangulations.resize(numHeightLevels);
    delPointStorage = std::make_unique<hcSetStorage<DelPoint>[]>(numHeightLevels);
    for(uint i=0;i<numHeightLevels;++i)
        delPointStorage[i].init(10000);
    triangulationsValid.assign(numHeightLevels, false);
    triangulationsVisible.assign(numHeightLevels, false);
    area.assign(numHeightLevels, 0.0f);
    flux.assign(numHeightLevels, 0.0f);
}

void Fluxtube::initFromContainer(uint lowerShell, uint upperShell){

    resetShells();		// FT3: allocated again over init()'s, which leaked
    if(upperShell > numHeightLevels)	// FT2: taken as given - written past the arrays
    {
        PRINTERR("shells " + std::to_string(lowerShell) + " to " + std::to_string(upperShell) + " asked of a grid of "
                 + std::to_string(numHeightLevels) + " shells: up to its top");
        upperShell = numHeightLevels;
    }
    for(uint i=lowerShell;i<upperShell;++i)
    {
        if(debugTriang)
        {
            std::ofstream delTriLog("../delTriLog");			// FT8: fopen's result written through unasked
            delTriLog << "Triangulating level " << i << "\n";
        }

        // FT9: getValuesAtHeight's failure was not asked - a line not crossing the shell was a point at the origin
        const hcFloat height = grid.getPos(grid.getIndex(i,0,0), false)[0];
        uint numPoints = 0;
        for(uint j=0;j<numMaxMaglines;++j)
        {
            if(!maglineContainer.occupied[j])	continue;

            Magline3D *line = maglineContainer.elements[j];
            Vec3D pos, mag;
            if(!line->getValuesAtHeight(height, pos, mag))	continue;

            auto newPoint = std::make_unique<DelPoint>(pos, mag);
            (static_cast<DelPointPayloadMag*>(newPoint->payload.get()))->magline = line;
            delPointStorage[i].appendElement(*newPoint.release());	// the shell's
            ++numPoints;
        }

        if(numPoints < 3)
        {
            PRINTERR("shell " + std::to_string(i) + ": " + std::to_string(numPoints) + " lines cross it, fewer than 3 - not triangulated");
            continue;
        }

        triangulations[i]       = std::make_unique<MaglineTriangulation>(numMaglines * 100);
        DelPoint::resetID();
        DelVert::resetID();
        triangulationsValid[i]  = triangulations[i]->createTriangulation(delPointStorage[i]);
        triangulationsVisible[i]= triangulationsValid[i];
    }

    create3DObjects(TEX_NONE, PRIM_WIRE, MAGLINE_DRAW);
    // parked (refactored at the gate): the area and flux computed after every triangulation
    //determineCharaceristics();
}


bool Fluxtube::isMaglinePartOfFluxtube(const Magline &magline) const{

    const hcFloat scaleFacLower = 1 / magline.posdata[0][0];
    const hcFloat scaleFacUpper = 1 / magline.posdata[magline.numSamples-1][0];

    hcFloat dist1 = 0.0;
    hcFloat dist2 = 0.0;

    Magline3D *distLine1 = nullptr;
    Magline3D *distLine2 = nullptr;

    for(uint i=0;i<maglineContainer.numMaxSlots;++i)
    {
        if(maglineContainer.occupied[i])
        {
            if(fabs(magline.posdata[0][0] - maglineContainer.elements[i]->posdata[0][0]) * scaleFacLower > 0.01)
            {
                PRINTERR("the lines' lowest samples lie at different heights");
                break;
            }

            if(fabs(magline.posdata[magline.numSamples-1][0] - maglineContainer.elements[i]->posdata[maglineContainer.elements[i]->numSamples-1][0]) \
                    * scaleFacUpper > 0.01)
            {
                PRINTERR("the lines' highest samples lie at different heights");
                break;
            }

            const hcFloat distUpper = distOnUnitSphere(magline.posdata[magline.numSamples-1], maglineContainer.elements[i]->posdata[maglineContainer.elements[i]->numSamples-1]);
            if(distUpper < num_eps)
            {
                PRINTERR("the line is one of the tube's");
                return false;
            }

            if(dist2 == 0.0 || distUpper < dist2)
            {
                dist2 = distUpper;
                distLine2 = maglineContainer.elements[i];
            }

            if(dist1 == 0.0 || distUpper < dist1)
            {
                dist2 = dist1;
                distLine2 = distLine1;
                dist1 = distUpper;
                distLine1 = maglineContainer.elements[i];
            }
        }
    }

    if(distLine1 == nullptr)
    {
        PRINTERR("the tube has no line to measure against");
        return false;
    }

    hcFloat distLower = distOnUnitSphere(magline.posdata[0], distLine1->posdata[0]);
    hcFloat distUpper = distOnUnitSphere(magline.posdata[magline.numSamples-1], distLine1->posdata[distLine1->numSamples-1]);

    if(distLower < distUpper)
    {
        // parked (refactored at the gate): the nearest line marked in the open-line colour
        //distLine1->texturePointer = 1;
        return true;
    }

    if(distLine2 == nullptr)	// FT5: one line in the tube - read null
        return false;

    distLower = distOnUnitSphere(magline.posdata[0], distLine2->posdata[0]);
    distUpper = distOnUnitSphere(magline.posdata[magline.numSamples-1], distLine2->posdata[distLine2->numSamples-1]);

    //distLine2->texturePointer = 1;		// parked (refactored at the gate), as the nearest line's: when it belongs
    return distLower < distUpper;
}

bool Fluxtube::refineTriangulationLevel(uint level, float maxTriangleArea, uint numTriangPoints){

    if(!triangulationsValid[level])
    {
        PRINTERR("shell " + std::to_string(level) + " is not triangulated");
        return false;
    }

    hcSet<DelPoint> pointSet(2048);
    triangulations[level]->subdivideTriangulation(pointSet, maxTriangleArea, numTriangPoints);

    for(uint i=0;i<=pointSet.lastOccSlot;++i)
        if(pointSet.occupied[i])
        {
            DelPoint &point = pointSet[i];
            auto candidate = std::make_unique<Magline3D>();
            const unsigned char result = candidate->createMaglineThroughPos(grid, point.coordsSpher);

            if(result <= 1 && isMaglinePartOfFluxtube(*candidate))	// a rejected line freed (FT6: leaked)
            {
                Magline3D *magline = candidate.release();
                maglineContainer.appendElement(*magline);
                (static_cast<DelPointPayloadMag*>(point.payload.get()))->magline = magline;
                for(uint j=0;j<numHeightLevels;++j)
                {
                    if(j != level && triangulationsValid[j])
                    {
                        const hcFloat height = grid.getPos(grid.getIndex(j,0,0), false)[0];
                        Vec3D pos;
                        Vec3D magVec;

                        if(magline->getValuesAtHeight(height, pos, magVec))
                        {
                            auto newPoint = std::make_unique<DelPoint>(pos, magVec);
                            (static_cast<DelPointPayloadMag*>(newPoint->payload.get()))->magline = magline;
                            bool valid = true;
                            if(triangulations[j]->insertDataPoint(newPoint.get(), &valid))	// FT6: the caller's - never stored
                                delPointStorage[j].appendElement(*newPoint.release());
                            if(!valid)
                            {
                                PRINTERR("inserting a point broke shell " + std::to_string(j) + "'s triangulation");
                                triangulationsValid[j] = false;
                            }
                        }
                    }
                }
            }
            delPointStorage[level].appendElement(point);	// FT6: shell 0's storage whatever the shell
        }

    //determineCharaceristics();		// parked, as after initFromContainer
    return true;
}

bool Fluxtube::appendMagline(Magline3D &magline){

    maglineContainer.appendElement(magline);
    for(uint j=0;j<numHeightLevels;++j)
    {
        if(triangulationsValid[j])
        {
            const hcFloat height = grid.getPos(grid.getIndex(j,0,0), false)[0];
            Vec3D pos;
            Vec3D magVec;

            if(magline.getValuesAtHeight(height, pos, magVec))
            {
                auto newPoint = std::make_unique<DelPoint>(pos, magVec);
                (static_cast<DelPointPayloadMag*>(newPoint->payload.get()))->magline = &magline;

                bool valid = true;
                if(triangulations[j]->insertDataPoint(newPoint.get(), &valid))	// a refused one freed (FT6's kind)
                    delPointStorage[j].appendElement(*newPoint.release());

                if(!valid)
                {
                    PRINTERR("inserting a point broke shell " + std::to_string(j) + "'s triangulation");
                    triangulationsValid[j] = false;
                    if(j==numHeightLevels-1)
                        return false;
                }
            }
        }
    }

    return true;
}

bool Fluxtube::expandFluxtube(){

    if(!triangulationsValid[numHeightLevels-1])
    {
        PRINTERR("the top shell (" + std::to_string(numHeightLevels-1) + ") is not triangulated");
        return false;
    }
    if(!triangulationsValid[0])
    {
        PRINTERR("the bottom shell is not triangulated");
        return false;
    }

    const hcFloat angStepSize = 0.01;

    MaglineTriangulation &triang = *triangulations[numHeightLevels-1];
    uint counter = 0;
    bool changed = true;

    while(changed && counter < 4)
    {
        changed = false;
        triang.findBoundaryVertices();
        PRINTMSG(3, "expansion step " + std::to_string(counter));

        // FT10: the boundary triangles were walked while each line added retriangulated the shell and freed some of
        // them - every open side's midpoint is taken first, then traced
        std::vector<Vec3D> candidates;
        for(uint i=0;i<triang.numBoundaryVertices;++i)
        {
            const DelVert &vertex = *triang.boundaryVertices[i];
            Vec3D pos;
            if(vertex.vert0 == nullptr)
            {
                getPosOnGreatArc(vertex.point1->coordsSpher, vertex.point2->coordsSpher, 0.5, pos);
                candidates.push_back(pos);
            }
            if(vertex.vert1 == nullptr)
            {
                getPosOnGreatArc(vertex.point2->coordsSpher, vertex.point0->coordsSpher, 0.5, pos);
                candidates.push_back(pos);
            }
            if(vertex.vert2 == nullptr)
            {
                getPosOnGreatArc(vertex.point0->coordsSpher, vertex.point1->coordsSpher, 0.5, pos);
                candidates.push_back(pos);
            }
        }

        for(uint i=0;i<candidates.size();++i)
        {
            PRINTMSG(3, "boundary side " + std::to_string(i) + " / " + std::to_string(candidates.size()));
            auto magline = std::make_unique<Magline3D>();
            const unsigned char result = magline->createMaglineThroughPos(grid, candidates[i]);
            if(result <= 1 && isMaglinePartOfFluxtube(*magline))
            {
                changed = true;
                if(!appendMagline(*magline.release()))
                    return false;
            }
        }


        triang.findBoundaryPoints();

        const Vec3D comCart = triang.centerOfMass.convCoordSpher2Cart();


        for(uint i=0;i<triang.numBoundaryPoints;++i)
        {
            if(static_cast<DelPointPayloadMag*>(triang.boundaryPoints[i]->payload.get())->magline != nullptr)
            {
                PRINTMSG(3, "checking a point outside the boundary");

                Vec3D dirVec(triang.boundaryPoints[i]->coordsCart);
                dirVec		-= comCart;
                dirVec		= dirVec.convVecCart2Spher(triang.boundaryPoints[i]->coordsCart);
                dirVec(0) 	= 0.0;
                dirVec		= dirVec.convVecSpher2Cart(triang.boundaryPoints[i]->coordsCart);
                dirVec.scale(angStepSize / dirVec.length());

                Vec3D newPos(triang.boundaryPoints[i]->coordsCart);
                newPos	+= dirVec;
                newPos 	= newPos.convCoordCart2Spher();
                newPos(0) = triang.centerOfMass[0];

                // parked (refactored at the gate): the point to be checked printed
                //newPos.dump();

                auto magline = std::make_unique<Magline3D>();
                const unsigned char result = magline->createMaglineThroughPos(grid, newPos);

                if(result <= 1 && isMaglinePartOfFluxtube(*magline))
                {
                    changed = true;
                    if(!appendMagline(*magline.release()))
                        return false;
                }
            }
        }

        determineCharaceristics();
        ++counter;
    }

    return true;
}

bool Fluxtube::edgeInsideFT(const DelPoint &p0, const DelPoint &p1) const
{
    Vec3D pos;
    pos.content[0] = p0.coordsSpher[0];
    pos.content[1] = 0.5 * (p0.coordsSpher.content[1] + p1.coordsSpher[1]);
    pos.content[2] = 0.5 * (p0.coordsSpher.content[2] + p1.coordsSpher[2]);

    Magline debugline;									// FT8: a new Magline3D, never freed
    debugline.createMaglineThroughPos(grid, pos, false);
    return false;
}

bool Fluxtube::checkBoundaryVertex(const DelVert &vertex, bool &edge0inFT, bool &edge1inFT, bool &edge2inFT) const
{
    if(!vertex.isOnBoundary())
    {
        PRINTERR("the triangle is not on the boundary");
        return true;
    }

    // each open side's answer in its out-parameter - they were never set; the side opposite point1 is (point2,
    // point0) - (point2, point1) before
    edge0inFT = vertex.vert0 == nullptr && edgeInsideFT(*vertex.point1, *vertex.point2);
    edge1inFT = vertex.vert1 == nullptr && edgeInsideFT(*vertex.point2, *vertex.point0);
    edge2inFT = vertex.vert2 == nullptr && edgeInsideFT(*vertex.point0, *vertex.point1);

    return false;
}

bool Fluxtube::isPointInsideFluxtube(const Vec3D &point) const
{
    Magline magline;
    const unsigned char result = magline.createMaglineThroughPos(grid, point, false);	// FT4: (true, false) - debug on, epsMin 0
    return result <= 1 && isMaglinePartOfFluxtube(magline);
}

void Fluxtube::determineCharaceristics()
{
#ifdef NUMTHREADS
    determinePartsOfFluxtube_inParallel(NUMTHREADS);
#else
    determinePartsOfFluxtube();
#endif
    float maxFlux = 0;
    float minFlux = 0;

    for(uint i=0;i<numHeightLevels;++i)
    {
        area[i] = 0.0;
        flux[i] = 0.0;

        if(triangulationsValid[i])
        {
            triangulations[i]->determineCharacteristics(false);
            for(uint j=0;j<=triangulations[i]->vertices.lastOccSlot;++j)
                if(triangulations[i]->vertices.occupied[j])
                {
                    if(static_cast<DelVertPayloadMag*>(triangulations[i]->vertices.elements[j]->payload.get())->isPartOfFluxube)
                    {
                        area[i] += triangulations[i]->vertices.elements[j]->area;
                        flux[i] += static_cast<DelVertPayloadMag*>(triangulations[i]->vertices.elements[j]->payload.get())->flux;
                    }
                }

            if(i != numHeightLevels-1)
            {
                if(fabs(flux[i]) > maxFlux)
                    maxFlux = fabs(flux[i]);

                if(fabs(flux[i]) < minFlux || minFlux == 0.0)
                    minFlux = fabs(flux[i]);
            }
        }

        PRINTMSG(3, "shell " + std::to_string(i) + (triangulationsValid[i] ? "" : " (not triangulated)") + ": area "
                 + toStr(area[i]) + ", flux " + toStr(flux[i]));
    }

    PRINTMSG(2, "the flux's largest relative fluctuation: " + toStr((maxFlux-minFlux) / minFlux));
}

void Fluxtube::checkLevel(uint level)
{
    for(uint j=0;j<=triangulations[level]->vertices.lastOccSlot;++j)
    {
        if(triangulations[level]->vertices.occupied[j])
        {
            DelVert &vertex = *triangulations[level]->vertices.elements[j];
            DelVertPayloadMag *payloadVert = (static_cast<DelVertPayloadMag*>(vertex.payload.get()));
            Vec3D pos;

            if((static_cast<DelPointPayloadMag*>(vertex.point0->payload.get()))->magline == nullptr)
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            if((static_cast<DelPointPayloadMag*>(vertex.point1->payload.get()))->magline == nullptr)
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            if((static_cast<DelPointPayloadMag*>(vertex.point2->payload.get()))->magline == nullptr)
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            getPosOnGreatArc(vertex.point0->coordsSpher, vertex.point1->coordsSpher, 0.5, pos);
            if(!isPointInsideFluxtube(pos))
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            getPosOnGreatArc(vertex.point1->coordsSpher, vertex.point2->coordsSpher, 0.5, pos);
            if(!isPointInsideFluxtube(pos))
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            getPosOnGreatArc(vertex.point2->coordsSpher, vertex.point0->coordsSpher, 0.5, pos);
            if(!isPointInsideFluxtube(pos))
            {
                payloadVert->isPartOfFluxube = false;
                continue;
            }

            payloadVert->isPartOfFluxube = true;
        }
    }
}

void Fluxtube::determinePartsOfFluxtube(){

    for(uint i=0;i<numHeightLevels;++i)
        if(triangulationsValid[i])
        {
            PRINTMSG(3, "checking shell " + std::to_string(i));
            checkLevel(i);
        }
}

// FT7: the threads shared volatile flags without atomics, the dispatcher spun over them, a thread that could not be
// started ended the program, and the end was polled with sleep(1). numThreads - 1 workers and the caller take the
// shells from one atomic counter now; each shell's triangles are written by one thread, the lines only read.
void Fluxtube::determinePartsOfFluxtube_inParallel(uint numThreads){

    std::atomic<uint> next{0};
    const auto check = [&]()
    {
        for(uint i = next++; i < numHeightLevels; i = next++)
            if(triangulationsValid[i])
                checkLevel(i);
    };

    std::vector<std::thread> workers;
    for(uint w=1; w<numThreads; ++w)
    {
        try
        {
            workers.emplace_back(check);
        }
        catch(const std::system_error &e)
        {
            PRINTERR("a thread could not be started (" + std::string(e.what()) + "): the others check its shells");
            break;
        }
    }
    check();
    for(std::thread &worker : workers)
        worker.join();
}

void Fluxtube::create3DObjects(textureID tex, primID prim, magID mag){

    const auto drawscale = static_cast<float>(1 / (1.5 * r_sol));

    hcDObject3D::init(numMaglines);
    texContainer = Magline3D::textureContainer;

    for(uint i=0; i<numHeightLevels; ++i)
    {
        if(triangulationsValid[i] && triangulationsVisible[i])
        {
            hcDObject3D ftVisSurf, ftVisWire, ftVisVoronoi;
            triangulations[i]->exportTriangulation(ftVisSurf, ftVisWire, ftVisVoronoi, drawscale, tex);
            if(prim == PRIM_SURF || prim == PRIM_BOTH)
                appendFragment(ftVisSurf, 0);
            if(prim == PRIM_WIRE || prim == PRIM_BOTH)
                appendFragment(ftVisWire, 0);
            // parked (refactored at the gate): the Voronoi vertices drawn too
            //appendFragment(ftVisVoronoi, 0);
        }
    }

    if(mag == MAGLINE_DRAW)
    {
        for(uint i=0; i<maglineContainer.numMaxSlots; ++i)
            if(maglineContainer.occupied[i])
                appendFragment(*std::make_unique<Magline3D>(maglineContainer[i]).release());	// FT1: copies - a redraw frees them
    }
}
