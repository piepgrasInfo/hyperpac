#include "src/delaunayTriangulationUtils.h"
#include "src/DMagline.h"

#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcFunction.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcPlane.h"
#include "engine/math/hcVec.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

uint DelPoint::idCounter = 0;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DelPoint
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DelPoint::DelPoint(const Vec3D &pos, uint classID){

    setPosition(pos);
    if(classID == 0)
        payload = std::make_unique<DelPointPayload>(this);
    else if(classID == 1)
        payload = std::make_unique<DelPointPayloadMag>(this, Vec3D(0.0, 0.0, 0.0));
    else																		// DU2: it was left uninitialised
        PRINTERR("class " + std::to_string(classID) + " is neither 0 (plain) nor 1 (field line): no payload");
}

DelPoint::DelPoint(const Vec3D &pos, const Vec3D &magVec) :
    payload(std::make_unique<DelPointPayloadMag>(this, magVec))
{
    setPosition(pos);
}

DelPoint::DelPoint(const Vec3D &pos){

    setPosition(pos);
}

void DelPoint::setPosition(const Vec3D &pos){

    coordsSpher 	= pos;
    coordsCart		= Vec3D(1.0, coordsSpher[1], coordsSpher[2]);
    coordsCart 		= coordsCart.convCoordSpher2Cart();
    this->radius 	= static_cast<float>(coordsSpher[0]);
}

bool DelPoint::operator==(const DelPoint &other) const{

    return (this == &other);
}

float DelPoint::dist(const DelPoint &p2) const{

    return static_cast<float>(distOnUnitSphere(coordsSpher, p2.coordsSpher));
}

bool DelPoint::isLeftOf(const DelPoint &p1, const DelPoint &p2) const{

    const double numEps = 1E-8;

    Vec3D zero;
    zero.zero();
    const hcPlane3D plane0(zero, p1.coordsCart, p2.coordsCart);
    const hcPlane3D plane1(zero, this->coordsCart, p2.coordsCart);
    float angle = static_cast<float>(plane0.normal.getAngle(plane1.normal));
    if(angle > PI / 2)
        angle = static_cast<float>(angle - PI);
    angle = std::fabs(angle);

    // parked (kept at the gate): an earlier test of the angle - the one below, after the determinant, decides; and the
    // older vector and matrix types
    //if(fabs(angle) < num_eps)       // TODO: ask yourself: when should this function return false or true? Upon this it depends, if triangles are to be drawn in delauaytriangulation
    //    return false;

    //Vec<3> vec0 = coordsCart;
    //Vec<3> vec1 = p1.coordsCart;
    //Vec<3> vec2 = p2.coordsCart;

    //MatrixNxN<3> testMat(coordsCart, p1.coordsCart, p2.coordsCart);
    const Matrix3x3 testMat(coordsCart, p1.coordsCart, p2.coordsCart);
    const double det = testMat.det();
    bool result = false;

    if(det > numEps)
        result = true;

    if(debugTriang)
    {
        printf("----------------------------------------------------------------------------\n");
        if(angle < numEps)
            printf("POINTS COLINEAR!!!!!!!!!!!!!!!!!!\n");
        printf("Angle: %E\n", angle);
        printf("Det: %E\n", det);
        printf("Point %u is left of %u->%u:\t%u\n\n", this->id, p1.id, p2.id, result);
        // parked (kept at the gate): the three points' dumps
        //this->dump();
        //p1.dump();
        //p2.dump();
    }

    if(fabs(angle) < num_eps)
        result = false;

    return result;
}

bool DelPoint::isOnList(DelPoint **list, uint numElements) const{

    for(uint i=0;i<numElements;++i)
        if(list[i] == this)
            return true;

    return false;
}

/*  The point around which is to be sorted has coordinates (1, theta0, phi0).
 *  All points in the list are processed as follows:
 *
 *  (0) use coordsCart-field of DelaunayPointSphere to do the sorting (reversed in 5)
 *     so copy the spherical position of the point here
 *  (1) rotate phi-component by -phi0
 *  (2) convert to cartesian coordinates
 *  (3) rotate around -y-axis (along the new central meridian, sphere is oriented along z)
 *  (4) Bubble-Sort list
 *  (5) reinstate the coords-field
 */
void DelPoint::sortPointsAround(DelPoint **list, uint numElem) const{

    if(numElem < 2)		// DU4: nothing to sort - for none, numElem-1 wrapped and the sort read past the list
        return;

    const float theta0    = static_cast<float>(this->coordsSpher[1]);		// the transform in float, as it was
    const float phi0      = static_cast<float>(this->coordsSpher[2]);

    // steps (0) - (3)
    for(uint i=0;i<numElem;++i)
    {
        DelPoint *point = list[i];
        // parked (kept at the gate): Vec3D's copy() before its assignment
        //point->coordsCart.copy(point->coordsSpher);
        point->coordsCart = point->coordsSpher;
        point->coordsCart.transformSphericalCoordSystem(theta0, phi0);
    }

    // step (4)
    bool changed = true;
    while(changed)
    {
        changed = false;
        for(uint i=0;i<numElem-1;++i)
        {
            if(list[i]->coordsCart[2] > list[i+1]->coordsCart[2])
            {
                DelPoint *temp = list[i];
                list[i] = list[i+1];
                list[i+1] = temp;
                changed = true;
            }
        }
    }

    // step (5)
    for(uint i=0;i<numElem;++i)
    {
        // parked (kept at the gate): as above
        //list[i]->coordsCart.copy(list[i]->coordsSpher);
    	list[i]->coordsCart 			= list[i]->coordsSpher;
        list[i]->coordsCart.content[0] 	= 1.0;
        list[i]->coordsCart				= list[i]->coordsCart.convCoordSpher2Cart();
    }
}

void DelPoint::dump() const{

    printf("---------------------------------------------------------------\n");
    printf("Dumping Delaunay Point %u\n", id);
    printf("---------------------------------------------------------------\n");
    // parked (kept at the gate): the cartesian coordinates' dump
    //printf("cartesian coordinates:");
    //this->coordsCart.dump();
    //printf("spherical coordinates:\n");
    printf("%E r_sol\n%E PI\n%E PI\n", coordsSpher[0] / r_sol, coordsSpher[1] / PI, coordsSpher[2] / PI);
    printf("---------------------------------------------------------------\n");
}

void DelPoint::dumpToFile(FILE *file) const{

    fprintf(file, "%u\t%E\t%E\n", id, coordsSpher[1] / PI, coordsSpher[2] / PI);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DelPointPr
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DelPointPr::DelPointPr(DelPoint *parentIn, hcProjectionStereo *projectionIn) :
    parent(parentIn),
    projection(projectionIn)
{
    projection->project(parent->coordsCart, planarPos);
}

void DelPointPr::dump() const{

    printf("Dumping projection of Delaunay Point %u\n", parent->id);
    planarPos.dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DelPointpayload / DelPointPayloadMag
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DelPointPayload::DelPointPayload(DelPoint *parentIn) :
    parent(parentIn)
{}

DelPointPayloadMag::DelPointPayloadMag(DelPoint *parentIn, const Vec3D &magVecIn) :
    DelPointPayload(parentIn),
    magVec(magVecIn)
{
    // parked (kept at the gate): Vec3D's copy() before its assignment
    //this->magVec.copy(magVec);
}

void DelPointPayloadMag::determineCharacteristics(bool debug){

    Vec3D pos;
    // DU7: a line that does not reach the point's height gives none, as no line - the vector the payload had was used
    if(magline != nullptr && magline->getValuesAtHeight(parent->coordsSpher[0], pos, magVec))
    {
        // parked (kept at the gate): the line's last sample instead of its value at the point's height
        //magVec.copy(magline->magdata[magline->numSamples-1]);
        magFieldStrength = static_cast<float>(magVec.length());

        const Vec3D magLower(magline->magdata[0]);
        const float r         = static_cast<float>(parent->coordsSpher[0]);
        const float magStr    = static_cast<float>(magVec[0]  * 1E-4);
        const float magStr_sol= static_cast<float>(magLower[0]* 1E-4);

        fte         = static_cast<float>(r_sol*r_sol / (r * r) * ( magStr_sol * magStr_sol / (magStr * magStr) ));
        swspeed     = static_cast<float>(267.5 + 410 / pow(fte, 2.0 / 5.0));
        // parked (kept at the gate): the vectors' dumps - the other side of a toggle whose debug print is live
        //printf("Dump mag vector upper (spherial):\n");
        //magVec.dump();
        //printf("Dump mag vector lower (spherical):\n");
        //magLower.dump();
        if(debug)
            printf("fte: %E, magStr_upper: %E, magStr_lower: %E, swspeed: %E\n", fte, magStr, magStr_sol, swspeed);
    }
    else
    {
        magVec.zero();
        magFieldStrength    = 0.0;
        fte                 = 0.0;
        swspeed             = 0.0;
    }
}
