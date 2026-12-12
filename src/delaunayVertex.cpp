#include "src/delaunayVertex.h"
#include "engine/hcTools.h"
#include "engine/math/hcFunction.h"
#include "src/delaunayTriangulationUtils.h"
#include "engine/math/hcVec.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

uint DelVert::idCounter = 0;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DelVert
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DelVert::DelVert(DelPoint *point0In, DelPoint *point1In, DelPoint *point2In, uint triangulationID){

    this->radius = static_cast<float>(point0In->coordsSpher[0]);

    if(triangulationID == 1)
        payload = std::make_unique<DelVertPayloadMag>(this);

    if(point0In->isLeftOf(*point1In, *point2In))
    {
        this->point0 = point0In;
        this->point1 = point1In;
        this->point2 = point2In;
    }
    else
    {
        this->point0 = point1In;
        this->point1 = point0In;
        this->point2 = point2In;
    }

    const Vec3D temp1	= this->point1->coordsCart - this->point0->coordsCart;
    const Vec3D temp2	= this->point2->coordsCart - this->point0->coordsCart;
    // parked (kept at the gate): the vector calls before the operators
    //Vec3D temp1(this->point1->coordsCart);
    //Vec3D temp2(this->point2->coordsCart);
    //temp1.minus(this->point0->coordsCart);
    //temp2.minus(this->point0->coordsCart);

    temp1.cp(temp2, *this);
    const float scaler = static_cast<float>(this->length());
    this->scale(1 / scaler);

    Vec3D spherCoords;
    spherCoords = static_cast<const Vec3D &>(*this).convCoordCart2Spher();
    // parked (kept at the gate): the older conversion
    //spherCoords.convertCartesianCoordsToSpherical();

    circumRadius = static_cast<float>(distOnUnitSphere(point0In->coordsSpher, spherCoords));

    computeFlatness();

    if(debugTriang)
    {
        printf("-------------------------------------------------------------------------\n");
        printf("New Voronoi Vertex created (%u / %u)\n", id, idCounter);
        printf("-------------------------------------------------------------------------\n");
        dump();
    }
}



bool DelVert::hasMember(const DelPoint &point) const{

    if(point0 == &point)
        return true;

    if(point1 == &point)
        return true;

    if(point2 == &point)
        return true;

    return false;
}

bool DelVert::isPointInCircumSphere(const DelPoint &point) const{

    Vec3D spherCoords;
    spherCoords = static_cast<const Vec3D &>(*this).convCoordCart2Spher();
    // parked (kept at the gate): the older conversion
    //spherCoords.convertCartesianCoordsToSpherical();
    const float dist = static_cast<float>(distOnUnitSphere(point.coordsSpher, spherCoords));

    if(dist < circumRadius)
        return true;

    return false;
}


bool DelVert::shareEdge(const DelVert &vert) const{

    const uint t1 = point0->coordsCart == vert.point0->coordsCart ? 1 : 0;
    const uint t2 = point1->coordsCart == vert.point1->coordsCart ? 1 : 0;
    const uint t3 = point2->coordsCart == vert.point2->coordsCart ? 1 : 0;

    const uint t4 = point0->coordsCart == vert.point1->coordsCart ? 1 : 0;
    const uint t5 = point0->coordsCart == vert.point2->coordsCart ? 1 : 0;

    const uint t6 = point1->coordsCart == vert.point0->coordsCart ? 1 : 0;
    const uint t7 = point1->coordsCart == vert.point2->coordsCart ? 1 : 0;

    const uint t8 = point2->coordsCart == vert.point0->coordsCart ? 1 : 0;
    const uint t9 = point2->coordsCart == vert.point1->coordsCart ? 1 : 0;

    const uint result = t1+t2+t3+t4+t5+t6+t7+t8+t9;
    if(result > 1)
        return true;
    return false;
}


bool DelVert::setNeighbor(DelVert *other, bool first){

    if(debugTriang)
    {
        printf("--------------------------------------\n");
        printf("Set neighbor this: %u, other: %u:\n", this->id, other->id);
        printf("--------------------------------------\n");
        printf("this->p0: %u\nthis->p1: %u\nthis->p2: %u\n\n", this->point0->id, this->point1->id, this->point2->id);
        printf("other->p0: %u\nother->p1: %u\nother->p2: %u\n\n", other->point0->id, other->point1->id, other->point2->id);
    }

    if(!this->shareEdge(*other))
    {
        PRINTERR("triangles " + std::to_string(id) + " and " + std::to_string(other->id) + " do not share an edge");
        return false;
    }

    if(other->hasMember(*point0) && other->hasMember(*point1))
    {
        if(vert2 != nullptr)
        {
            PRINTERR("triangle " + std::to_string(other->id) + " belongs in slot 2 of " + std::to_string(id)
                     + ", already occupied by " + std::to_string(vert2->id));
            return false;
        }
        vert2 = other;
        if(first)
            return other->setNeighbor(this, false);
        else
            return true;
    }

    if(other->hasMember(*point1) && other->hasMember(*point2))
    {
        if(vert0 != nullptr)
        {
            PRINTERR("triangle " + std::to_string(other->id) + " belongs in slot 0 of " + std::to_string(id)
                     + ", already occupied by " + std::to_string(vert0->id));
            return false;
        }
        vert0 = other;
        if(first)
            return other->setNeighbor(this, false);
        else
            return true;
    }

    if(other->hasMember(*point2) && other->hasMember(*point0))
    {
        if(vert1 != nullptr)
        {
            PRINTERR("triangle " + std::to_string(other->id) + " belongs in slot 1 of " + std::to_string(id)
                     + ", already occupied by " + std::to_string(vert1->id));
            return false;
        }
        vert1 = other;
        if(first)
            return other->setNeighbor(this, false);
        else
            return true;
    }

    // DV6: it ended the program - an edge shared by position (shareEdge) but not by point (the slots)
    PRINTERR("triangles " + std::to_string(id) + " and " + std::to_string(other->id)
             + " share an edge by their points' positions, not by their points: no slot for it");
    return false;
}


bool DelVert::isNeighborOf(const DelVert &other) const{


    if((other.vert0 == this) || (other.vert1 == this) || (other.vert2 == this))
    {
        if(!((this->vert0 == &other) || (this->vert1 == &other) || (this->vert2 == &other)))
        {
            PRINTERR("triangle " + std::to_string(id) + " is a neighbour of " + std::to_string(other.id) + ", though not vice versa");
            return false;		// DV6: under debugTriang it ended the program
        }
        return true;
    }

    return false;		// DV3: it fell off its end here - the program trapped
}


bool DelVert::isOnBoundary() const{

    return (vert0 == nullptr || vert1 == nullptr || vert2 == nullptr);
}


bool DelVert::isEdgeLeftOfPoint(uint edge, const DelPoint &point) const{

    if(edge == 0)
    {
        if(point == *point1 || point == *point2)
            return false;
        else
            return(point.isLeftOf(*point2, *point1));
    }

    if(edge == 1)
    {
        if(point == *point2 || point == *point0)
            return false;
        else
            return(point.isLeftOf(*point0, *point2));
    }

    if(edge == 2)
    {
        if(point == *point0 || point == *point1)
            return false;
        else
            return(point.isLeftOf(*point1, *point0));
    }

    PRINTERR("edge " + std::to_string(edge) + " out of bounds: a triangle has 0, 1 and 2");
    return false;
}


void DelVert::createDeletionList(uint &wp, DelVert **list, const DelPoint &point){

    if(!this->isOnList(list, wp) && this->isPointInCircumSphere(point))
    {
        list[wp++] = this;
        if(vert0 != nullptr)
            vert0->createDeletionList(wp, list, point);
        if(vert1 != nullptr)
            vert1->createDeletionList(wp, list, point);
        if(vert2 != nullptr)
            vert2->createDeletionList(wp, list, point);
    }
}


bool DelVert::isOnList(DelVert **list, uint numElements) const{

    for(uint i=0;i<numElements;++i)
        if((list[i] != nullptr) && (this == list[i]))
            return true;
    return false;
}


bool DelVert::getPointsToTriangulate(DelPoint **list, \
      uint numElements, DelPoint *&first, DelPoint *&second) const{

    first = nullptr;
    second = nullptr;

    bool firstFound = false;
    bool secondFound = false;

    for(uint i=0;i<numElements;++i)
    {
        if(list[i] != nullptr)
        {
            if(this->point0 == list[i])
            {
                if(!firstFound)
                {
                    first = list[i];
                    firstFound = true;
                }
                else
                {
                    second = list[i];
                    secondFound = true;
                }
            }

            if(this->point1 == list[i])
            {
                if(!firstFound)
                {
                    first = list[i];
                    firstFound = true;
                }
                else
                {
                    second = list[i];
                    secondFound = true;
                }
            }

            if(this->point2 == list[i])
            {
                if(!firstFound)
                {
                    first = list[i];
                    firstFound = true;
                }
                else
                {
                    second = list[i];
                    secondFound = true;
                }
            }
        }
    }

    if(!(firstFound && secondFound))
    {
        PRINTERR("the list does not contain two points of triangle " + std::to_string(id));
        return false;
    }

    return true;
}


void DelVert::getBarycenter(Vec3D &result) const{

    Vec3D temp;
    result.zero();

    temp = point0->coordsCart;
    temp.scale(0.333);
    result = result + temp;

    temp = point1->coordsCart;
    temp.scale(0.333);
    result = result + temp;

    temp = point2->coordsCart;
    temp.scale(0.333);
    result = result + temp;

    result = result.convCoordCart2Spher();
    result(0) = point0->coordsSpher[0];
}


void DelVert::getPointsOfLongestSide(DelPoint **p0, DelPoint **p1) const{

    float maxLength = point0->dist(*point1);
    *p0 = point0;
    *p1 = point1;

    if(point1->dist(*point2) > maxLength){
        maxLength = point1->dist(*point2);
        *p0 = point1;
        *p1 = point2;
    }

    if(point2->dist(*point0) > maxLength)
    {
        maxLength = point2->dist(*point0);
        *p0 = point2;
        *p1 = point0;
    }
}


float DelVert::getMaxSideLength() const{

    float maxLength = point0->dist(*point1);

    if(point1->dist(*point2) > maxLength)
        maxLength = point1->dist(*point2);

    if(point2->dist(*point0) > maxLength)
        maxLength = point2->dist(*point0);

    return maxLength;
}


float DelVert::getMinSideLength() const{

    float minLength = point0->dist(*point1);

    if(point1->dist(*point2) < minLength)
        minLength = point1->dist(*point2);

    if(point2->dist(*point0) < minLength)
        minLength = point2->dist(*point0);

    return minLength;
}


float DelVert::getMaxSideLength(DelPoint **p0, DelPoint **p1) const{

    float maxLength = point0->dist(*point1);
    *p0 = point0;
    *p1 = point1;

    if(point1->dist(*point2) > maxLength)
    {
        maxLength = point1->dist(*point2);
        *p0 = point1;
        *p1 = point2;
    }

    if(point2->dist(*point0) > maxLength)
    {
        maxLength = point2->dist(*point0);
        *p0 = point2;
        *p1 = point0;
    }

    return maxLength;
}


float DelVert::getMinSideLength(DelPoint **p0, DelPoint **p1) const{

    float minLength = point0->dist(*point1);
    *p0 = point0;
    *p1 = point1;

    if(point1->dist(*point2) < minLength)
    {
        minLength = point1->dist(*point2);
        *p0 = point1;
        *p1 = point2;
    }

    if(point2->dist(*point0) < minLength)
    {
        minLength = point2->dist(*point0);
        *p0 = point2;
        *p1 = point0;
    }

    return minLength;
}

// parked (kept at the gate): the area in float - computeArea_double() is the one used
/*
float DelVert::computeArea(){

    float a = point1->dist(*point2);
    float b = point2->dist(*point0);
    float c = point0->dist(*point1);

    float s = (a + b + c) / 2.0;

    float tanS = tan(0.5 * s);
    float tanA = tan(0.5 * (s-a));
    float tanB = tan(0.5 * (s-b));
    float tanC = tan(0.5 * (s-c));

    if(tanA < 0)
        tanA = 0.0;

    if(tanB < 0)
        tanB = 0.0;

    if(tanC < 0)
        tanC = 0.0;

    float height = point0->radius;

    //L'Huilier formula
    float tanE = sqrt(tanS * tanA * tanB * tanC);
    area = 4 * atan(tanE) * height * height;

    return area;
}//*/

float DelVert::computeArea_double(){

    const double a = point1->dist(*point2);
    const double b = point2->dist(*point0);
    const double c = point0->dist(*point1);

    const double s = (a + b + c) / 2.0;

    const double r = point0->radius;

    const double tanS = tan(0.5 * s    );
    double tanA = tan(0.5 * (s-a));
    double tanB = tan(0.5 * (s-b));
    double tanC = tan(0.5 * (s-c));

    if(tanA < 0)
        tanA = 0.0;

    if(tanB < 0)
        tanB = 0.0;

    if(tanC < 0)
        tanC = 0.0;

    // parked (kept at the gate): the debug print
    //printf("Height: %E\n", height / r_sol);

    //L'Huilier formula
    const double tanE = sqrt(tanS * tanA * tanB * tanC);
    area = static_cast<float>(4 * atan(tanE) * r * r);

    return area;
}

float DelVert::computeFlatness(){

    flatness = static_cast<float>((getMaxSideLength() * point0->coordsSpher[0] * point0->coordsSpher[0]) / computeArea_double());
    return flatness;
}

void DelVert::dump() const{

    Vec3D spherCoords;
    spherCoords = static_cast<const Vec3D &>(*this).convCoordCart2Spher();
    // parked (kept at the gate): the older conversion and the dumps of the circumcentre and the points
    //spherCoords.convertCartesianCoordsToSpherical();
    printf("Dump Vertex %u:\n", id);
    printf("-------------------------------------------------------------------\n");
    //spherCoords.dump();
    printf("p0: %u\np1: %u\np2: %u\n\n", point0->id, point1->id, point2->id);
    printf("v0: %i\nv1: %i\nv2: %i\n\n", vert0 == nullptr ? -1 : static_cast<int>(vert0->id), vert1 == nullptr ? -1 : static_cast<int>(vert1->id), vert2 == nullptr ? -1 : static_cast<int>(vert2->id));
    printf("Flatness: %E\n", flatness);
    //point0->dump();
    //point1->dump();
    //point2->dump();
    printf("-------------------------------------------------------------------\n");
}

void DelVert::dumpToFile(FILE *file) const{

    fprintf(file, "---------------------- Vertex %u:\n", id);
    fprintf(file, "p0: %u\np1: %u\np2: %u\n\n", point0->id, point1->id, point2->id);
    fprintf(file, "v0: %i\nv1: %i\nv2: %i\n\n", vert0 == nullptr ? -1 : static_cast<int>(vert0->id), vert1 == nullptr ? -1 : static_cast<int>(vert1->id), vert2 == nullptr ? -1 : static_cast<int>(vert2->id));
    fprintf(file, "Flatness: %E\n", flatness);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DelVertPayload / DelVertPayloadMag
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DelVertPayload::DelVertPayload(DelVert *parentIn) :
    parent(parentIn)
{}

DelVertPayloadMag::DelVertPayloadMag(DelVert *parentIn) :
    DelVertPayload(parentIn)
{}

// CAUTION: getMeanVec() has to be invoked first in order to get the current flux
float DelVertPayloadMag::getFlux(){

    flux = static_cast<float>(parent->computeArea_double() * meanMagVec[0]);
    return flux;
}

Vec3D* DelVertPayloadMag::getMeanVec(){

    // DV7: at the real positions - at the unit-sphere directions the RSCALE gradient basis took them for the origin,
    // with x and y for e_theta and e_phi, and B_r came out as B_z / cos theta
    const Vec3D pos0	= parent->point0->coordsSpher.convCoordSpher2Cart();
    const Vec3D pos1	= parent->point1->coordsSpher.convCoordSpher2Cart();
    const Vec3D pos2	= parent->point2->coordsSpher.convCoordSpher2Cart();

    Vec3D pos			= static_cast<const Vec3D &>(*parent);		// the circumcentre's direction, at the triangle's radius
    pos.scale(parent->point0->coordsSpher[0]);

    Vec3D magVec0((static_cast<DelPointPayloadMag*>(parent->point0->payload.get())->magVec));
    Vec3D magVec1(static_cast<DelPointPayloadMag*>(parent->point1->payload.get())->magVec);
    Vec3D magVec2(static_cast<DelPointPayloadMag*>(parent->point2->payload.get())->magVec);

    // parked (kept at the gate): the older conversions
    //magVec0.convertSphericalToCartesian(pos0);
    //magVec1.convertSphericalToCartesian(pos1);
    //magVec2.convertSphericalToCartesian(pos2);
    magVec0	= magVec0.convVecSpher2Cart(pos0);
    magVec1	= magVec1.convVecSpher2Cart(pos1);
    magVec2	= magVec2.convVecSpher2Cart(pos2);

    const float Bx        = static_cast<float>((magVec0[0] + magVec1[0] + magVec2[0]) / 3.0);
    const float By        = static_cast<float>((magVec0[1] + magVec1[1] + magVec2[1]) / 3.0);
    const float Bz        = static_cast<float>((magVec0[2] + magVec1[2] + magVec2[2]) / 3.0);

    //meanMagVec.set(Bx, By, Bz);
    //meanMagVec.convertCartesianToSpherical(pos);
    meanMagVec		= Vec3D(Bx, By, Bz).convVecCart2Spher(pos);

    return &meanMagVec;
}
