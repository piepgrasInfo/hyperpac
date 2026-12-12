#include "engine/math/hcFunction.h"
#include "src/delaunayTriangulationSpherical.h"
#include "src/delaunayVertex.h"
#include "engine/hcDObject3D.h"
#include "engine/hcTools.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

/*!	\brief closes the insertion's debug log when it goes out of scope	*/
struct LogCloser{
    void operator()(FILE *file) const { fclose(file); }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SphericalDelaunayTriangulation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


SphericalDelaunyTriangulation::SphericalDelaunyTriangulation(uint numMaxVerts, uint classIDIn) :
    classID(classIDIn){

    init(numMaxVerts);
}


SphericalDelaunyTriangulation::~SphericalDelaunyTriangulation(){

    clear();
}


void SphericalDelaunyTriangulation::clear(){

    vertices.clear();
    points.clear();

    boundaryVertices.clear();
    numBoundaryVertices = 0;
    boundaryPoints.clear();
    numBoundaryPoints   = 0;
    numTooFlat          = 0;
}


void SphericalDelaunyTriangulation::init(uint numMaxVerts){

    clear();

    vertices.init(numMaxVerts);
    points.init(3*numMaxVerts);
}


uint SphericalDelaunyTriangulation::numOfVerticesContainingLine(DelVert **list, uint numElements, DelPoint *p1, DelPoint *p2){

    if(debugTriang)
        printf("Check, how many vertices contain line %u -> %u:\n", p1->id, p2->id);
    uint count = 0;
    for(uint i=0;i<numElements;++i)
    {
        const DelVert *vert = list[i];

        if((vert != nullptr) && (vert->hasMember(*p1) && vert->hasMember(*p2)))
        {
            if(debugTriang)
                printf("Vertex %u contains this line\n", vert->id);
            ++count;
        }
    }
    if(debugTriang)
        printf("Number of vertices containing line %u -> %u: %u\n", p1->id, p2->id, count);
    return count;
}

void SphericalDelaunyTriangulation::dumpVerticesAndPointsToFile() const{

    // TS11: neither file was asked whether it opened
    FILE *delVertices = fopen("../delTriVertices", "w");
    if(delVertices == nullptr)
        PRINTERR("../delTriVertices cannot be written: no dump of the triangles");
    else
    {
        for(uint i=0;i<=vertices.lastOccSlot;++i)
            if(vertices.occupied[i])
                vertices[i].dumpToFile(delVertices);
        fclose(delVertices);
    }

    FILE *delPoints = fopen("../delTriPoints", "w");
    if(delPoints == nullptr)
        PRINTERR("../delTriPoints cannot be written: no dump of the points");
    else
    {
        for(uint i=0;i<=points.lastOccSlot;++i)
            if(points.occupied[i])
                points[i].dumpToFile(delPoints);
        fclose(delPoints);
    }
}

bool SphericalDelaunyTriangulation::createNewConvexHullTriangle(
        DelVert *vertex, DelVert *neighborVertex, uint edgeNumber, DelPoint *newPoint, DelPoint *point0, DelPoint *point1,
        DelVert **newVertices, uint *numNewVertices, uint numMaxNewVerts, [[maybe_unused]] float maxTriangleFlatness, FILE *delTriLog){

    DelVert *newVert        = nullptr;

    if(neighborVertex == nullptr)
    {
        const bool tester = (vertex->isEdgeLeftOfPoint(edgeNumber, *newPoint) && !vertex->hasMember(*newPoint));
        if(tester)
        {
            if(*numNewVertices >= numMaxNewVerts)	// TS4: checked only after the write below - past the slots
            {
                PRINTERR("numMaxNewVerts exceeded (" + std::to_string(*numNewVertices) + " >= " + std::to_string(numMaxNewVerts) + "): the point is not inserted");
                return false;
            }
            newVert = new DelVert(newPoint, point0, point1, classID);
            if(debugTriang)
                fprintf(delTriLog, "Edge0 - New conHull vertex %u created.\n", newVert->id);

            // parked (kept at the gate): the flatness test - if(true) stands in its place
            //if(newVert->flatness < maxTriangleFlatness)
            if(true)
            {
                if(debugTriang)
                    fprintf(delTriLog, "Set neighbors (%u <-> %u)\n", newVert->id, vertex->id);

                if(!vertex->setNeighbor(newVert))
                {
                    if(debugTriang)
                    {
                        printf("Shit! when trying to ensure convHull, setting neighbor of %u failed!\n", vertex->id);
                        printf("Hull vertex:\n");
                        vertex->dump();
                        printf("NewVertex:\n");
                        newVert->dump();
                    }						// TS7: it ended the program here
                    return false;
                }
                vertices.appendElement(*newVert);
                newVertices[(*numNewVertices)++] = newVert;
            }else
            {
                ++numTooFlat;
                PRINTERR("triangle " + std::to_string(newVert->id) + " too flat (" + std::to_string(newVert->flatness) + "): deleted");
                if(debugTriang)
                {
                    fprintf(delTriLog, "Vertex %u too flat (%E), delete it from list\n", newVert->id, newVert->flatness);
                    printf("Vertex %u too flat (%E), delete it from list\n", newVert->id, newVert->flatness);
                }                
                delete newVert;
                return false;	// not reached: the flatness test is parked, if(true) above
            }
        }
    }

    if(*numNewVertices >= numMaxNewVerts)
    {
        PRINTERR("numMaxNewVerts exceeded (" + std::to_string(*numNewVertices) + " >= " + std::to_string(numMaxNewVerts) + "): the point is not inserted");

        if(debugTriang)
        {
            fprintf(delTriLog, "ERROR! SphericalDelaunyTriangulation::insertDataPoint: numMaxNewVerts exceeded (%u >= %u)\n", *numNewVertices, numMaxNewVerts);
            dumpVerticesAndPointsToFile();
        }						// TS7: it ended the program here

        return false;
    }

    return true;

}

bool SphericalDelaunyTriangulation::insertDataPoint(DelPoint *point, bool *valid){

    // TS5: closed by hand on some returns, left open on others - and twice after the convex hull's refusal (TS7)
    const std::unique_ptr<FILE, LogCloser> logFile(debugTriang ? fopen("../delTriLog", "a") : nullptr);
    FILE *delTriLog = logFile.get();
    if(debugTriang && delTriLog == nullptr)		// TS15: the trace went to NULL - a crash
    {
        PRINTERR("../delTriLog cannot be written: the insertion's trace goes to stdout");
        delTriLog = stdout;
    }

    const uint numMaxSlots    = vertices.numMaxSlots;
    auto &occupied      = vertices.occupied;
    auto &elements  = vertices.elements;

    const float maxTriangleFlatness = INFINITY;

    if(debugTriang)
    {
        fprintf(delTriLog, "\n\n-------------------------------------------------------------------------------\n");
        fprintf(delTriLog, "-------------------------------------------------------------------------------\n");
        fprintf(delTriLog, "Insert a new point to triangulation. Point ID: %u\n", point->id);
        fprintf(delTriLog, "-------------------------------------------------------------------------------\n");
        fprintf(delTriLog, "-------------------------------------------------------------------------------\n");
        printf("yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy\n");
        printf("Insert a new point to triangulation.\n");
        point->dump();
        printf("yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy\n");//*/
    }

    // TS4, TS5: malloc'd before - the new triangles written past their 100 slots, the deletion list leaked on returns
    const uint numMaxNewVerts = 100;
    std::vector<DelVert *> newVertices(numMaxNewVerts, nullptr);
    std::vector<DelVert *> verticesToDelete(numMaxSlots, nullptr);

    uint numNewVertices             = 0;

    // accumulate each vertex which circumcenter is closer to new point
    // than to its three constructing points (which are already part of the triangulation)
    bool found = false;
    uint numVertOnDeletionList = 0;
    for(uint i=0;i<numMaxSlots;++i)
        if(occupied[i])
            if(elements[i]->isPointInCircumSphere(*point))
            {
                verticesToDelete[numVertOnDeletionList++] = elements[i];
                found = true;
            }

    // if there are vertices with circumcenter closer to the new point than to their
    // defining points, these vertices have to be destroyed and the remaining points
    // be triangulated
    if(found)
    {
        if(debugTriang)
        {
            printf("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n");
            printf("There are %u vertices to be deleted:\n", numVertOnDeletionList);
            fprintf(delTriLog, "-------------------------There are %u vertices to be deleted:\n", numVertOnDeletionList);
        }
        std::vector<DelPoint *> pointsToTriangulate(static_cast<size_t>(numVertOnDeletionList) * 3, nullptr);
        std::vector<DelVert *> verticesWithDeletedNeighbors(static_cast<size_t>(numVertOnDeletionList) * 3, nullptr);

        uint numPointsOnTriangulationList   = 0;
        uint numVertDeletedNeighborList     = 0;

        // collect all the points that have to be retriangulated and all the vertices
        // which are neighbors of deleted ones (so they can get new neighbors after
        // creating the appropriate new vertices)
        for(uint i=0;i<numVertOnDeletionList;++i)
        {
            if(debugTriang)
            {
                printf("VertexID: %u\n", verticesToDelete[i]->id);
                fprintf(delTriLog, "VertexID: %u\n", verticesToDelete[i]->id);
            }
            const DelVert *vertex = verticesToDelete[i];
            if(!vertex->point0->isOnList(pointsToTriangulate.data(), numPointsOnTriangulationList))
                pointsToTriangulate[numPointsOnTriangulationList++] = vertex->point0;
            if(!vertex->point1->isOnList(pointsToTriangulate.data(), numPointsOnTriangulationList))
                pointsToTriangulate[numPointsOnTriangulationList++] = vertex->point1;
            if(!vertex->point2->isOnList(pointsToTriangulate.data(), numPointsOnTriangulationList))
                pointsToTriangulate[numPointsOnTriangulationList++] = vertex->point2;

            if(vertex->vert0 != nullptr && !vertex->vert0->isOnList(verticesToDelete.data(), numVertOnDeletionList) \
                    && !vertex->vert0->isOnList(verticesWithDeletedNeighbors.data(), numVertDeletedNeighborList))
                verticesWithDeletedNeighbors[numVertDeletedNeighborList++] = vertex->vert0;

            if(vertex->vert1 != nullptr && !vertex->vert1->isOnList(verticesToDelete.data(), numVertOnDeletionList) \
                    && !vertex->vert1->isOnList(verticesWithDeletedNeighbors.data(), numVertDeletedNeighborList))
                verticesWithDeletedNeighbors[numVertDeletedNeighborList++] = vertex->vert1;

            if(vertex->vert2 != nullptr && !vertex->vert2->isOnList(verticesToDelete.data(), numVertOnDeletionList) \
                    && !vertex->vert2->isOnList(verticesWithDeletedNeighbors.data(), numVertDeletedNeighborList))
                verticesWithDeletedNeighbors[numVertDeletedNeighborList++] = vertex->vert2;

        }

        if(debugTriang)
        {
            printf("\nThere are %u points to be retriangulated!\n", numPointsOnTriangulationList);

            for(uint i=0;i<numPointsOnTriangulationList;++i)
                printf("PointID: %u\n", pointsToTriangulate[i]->id);            
        }        

        // sort points in counter-clockwise order so that the retriangulation
        // can be done quickly
        point->sortPointsAround(pointsToTriangulate.data(), numPointsOnTriangulationList);

        if(debugTriang)
        {
            fprintf(delTriLog, "-----------------------There are %u points to be retriangulated:\n", numPointsOnTriangulationList);
            printf("\nSorted point list:\n");
            for(uint i=0;i<numPointsOnTriangulationList;++i)
            {
                printf("PointID: %u\n", pointsToTriangulate[i]->id);
                fprintf(delTriLog, "PointID: %u\n", pointsToTriangulate[i]->id);
            }
        }

        // this is the retriangulation of the remaining points
        for(uint i=0;i<numPointsOnTriangulationList;++i)
        {
            DelVert *newTriangle = nullptr;
            DelPoint *p1 = pointsToTriangulate[i];
            DelPoint *p2 = pointsToTriangulate[(i+1)%numPointsOnTriangulationList];

            if(debugTriang)
                printf("Check, if point %u lies left of %u->%u:\n", point->id, p1->id, p2->id);

            if(numOfVerticesContainingLine(verticesToDelete.data(), numVertOnDeletionList, p1, p2) == 1 \
                    && point->isLeftOf(*p1, *p2)) // a point on the arc is not left of it: no triangle of no area
            {
                newTriangle = new DelVert(point, p1, p2, classID);
                if(debugTriang)
                    fprintf(delTriLog, "New vertex %u created\n", newTriangle->id);

                if(newTriangle->flatness < maxTriangleFlatness)
                {
                    if(numNewVertices >= numMaxNewVerts)	// TS4: the count was checked after the loop - past the slots
                    {
                        PRINTERR("numMaxNewVerts exceeded (" + std::to_string(numNewVertices) + " >= " + std::to_string(numMaxNewVerts) + "): the point is not inserted");
                        *valid = true;
                        delete newTriangle;
                        for(uint j=0;j<numNewVertices;++j)
                            delete newVertices[j];
                        return false;
                    }
                    newVertices[numNewVertices] = newTriangle;
                    ++numNewVertices;
                }
                else
                {                    
                    if(debugTriang)
                    {
                        printf("New triangle around point %u (with points %u and %u) too flat!\n", point->id, p1->id, p2->id);
                        printf("Flatness: %E\n", newTriangle->flatness);
                        fprintf(delTriLog, "New vertex %u too flat: %E. Delete it!\n", newTriangle->id, newTriangle->flatness);
                        dumpVerticesAndPointsToFile();
                    }
                    delete newTriangle;                    
                    *valid = true;
                    for(uint j=0;j<numNewVertices;++j)
                        delete newVertices[j];

                    return false;
                }
            }
        }

        if(debugTriang)
        {
            printf("--------------------------There are %u vertices which have to get new neighbors!\n", numVertDeletedNeighborList);
            fprintf(delTriLog, "-------------------There are %u vertices which have to get new neighbors:\n", numVertDeletedNeighborList);
        }
        for(uint i=0;i<numVertDeletedNeighborList;++i)
        {
            if(debugTriang)
            {
                fprintf(delTriLog, "VertexID: %u\n", verticesWithDeletedNeighbors[i]->id);
                printf("VertexID: %u\n", verticesWithDeletedNeighbors[i]->id);
            }
            DelVert *vertex = verticesWithDeletedNeighbors[i];
            if(vertex->vert0 != nullptr)
                if(vertex->vert0->isOnList(verticesToDelete.data(), numVertOnDeletionList))
                    vertex->vert0 = nullptr;
            if(vertex->vert1 != nullptr)
                if(vertex->vert1->isOnList(verticesToDelete.data(), numVertOnDeletionList))
                    vertex->vert1 = nullptr;
            if(vertex->vert2 != nullptr)
                if(vertex->vert2->isOnList(verticesToDelete.data(), numVertOnDeletionList))
                    vertex->vert2 = nullptr;
        }

        if(numNewVertices >= numMaxNewVerts)
        {
            PRINTERR("numMaxNewVerts exceeded (" + std::to_string(numNewVertices) + " >= " + std::to_string(numMaxNewVerts) + "): the point is not inserted");
            *valid = true;
            for(uint j=0;j<numNewVertices;++j)
                delete newVertices[j];

            return false;
        }

        if(debugTriang)
        {
            printf("Retriangulation concluded, remove vertices on deletion list from triangulation.\n");
            fprintf(delTriLog, "---------------Retriangulation concluded, remove vertices on deletion list from triangulation.\n");
        }

        for(uint i=0;i<numVertOnDeletionList;++i)
            vertices.removeElement(*verticesToDelete[i]);

        if(debugTriang)
            printf("Set neighbor relations.\n");

        // set neighbor relations
        for(uint i=0;i<numNewVertices;++i)
            for(uint j=0;j<numVertDeletedNeighborList;++j)
                if(newVertices[i]->shareEdge(*verticesWithDeletedNeighbors[j]) \
                        && !newVertices[i]->isNeighborOf(*verticesWithDeletedNeighbors[j]))
                {
                    if(debugTriang)
                    {
                        fprintf(delTriLog, "Vertices %u and %u share an edge. Set them as neighbors\n", newVertices[i]->id, verticesWithDeletedNeighbors[j]->id);
                    }
                    if(!newVertices[i]->setNeighbor(verticesWithDeletedNeighbors[j]))
                    {
                        if(debugTriang)
                        {
                            printf("OhOh, setting neighbor failed! This is not good");
                            newVertices[i]->dump();
                            // a bare "verticesWithDeletedNeighbors[j];" stood here, doing nothing - a dump meant?
                            dumpVerticesAndPointsToFile();
                        }		// TS7: it ended the program here
                        *valid = false;
                        for(uint k=0;k<numNewVertices;++k)
                            delete newVertices[k];

                                    return false;
                    }
                }

        if(debugTriang)
        {
            fprintf(delTriLog, "----------------------Append new vertices to triangulation\n");
            printf("Neighbor relations in order. Append new vertex to triangulation\n");
        }

        for(uint i=0;i<numNewVertices;++i)
        {
            if(debugTriang)
                fprintf(delTriLog, "VertexID: %u\n", newVertices[i]->id);
            vertices.appendElement(*newVertices[i]);
        }

        // parked (kept at the gate): the list freed here, once
        //free(verticesToDelete);
    }

    //--------------------------------------------------------------------------------------------------------------------------
    // the following ensures the convex hull property of the delaunay triangulation
    // this is the only part of this procedure that is triggered if the new point does
    // not lie within a already existing cirumcircle
    //--------------------------------------------------------------------------------------------------------------------------

    findBoundaryVertices();

    if(debugTriang)
    {
        fprintf(delTriLog, "---------------------Ensure convex hull property\n");
        printf("Go through boundary vertices and check, if the convex hull has to be updated\n");
    }

    for(uint i=0;i<numBoundaryVertices;++i)
    {
        DelVert *vertex         = boundaryVertices[i];

        if(debugTriang)
        {
            fprintf(delTriLog, "Check boundary vertex %u\n", vertex->id);
            printf("Check boundary vertex %u\n", vertex->id);
        }

        // check neighbor vertex 0
        DelVert *neighborVert   = vertex->vert0;
        uint edgeNumber         = 0;
        DelPoint *point0        = vertex->point1;
        DelPoint *point1        = vertex->point2;
        bool result = false;

        result = createNewConvexHullTriangle(vertex, neighborVert, edgeNumber, point, point0, point1,
                                             newVertices.data(), &numNewVertices, numMaxNewVerts, maxTriangleFlatness, delTriLog);
        if(!result)
        {
            if(debugTriang)
            {
                dumpVerticesAndPointsToFile();
                // parked (kept at the gate): the program's end
                //exit(1);
            }
            *valid = false;
            return false;
        }

        // check neighbor vertex 1
        neighborVert    = vertex->vert1;
        edgeNumber      = 1;
        point0          = vertex->point2;
        point1          = vertex->point0;

        result = createNewConvexHullTriangle(vertex, neighborVert, edgeNumber, point, point0, point1,
                                             newVertices.data(), &numNewVertices, numMaxNewVerts, maxTriangleFlatness, delTriLog);
        if(!result)
        {
            if(debugTriang)
            {
                dumpVerticesAndPointsToFile();
                // parked (kept at the gate): the program's end
                //exit(1);
            }
            *valid = false;
            return false;
        }

        // check neighbor vertex 2
        neighborVert    = vertex->vert2;
        edgeNumber      = 2;
        point0          = vertex->point0;
        point1          = vertex->point1;

        result = createNewConvexHullTriangle(vertex, neighborVert, edgeNumber, point, point0, point1,
                                             newVertices.data(), &numNewVertices, numMaxNewVerts, maxTriangleFlatness, delTriLog);
        if(!result)
        {
            if(debugTriang)
            {
                dumpVerticesAndPointsToFile();
                // parked (kept at the gate): the program's end
                //exit(1);
            }
            *valid = false;
            return false;
        }
    }

    if(debugTriang)
        printf("-------Set new neighbor relations for convex hull run\n");
    // again, set the new neighbor relationsphips
    for(uint i=0;i+1<numNewVertices;++i)
    {
        if(newVertices[i] != nullptr)
        {
            for(uint j=i+1;j<numNewVertices;++j)
            {
                if(newVertices[j] != nullptr)
                {
                    if(newVertices[i]->shareEdge(*newVertices[j]))
                    {
                        if(debugTriang)
                            fprintf(delTriLog, "Vertices %u and %u share an edge. Set them as neighbors\n", newVertices[i]->id, newVertices[j]->id);
                        if(!newVertices[i]->setNeighbor(newVertices[j]))
                        {
                            PRINTERR("the convex hull's triangles " + std::to_string(newVertices[i]->id) + " and " + std::to_string(newVertices[j]->id)
                                     + " cannot be linked, inserting point " + std::to_string(point->id));
                            if(debugTriang)
                            {
                                dumpVerticesAndPointsToFile();
                            }	// TS7: it ended the program here
                            *valid = false;
                                    return false;
                        }
                    }
                }
            }
        }
    }

    findBoundaryVertices();
    appendPoint(point);
    if(debugTriang)
    {
        printf("Return true!!!!!!!!!!!!!!!!!!!\n");
        fprintf(delTriLog, "Point %u successfully added to triangulation!", point->id);
        dumpVerticesAndPointsToFile();
    }
    *valid = true;
    return true;
}


void SphericalDelaunyTriangulation::exportTriangulation(hcDObject3D &visObjSurf, hcDObject3D &visObjWire, hcDObject3D &visObjVoronoi, float scale) const{

    const uint numOccupiedSlots   = vertices.numOccupiedSlots;
    auto &elements      = vertices.elements;

    // parked (kept at the gate): the export's banner
    /*
    printf("-------------------------------------------------------------------------\n");
    printf("Export triangulation. numOccupiedSlots: %u\n", numOccupiedSlots);
    printf("-------------------------------------------------------------------------\n");//*/

    std::vector<VecVertexData3D> vertexData(static_cast<size_t>(numOccupiedSlots) * 3);
    std::vector<VecVertexData3D> vertexDataVoronoi(numOccupiedSlots);
    std::vector<uint> indexData(static_cast<size_t>(numOccupiedSlots) * 3);
    std::vector<uint> indexDataWire(static_cast<size_t>(numOccupiedSlots) * 6);
    std::vector<uint> indexDataVoronoi(numOccupiedSlots);

    uint wp_vertices = 0;
    uint wp_indices = 0;
    uint wp_wire_indices = 0;
    uint wireIndexCounter = 0;
    uint wp_v_vertices = 0;
    uint wp_v_indices = 0;

    for(uint i=0;i<=vertices.lastOccSlot;++i)
    {
        if(vertices.occupied[i])
        {
            const DelVert *vertex = elements[i];
            const float radius = vertex->point0->radius;
            Vec3D vertPos;
            Vec3D norm;
            Vec3D cartCoord0;
            Vec3D cartCoord1;
            Vec3D cartCoord2;
            Vec3D edgeVec0;
            Vec3D edgeVec1;

            vertPos = static_cast<const Vec3D &>(*vertex).convCoordCart2Spher();
            // parked (kept at the gate): the older vector API, here and below
            //vertPos.convertCartesianCoordsToSpherical();
            vertPos.content[0] = radius;
            //vertPos.convertSphericalCoordsToCartesian();
            vertPos = vertPos.convCoordSpher2Cart();
            vertPos.scale(scale);

            cartCoord0 = (vertex->point0->coordsSpher).convCoordSpher2Cart();
            //cartCoord0.convertSphericalCoordsToCartesian();
            cartCoord0.scale(scale);

            cartCoord1 = (vertex->point1->coordsSpher).convCoordSpher2Cart();
            //cartCoord1.convertSphericalCoordsToCartesian();
            cartCoord1.scale(scale);

            cartCoord2 = (vertex->point2->coordsSpher).convCoordSpher2Cart();
            //cartCoord2.convertSphericalCoordsToCartesian();
            cartCoord2.scale(scale);

            //edgeVec0.copy(cartCoord2);
            //edgeVec0.minus(cartCoord1);
            edgeVec0 = cartCoord2;
			edgeVec0 -= cartCoord1;

            //edgeVec1.copy(cartCoord0);
            //edgeVec1.minus(cartCoord2);
			edgeVec1 = cartCoord0;
			edgeVec1 -= cartCoord2;

            edgeVec0.cp(edgeVec1, norm);

            vertexDataVoronoi[wp_v_vertices].setPos(vertPos);
            vertexDataVoronoi[wp_v_vertices].setNorm(norm);
            vertexDataVoronoi[wp_v_vertices].setTex(0.0, 0.0);
            vertexDataVoronoi[wp_v_vertices].setColor(180, 150, 20, 255);
            ++wp_v_vertices;
            indexDataVoronoi[wp_v_indices] = wp_v_indices;
            ++wp_v_indices;

            vertexData[wp_vertices].setPos(cartCoord0);
            vertexData[wp_vertices].setNorm(norm);
            vertexData[wp_vertices].setTex(0.0 ,0.0);
            vertexData[wp_vertices].setColor(0, 200, 0, 255);
            // parked (kept at the gate): the last triangles marked red, here and below
            //if(i>=lastOccSlot-5)
            //    vertexData[wp_vertices].setColor(200, 0, 0, 255);
            if(vertex->marked)
            {
                if(debugTriang)			// TS8: printed always
                    printf("Marked!\n");
                vertexData[wp_vertices].setColor(200, 0, 100, 255);
            }
            indexData[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            ++wp_indices;

            vertexData[wp_vertices+1].setPos(cartCoord1);
            vertexData[wp_vertices+1].setNorm(norm);
            vertexData[wp_vertices+1].setTex(0.0 ,1.0);
            vertexData[wp_vertices+1].setColor(0, 200, 0, 255);
            //if(i>=lastOccSlot-5)
            //    vertexData[wp_vertices+1].setColor(200, 0, 0, 255);
            if(vertex->marked)
                vertexData[wp_vertices+1].setColor(200, 0, 100, 255);
            indexData[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            ++wp_indices;

            vertexData[wp_vertices+2].setPos(cartCoord2);
            vertexData[wp_vertices+2].setNorm(norm);
            vertexData[wp_vertices+2].setTex(1.0 ,0.0);
            vertexData[wp_vertices+2].setColor(0, 200, 0, 255);
            //if(i>=lastOccSlot-5)
            //    vertexData[wp_vertices+2].setColor(200, 0, 0, 255);
            if(vertex->marked)
                vertexData[wp_vertices+2].setColor(200, 0, 100, 255);
            indexData[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            indexDataWire[wp_wire_indices++] = wireIndexCounter-3;
            ++wp_indices;

            wp_vertices += 3;
        }
    }

    // parked (kept at the gate): the objects made with their sizes
    /*
    visObjSurf.init(numOccupiedSlots * 3, numOccupiedSlots * 3, 1);
    visObjWire.init(numOccupiedSlots * 3, numOccupiedSlots * 6, 1);
    visObjVoronoi.init(numOccupiedSlots, numOccupiedSlots, 1);//*/
    visObjSurf.init();
    visObjWire.init();
    visObjVoronoi.init();

    hcDrawOptions drawOpt;

    drawOpt.computeLighting = true;
    drawOpt.depthTest       = true;
    drawOpt.useTexColor     = false;
    drawOpt.backfaceCulling = false;
    drawOpt.renderingMode   = GL_TRIANGLES;

    visObjSurf.texContainer.addMonoTexture(char2RGBA8(0, 255, 0, 255));
    visObjSurf.appendFragment(vertexData.data(), indexData.data(), wp_vertices, wp_indices, drawOpt);

    drawOpt.computeLighting = false;
    drawOpt.depthTest       = true;
    drawOpt.useTexColor     = false;
    drawOpt.backfaceCulling = false;
    drawOpt.renderingMode   = GL_LINES;

    visObjWire.texContainer.addMonoTexture(char2RGBA8(255, 0, 0, 255));
    visObjWire.appendFragment(vertexData.data(), indexDataWire.data(), wp_vertices, wp_wire_indices, drawOpt);

    drawOpt.useTexColor     = false;
    drawOpt.renderingMode   = GL_POINTS;

    visObjVoronoi.texContainer.addMonoTexture(char2RGBA8(0, 0, 255, 255));
    visObjVoronoi.appendFragment(vertexDataVoronoi.data(), indexDataVoronoi.data(), wp_v_vertices, wp_v_indices, drawOpt);
}


bool SphericalDelaunyTriangulation::appendPoint(DelPoint *point){

    const int id = points.appendElement(*point);

    if(id != -1)
    {
        return true;
    }
    else
    {
        PRINTERR("no space in the points' container to add a point");
        return false;
    }
}



bool SphericalDelaunyTriangulation::createTriangulation_proj(hcSet<DelPoint> &dataPointStorage){

    init(vertices.numMaxSlots);

    projPoints.init(dataPointStorage.numMaxSlots);

    centerOfPoints.zero();

    for(uint i=0;i<=dataPointStorage.lastOccSlot;++i)
        if(dataPointStorage.occupied[i])
        {
            // parked (kept at the gate): the older vector API
            //centerOfPoints.plus(dataPointStorage[i].coordsCart);
        	centerOfPoints += dataPointStorage[i].coordsCart;
        }

    centerOfPoints.scale(1.0/dataPointStorage.numOccupiedSlots);
    centerOfPoints = centerOfPoints.convCoordCart2Spher();
    Vec2D tangentCoords;
    tangentCoords(0) = centerOfPoints[1];
    tangentCoords(1) = centerOfPoints[2];

    if(debugTriang)		// TS8: dumped always
    {
        centerOfPoints.dump();
        tangentCoords.dump();
    }

    Vec3D zero;
    zero.zero();
    stereoProjection.init(tangentCoords, zero, 1.0);

    for(uint i=0;i<=dataPointStorage.lastOccSlot;++i)
        if(dataPointStorage.occupied[i])
        {
            DelPointPr &newPoint = *std::make_unique<DelPointPr>(&dataPointStorage[i], &stereoProjection).release();
            projPoints.appendElement(newPoint);			// the storage takes it over
            appendPoint(newPoint.parent);
        }

    if(debugTriang)		// TS8: dumped always, every projected point
    {
        printf("Dump projected points container:\n");
        for(uint i=0;i<=projPoints.lastOccSlot;++i)
            projPoints[i].dump();
    }


    triangleStruct.init(projPoints);
    triangleStruct.triang();
    triangleStruct.createDelVertices(vertices, classID);
    // parked (kept at the gate): the dump of Triangle's output
    //triangleStruct.dump(triangleStruct.out);

    PRINTMSG(2, "Triangulation created! Num triangles: " + std::to_string(vertices.numOccupiedSlots) + ", numTooFlat: " + std::to_string(numTooFlat));
    return vertices.numOccupiedSlots > 0;		// TS1: it fell off its end here - the program trapped
}


bool SphericalDelaunyTriangulation::createTriangulation(hcSet<DelPoint> &dataPointStorage){

    init(vertices.numMaxSlots);

    if(dataPointStorage.numOccupiedSlots < 3)
    {
        PRINTERR("To few data points (" + std::to_string(dataPointStorage.numOccupiedSlots) + "): no triangulation");
        return false;
    }

    DelPoint *p0 = nullptr;
    DelPoint *p1 = nullptr;
    DelPoint *p2 = nullptr;
    uint counter = 0;
    uint firstToInsert = 0;     // the slot after the seed triangle's third point

    for(uint i=0;i<=dataPointStorage.lastOccSlot;++i)
    {
        if(dataPointStorage.occupied[i])
        {
            if(counter == 0)
                p0 = dataPointStorage.elements[i];
            if(counter == 1)
                p1 = dataPointStorage.elements[i];
            if(counter == 2)
            {
                p2 = dataPointStorage.elements[i]; // three on one great circle make a triangle of no area (TS9)
                firstToInsert = i + 1;
            }

            ++counter;
        }

        if(counter == 3)
            break;
    }

    if(p0 == nullptr || p1 == nullptr || p2 == nullptr)
    {
        PRINTERR("fewer than three points found among more (this should not be reachable)");
        return false;
    }

    appendPoint(p0);
    appendPoint(p1);
    appendPoint(p2);
    vertices.appendElement(*std::make_unique<DelVert>(p0, p1, p2, classID).release());	// the storage takes it over
    findBoundaryVertices();

    bool valid = false;

    for(uint i=firstToInsert;i<=dataPointStorage.lastOccSlot;++i)	// TS14: from slot 3 - an empty slot before it inserted the third point again
    {
        if(dataPointStorage.occupied[i])
        {
            DelPoint &point = dataPointStorage[i];
            // parked (kept at the gate): a debug print
            //printf("Appending point %u to triangulation:\n", point.id);
            if(!insertDataPoint(&point, &valid))   // if point simply cannot be added, ignore it and move on to the next
                if(!valid)                         // if triangulation becomes invalid, return false - not repaired (the offending point could be removed and the rest retried)
                {
                    PRINTERR("TRIANGULATION NOT VALID! numTooFlat: " + std::to_string(numTooFlat));
                    return false;
                }
        }
    }

    PRINTMSG(2, "Triangulation created! Num triangles: " + std::to_string(vertices.numOccupiedSlots) + ", numTooFlat: " + std::to_string(numTooFlat));
    return true;
}

bool SphericalDelaunyTriangulation::insertDataPointsFromStorage(hcSet<DelPoint> &newDataPoints){

    bool valid = false;

    for(uint i=0;i<newDataPoints.numMaxSlots;++i)
    {
        if(vertices.numOccupiedSlots >= vertices.numMaxSlots - 1)
        {
            PRINTERR("numMaxSlots (" + std::to_string(vertices.numMaxSlots) + ") reached: no more room for triangles");
            return false;
        }

        if(newDataPoints.occupied[i])
            if(!insertDataPoint(newDataPoints.elements[i], &valid))
                if(!valid)
                    return false;
    }

    PRINTMSG(2, "Triangulation created from storage! NumTriangles: " + std::to_string(vertices.numOccupiedSlots));
    return true;
}

void SphericalDelaunyTriangulation::subdivideTriangulation(
        hcSet<DelPoint> &dataPointStorage, float maxTriangleArea, uint numPoints){

    if(debugTriang)		// TS2: truncated on every subdivision, debugging or not - next to the working folder
    {
        FILE *delTriLog = fopen("../delTriLog", "w");
        if(delTriLog != nullptr)
            fclose(delTriLog);
    }

    if(vertices.numOccupiedSlots < 1)
    {
        PRINTERR("the triangulation is empty: nothing to subdivide");
        return;
    }

    uint counter = 0;
    [[maybe_unused]] uint numLoop = 0;		// the parked debug print's
    computeArea();
    DelVert *vertex     = getLargestTriangle();
    if(vertex == nullptr)		// TS9: it was used before this was asked - none when no triangle has an area
    {
        PRINTERR("no triangle with an area: nothing to subdivide");
        return;
    }
    const float radius        = getRadiusOfSphere();
    float areaNormed    = vertex->area / (radius*radius);

    vertex->marked      = true;
    // parked (kept at the gate): an early return
    //return;

    while(areaNormed > maxTriangleArea)
    {
        // parked (kept at the gate): the subdivision's debug prints, here and below
        //printf("NumLoop: %u,AreaNormed: %E\n", numLoop++, areaNormed);
        std::array<std::unique_ptr<DelPoint>, 3> candidates;	// TS3: owned until the storage takes them - the rest leaked

        if(vertex == nullptr)
        {
            PRINTERR("the largest triangle not found: the subdivision stops");
            return;			// TS7: it ended the program here
        }

        Vec3D newPos;

        //printf("numPoints: %u, getFirstPoint\n", numPoints);
        getPosOnGreatArc(vertex->point0->coordsSpher, vertex->point1->coordsSpher, 0.5, newPos);
        candidates[0] = std::make_unique<DelPoint>(newPos, classID);

        //printf("numPoints: %u, getSecondPoint\n", numPoints);
        getPosOnGreatArc(vertex->point1->coordsSpher, vertex->point2->coordsSpher, 0.5, newPos);
        candidates[1] = std::make_unique<DelPoint>(newPos, classID);

        //printf("numPoints: %u, getThirdPoint\n", numPoints);
        getPosOnGreatArc(vertex->point2->coordsSpher, vertex->point0->coordsSpher, 0.5, newPos);
        candidates[2] = std::make_unique<DelPoint>(newPos, classID);

        bool pointAppended = false;
        bool valid = false;

        for(std::unique_ptr<DelPoint> &candidate : candidates)
        {
            const bool inserted = insertDataPoint(candidate.get(), &valid);
            if(inserted)
                pointAppended = true;
            if(inserted || !valid)		// in the triangulation - or perhaps in the broken one's triangles: kept alive
                dataPointStorage.appendElement(*candidate.release());
            if(!valid)
            {
                PRINTERR("the triangulation became invalid: the subdivision stops incomplete");
                return;
            }

            if(++counter >= numPoints)
            {
                PRINTMSG(2, "MaxNum reached: " + std::to_string(counter));
                break;		// and the step's end below ends the subdivision
            }
        }

        if(!pointAppended)
        {
            PRINTERR("no point of this step could be inserted: the subdivision stops");
            return;

        }

        //printf("Dumping finished!\n");

        vertex      = getLargestTriangle();
        areaNormed  = vertex->area / (radius*radius);

        //printf("LoopEnd: AreaNormed: %E\n", areaNormed);

        if(counter >= numPoints)
            break;
    }

    PRINTMSG(2, "Subtriangulation concluded: numTriangles " + std::to_string(vertices.numOccupiedSlots) + ", numTooFlat " + std::to_string(numTooFlat));
}

void SphericalDelaunyTriangulation::computeArea(){

    area = 0.0;

    for(uint i=0;i<=vertices.lastOccSlot;++i)
        if(vertices.occupied[i])
            area += vertices[i].computeArea_double();
}

DelVert *SphericalDelaunyTriangulation::getLargestTriangle() const{

    DelVert *result = nullptr;
    float largest = 0.0;

    for(uint i=0;i<=vertices.lastOccSlot;++i)
        if(vertices.occupied[i])
            if(vertices[i].area > largest)
            {
                largest = vertices[i].area;
                result = vertices.elements[i];
            }

    return result;
}

float SphericalDelaunyTriangulation::getLargestTriangleArea() const{

    const uint numMaxSlots        = vertices.numMaxSlots;
    auto &occupied          = vertices.occupied;
    auto &elements      = vertices.elements;

    float maxArea = 0.0;

    for(uint i=0;i<numMaxSlots;++i)
        if(occupied[i])
            if(elements[i]->area > maxArea)
                maxArea = elements[i]->area;

    return maxArea;
}

float SphericalDelaunyTriangulation::getRadiusOfSphere() const{

    float result = 0.0;

    for(uint i=0;i<=vertices.lastOccSlot;++i)
        if(vertices.occupied[i])
        {
            result = static_cast<float>(vertices[i].point0->coordsSpher[0]);
            if(debugTriang)		// TS8: printed on every call
                printf("i: %u, radius: %E\n", i, result);
            break;
        }

    return result;
}


void SphericalDelaunyTriangulation::findBoundaryVertices(){

    boundaryVertices.assign(vertices.numOccupiedSlots, nullptr);
    numBoundaryVertices = 0;

    for(uint i=0;i<=vertices.lastOccSlot;++i)
        if(vertices.occupied[i])
            if(vertices[i].isOnBoundary())
                boundaryVertices[numBoundaryVertices++] = vertices.elements[i];
}

void SphericalDelaunyTriangulation::findBoundaryPoints(){

    findBoundaryVertices();

    boundaryPoints.assign(static_cast<size_t>(numBoundaryVertices) * 3, nullptr);
    numBoundaryPoints = 0;

    for(uint i=0;i<numBoundaryVertices;++i)
    {
        const DelVert &vertex = *boundaryVertices[i];

        if(vertex.vert0 == nullptr)
        {
            if(!vertex.point1->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point1;

            if(!vertex.point2->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point2;
        }

        if(vertex.vert1 == nullptr)
        {
            if(!vertex.point2->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point2;

            if(!vertex.point0->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point0;
        }

        if(vertex.vert2 == nullptr)
        {
            if(!vertex.point0->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point0;

            if(!vertex.point1->isOnList(boundaryPoints.data(), numBoundaryPoints))
                boundaryPoints[numBoundaryPoints++] = vertex.point1;
        }
    }
}

Vec3D &SphericalDelaunyTriangulation::getCenterOfMass(){

    Vec3D comCoords;
    hcFloat height = 0.0;		// TS12: a float before - 2 r_sol read 1391000064
    comCoords.zero();

    if(points.numOccupiedSlots == 0)		// TS12: no points divided by zero below
    {
        centerOfMass.zero();
        return centerOfMass;
    }

    for(uint i=0;i<=points.lastOccSlot;++i)
        if(points.occupied[i])
        {
            // parked (kept at the gate): a dump and the older vector API
            //points[i].coordsCart.dump();
            //comCoords.plus(points[i].coordsCart);
        	comCoords += points[i].coordsCart;
            if(height == 0.0)
                height = points[i].coordsSpher[0];
        }

    for(uint i=0;i<3;++i)
        comCoords(i) /= points.numOccupiedSlots;

    comCoords = comCoords.convCoordCart2Spher();
    centerOfMass(0) = height;
    centerOfMass(1) = comCoords[1];
    centerOfMass(2) = comCoords[2];

    // parked (kept at the gate): a dump
    //centerOfMass.dump();
    return centerOfMass;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          MaglineTriangulation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

MaglineTriangulation::MaglineTriangulation(uint numMaxVerts) : SphericalDelaunyTriangulation(numMaxVerts, 1){}

void MaglineTriangulation::detVertexCharacteristics(){

    flux = 0.0;
    computeArea();

    for(uint i=0;i<=vertices.lastOccSlot;++i)
        if(vertices.occupied[i])
        {            
            auto *payload = static_cast<DelVertPayloadMag*>(vertices[i].payload.get());
            if(payload->isPartOfFluxube)
            {
                payload->getMeanVec();
                flux += payload->getFlux();
            }
        }
}

void MaglineTriangulation::detPointCharacteristics(bool debug){

    for(uint i=0;i<=points.lastOccSlot;++i)
        if(points.occupied[i])
            static_cast<DelPointPayloadMag*>(points[i].payload.get())->determineCharacteristics(debug);
}

void MaglineTriangulation::determineCharacteristics(bool debug){

    getCenterOfMass();
    detPointCharacteristics(debug);
    detVertexCharacteristics();
}

void MaglineTriangulation::exportTriangulation(
        hcDObject3D &visObjSurf, hcDObject3D &visObjWire, hcDObject3D &visObjVoronoi, float scale, textureID id) const{

    const uint numOccupiedSlots   = vertices.numOccupiedSlots;

    std::vector<VecVertexData3D> vertexDataWire(static_cast<size_t>(numOccupiedSlots) * 3);
    std::vector<VecVertexData3D> vertexDataSurf(static_cast<size_t>(numOccupiedSlots) * 3);
    std::vector<VecVertexData3D> vertexDataVoronoi(static_cast<size_t>(numOccupiedSlots) + 1);
    std::vector<uint> indexDataSurf(static_cast<size_t>(numOccupiedSlots) * 3);
    std::vector<uint> indexDataWire(static_cast<size_t>(numOccupiedSlots) * 6);
    std::vector<uint> indexDataVoronoi(static_cast<size_t>(numOccupiedSlots) + 1);

    uint wp_vertices        = 0;
    uint wp_indices         = 0;
    uint wp_wire_indices    = 0;
    uint wireIndexCounter   = 0;
    uint wp_v_vertices      = 0;
    uint wp_v_indices       = 0;

    float texMaxValue       = -1E36f;
    float texMinValue       = 1E36f;

    for(uint i=0;i<=points.lastOccSlot;++i)
        if(points.occupied[i])
        {           
            DelPointPayloadMag &payload = *static_cast<DelPointPayloadMag*>(points[i].payload.get());
            payload.determineCharacteristics();

            if(id == TEX_FTE)
            {
                if(payload.fte != 0.0 && payload.fte > texMaxValue)
                    texMaxValue = payload.fte;

                if(payload.fte != 0.0 && payload.fte < texMinValue)
                    texMinValue = payload.fte;
            }
            else if(id == TEX_FIELDSTRENGTH)
            {
                if(payload.magFieldStrength != 0.0 && payload.magFieldStrength > texMaxValue)
                    texMaxValue = payload.magFieldStrength;

                if(payload.magFieldStrength != 0.0 && payload.magFieldStrength < texMinValue)
                    texMinValue = payload.magFieldStrength;
            }
            else if(id == TEX_SWSPEED)
            {
                if(payload.swspeed != 0.0 && payload.swspeed > texMaxValue && payload.swspeed < 400)
                    texMaxValue = payload.swspeed;

                if(payload.swspeed != 0.0 && payload.swspeed < texMinValue)
                    texMinValue = payload.swspeed;
            }
        }

    PRINTMSG(2, "texMinValue: " + std::to_string(texMinValue) + ", texMaxValue: " + std::to_string(texMaxValue));

    // TS13: (value - min) / (max - min), into [0, 1] - value / (max - min) went beyond 1, and the red channel,
    // value * 255, overflowed its unsigned char; no range, no colour
    const float texRange = texMaxValue - texMinValue;
    const auto scaled = [&](float value)
    {
        return texRange > 0.0f ? std::clamp((value - texMinValue) / texRange, 0.0f, 1.0f) : 0.0f;
    };

    for(uint i=0;i<=vertices.lastOccSlot;++i)
    {
        if(vertices.occupied[i])
        {
            const DelVert *vertex = vertices.elements[i];
            const bool partOfFT   = static_cast<DelVertPayloadMag*>(vertices[i].payload.get())->isPartOfFluxube;
            const float radius    = vertex->point0->radius;
            Vec3D vertPos;
            Vec3D norm;            
            DelPointPayloadMag *payload = nullptr;
            uint color = 0;
            Vec3D cartCoord0;
            Vec3D cartCoord1;
            Vec3D cartCoord2;
            Vec3D edgeVec0;
            Vec3D edgeVec1;
            float texValue = 0.0f;

            vertPos = static_cast<const Vec3D &>(*vertex).convCoordCart2Spher();
            // parked (kept at the gate): the older vector API, here and below
            //vertPos.convertCartesianCoordsToSpherical();
            vertPos.content[0] = radius;
            vertPos = vertPos.convCoordSpher2Cart();
            vertPos.scale(scale);

            cartCoord0 = vertex->point0->coordsSpher.convCoordSpher2Cart();
            //cartCoord0.convertSphericalCoordsToCartesian();
            cartCoord0.scale(scale);

            cartCoord1 = vertex->point1->coordsSpher.convCoordSpher2Cart();
            //cartCoord1.convertSphericalCoordsToCartesian();
            cartCoord1.scale(scale);

            cartCoord2 = vertex->point2->coordsSpher.convCoordSpher2Cart();
            //cartCoord2.convertSphericalCoordsToCartesian();
            cartCoord2.scale(scale);

            edgeVec0 = cartCoord2 - cartCoord1;
            //edgeVec0.minus(cartCoord1);

            edgeVec1 = cartCoord0 - cartCoord2;
            //edgeVec1.minus(cartCoord2);

            edgeVec0.cp(edgeVec1, norm);

            // Voronoi Vertex data
            vertexDataVoronoi[wp_v_vertices].setPos(vertPos);
            vertexDataVoronoi[wp_v_vertices].setNorm(norm);
            vertexDataVoronoi[wp_v_vertices].setTex(0.0, 0.0);
            vertexDataVoronoi[wp_v_vertices].setColor(180, 150, 20, 255);
            ++wp_v_vertices;
            indexDataVoronoi[wp_v_indices] = wp_v_indices;
            ++wp_v_indices;

            // Wire + Surface data

            payload = static_cast<DelPointPayloadMag*>(vertex->point0->payload.get());

            if(id == TEX_FTE)
                texValue = scaled(payload->fte);
            else if(id == TEX_FIELDSTRENGTH)
                texValue = scaled(payload->magFieldStrength);
            else if(id == TEX_SWSPEED)
                texValue = scaled(payload->swspeed);
            else
                texValue = 1.0;

            color = char2RGBA8(static_cast<unsigned char>(texValue * 255), 0, 0, 255);

            vertexDataSurf[wp_vertices].setPos(cartCoord0);
            vertexDataSurf[wp_vertices].setNorm(norm);
            vertexDataSurf[wp_vertices].setTex(texValue, 0.0);
            if(partOfFT)
                vertexDataSurf[wp_vertices].setColor(color);
            else
                vertexDataSurf[wp_vertices].setColor(0, 0, 200, 255);
            if(vertex->marked)
                vertexDataSurf[wp_vertices].setColor(200, 0, 100, 255);

            vertexDataWire[wp_vertices].setPos(cartCoord0);
            vertexDataWire[wp_vertices].setNorm(norm);
            vertexDataWire[wp_vertices].setTex(texValue, 0.0);
            vertexDataWire[wp_vertices].setColor(0, 0, 0, 255);

            indexDataSurf[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            ++wp_indices;

            payload = static_cast<DelPointPayloadMag*>(vertex->point1->payload.get());


            if(id == TEX_FTE)
                texValue = scaled(payload->fte);
            else if(id == TEX_FIELDSTRENGTH)
                texValue = scaled(payload->magFieldStrength);
            else if(id == TEX_SWSPEED)
                texValue = scaled(payload->swspeed);
            else
                texValue = 1.0;

            color = char2RGBA8(static_cast<unsigned char>(texValue * 255), 0, 0, 255);

            vertexDataSurf[wp_vertices+1].setPos(cartCoord1);
            vertexDataSurf[wp_vertices+1].setNorm(norm);
            vertexDataSurf[wp_vertices+1].setTex(texValue, 0.0);		// TS6: it went to the first vertex
            if(partOfFT)
                vertexDataSurf[wp_vertices+1].setColor(color);
            else
                vertexDataSurf[wp_vertices+1].setColor(0, 0, 200, 255);
            if(vertex->marked)
                vertexDataSurf[wp_vertices+1].setColor(200, 0, 100, 255);

            vertexDataWire[wp_vertices+1].setPos(cartCoord1);
            vertexDataWire[wp_vertices+1].setNorm(norm);
            vertexDataWire[wp_vertices+1].setTex(texValue, 0.0);
            vertexDataWire[wp_vertices+1].setColor(0, 0, 0, 255);

            indexDataSurf[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            ++wp_indices;

            payload = static_cast<DelPointPayloadMag*>(vertex->point2->payload.get());

            if(id == TEX_FTE)
                texValue = scaled(payload->fte);
            else if(id == TEX_FIELDSTRENGTH)
                texValue = scaled(payload->magFieldStrength);
            else if(id == TEX_SWSPEED)
                texValue = scaled(payload->swspeed);
            else
                texValue = 1.0;

            color = char2RGBA8(static_cast<unsigned char>(texValue * 255), 0, 0, 255);

            vertexDataSurf[wp_vertices+2].setPos(cartCoord2);
            vertexDataSurf[wp_vertices+2].setNorm(norm);
            vertexDataSurf[wp_vertices+2].setTex(texValue, 0.0);		// TS6: it went to the first vertex
            if(partOfFT)
                vertexDataSurf[wp_vertices+2].setColor(color);
            else
                vertexDataSurf[wp_vertices+2].setColor(0, 0, 200, 255);
            if(vertex->marked)
                vertexDataSurf[wp_vertices+2].setColor(200, 0, 100, 255);

            vertexDataWire[wp_vertices+2].setPos(cartCoord2);
            vertexDataWire[wp_vertices+2].setNorm(norm);
            vertexDataWire[wp_vertices+2].setTex(texValue, 0.0);
            vertexDataWire[wp_vertices+2].setColor(0, 0, 0, 255);

            indexDataSurf[wp_indices] = wp_indices;
            indexDataWire[wp_wire_indices++] = wireIndexCounter;
            indexDataWire[wp_wire_indices++] = wireIndexCounter++;
            indexDataWire[wp_wire_indices++] = wireIndexCounter-3;
            ++wp_indices;

            wp_vertices += 3;
        }
    }

    // Append center of mass
    Vec3D com = centerOfMass.convCoordSpher2Cart();
    Vec3D norm(1.0, 0.0, 0.0);
    // parked (kept at the gate): the older vector API, here and below
    //com.convertSphericalCoordsToCartesian();
    com.scale(scale);
    //norm.convertSphericalToCartesian(com);
    norm = norm.convVecSpher2Cart(com);
    vertexDataVoronoi[wp_v_vertices].setPos(com);
    vertexDataVoronoi[wp_v_vertices].setNorm(norm);
    vertexDataVoronoi[wp_v_vertices].setTex(0.0, 0.0);
    vertexDataVoronoi[wp_v_vertices].setColor(220, 0, 120, 255);
    ++wp_v_vertices;
    indexDataVoronoi[wp_v_indices] = wp_v_indices;
    ++wp_v_indices;

    // parked (kept at the gate): the objects made with their sizes
    /*
    visObjSurf.init(numOccupiedSlots * 3, numOccupiedSlots * 3, 1);
    visObjWire.init(numOccupiedSlots * 3, numOccupiedSlots * 6, 1);
    visObjVoronoi.init(numOccupiedSlots+1, numOccupiedSlots+1, 1);//*/
    visObjSurf.init();
    visObjWire.init();
    visObjVoronoi.init();

    hcDrawOptions drawOpt;

    drawOpt.computeLighting = false;
    drawOpt.depthTest       = true;
    drawOpt.useTexColor     = false;
    drawOpt.backfaceCulling = false;
    drawOpt.renderingMode   = GL_TRIANGLES;

    visObjSurf.texContainer.addTextureRange(char2RGBA8(0, 255, 0, 255), char2RGBA8(255, 0, 0, 255));
    visObjSurf.appendFragment(vertexDataSurf.data(), indexDataSurf.data(), wp_vertices, wp_indices, drawOpt);

    drawOpt.computeLighting = false;
    drawOpt.depthTest       = true;
    drawOpt.useTexColor     = false;
    drawOpt.backfaceCulling = false;
    drawOpt.renderingMode   = GL_LINES;

    visObjWire.texContainer.addMonoTexture(char2RGBA8(255, 0, 0, 255));
    visObjWire.appendFragment(vertexDataWire.data(), indexDataWire.data(), wp_vertices, wp_wire_indices, drawOpt);

    drawOpt.useTexColor     = false;
    drawOpt.renderingMode   = GL_POINTS;

    visObjVoronoi.texContainer.addMonoTexture(char2RGBA8(0, 0, 255, 255));
    visObjVoronoi.appendFragment(vertexDataVoronoi.data(), indexDataVoronoi.data(), wp_v_vertices, wp_v_indices, drawOpt);
}
