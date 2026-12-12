#include "engine/hcOrbit.h"
#include "engine/math/hcCoordTransform.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcMath.h"

#include <cmath>

#include <vector>

namespace {

// the elements' rates are per Julian century, as JPL's: 36525 days
constexpr double daysPerCentury = 36525.0;

// whether an eccentricity is an ellipse's, the model's domain: 0 <= e < 1
bool isEllipse(double eccentricity)
{
    return eccentricity >= 0.0 && eccentricity < 1.0;
}

// Julian centuries from an epoch to a time, to the second: the time the elements are evaluated at
double centuriesSince(int128 epoch, int128 time)
{
    return static_cast<double>((time - epoch) / hcDate::facSec) / secondsPerDay / daysPerCentury;
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcOrbit
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcOrbit::hcOrbit(double semiMajorAxis, double eccentricity, double inclination, double meanLongitude,
		double perihelionLongitude, double ascendingNode, double semiMajorAxisRate, double eccentricityRate,
		double inclinationRate, double meanLongitudeRate, double perihelionLongitudeRate, double ascendingNodeRate,
		int128 epochTT) :
	epoch(epochTT),
	sma0(semiMajorAxis), ecc0(eccentricity), inc0(inclination), mlong0(meanLongitude), w0(perihelionLongitude),
	asc0(ascendingNode),
	d_sma(semiMajorAxisRate), d_ecc(eccentricityRate), d_inc(inclinationRate), d_mlong(meanLongitudeRate),
	d_w(perihelionLongitudeRate), d_asc(ascendingNodeRate)
{
    if(!isEllipse(eccentricity))
        PRINTERR("eccentricity " + std::to_string(eccentricity) + " is no ellipse's, in [0, 1): placed at the focus");
}

double hcOrbit::getSemiMajorAxis(int128 time) const{

    return sma0 + d_sma * centuriesSince(epoch, time);
}

double hcOrbit::getSemiMajorAxis(const hcDate &time) const{

    return getSemiMajorAxis(time.absoluteTime);
}

int128 hcOrbit::getOrbitalPeriod() const{

    if(d_mlong == 0.0)                              // no motion: no period, which int128 could not hold as infinite
        return 0;
    return static_cast<int128>(2 * PI / d_mlong * daysPerCentury * secondsPerDay * static_cast<double>(hcDate::facSec));
}

Vec3D hcOrbit::evaluateAt(int128 time) const{

    const double cents	= centuriesSince(epoch, time);

	const double sma		= sma0 + d_sma * cents;
	const double ecc		= ecc0 + d_ecc * cents;
	const double inc		= inc0 + d_inc * cents;
	const double mlong	= mlong0 + d_mlong * cents;
	const double w		= w0 + d_w * cents;
	const double asc		= asc0 + d_asc * cents;

    if(!isEllipse(ecc))                                                 // a parabola or hyperbola: not modelled
    {
        PRINTERR("eccentricity " + std::to_string(ecc) + " is no ellipse's, in [0, 1): placed at the focus");
        return Vec3D(0.0, 0.0, 0.0);
    }

    const double p          = w - asc;                                  // the argument of perihelion
    const double mAnomaly   = std::remainder(mlong - w, 2 * PI);        // the mean anomaly, in [-pi, pi]

    // Kepler's equation, E - e sin E = M, by Newton's method; for an ellipse it converges in a few steps, and the
    // bound is a guard
    constexpr double tolerance  = 1E-8;
    constexpr uint maxSteps     = 50;
    double eAnomaly = mAnomaly + ecc * std::sin(mAnomaly);
    double dE       = 1;
	for(uint step = 0; std::fabs(dE) > tolerance && step < maxSteps; ++step)
    {
        const double dM = mAnomaly - (eAnomaly - ecc * std::sin(eAnomaly));
		dE			    = dM / (1 - ecc * std::cos(eAnomaly));
        eAnomaly	    += dE;
	}

	// the place in the orbital plane
	const double x_dash	= sma * (std::cos(eAnomaly) - ecc);
	const double y_dash	= sma * std::sqrt(1 - ecc * ecc) * std::sin(eAnomaly);

	// turned into the ecliptic plane of J2000
    const double cp = std::cos(p), sp = std::sin(p), ca = std::cos(asc), sa = std::sin(asc);
    const double ci = std::cos(inc), si = std::sin(inc);
    return Vec3D((cp * ca - sp * sa * ci) * x_dash + (-sp * ca - cp * sa * ci) * y_dash,
                 (cp * sa + sp * ca * ci) * x_dash + (-sp * sa + cp * ca * ci) * y_dash,
                  sp * si               * x_dash +   cp * si                * y_dash);
}

Vec3D hcOrbit::evaluateAt(const hcDate &time) const{

	return evaluateAt(time.absoluteTime);
}

#ifdef GUI
std::unique_ptr<hcDLineStrip3D> hcOrbit::createDrawableOrbit(const hcDate &time, double scale, uint numPoints,
                                                             uint colour) const{

    if(d_mlong == 0.0 || numPoints == 0)            // no motion: no period to draw (no-motion-and-hyperbolic.pdf)
        return nullptr;

    const int128 step = getOrbitalPeriod() / numPoints;
    std::vector<Vec3D> places;
    places.reserve(numPoints + 1);
    for(uint i=0; i<numPoints; ++i)
    {
        Vec3D place = evaluateAt(time.absoluteTime + step * i);
        place *= scale;
        places.push_back(place);
    }
    places.push_back(places.front());               // closed

    return std::make_unique<hcDLineStrip3D>(numPoints + 1, places.data(), colour);
}
#endif

void hcOrbit::dump() const{

	printf("Epoch:\t%lli\n", static_cast<long long>(epoch));
	printf("Semi-major axis\t\t(m , m / century):\t%E , %E\n", 		sma0, d_sma);
	printf("Eccentricity\t\t(1 , 1 / century):\t%E , %E\n", 		ecc0, d_ecc);
	printf("Inclination\t\t(rad, rad / century):\t%E , %E\n", 		inc0, d_inc);
	printf("Mean longitude\t\t(rad, rad / century):\t%E , %E\n", 	mlong0, d_mlong);
	printf("Long. of perihelion\t(rad, rad / century):\t%E , %E\n", w0, d_w);
	printf("Ascending node\t\t(rad , rad / century):\t%E , %E\n", 	asc0, d_asc);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcObliquity
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


hcObliquity::hcObliquity(double tilt, double rightAscension, double declination, double rotationAtJ2000,
						 double rotationHours) :
    angle(tilt),
    rasc(rightAscension),
    decl(declination),
    phi0(rotationAtJ2000),
    rotperiod(std::llround(rotationHours * 3600 * static_cast<double>(hcDate::facSec)))     // to the nanosecond
{}

Vec3D hcObliquity::getCartRotAxis() const{

    const Vec2D equCoords(rasc, decl);
    const Vec2D eclipCoords = equ2Eclip_s(equCoords);
    return Vec3D(1.0, PI / 2 - eclipCoords[1], eclipCoords[0]).convCoordSpher2Cart();
}

double hcObliquity::getRotState(const hcDate &date) const
{
    const hcDate j2000(2000, 0, 0, 12, 0, 0);
    const int128 sinceTurn  = (date - j2000) % rotperiod;
    return cyclicPhi(phi0 + static_cast<double>(sinceTurn) / static_cast<double>(rotperiod) * 2 * PI);
}

Matrix4x4 hcObliquity::getOrientation(const hcDate &date) const
{
    // the IAU's body frame (Archinal et al. 2018), turned into the ecliptic: the prime meridian turned about the pole by
    // the rotation angle, which counts from the node of the body's equator on the Earth's; the pole put at its right
    // ascension and declination; the Earth's equatorial frame turned into the ecliptic by its obliquity. Each turn
    // premultiplies, so the first is applied first
    Matrix4x4 orientation;
    orientation.loadIdentity();
    orientation.rotatez(getRotState(date));
    orientation.rotatex(PI/2 - decl);
    orientation.rotatez(PI/2 + rasc);
    orientation.rotatex(-eclipObliquity);
    return orientation;
}

void hcObliquity::dump() const{

    printf("Dump hcObliquity:\n");
    printf("Angle (rad):\t\t%E\n", angle);
    printf("Right Ascension (rad):\t%E\n", rasc);
    printf("Declination (rad):\t%E\n", decl);
    printf("Rotational period (s):\t%E\n", static_cast<double>(rotperiod / hcDate::facSec));
}
