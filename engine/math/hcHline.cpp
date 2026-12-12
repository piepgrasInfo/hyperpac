#include "engine/math/hcHline.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <cmath>
#include <cstdio>
#include <utility>

hcHLineFlat::hcHLineFlat(const Vec2D &a, const Vec2D &b)
{
    (void)init(a, b);		// a refused pair leaves the defaults: the unit circle, both ends at 0
}

// the construction: http://home.cc.umanitoba.ca/discus/messages/318/390.html, in the five steps marked below
int hcHLineFlat::init(const Vec2D &a, const Vec2D &b){

    if(a.length() > 1.0 || b.length() > 1.0)
    {
        PRINTERR("one or both points lie outside of the unit circle");
        return 0;
    }

    const Vec2D origin(0.0, 0.0);
    const hcCircleFlat hyperplane(origin, 1.0f);
    Vec2D pos1, pos2;

    // the geodesic is straight — a diameter — when the points are in line with the origin, which a point AT
    // the origin always is. Multiplied out rather than divided, so that case is no 0/0; the threshold is
    // the one the quotient had
    const hcFloat la = a.length(), lb = b.length();
    if (la < num_eps || lb < num_eps || std::fabs(a.sp(b)) > (1 - num_eps) * la * lb)
    {
        if(la < num_eps && lb < num_eps)
        {
            PRINTERR("both points are at the origin and determine no line");
            return 0;
        }

        phi_f = 0.0f;
        radius = 0.0f;                // this signals that the hyperbolic line is actually straight

        hcLine2D straightline;
        if(la < num_eps)
        {
            straightline.set(b,b);
            pos = b;
        }
        else
        {
            straightline.set(a,a);
            pos = a;
        }

        hyperplane.intersectsL2D(straightline, pos1, pos2);
        straightline.intersectsP(pos1, phi_i);
        straightline.intersectsP(pos2, phi_f);
        return(2);

    }
    // stuff we need
    Vec2D perpvec;
    Vec2D resultvec1;
    Vec2D resultvec2;
    Vec2D b_copy(b);

    const hcLine2D startline(origin, a);       	// step 1: draw line through OA

    perpvec(0) = -a[1];		// step 2: draw line perp. to OA and get intersec. with hyperplane boundary (unit circle)
    perpvec(1) = a[0];
    const hcLine2D perpline(a, perpvec);

    if(!hyperplane.intersectsL2D(perpline, resultvec1, resultvec2))
    {
        PRINTERR("step 2: the perpendicular misses the unit circle");
        return 0;
    }

    Vec2D tangentvec;             			// step 3: find intersection between tangentline in intersect. point from step 2
                                     	 	//         and line OA
    hyperplane.getTangentVecForced(resultvec1, tangentvec);
    const hcLine2D tangentline(resultvec1, tangentvec);

    Vec2D adash;
    tangentline.intersectsL(startline, adash);

    adash -= a;
    hcLine2D bisec_a_adash(a, adash);    	// step 4: bisect AA' and AB, draw perpendiculars and find THEIR intersection
    resultvec1	= bisec_a_adash.getPos(0.5);
    auto temp	= static_cast<float>(adash[0]);	// rounds a component to float, as it always did (L4)
    adash(0) 	= -adash[1];
    adash(1) 	= temp;
    bisec_a_adash.setV1(resultvec1);
    bisec_a_adash.setV2(adash);

    b_copy -= a;
    hcLine2D bisec_a_b(a, b_copy);
    resultvec2	= bisec_a_b.getPos(0.5);
    temp 		= static_cast<float>(b_copy[0]);
    b_copy(0) 	= -b_copy[1];
    b_copy(1) 	= temp;
    bisec_a_b.setV1(resultvec2);
    bisec_a_b.setV2(b_copy);

    Vec2D middlepoint;
    bisec_a_adash.intersectsL(bisec_a_b, middlepoint);
                                        	// step 5: draw circle and compute intersection with hyperplane
    perpvec = a;
    perpvec -= middlepoint;

    pos		= middlepoint;
    radius 	= static_cast<float>(perpvec.length());

    hcLine2D chordline;
    intersectsC2D(hyperplane, pos1, pos2, chordline);

    // the ends' angles seen from the centre, in [0, 2 pi): atan2 is exact where acos(x / r) is steep
    const auto angleOf = [this](const Vec2D &end)
    {
        const hcFloat angle = std::atan2(end[1] - pos[1], end[0] - pos[0]);
        return static_cast<float>(angle < 0 ? angle + 2 * PI : angle);
    };
    phi_i = angleOf(pos1);
    phi_f = angleOf(pos2);

    orderPhi();

    return 1;
}

void hcHLineFlat::orderPhi(){

    const bool shortArcFirst = (phi_i < phi_f && phi_f < PI + phi_i) || phi_f + PI < phi_i;
    if (!shortArcFirst)
        std::swap(phi_i, phi_f);
}

void hcHLineFlat::dump() const{

    printf("Dumping hcHLineFlat:");
    this->pos.dump();
    printf("Phi_i: %E, Phi_f: %E\n", phi_i, phi_f);
    printf("Radius: %e\n", radius);
}
