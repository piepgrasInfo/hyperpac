#include "src/solarRotation.h"

#include <cmath>
#include <string>

#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcMath.h"

#ifdef GUI
#include "engine/math/hcCoordTransform.h"
#endif

using namespace std;

hcFloat solarDiffRotSpeed(hcFloat theta)
{
	const hcFloat dts	= secondsPerDay;		// the Snodgrass coefficients below are degrees per day
	const hcFloat A		= 14.713/dts;
	const hcFloat B		= -2.396/dts;
	const hcFloat C		= -1.787/dts;
	const hcFloat lat	= PI / 2 - theta;
	return (A + B * pow(sin(lat), 2) + C * pow(sin(lat), 4)) * deg2rad;
}

#ifdef GUI
Vec3D parkerBackmapHAE_s(const Vec3D &posHAE_s, const hcDate &date, hcFloat radiusSphere, hcFloat solarWindSpeed, bool constRotSpeed)
{
	return parkerBackmapHAE_c(posHAE_s.convCoordSpher2Cart(), date, radiusSphere, solarWindSpeed, constRotSpeed).convCoordCart2Spher();
}

Vec3D parkerBackmapHAE_c(const Vec3D &posHAE_c, const hcDate &date, hcFloat radiusSphere, hcFloat solarWindSpeed, bool constRotSpeed)
{
	const Vec3D posHGC_s		= HAE2HGC_c(posHAE_c, date).convCoordCart2Spher();
	const Vec3D posHGC_BM_c	= parkerBackmapHGC_s(posHGC_s, date, radiusSphere, solarWindSpeed, constRotSpeed).convCoordSpher2Cart();
	const Vec3D posHAE_BM_c	= HGC2HAE_c(posHGC_BM_c, date);
	return posHAE_BM_c;
}
#endif

Vec3D parkerBackmapHGC_s(const Vec3D &posHGC_s, const hcDate &date, hcFloat radiusSphere, hcFloat solarWindSpeed, bool constRotSpeed)
{
	(void)date;												// kept so the three overloads share one signature

	if(solarWindSpeed < 1)
	{
		PRINTERR("solar wind speed (" + to_string(solarWindSpeed) + ") is too low for a valid computation");
		return Vec3D(0.0, 0.0, 0.0);
	}

	if(!posHGC_s.isValid())
	{
		PRINTERR("invalid heliocentric position: " + to_string(posHGC_s[0]) + "/"
		         + to_string(posHGC_s[1]) + "/" + to_string(posHGC_s[2]));
		return Vec3D(0.0, 0.0, 0.0);
	}

	const hcFloat omega			= constRotSpeed ? 2*PI/(solarEquatorialRotPeriodDays*secondsPerDay) : solarDiffRotSpeed(posHGC_s[1]);
	const hcFloat dr			= (posHGC_s[0] - radiusSphere);
	const hcFloat dPhi			= omega * dr / solarWindSpeed;
	const Vec3D posHGC_bm_s		= Vec3D(radiusSphere, posHGC_s[1], cyclicPhi(posHGC_s[2]+dPhi));

	return posHGC_bm_s;
}

double parkerBackmapping(const Vec3D &heliographicPos, double radiusSphere, double solarWindSpeed)
{
    double dr           = (heliographicPos[0] - radiusSphere);
    double dt           = dr / solarWindSpeed;
    double omega        = solarDiffRotSpeed(heliographicPos[1]);
    double dphi         = omega * dt;
    return dphi;
}
