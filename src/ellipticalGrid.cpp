#include "src/ellipticalGrid.h"
#include "src/magMapping.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcMatrix.h"

#include <cmath>
#include <iomanip>
#include <iostream>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          EllipticalGrid
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void EllipticalGrid::release()
{
	SphericalGrid::release();
	std::vector<hcFloat>().swap(a);
	prolate	= false;
}

bool EllipticalGrid::init(bool sinLatSpacing, hcFloat maxSinLatitude, hcFloat minSinLatitude, hcFloat innerR,
						  hcFloat outerR, uint shells, hcFloat ell)
{
	if(ell <= 0.0)
	{
		release();
		PRINTERR("the ellipticity parameter must be above 0, not " + to_string(ell));
		return false;
	}

	if(!SphericalGrid::init(sinLatSpacing, maxSinLatitude, minSinLatitude, innerR, outerR, shells, ell))
		return false;												// the members hold the dimensions from here on

	a.assign(numR, 0.0);
	hcFloat ru			= upperR;
	hcFloat rl			= lowerR;
#ifdef RSCALE
	ru					/= r_sol;
	rl					/= r_sol;
#endif
	if(ell < 1.0)
	{
		prolate = true;
		ell 	= 1.0/ell;
	}
	else prolate = false;

	const hcFloat as			= (ell-1.0)/(ru*ru-rl*rl);
	const hcFloat alpha		= (1.0-as*rl*rl) / 2.0;

	for(uint i=0;i<numR;++i)
	{
		const hcFloat r 	= pos[getIndex(i, 0, 0)][0];
		hcFloat ra	= r;
#ifdef RSCALE
		ra			/= r_sol;
#endif
		const hcFloat ad	= 2*alpha + as*ra*ra;
		this->a[i]	= ad;
	}

	for(uint i=0;i<numR;++i)
		for(uint j=0;j<numTheta;++j)
			for(uint k=0;k<numPhi;++k)
			{
				const uint ind 		= getIndex(i, j, k);
				const Vec3D posE		= pos[ind];
				const Vec3D posC		= convCoordEll2Cart(posE, *this);
				Vec3D erU, etU, epU, erL, etL, epL;
				getGradientVectors(posC, erU, etU, epU, prolate);
				getTangentVectors( posC, erL, etL, epL, prolate);

				g[ind].loadZeroes();
				p[ind].loadZeroes();
				p_r[ind].loadZeroes();
				p_t[ind].loadZeroes();
				p_p[ind].loadZeroes();

				g[ind](0,0)	= erL * erL;
				g[ind](0,1)	= erL * etL;
				g[ind](0,2)	= erL * epL;

				g[ind](1,0)	= g[ind](0,1);
				g[ind](1,1)	= etL * etL;
				g[ind](1,2)	= etL * epL;

				g[ind](2,0)	= g[ind](0,2);
				g[ind](2,1)	= g[ind](1,2);
				g[ind](2,2)	= epL * epL;

				h[ind](0,0)	= erU * erU;
				h[ind](0,1)	= erU * etU;
				h[ind](0,2)	= erU * epU;

				h[ind](1,0)	= h[ind](0,1);
				h[ind](1,1)	= etU * etU;
				h[ind](1,2)	= etU * epU;

				h[ind](2,0)	= h[ind](0,2);
				h[ind](2,1)	= h[ind](1,2);
				h[ind](2,2)	= epU * epU;

				static_cast<Matrix<3,3,hcFloat> &>(p[ind]) = h[ind] * sqrt(g[ind].det());
			}

	compDerivR(p, p_r);
	compDerivT(p, p_t);
	compDerivP(p, p_p);

	// make sure we don't have an invalid grid
	hcFloat rpos 	= 0.0;
	const hcFloat s		= (ell-1.0)/(numR-1);

	for(uint i=0; i<numR; ++i)
	{
		const hcFloat di	= i*s + 1.0;
		const Vec3D posE 	= getPos(getIndex(i, 0, 0),true);
		Vec3D posS 	= posE;
		posS.convertEllipticalCoordsToCartesian(di, prolate);
		posS = posS.convCoordCart2Spher();

		if(posS[0] < rpos)
		{
			PRINTERR("the ellipticity parameter " + to_string(ell) + " makes an invalid grid: its shells do not grow");
			release();
			return false;
		}
		rpos = posS[0];
	}

	computeScalingFactors();

	return true;
}

bool EllipticalGrid::isElliptical() const
{
	return true;
}

Vec3D EllipticalGrid::getPos(uint index, bool ellipticCoords) const
{
	if (index < numGridPoints)
	{
		if(ellipticCoords)
			return pos[index];
		else
		{
			uint i, j, k;
			getIndicesFromIndex(index, i, j, k);
			Vec3D sPos = pos[index];
			sPos.convertEllipticalCoordsToCartesian(a[i], prolate);
			sPos = sPos.convCoordCart2Spher();
			return sPos;
		}
	}
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds (" + to_string(numGridPoints) + ")");
		return Vec3D(0.0, 0.0, 0.0);
	}
}

Vec3D EllipticalGrid::getB(uint index, bool computationalCoords) const
{
	if (index < numGridPoints)
	{
		if(computationalCoords)
			return B[index];
		else
		{
			Vec3D sB 	= B[index];
			sB 			= convVecEll2Spher(sB, pos[index], *this);
			return sB;
		}
	}
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds (" + to_string(numGridPoints) + ")");
		return Vec3D(0.0, 0.0, 0.0);
	}
}

void EllipticalGrid::setB(uint index, const Vec3D &value, bool ellipticCoords)
{
	if (index < numGridPoints)
	{
		if(ellipticCoords)
			this->B[index] = value;
		else
		{
			const Vec3D cPos 	= convCoordEll2Cart(pos[index], *this);
			Vec3D sB 	= value.convVecSpher2Cart(cPos);
			sB 			= convVecCart2Ell(sB, cPos, *this);
			this->B[index] = sB;
		}
	}
	else
		PRINTERR("index " + to_string(index) + " out of bounds (" + to_string(numGridPoints) + ")");
}

Vec3D EllipticalGrid::getSphericalPos(uint index) const
{
	Vec3D sPos  = convCoordEll2Cart(pos[index], *this);
	sPos		= sPos.convCoordCart2Spher();
	return sPos;
}

const hcFloat* EllipticalGrid::getEllAArray() const
{
	return a.data();
}

hcFloat EllipticalGrid::getEllA(uint index) const
{
	if (index < numR)
		return this->a[index];
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds (" + to_string(numR) + ")");
		return 0.0;
	}
}

void EllipticalGrid::dump() const
{
	cout << "Dumping EllipticalGrid:--------------------------------\n";
	cout << setfill(' ') << left;
	cout << setw(20) << "numR:" 			<< numR 			<< "\n";
	cout << setw(20) << "numTheta:" 		<< numTheta 		<< "\n";
	cout << setw(20) << "numPhi:" 			<< numPhi 			<< "\n";
	cout << setw(20) << "numGridPoints:" 	<< numGridPoints 	<< "\n";
	cout << setw(20) << "prolate:" 			<< prolate 			<< "\n";
	cout << setw(20) << "a:" 				<< this->getEllA(this->numR - 1) << "\n";
	cout << setw(20) << "sinLatGrid:" 		<< sinLatGrid 		<< "\n";
	cout << setw(20) << "maxSinLat:" 		<< maxSinLat 		<< "\n";
	cout << setw(20) << "lowerR:" 			<< lowerR/r_sol 	<< "r_sol\n";
	cout << setw(20) << "upperR:" 			<< upperR/r_sol 	<< "r_sol\n";
	cout << setw(20) << "geomFactor:" 		<< geometricFactor 	<< "r_sol\n";
}

hcFloat EllipticalGrid::getEllParamsFromPos(const Vec3D &position, bool posElliptical) const
{
	uint i;

	if(position[0] < lowerR) return getEllA(0);

	if(posElliptical) 	// position in elliptical coordinates
	{
		if(position[0] > upperR) return getEllA(numR-1);

		i = 0;
		while(++i < numR && position[0] > this->pos[getIndex(i, 0, 0)][0]);
	}
	else				// position in spherical coordinates
	{
		const Vec3D pos_cart 	= position.convCoordSpher2Cart();
		i				= 1;
		bool condition	= false;
		do
		{
			const hcFloat ai 		= getEllA(i);
			Vec3D posCopy	= pos_cart;
			posCopy.convertCartesianCoordsToElliptical(ai, prolate);
			condition		= posCopy[0] <= this->pos[getIndex(i, 0, 0)][0];
		}
		while(!condition && ++i < numR);
	}

	if(i==numR) return getEllA(numR-1);

	const hcFloat a0		= getEllA(i-1);
	const hcFloat a1		= getEllA(i);

	hcFloat r_low	= this->pos[getIndex(i-1, 0, 0)][0];
	hcFloat r_high 	= this->pos[getIndex(i  , 0, 0)][0];

	if(!posElliptical)
	{
		const Vec3D pos_c	= position.convCoordSpher2Cart();
		const hcFloat x 	= pos_c[0];
		const hcFloat y 	= pos_c[1];
		const hcFloat z 	= pos_c[2];
		const hcFloat s0	= prolate ? sqrt(r_low *r_low  / ((x*x) + (y*y) + (z*z)/(a0*a0))) : sqrt(r_low *r_low  / ((x*x)/(a0*a0) + (y*y)/(a0*a0) + (z*z)));
		const hcFloat s1	= prolate ? sqrt(r_high*r_high / ((x*x) + (y*y) + (z*z)/(a1*a1))) : sqrt(r_high*r_high / ((x*x)/(a1*a1) + (y*y)/(a1*a1) + (z*z)));
		Vec3D pos0	= pos_c * s0;
		Vec3D pos1 	= pos_c * s1;
		pos0		= pos0.convCoordCart2Spher();
		pos1		= pos1.convCoordCart2Spher();
		r_low		= pos0[0];
		r_high		= pos1[0];
	}

	const hcFloat drm 	= (position[0] - r_low) / (r_high - r_low);
	return a0 + (a1 - a0) * drm;
}

bool EllipticalGrid::getGradientVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep, bool isProlate) const
{
	const Vec3D posE		= convCoordCart2Ell(cartPos, *this);
	hcFloat rd		= posE[0];
	const hcFloat thetad	= posE[1];
	const hcFloat phid	= posE[2];

	hcFloat rud		= upperR;
	hcFloat rld		= lowerR;
#ifdef RSCALE
	rd 				/= r_sol;
	rud				/= r_sol;
	rld				/= r_sol;
#endif

	const hcFloat std		= sin(thetad);
	const hcFloat spd		= sin(phid);
	const hcFloat ctd		= cos(thetad);
	const hcFloat cpd		= cos(phid);

	const hcFloat as		= (this->a[numR-1]-1.0)/(rud*rud-rld*rld);
	const hcFloat alpha	= (1.0-as*rld*rld) / 2.0;
	const hcFloat ad		= 2*alpha + as*rd*rd;
	const hcFloat dad_drd = 2*as*rd;

	const hcFloat drd_dx	= isProlate ? 1.0/(ad + ctd*ctd*dad_drd*rd)	* (ad * std * cpd) 	: 1.0/(ad + std*std*dad_drd*rd)	* ( std * cpd);
	const hcFloat drd_dy	= isProlate ? 1.0/(ad + ctd*ctd*dad_drd*rd)	* (ad * std * spd)	: 1.0/(ad + std*std*dad_drd*rd)	* ( std * spd);
	const hcFloat drd_dz	= isProlate ? 1.0/(ad + ctd*ctd*dad_drd*rd)	*  ctd				: 1.0/(ad + std*std*dad_drd*rd)	* ( ctd * ad );

	const hcFloat dtd_dx	= isProlate ? 1.0/(rd * (ad+rd*ctd*ctd*dad_drd)) 	* ( ctd * cpd * (ad+rd*dad_drd)) : 1.0/(rd*(ad + std*std*dad_drd*rd)) * ( ctd * cpd);
	const hcFloat dtd_dy	= isProlate ? 1.0/(rd * (ad+rd*ctd*ctd*dad_drd)) 	* ( ctd * spd * (ad+rd*dad_drd)) : 1.0/(rd*(ad + std*std*dad_drd*rd)) * ( ctd * spd);
	const hcFloat dtd_dz	= isProlate ? 1.0/(rd * (ad+rd*ctd*ctd*dad_drd)) 	* (-std)						 : 1.0/(rd*(ad + std*std*dad_drd*rd)) * (-std * (ad+rd*dad_drd));

	const hcFloat dpd_dx	= isProlate ? 1.0/(rd*std) * (-spd)			: 1.0/(ad*rd*std) * (-spd);
	const hcFloat dpd_dy	= isProlate ? 1.0/(rd*std) * (cpd)			: 1.0/(ad*rd*std) * ( cpd);
	const hcFloat dpd_dz	= 0.0;

	er				= 													 Vec3D(drd_dx, drd_dy, drd_dz);
	et				= rd<num_eps || std<num_eps	? Vec3D(1.0, 0.0, 0.0) : Vec3D(dtd_dx, dtd_dy, dtd_dz);
	ep				= rd<num_eps || std<num_eps ? Vec3D(0.0, 1.0, 0.0) : Vec3D(dpd_dx, dpd_dy, dpd_dz);

	return true;
}

bool EllipticalGrid::getTangentVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep, bool isProlate) const
{
	const Vec3D posE		= convCoordCart2Ell(cartPos, *this);

	hcFloat rd		= posE[0];
	const hcFloat thetad	= posE[1];
	const hcFloat phid	= posE[2];

	hcFloat rud		= upperR;
	hcFloat rld		= lowerR;
#ifdef RSCALE
	rd 				/= r_sol;
	rud				/= r_sol;
	rld				/= r_sol;
#endif

	const hcFloat std		= sin(thetad);
	const hcFloat spd		= sin(phid);
	const hcFloat ctd		= cos(thetad);
	const hcFloat cpd		= cos(phid);

	const hcFloat as		= (this->a[numR-1]-1.0)/(rud*rud-rld*rld);
	const hcFloat alpha	= (1.0-as*rld*rld) / 2.0;
	const hcFloat ad		= 2*alpha + as*rd*rd;
	const hcFloat dad_drd = 2*as*rd;

	const hcFloat dx_drd	= isProlate ? std*cpd					: std*cpd * (ad + dad_drd*rd);
	const hcFloat dy_drd	= isProlate ? std*spd 				: std*spd * (ad + dad_drd*rd);
	const hcFloat dz_drd	= isProlate ? ctd * (ad+rd*dad_drd)	: ctd;

	const hcFloat dx_dtd	= isProlate ? rd * ctd*cpd			: rd *  ad*ctd*cpd;
	const hcFloat dy_dtd	= isProlate ? rd * ctd*spd			: rd *  ad*ctd*spd;
	const hcFloat dz_dtd	= isProlate ? rd * ad*(-std)			: rd * (-std);

	const hcFloat dx_dpd	= isProlate ? rd * std * (-spd)		: ad*rd*std * (-spd);
	const hcFloat dy_dpd	= isProlate ? rd * std * (cpd)		: ad*rd*std *   cpd;
	const hcFloat dz_dpd	= 0.0;

	er				= Vec3D(dx_drd, dy_drd, dz_drd);
	et				= Vec3D(dx_dtd, dy_dtd, dz_dtd);
	ep				= Vec3D(dx_dpd, dy_dpd, dz_dpd);

	return true;
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


Vec3D convCoordCart2Ell(const Vec3D &cartPos, const EllipticalGrid &grid)
{
	Vec3D retval 		= cartPos;
	const hcFloat a		= grid.getEllParamsFromPos(cartPos.convCoordCart2Spher(), false);

	if(grid.prolate)
	{
		retval(2)	/= a;
	}
	else
	{
		retval(0) 	/= a;
		retval(1) 	/= a;
	}
	return retval.convCoordCart2Spher();
}

Vec3D convCoordEll2Cart(const Vec3D &ellPos, const EllipticalGrid &grid)
{
	const hcFloat a		= grid.getEllParamsFromPos(ellPos, true);
	Vec3D retval		= ellPos.convCoordSpher2Cart();
	if(grid.prolate)
	{
		retval(2)	*= a;
	}
	else
	{
		retval(0)	*= a;
		retval(1)	*= a;
	}
	return retval;
}

Vec3D convCoordSpher2Ell(const Vec3D &spherPos, const EllipticalGrid &grid)
{
	return convCoordCart2Ell(spherPos.convCoordSpher2Cart(), grid);
}

Vec3D convCoordEll2Spher(const Vec3D &ellPos, const EllipticalGrid &grid)
{
	return convCoordEll2Cart(ellPos, grid).convCoordCart2Spher();
}

Vec3D convVecCart2Ell(const Vec3D &vec, const Vec3D &cartPos, const EllipticalGrid &grid)
{
	// the gradient basis inverted by solving the 3x3 system, not in closed form; solveSLE()'s status is not checked
	// (refactor/BUGS.md)

	Vec3D er, et, ep;
	grid.getGradientVectors(cartPos, er, et, ep, grid.prolate);

	Matrix<3,4,double> M;
	M(0,0) = er[0];	M(0,1) = et[0];	M(0,2) = ep[0]; M(0,3) = vec[0];
	M(1,0) = er[1];	M(1,1) = et[1];	M(1,2) = ep[1]; M(1,3) = vec[1];
	M(2,0) = er[2];	M(2,1) = et[2];	M(2,2) = ep[2]; M(2,3) = vec[2];

	Vec3D retval;
	M.solveSLE(retval);

	return retval;
}

Vec3D convVecEll2Cart(const Vec3D &vec, const Vec3D &cartPos, const EllipticalGrid &grid)
{
	Vec3D er, et, ep;
	grid.getGradientVectors(cartPos, er, et, ep, grid.prolate);

	return er * vec[0] + et * vec[1] + ep * vec[2];
}

Vec3D convVecSpher2Ell(const Vec3D &vec, const Vec3D &posSpher, const EllipticalGrid &grid)
{
	const Vec3D posC = posSpher.convCoordSpher2Cart();
	return convVecCart2Ell(vec.convVecSpher2Cart(posC), posC, grid);
}

Vec3D convVecEll2Spher(const Vec3D &vec, const Vec3D &posEll, const EllipticalGrid &grid)
{
	const Vec3D posC	= convCoordEll2Cart(posEll, grid);
	return convVecEll2Cart(vec, posC, grid).convVecCart2Spher(posC);
}


// in place: a second call would convert coordinates that are already spherical
void EllipticalGrid::convertMagMapping(MagMapping &map) const
{
	for(uint j=0; j<map.numTheta; ++j)
		for(uint k=0; k<map.numPhi; ++k)
		{
			Magline &magl 	= map(j,k);
			map.setCoords(j, k, convCoordEll2Spher(map.getCoords(j, k), *this));

			for(uint i=0; i<magl.numSamples; ++i)
			{
				const Vec3D posE		= magl.posdata[i];
				const Vec3D magE		= magl.magdata[i];

				const Vec3D posC		= convCoordEll2Cart(posE, *this);
				const Vec3D magC 		= convVecEll2Cart(magE, posC, *this);

				const Vec3D posS		= posC.convCoordCart2Spher();
				const Vec3D magS		= magC.convVecCart2Spher(posC);


				magl.posdata[i]	= posS;
				magl.magdata[i]	= magS;
			}
		}
}

