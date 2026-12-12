#include "engine/math/hcCoordTransform.h"
#include "engine/hcTime.h"
#include "engine/hcConstants.h"
#include "engine/math/hcMatrix.h"

#ifdef GUI
	#include "engine/spice.h"
#endif

#include <array>
#include <cmath>

using namespace std;

namespace {

// an angle brought into [0, 2 pi) by whole turns
hcFloat cycPhi(hcFloat phi)
{
	return phi	+ (phi<0 ? (fabs(trunc(phi/(2*PI)))+1)*2*PI : (phi>=2*PI ?  -trunc(phi/(2*PI))*2*PI : 0.0));
}

// J2000 equatorial to galactic: the rotation that defines the galactic system on the J2000/ICRS frame
// (The Hipparcos and Tycho Catalogues, ESA SP-1200, 1997, vol. 1, sect. 1.5.3). Its rows are the directions of
// the galactic centre, of l = 90° and of the galactic north pole.
constexpr std::array<std::array<double, 3>, 3> equ2gal = {{
	{-0.0548755604162154, -0.8734370902348850, -0.4838350155487132},
	{ 0.4941094278755837, -0.4448296299600112,  0.7469822444972189},
	{-0.8676661490190047, -0.1980763734312015,  0.4559837761750669}}};

// the unit vector towards (longitude, latitude)
Vec3D unitVectorOf(const Vec2D &lonLat)
{
	return Vec3D(cos(lonLat[1]) * cos(lonLat[0]), cos(lonLat[1]) * sin(lonLat[0]), sin(lonLat[1]));
}

// (longitude in [0, 2 pi), latitude) of a direction
Vec2D lonLatOf(const Vec3D &v)
{
	const double lon = atan2(v[1], v[0]);
	return Vec2D(lon < 0.0 ? lon + 2*PI : lon, asin(max(-1.0, min(1.0, v[2] / v.length()))));
}

}	// namespace

/*	Secular terms of classical planetary theories using the results of general theory, Laskar, J. (1986)
 *
 */
hcFloat eclipticObliquityOfDate(const hcDate &date)
{
	const hcJulianDate julian = date.getJulianDate();
	const long double t = (julian.day + julian.frac - 2451545.0)/3652500;		// in 10000 Julian years
	long double retval = eclipObliquityArcsec - 4680.93*t - 1.55*t*t + 1999.25*t*t*t - 51.38*t*t*t*t
			- 249.67*t*t*t*t*t - 39.05*t*t*t*t*t*t + 7.12*t*t*t*t*t*t*t + 27.87*t*t*t*t*t*t*t*t + 5.79*t*t*t*t*t*t*t*t*t
			+ 2.45*t*t*t*t*t*t*t*t*t*t;

	retval = retval/3600 * deg2rad;
	return static_cast<hcFloat>(retval);
}

/*	the old system is defined by a pole at (0.0, PI/2.0) and origin at (0.0, 0.0)
 *
 *  all coordinates are given in (longitude, latitude)-format, where
 *  longitude in [0, 2PI) and
 *  latitude  in [-PI/2,PI/2]
 *
 *  the algorithm was copied from
 *  John A. Smith - Some Fortran Subprograms used in Astronomy (1969)
 *
 */
Vec2D hcTFcelCoords(const Vec2D &pole, const Vec2D &origin, const Vec2D &coords)
{
	// the trigonometry in long double, as Smith's Fortran did in double precision, each result rounded back
	const auto rounded = [](long double x) { return static_cast<hcFloat>(x); };

	const hcFloat alpha		= (coords[0] < PI ? coords[0] : coords[0] - 2*PI);
	const hcFloat delta		= coords[1];
	const hcFloat alphaO	= (origin[0] < PI ? origin[0] : origin[0] - 2*PI);
	const hcFloat deltaO	= origin[1];
	const hcFloat alphaP	= (pole[0]   < PI ? pole[0]   : pole[0]   - 2*PI);
	const hcFloat deltaP	= pole[1];

	const hcFloat sbo		= rounded(sinl(deltaO));
	const hcFloat cbo		= rounded(cosl(deltaO));
	const hcFloat sbp		= rounded(sinl(deltaP));
	const hcFloat cbp		= rounded(cosl(deltaP));
	const hcFloat sb1		= rounded(sinl(delta));
	const hcFloat cb1		= rounded(cosl(delta));

	const hcFloat sb2		= rounded(sbp * sb1 + cbp * cb1 * cosl(alphaP-alpha));
	const hcFloat b2		= rounded(asinl(sb2));
	const hcFloat cb2		= rounded(cosl(b2));
	const hcFloat saa		= rounded(sinl(alphaP-alpha) * cb1 / cb2);
	const hcFloat caa		= (sb1-sb2*sbp) / (cb2 * cbp);
	const hcFloat cbb		= sbo/cbp;
	const hcFloat sbb		= rounded(sinl(alphaP-alphaO) * cbo);

	const hcFloat ta202		= (1.0-caa*cbb-saa*sbb) / (saa*cbb-caa*sbb);
	hcFloat a2				= rounded(2.0*atanl(ta202));
	a2						+= a2 < 0.0 ? 2*PI : 0.0;

	return Vec2D(a2, b2);
}

void convDeg2HMS(hcFloat angle, hcFloat &h, hcFloat &m, hcFloat &s)
{
	h	= trunc(angle * 24 / 360);
	m	= trunc((angle * 24 / 360 - h) * 60);
	s	= ((angle * 24 / 360 - h) * 60 - m) * 60;
}

/* see http://en.wikipedia.org/wiki/Celestial_coordinate_system#Converting_coordinates
 *
 *  equCoords[0]    = right ascension       = alpha  	in [0		, 2*PI  )
 *  equCoords[1]    = declination           = delta  	in [-PI/2.0	, PI/2.0]
 *
 *  retval[0]       = ecliptic longitude    = lambda 	in [0      	, 2*PI  )
 *  retval[1]       = ecliptic latitude     = beta   	in [-PI/2.0	, PI/2.0]
 *
 */
Vec2D equ2Eclip_s(const Vec2D &equCoords)
{
    Vec2D retval;
    const double epsilon  = eclipObliquity; 	// obliquity of the ecliptic
    const double alpha    = equCoords[0];
    const double delta    = equCoords[1];
    retval(0)       = static_cast<hcFloat>(atan2l(sinl(alpha) * cosl(epsilon) + tanl(delta) * sinl(epsilon),  cosl(alpha)));
    retval(1)       = static_cast<hcFloat>(asinl( sinl(delta) * cosl(epsilon) - cosl(delta) * sinl(epsilon) * sinl(alpha)));

    retval(0)		+= retval[0] < 0.0 ? 2*PI : 0.0;

    return retval;
}

/* see http://en.wikipedia.org/wiki/Celestial_coordinate_system#Converting_coordinates
 *
 *  eclipCoords[0]  = ecliptic longitude    = lambda	in [0		, 2*PI )
 *  eclipCoords[1]  = ecliptic latitude     = beta		in [-PI/2.0	, PI/2.0]
 *
 *  retval[0]       = right ascension       = alpha		in [0		, 2*PI )
 *  retval[1]       = declination           = delta		in [-PI/2.0	, PI/2.0]
 *
 */
Vec2D eclip2Equ_s(const Vec2D &eclipCoords)
{
    Vec2D retval;
    const double epsilon  = eclipObliquity; 	// obliquity of the ecliptic
    const double lambda   = eclipCoords[0];
    const double beta     = eclipCoords[1];

    retval(0)       = static_cast<hcFloat>(atan2l(sinl(lambda) * cosl(epsilon) - tanl(beta) * sinl(epsilon),  cosl(lambda)));
    retval(1)       = static_cast<hcFloat>(asinl( sinl(beta)   * cosl(epsilon) + cosl(beta) * sinl(epsilon) * sinl(lambda)));

    retval(0)		+= retval[0] < 0.0 ? 2*PI : 0.0;

    return retval;
}

/* transforms coordinates from celestial ecliptic to celestial galactic (both in J2000.0)
 *  coordinate system origin is in the sun
 *
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelECL2GAL(const Vec2D &coordsECL)
{
	// ecliptic to equatorial is a turn by the obliquity about the vernal equinox, the x axis
	const Vec3D ecl = unitVectorOf(coordsECL);
	const Vec3D equ(ecl[0], cos(eclipObliquity) * ecl[1] - sin(eclipObliquity) * ecl[2],
						   sin(eclipObliquity) * ecl[1] + cos(eclipObliquity) * ecl[2]);
	Vec3D gal;
	for(uint i=0; i<3; ++i)
		gal(i) = equ2gal[i][0] * equ[0] + equ2gal[i][1] * equ[1] + equ2gal[i][2] * equ[2];
	return lonLatOf(gal);
}

/* transforms coordinates from celestial galactic to celestial ecliptic (both in J2000.0)
 *  coordinate system origin is in the sun
 *
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelGAL2ECL(const Vec2D &coordsGAL)
{
	const Vec3D gal = unitVectorOf(coordsGAL);
	Vec3D equ;
	for(uint i=0; i<3; ++i)			// the transpose: the inverse of a rotation
		equ(i) = equ2gal[0][i] * gal[0] + equ2gal[1][i] * gal[1] + equ2gal[2][i] * gal[2];
	const Vec3D ecl(equ[0],  cos(eclipObliquity) * equ[1] + sin(eclipObliquity) * equ[2],
						   -sin(eclipObliquity) * equ[1] + cos(eclipObliquity) * equ[2]);
	return lonLatOf(ecl);
}

/*
 *
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelECL2HGC(const Vec2D &coordsECL, const hcDate &date)
{
	const Vec2D coordsEQU = hcTFcelECL2EQU(coordsECL);
	const Vec2D pole(sunPoleRightAscension, sunPoleDeclination);
	const Vec2D origin(PI/2.0 + sunPoleRightAscension - 2*PI, 0.0);	// ascending node of solar equator on celestial equator
																// according to Fränz, Harper, HGC longitude is measured from the ascending node on the ECLIPTIC westwards
	const hcJulianDate julian = date.getJulianDate();
	const hcFloat d0 	= static_cast<double>(julian.day - 2451545 + julian.frac);
	const hcFloat w0	= cycPhi(sunRotationAtJ2000 + sunRotationRate * d0);

	Vec2D retval= hcTFcelCoords(pole, origin, coordsEQU);
	retval(0)	-= w0;
	retval(0)	+= retval[0] < 0.0 ? 2*PI : 0.0;

	return retval;
}

/*
 *
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelHGC2ECL(const Vec2D &coordsHGC, const hcDate &date)
{
	const Vec2D pole_ECL	= hcTFcelECL2HGC(Vec2D(0.0, PI/2.0), date);
	const Vec2D origin_ECL= hcTFcelECL2HGC(Vec2D(0.0, 0.0), date);
	Vec2D retval 	= hcTFcelCoords(pole_ECL, origin_ECL, coordsHGC);

	return retval;
}

/*	Heliographic Inertial Coordinate System (HGI)
 *	The HGI coordinates are Sun-centered and inertially fixed with respect to an X-axis directed along the intersection line of
 *	the ecliptic and solar equatorial planes, and defines zero of the longitude, HGI_LONG. The solar equator plane is inclined
 *	at 7.25 degrees from the ecliptic. This direction was towards ecliptic longitude of 74.367 deg on 1 January 1900 at 12:00 UT;
 *	because of the precession of the Earth's equator, this longitude increases by 1.4 deg/century.
 *	The Z-axis is directed perpendicular to and northward of the solar equator, and the Y-axis completes the right-handed set.
 *	The longitude, HGI_LONG increase from zero in the X-direction towards Y-direction.The latitude HG_LAT increases to +90 deg
 *	towards the north pole, and to -90 deg towards south pole.These Lat/Long are designated as HLAT & HILON in output
 *	(from https://omniweb.gsfc.nasa.gov/coho/helios/plan_des.html)
 *
 *
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelECL2HGI(const Vec2D &coordsECL)
{
	const Vec2D poleEQU(sunPoleRightAscension, sunPoleDeclination);
	const Vec2D poleECL = hcTFcelEQU2ECL(poleEQU);
	const Vec2D origin(solarEquatorNodeJ2000, 0.0);		// ascending node of solar equator on ecliptic

	Vec2D retval	= hcTFcelCoords(poleECL, origin, coordsECL);

	return retval;
}

/*
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelECL2EQU(const Vec2D &coordsECL)
{
	const Vec2D pole(1.0/2.0*PI, PI/2.0 - eclipObliquity);
	const Vec2D origin(0.0, 0.0);
	Vec2D retval = hcTFcelCoords(pole, origin, coordsECL);
	return retval;
}

/*
 *  input/output coordinates are stored in (longitude, latitude)-format with
 *  longitude in [0, 2PI) and
 *  latitude in [-PI/2, PI/2]
 */
Vec2D hcTFcelEQU2ECL(const Vec2D &coordsEQU)
{
	const Vec2D pole 		= hcTFcelECL2EQU(Vec2D(0.0, PI/2.0));	// pole of ecliptic system in equatorial coordinates
	const Vec2D origin	= hcTFcelECL2EQU(Vec2D(0.0,    0.0));		// origin direction of ecliptic system in equatorial coordinates
	Vec2D retval	= hcTFcelCoords(pole, origin, coordsEQU);
	return retval;
}

#ifdef GUI
namespace {

// the Sun's position seen from the Earth, J2000 equatorial cartesian (m): SPICE's Earth, turned from the
// ecliptic to the equator through spherical coordinates
Vec3D sunGEI_c(const hcDate &date)
{
	string target	= "EARTH";
	const Vec3D earthHAE	= Spicer::getPosHAE_J2000(date, target);
	const Vec3D sunECL_c 	= -earthHAE;
	const Vec3D sunECL_s 	= sunECL_c.convCoordCart2Spher();
	const Vec2D sunECL2D	= Vec2D(sunECL_s[2], PI/2.0-sunECL_s[1]);
	const Vec2D sunEQU2D	= hcTFcelECL2EQU(sunECL2D);
	const Vec3D sunEQU_s	= Vec3D(sunECL_s[0], PI/2.0-sunEQU2D[1], sunEQU2D[0]);
	return sunEQU_s.convCoordSpher2Cart();
}

// J2000 equatorial to heliographic (of date): the IAU solar pole (286.13°, 63.87°) and prime meridian
// (84.1° + 14.1844°/day)
Matrix3x3 equ2HGC(const hcDate &date)
{
	Matrix3x3 rotMat;
	const hcJulianDate julian = date.getJulianDate();
	const double d0 		= static_cast<double>(julian.day - 2451545 + julian.frac);		// days since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)
	const double delta	= sunPoleDeclination;
	const double alpha	= sunPoleRightAscension;
	const double w0		= cycPhi(sunRotationAtJ2000 + sunRotationRate * d0);
	rotMat.loadEulerTransform(alpha + PI/2.0, PI/2.0 - delta, w0);
	return rotMat;
}

}	// namespace


Vec3D GSE2HAE(const Vec3D &posGSE, const hcDate &date)
{
	const Vec3D sunGSE_c 			= Spicer::getPos(date, "EARTH", "SUN", "GSE");
	const Vec3D posVec			= posGSE - sunGSE_c;
	const Vec3D posHAE_ofDate_c	= Spicer::transformFrame(posVec, date, "GSE", "ECLIPDATE");
	Vec3D posHAE_J2000_c	= Spicer::transformFrame(posHAE_ofDate_c, date, "ECLIPDATE", "ECLIPJ2000");
	return posHAE_J2000_c;
}


Vec3D HAE2GSE(const Vec3D &posHAE, const hcDate &date)
{
	const Vec3D earthHAE_c 		= Spicer::getPos(date, "SUN", "EARTH", "ECLIPJ2000");
	const Vec3D posVec			= posHAE - earthHAE_c;
	Vec3D posGSE_ofDate_c	= Spicer::transformFrame(posVec, date, "ECLIPJ2000", "GSE");
	return posGSE_ofDate_c;
}

/*	just tilt around x-axis (which points towards the vernal equinox) and shift coordinate center
 *
 *
 *
 */
Vec3D HAE2GEI_c(const Vec3D &posHAE, const hcDate &date)
{
	string target	= "EARTH";
	const Vec3D earthHAE	= Spicer::getPosHAE_J2000(date, target);

	Vec3D retval;
	Matrix3x3 rotMat;
	rotMat.loadRotationX(eclipObliquity);
	retval = rotMat * (posHAE - earthHAE);
	return retval;
}

/*	just tilt around x-axis (which points towards the vernal equinox)  and shift coordinate center
 *
 *
 *
 */
Vec3D GEI2HAE_c(const Vec3D &posGEI, const hcDate &date)
{
	const Vec3D sunEQU_c	= sunGEI_c(date);

	Vec3D retval;
	Matrix3x3 rotMat;
	rotMat.loadRotationX(-eclipObliquity);
	retval 	= rotMat * (posGEI - sunEQU_c);

	return retval;
}


/*	see Fränz, Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 *
 */
Vec3D GEI2HGC_c(const Vec3D &posGEI, const hcDate &date)
{
	Vec3D retval 	= equ2HGC(date) * (posGEI - sunGEI_c(date));
	return retval;
}

/*	see Fränz, Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 *
 */
Vec3D HGC2GEI_c(const Vec3D &posHGC, const hcDate &date)
{
	// the inverse of GEI2HGC_c: turn back with the same rotation, then move to the Earth by the same Sun
	const Vec3D retval 	= equ2HGC(date).transpose() * posHGC;
	return retval + sunGEI_c(date);
}

Vec3D HAE2HGC_c2(const Vec3D &posHAE, const hcDate &date)
{
	Vec3D retval 	= HAE2GEI_c(posHAE, date);
	retval			= GEI2HGC_c(retval, date);
	return retval;
}


Vec3D HGC2HAE_c2(const Vec3D &posHGC, const hcDate &date)
{
	Vec3D retval 	= HGC2GEI_c(posHGC, date);
	retval			= GEI2HAE_c(retval, date);
	return retval;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HCI2HAE(const Vec3D &posHCI)
{
	const hcDate date = hcDate(300,0,0,0,0,0);	// not relevant for ECLIPJ2000 -> HCI
	return Spicer::transformFrame(posHCI, date, "HCI", "ECLIPJ2000");
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HAE2HCI(const Vec3D &posHAE)
{
	const hcDate date = hcDate(2200,0,0,0,0,0); 	// not relevant for ECLIPJ2000 -> HCI
	return Spicer::transformFrame(posHAE, date, "ECLIPJ2000", "HCI");
}

Vec3D HEEQ2HAE(const Vec3D &posHEEQ, const hcDate &date)
{
	Vec3D posHAE	= Spicer::transformFrame(posHEEQ, date, "HEEQ", "ECLIPJ2000");
	return posHAE;
}

Vec3D HAE2HEEQ(const Vec3D &posHAE, const hcDate &date)
{
	Vec3D posHEEQ	= Spicer::transformFrame(posHAE, date, "ECLIPJ2000", "HEEQ");
	return posHEEQ;
}

Vec3D Vec3D::convVecHAE2GSE(const hcDate &date) const
{
	Vec<6, hcFloat> stateVec, retvec;
	stateVec(0) = 0.0;
	stateVec(1) = 0.0;
	stateVec(2) = 0.0;
	stateVec(3) = this->content[0];
	stateVec(4) = this->content[1];
	stateVec(5) = this->content[2];
	retvec		= Spicer::transformFrame(stateVec, date, "ECLIPJ2000", "GSE");
	Vec3D retval;
	retval(0)	= retvec[3];
	retval(1)	= retvec[4];
	retval(2)	= retvec[5];
	return retval;
}

Vec3D Vec3D::convVecGSE2HAE(const hcDate &date) const
{
	Vec<6, hcFloat> stateVec, retvec;
	stateVec(0) = 0.0;
	stateVec(1) = 0.0;
	stateVec(2) = 0.0;
	stateVec(3) = this->content[0];
	stateVec(4) = this->content[1];
	stateVec(5) = this->content[2];
	retvec		= Spicer::transformFrame(stateVec, date, "GSE", "ECLIPJ2000");
	Vec3D retval;
	retval(0)	= retvec[3];
	retval(1)	= retvec[4];
	retval(2)	= retvec[5];
	return retval;
}
#endif

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *	used for transform from HAE_J2000 -> HAE_D
 *
 *
 *
 */
Vec3D HAE2HAED(const Vec3D &posHAE, const hcDate &date)
{
	Matrix3x3 rotMat;

	const hcJulianDate julian = date.getJulianDate();
	const double t 	= static_cast<double>((julian.day - 2451545 + julian.frac)/36525);		// centuries since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)

	const double pi	= (47.0029*t - 0.03302*t*t + 0.00006*t*t*t)				/ 3600*deg2rad;
	const double D	= (174*3600+52*60+34.982 - 869.8089*t + 0.03536*t*t)	/ 3600*deg2rad;
	const double p	= (5029.0966*t + 1.11113*t*t - 0.000006*t*t*t)			/ 3600*deg2rad;

	rotMat.loadEulerTransform(D,pi,-p-D);

	return rotMat * posHAE;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *	used for transform from HAE_J2000 -> HAE_D
 *
 *
 *
 */
Vec3D HAED2HAE(const Vec3D &posHAED, const hcDate &date)
{
	Matrix3x3 rotMat;

	const hcJulianDate julian = date.getJulianDate();
	const double t 	= static_cast<double>((julian.day - 2451545 + julian.frac)/36525);		// centuries since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)

	const double pi	= (47.0029*t - 0.03302*t*t + 0.00006*t*t*t)				/ 3600*deg2rad;
	const double D	= (174*3600+52*60+34.982 - 869.8089*t + 0.03536*t*t)	/ 3600*deg2rad;
	const double p	= (5029.0966*t + 1.11113*t*t - 0.000006*t*t*t)			/ 3600*deg2rad;

	rotMat.loadEulerTransform(D,pi,-p-D);

	return rotMat.transpose() * posHAED;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 * 	take the revised version from 2017, there is an error in the 2002 version !!
 *
 *
 */
Vec3D HAE2HGC_c(const Vec3D &posHAE_c, const hcDate &date)
{
	Matrix3x3 rotMat;

	const hcJulianDate julian = date.getJulianDate();
	const double d0 		= static_cast<double>(julian.day - 2451545 + julian.frac);		// days since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)
	const double T0 		= d0/36525.0;					// Julian centuries since epoch
	const double inc		= solarEquatorInclination;
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;	// longitude of ascending node
	const double w0		= (d0 + 2451545.0 - carringtonEpochJD) / carringtonSiderealPeriodDays * 2 * PI;	// prime meridian angle
																	// noon on January 1, 1854 		= Julian Day 2398220.0
																	// noon on December 31, 1899 	= Julian Day 2415020.0 (Doublin JD)
	rotMat.loadEulerTransform(omega, inc, w0);

	return rotMat * posHAE_c;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 * 	take the revised version from 2017, there is an error in the 2002 version !!
 *
 *
 */
Vec3D HGC2HAE_c(const Vec3D &posHGC_c, const hcDate &date)
{
	Matrix3x3 rotMat;

	const hcJulianDate julian = date.getJulianDate();
	const double d0 		= static_cast<double>(julian.day - 2451545 + julian.frac);		// days since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)
	const double T0 		= d0/36525.0;					// Julian centuries since epoch
	const double inc		= solarEquatorInclination;
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;	// longitude of ascending node
	const double w0		= (d0 + 2451545.0 - carringtonEpochJD) / carringtonSiderealPeriodDays * 2 * PI;	// prime meridian angle
																	// noon on January 1, 1854 		= Julian Day 2398220.0
																	// noon on December 31, 1899 	= Julian Day 2415020.0 (Doublin JD)
	rotMat.loadEulerTransform(omega, inc, w0);

	return rotMat.transpose() * posHGC_c;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HCD2HAED(const Vec3D &posHCD, const hcDate &date)
{
	const hcJulianDate julian = date.getJulianDate();
	const double d0 		= static_cast<double>(julian.day - 2451545 + julian.frac);		// days since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)
	const double T0 		= d0/36525.0;					// Julian centuries since epoch
	const double inc		= solarEquatorInclination;
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;	// longitude of ascending node
	Matrix3x3 rotMat;
	rotMat.loadEulerTransform(omega, inc, 0.0);

	return rotMat.transpose() * posHCD;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HAED2HCD(const Vec3D &posHAED, const hcDate &date)
{
	const hcJulianDate julian = date.getJulianDate();
	const double d0 		= static_cast<double>(julian.day - 2451545 + julian.frac);		// days since epoch noon January 1, 2000 = Julian Day 2451545.0 (J2000.0)
	const double T0 		= d0/36525.0;					// Julian centuries since epoch
	const double inc		= solarEquatorInclination;
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;	// longitude of ascending node
	Matrix3x3 rotMat;
	rotMat.loadEulerTransform(omega, inc, 0.0);

	return rotMat * posHAED;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HGRTN2HAE(const Vec3D &posHGRTN, const Vec3D &posSC_HAE, const hcDate &date)
{
	const Vec3D posSC_HCD_s	= HAED2HCD(HAE2HAED(posSC_HAE, date), date).convCoordCart2Spher();
	const hcFloat longitude	= posSC_HCD_s[2];
	const hcFloat latitude	= PI/2.0 - posSC_HCD_s[1];

	Matrix3x3 rotMat;
	rotMat.loadEulerTransform(longitude-PI/2.0, latitude, PI/2.0);

	const Vec3D posHCD		= rotMat.transpose() * posHGRTN;
	const Vec3D posHAED		= HCD2HAED(posHCD, date);
	Vec3D posHAE		= HAED2HAE(posHAED, date);
	return posHAE;
}

/*	see Fränz,Harper - Heliospheric coordinate systems transforms (2002)
 *
 *
 */
Vec3D HAE2HGRTN(const Vec3D &posHAE, const Vec3D &posSC_HAE, const hcDate &date)
{
	const Vec3D posSC_HCD_s	= HAED2HCD(HAE2HAED(posSC_HAE, date), date).convCoordCart2Spher();
	const hcFloat longitude	= posSC_HCD_s[2];
	const hcFloat latitude	= PI/2.0 - posSC_HCD_s[1];

	Matrix3x3 rotMat;
	rotMat.loadEulerTransform(longitude-PI/2.0, latitude, PI/2.0);

	const Vec3D posHAED		= HAE2HAED(posHAE, date);
	const Vec3D posHCD		= HAED2HCD(posHAED, date);
	Vec3D posHGRTN		= rotMat * posHCD;
	return posHGRTN;
}

/* see Hapgood 1991
 *
 */
Vec3D HEEQ2HAE2(const Vec3D &posHEEQ, const hcDate &date)
{
	hcDate d		= date;
	d.convert2(HC_UTC);
	const hcJulianDate mjd = d.getModifiedJulianDate();
	const double UT		= (d.hour + d.minute/60.0 + (d.second + d.millisec/1E3)/3600.0);
	const double T0 		= (static_cast<double>(mjd.day) - 51544.5) / 36525.0;
	const double gamma	= (280.460 + 36000.772 * T0 + 0.04107 * UT) * 2*PI/360.0;
	const double M		= (357.528 + 35999.050 * T0 + 0.04107 * UT) * 2*PI/360.0;
	const double lambda	= static_cast<double>((gamma*(360.0/2.0/PI) + (1.915-0.0048*T0)*sinl(M) + 0.02*sinl(2*M)) * 2*PI/360.0);
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;		// the solar equator's node
	const double ang		= solarEquatorInclination;
	const double lm		= (lambda-omega) - floor((lambda-omega)/(2*PI)) * 2*PI;
	double theta	= static_cast<double>(atanl(cosl(ang)*tanl(lm)));

	if(lm > PI/2.0 && lm < 3.0/2.0*PI) 	theta += PI;
	else if(lm >= 3.0/2.0*PI)			theta += 2*PI;

	theta += PI;
	if(theta > 2*PI) 					theta -= 2*PI;

	Matrix3x3 transform, rotZ1, rotZ2, rotX;
	rotZ1.loadRotationZ(omega);
	rotX.loadRotationX(ang);
	rotZ2.loadRotationZ(theta);
	transform 		= rotZ1 * rotX * rotZ2;
	Vec3D posHAE 	= transform * posHEEQ;

	return posHAE;
}

/* see Hapgood 1991
 *
 */
Vec3D HAE2HEEQ2(const Vec3D &posHAE, const hcDate &date)
{
	hcDate d		= date;
	d.convert2(HC_UTC);										// the clock and the day in the same standard, as in HEEQ2HAE2
	const hcJulianDate mjd = d.getModifiedJulianDate();
	const double UT		= (d.hour + d.minute/60.0 + (d.second + d.millisec/1E3)/3600.0);
	const double T0 		= (static_cast<double>(mjd.day) - 51544.5) / 36525.0;
	const double gamma	= (280.460 + 36000.772 * T0 + 0.04107 * UT) * 2*PI/360.0;
	const double M		= (357.528 + 35999.050 * T0 + 0.04107 * UT) * 2*PI/360.0;
	const double lambda	= static_cast<double>((gamma*(360.0/2.0/PI) + (1.915-0.0048*T0)*sinl(M) + 0.02*sinl(2*M)) * 2*PI/360.0);
	const double omega	= solarEquatorNodeJ2000 + solarEquatorNodeRate * T0;		// the solar equator's node
	const double ang		= solarEquatorInclination;
	const double lm		= (lambda-omega) - floor((lambda-omega)/(2*PI)) * 2*PI;
	double theta	= static_cast<double>(atanl(cosl(ang)*tanl(lm)));

	if(lm > PI/2.0 && lm < 3.0/2.0*PI) 	theta += PI;
	else if(lm >= 3.0/2.0*PI)			theta += 2*PI;

	theta += PI;
	if(theta > 2*PI) 					theta -= 2*PI;

	Matrix3x3 transform, rotZ1, rotZ2, rotX;
	rotZ1.loadRotationZ(omega);
	rotX.loadRotationX(ang);
	rotZ2.loadRotationZ(theta);
	transform 					= rotZ1 * rotX * rotZ2;
	Vec3D posHEEQ 				= transform.transpose() * posHAE;

	return posHEEQ;
}

/*	@param	pos_HAE_c	position in HAE cartesian at which this is to be transformed				( m   )
 * 	@param	swSpeed		speed of solar wind package													( m/s )
 * 	@param	lowerR		height at which solar wind is emitted (e.g., source surface or photosphere)	( m   )
 * 	@param	date		time of measurment
 *
 */
Vec3D Vec3D::convVecHAE2SW(const Vec3D &pos_HAE_c, hcFloat swSpeed, hcFloat lowerR, const hcDate &date) const
{
	const Vec3D pos_HAE_s			= pos_HAE_c.convCoordCart2Spher();
	const Vec3D pos_HGC_c			= HAE2HGC_c(pos_HAE_c, date);
	const Vec3D pos_HGC_s			= pos_HGC_c.convCoordCart2Spher();

	const hcFloat dr				= pos_HAE_s[0] - lowerR;
	const hcFloat omega   		= 2*PI/(24.47*24*60*60);
	const hcFloat parkerAng		= atan2(omega * dr, swSpeed);

	const hcFloat theta			= pos_HGC_s[1];
	const hcFloat phi				= pos_HGC_s[2];

	// the local spherical unit vectors, from long double trigonometry
	const auto rounded = [](long double x) { return static_cast<hcFloat>(x); };
	const Vec3D er(rounded( sinl(theta)*cosl(phi)), rounded(sinl(theta)*sinl(phi)), rounded( cosl(theta)));
	const Vec3D et(rounded( cosl(theta)*cosl(phi)), rounded(cosl(theta)*sinl(phi)), rounded(-sinl(theta)));
	const Vec3D ep(rounded(-sinl(phi)),             rounded(cosl(phi)),             0.0);

	Matrix3x3 rotmat;
	rotmat.rotateAroundAxis(-et, PI/2.0-parkerAng);

	const Vec3D roter		= rotmat * er;
	const Vec3D rotet		= rotmat * et;
	const Vec3D rotep		= rotmat * ep;

	const Vec3D ex_HGC	= -rotep;
	const Vec3D ey_HGC	= roter;
	const Vec3D ez_HGC	= -rotet;

	const Vec3D ex_HAE	= HGC2HAE_c(ex_HGC, date);
	const Vec3D ey_HAE	= HGC2HAE_c(ey_HGC, date);
	const Vec3D ez_HAE	= HGC2HAE_c(ez_HGC, date);

	const Vec3D e1		= Vec3D(1.0, 0.0, 0.0);
	const Vec3D e2		= Vec3D(0.0, 1.0, 0.0);
	const Vec3D e3		= Vec3D(0.0, 0.0, 1.0);

	Vec3D retval	= convCoordCart2Cart(e1, e2, e3, ex_HAE, ey_HAE, ez_HAE);

	return retval;
}
