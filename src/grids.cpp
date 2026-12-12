#include "src/grids.h"
#include "src/ellipticalGrid.h"
#include "src/pfss.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <type_traits>

using namespace std;

SphericalGrid::~SphericalGrid()
{
#ifdef CUDA
	clear_GPU();												// the storage frees itself
#endif
}

void SphericalGrid::release()
{
	std::vector<Vec3D>().swap(vectorStorage);					// the memory itself, not only the elements
	std::vector<hcFloat>().swap(scalarStorage);
	std::vector<Matrix3x3>().swap(matrixStorage);

	sizeofFloat		= 0;
    numR            = 0;
    numTheta        = 0;
    numPhi          = 0;
    numGridPoints   = 0;
    sinLatGrid      = false;
    maxSinLat       = 0.0;
    minSinLat       = 0.0;
    lowerR          = 0.0;
    upperR          = 0.0;
    geometricFactor = 1.0;
    harmSolution	= nullptr;
    bindViews(nullptr, nullptr, nullptr);
#ifdef CUDA
    clear_GPU();
#endif
}

namespace {

// the views of each block, in the block's order: the host's storage and the device's copy are laid out alike
constexpr Vec3D *SphericalGrid::*vectorViews[] = {&SphericalGrid::pos, &SphericalGrid::B};

constexpr hcFloat *SphericalGrid::*scalarViews[] = {
	&SphericalGrid::psi, &SphericalGrid::relError, &SphericalGrid::temp,
	&SphericalGrid::s_ijk, &SphericalGrid::s_imjk, &SphericalGrid::s_ipjk,
	&SphericalGrid::s_ijmk, &SphericalGrid::s_ijpk, &SphericalGrid::s_ijkm, &SphericalGrid::s_ijkp,
	&SphericalGrid::s_imjmk, &SphericalGrid::s_imjpk, &SphericalGrid::s_ipjmk, &SphericalGrid::s_ipjpk,
	&SphericalGrid::s_imjkm, &SphericalGrid::s_imjkp, &SphericalGrid::s_ipjkm, &SphericalGrid::s_ipjkp,
	&SphericalGrid::s_ijmkm, &SphericalGrid::s_ijmkp, &SphericalGrid::s_ijpkm, &SphericalGrid::s_ijpkp};

constexpr Matrix3x3 *SphericalGrid::*matrixViews[] = {
	&SphericalGrid::g, &SphericalGrid::h, &SphericalGrid::p, &SphericalGrid::p_r, &SphericalGrid::p_t, &SphericalGrid::p_p};

}	// namespace

void SphericalGrid::bindViews(Vec3D *vectors, hcFloat *scalars, Matrix3x3 *matrices)
{
	const bool empty	= numGridPoints == 0;
	const size_t n		= numGridPoints;
	size_t k			= 0;

	k = 0;	for(const auto view : vectorViews)	this->*view = empty ? nullptr : vectors  + n * k++;
	k = 0;	for(const auto view : scalarViews)	this->*view = empty ? nullptr : scalars  + n * k++;
	k = 0;	for(const auto view : matrixViews)	this->*view = empty ? nullptr : matrices + n * k++;
}

bool SphericalGrid::init(bool sinLatSpacing, hcFloat maxSinLatitude, hcFloat minSinLatitude, hcFloat innerR,
						 hcFloat outerR, uint shells, hcFloat /*ellipticity*/)
{
	release();

	if(shells < 3)												// the radial differences take three shells
	{
		PRINTERR("a grid takes three shells or more, not " + to_string(shells));
		return false;
	}

	uint numT = 0, numP = 0;
	hcFloat factor = 1.0;
	getOptimalGridParameters(shells, innerR, outerR, factor, numT, numP);
	initMembers(shells, numT, numP, sinLatSpacing, maxSinLatitude, minSinLatitude, innerR, outerR);
	geometricFactor = factor;

	const hcFloat dr 			= (1-geometricFactor) / (1-pow(geometricFactor, numR-1)) * (upperR - lowerR);
	const hcFloat dSinTheta		= (maxSinLat-minSinLat) / (numTheta-1);

	// the latitudes are spaced evenly in sin(latitude), whatever sinLatGrid says; interpolation is linear in theta
	// and phi (not in sin(theta))
	for(uint i=0;i<numR;++i)
	{
		const hcFloat r 	= i==0 ? lowerR : lowerR + dr * (1-pow(geometricFactor, i)) / (1-geometricFactor);
		hcFloat ra	= r;
#ifdef RSCALE
		ra			/= r_sol;
#endif
		for(uint j=0;j<numTheta;++j)
		{
			const hcFloat theta = PI/2.0 - asin(maxSinLat - j * dSinTheta);

			for(uint k=0;k<numPhi;++k)
			{
#ifdef PHINOTCENTERED
				const hcFloat phi	= (k + 1.0/2.0) * 2 * PI / numPhi;
#else
				const hcFloat phi	= k * 2 * PI / numPhi;
#endif
				const uint ind		= getIndex(i, j, k);			// the storage starts zeroed: values, fields, metric

				pos[ind]		= Vec3D(r, theta, phi);

				g[ind](0,0) = 1;
				g[ind](1,1)	= ra*ra;
				g[ind](2,2) = ra*ra*sin(theta)*sin(theta);

				h[ind](0,0) = 1;
				h[ind](1,1)	= 1/(ra*ra);
				h[ind](2,2) = 1/(ra*ra*sin(theta)*sin(theta));

				static_cast<Matrix<3,3,hcFloat> &>(p[ind])	= h[ind] * sqrt(g[ind].det());
			}
		}
	}

	compDerivR(p, p_r);
	compDerivT(p, p_t);
	compDerivP(p, p_p);

	computeScalingFactors();

	return true;
}

void SphericalGrid::initMembers(uint shells, uint latitudes, uint longitudes, bool sinLatSpacing,
								hcFloat maxSinLatitude, hcFloat minSinLatitude, hcFloat innerR, hcFloat outerR)
{
	if(shells == 0 || latitudes == 0 || longitudes == 0)
	{
		PRINTERR("a grid has points in each dimension, not " + to_string(shells) + "/" + to_string(latitudes) + "/"
				 + to_string(longitudes));
		return;
	}

	sizeofFloat		= sizeof(hcFloat);
	numR			= shells;
	numTheta		= latitudes;
	numPhi			= longitudes;
	numGridPoints	= shells * latitudes * longitudes;
	sinLatGrid		= sinLatSpacing;
	maxSinLat		= maxSinLatitude;
	minSinLat		= minSinLatitude;
	lowerR			= innerR;
	upperR			= outerR;

	const size_t n	= numGridPoints;
	vectorStorage.assign(std::size(vectorViews) * n, Vec3D(0.0, 0.0, 0.0));
	scalarStorage.assign(std::size(scalarViews) * n, 0.0);
	matrixStorage.assign(std::size(matrixViews) * n, Matrix3x3());
	bindViews(vectorStorage.data(), scalarStorage.data(), matrixStorage.data());
}

void SphericalGrid::computeScalingFactors()
{
	const uint numT	= numTheta;
	const uint numP	= numPhi;

	for(uint i=1; i<numR-1; ++i)		// we dont need scaling factors for spherical boundaries
		for(uint j=0; j<numT; ++j)
			for(uint k=0; k<numP; ++k)
			{
				const uint km			= k==0		? numP-1: k-1;
				const uint kp			= k==numP-1	? 0		: k+1;

				const uint ind		= getIndex(i,j,k);

				const uint ind_imjk	= 				  	  getIndex(i-1,	j,	 k );
				const uint ind_ipjk   = 				  	  getIndex(i+1,	j,	 k );

				const uint ind_ijmk	= j==0		? 0		: getIndex(i,	j-1, k );
				const uint ind_ijpk	= j==numT-1	? 0		: getIndex(i,	j+1, k );

				const uint ind_ijkm  	= 				  	  getIndex(i,	j,	 km);
				const uint ind_ijkp  	= 				  	  getIndex(i,	j,	 kp);

				const Vec3D pos_ijk	= pos[ind];

				const Vec3D pos_imjk	= pos[ind_imjk];
				const Vec3D pos_ipjk	= pos[ind_ipjk];

				const Vec3D pos_ijmk	= pos[ind_ijmk];
				const Vec3D pos_ijpk	= pos[ind_ijpk];

				const Vec3D pos_ijkm	= pos[ind_ijkm];
				const Vec3D pos_ijkp	= pos[ind_ijkp];

				hcFloat dr_p    = pos_ipjk[0] - pos_ijk[0] ;
				hcFloat dr_m    = pos_ijk[0]  - pos_imjk[0];

			#ifdef RSCALE
				dr_p    /=  r_sol;
				dr_m    /=  r_sol;
			#endif

				const hcFloat dt_p	= j==numT-1	? PI - pos_ijk[1] 	  				: pos_ijpk[1]  	- pos_ijk[1];
				const hcFloat dt_m	= j==0		? pos_ijk[1]		  				: pos_ijk[1] 	- pos_ijmk[1];

				const hcFloat dp_p	= k==numP-1 ? pos_ijkp[2]  + 2*PI - pos_ijk[2] 	: pos_ijkp[2]  	- pos_ijk[2];
				const hcFloat dp_m	= k==0		? 2*PI - pos_ijkm[2]  + pos_ijk[2] 	: pos_ijk[2]    - pos_ijkm[2];

				const hcFloat dr_p2	= dr_p*dr_p;
				const hcFloat dr_m2	= dr_m*dr_m;
				const hcFloat dt_p2	= dt_p*dt_p;
				const hcFloat dt_m2	= dt_m*dt_m;
				const hcFloat dp_p2	= dp_p*dp_p;
				const hcFloat dp_m2	= dp_m*dp_m;

				const hcFloat Cr		= 1 / (dr_p*dr_m2 + dr_p2*dr_m);
				const hcFloat Ct		= 1 / (dt_p*dt_m2 + dt_p2*dt_m);
				const hcFloat Cp		= 1 / (dp_p*dp_m2 + dp_p2*dp_m);

				const hcFloat t_r			= Cr*(p_r[ind](0,0) + p_t[ind](1,0) + p_p[ind](2,0));
				const hcFloat t_t			= Ct*(p_r[ind](0,1) + p_t[ind](1,1) + p_p[ind](2,1));
				const hcFloat t_p			= Cp*(p_r[ind](0,2) + p_t[ind](1,2) + p_p[ind](2,2));
				const hcFloat t_rt		= 2*p[ind](0,1)*Cr*Ct;
				const hcFloat t_rp		= 2*p[ind](0,2)*Cr*Cp;
				const hcFloat t_tp		= 2*p[ind](1,2)*Ct*Cp;

				s_imjk[ind]		= -t_r*dr_p2 + t_rt*dr_p2*(dt_m2-dt_p2) + t_rp*dr_p2*(dp_m2-dp_p2) + 2*p[ind](0,0)*Cr*dr_p;
				s_ipjk[ind]		=  t_r*dr_m2 - t_rt*dr_m2*(dt_m2-dt_p2) - t_rp*dr_m2*(dp_m2-dp_p2) + 2*p[ind](0,0)*Cr*dr_m;

				s_ijmk[ind]		= -t_t*dt_p2 + t_rt*(dr_m2-dr_p2)*dt_p2 + t_tp*dt_p2*(dp_m2-dp_p2) + 2*p[ind](1,1)*Ct*dt_p;
				s_ijpk[ind]		=  t_t*dt_m2 - t_rt*(dr_m2-dr_p2)*dt_m2 - t_tp*dt_m2*(dp_m2-dp_p2) + 2*p[ind](1,1)*Ct*dt_m;

				s_ijkm[ind]		= -t_p*dp_p2 + t_rp*(dr_m2-dr_p2)*dp_p2 + t_tp*(dt_m2-dt_p2)*dp_p2 + 2*p[ind](2,2)*Cp*dp_p;
				s_ijkp[ind]		=  t_p*dp_m2 - t_rp*(dr_m2-dr_p2)*dp_m2 - t_tp*(dt_m2-dt_p2)*dp_m2 + 2*p[ind](2,2)*Cp*dp_m;

				s_imjmk[ind]		=  t_rt*dr_p2*dt_p2;
				s_imjpk[ind]		= -t_rt*dr_p2*dt_m2;
				s_ipjmk[ind]		= -t_rt*dr_m2*dt_p2;
				s_ipjpk[ind]		=  t_rt*dr_m2*dt_m2;

				s_imjkm[ind]		=  t_rp*dr_p2*dp_p2;
				s_imjkp[ind]		= -t_rp*dr_p2*dp_m2;
				s_ipjkm[ind]		= -t_rp*dr_m2*dp_p2;
				s_ipjkp[ind]		=  t_rp*dr_m2*dp_m2;

				s_ijmkm[ind]		=  t_tp*dt_p2*dp_p2;
				s_ijmkp[ind]		= -t_tp*dt_p2*dp_m2;
				s_ijpkm[ind]		= -t_tp*dt_m2*dp_p2;
				s_ijpkp[ind]		=  t_tp*dt_m2*dp_m2;

				s_ijk[ind]		= -t_r *(dr_m2-dr_p2) - t_t*(dt_m2-dt_p2) - t_p*(dp_m2-dp_p2)
									+  t_rt*(dr_m2-dr_p2)*(dt_m2-dt_p2)
									+  t_rp*(dr_m2-dr_p2)*(dp_m2-dp_p2)
									+  t_tp*(dt_m2-dt_p2)*(dp_m2-dp_p2)
									- 2*p[ind](0,0)*Cr*(dr_p+dr_m) - 2*p[ind](1,1)*Ct*(dt_p+dt_m) - 2*p[ind](2,2)*Cp*(dp_p+dp_m);
			}
}


void SphericalGrid::clearValues()
{
    if(pos == nullptr)
    	return;

    for(uint i=0; i<numGridPoints; i++)
    {
        psi[i]      = 0.0;
        temp[i]     = 0.0;
        relError[i] = 0.0;
    }
}

void SphericalGrid::compDerivR(const Matrix3x3 *arr, Matrix3x3 *deriv)
{
	const Matrix3x3 zeros;

	for(uint i=0; i<numR; ++i)
		for(uint j=0; j<numTheta; ++j)
			for(uint k=0; k<numPhi; ++k)
			{
				const uint ind 		= getIndex(i,j,k);
				const uint ind_p 		= i>=numR-1		? 0					: getIndex(i+1,j,k);
				const uint ind_pp 	= i>=numR-2		? 0 				: getIndex(i+2,j,k);
				const uint ind_m 		= i<=0			? 0 				: getIndex(i-1,j,k);
				const uint ind_mm 	= i<=1			? 0					: getIndex(i-2,j,k);

				const Matrix3x3 f		= arr[ind];
				const Matrix3x3 fp	= i < numR-1	? arr[ind_p]		: zeros;
				const Matrix3x3 fpp	= i < numR-2	? arr[ind_pp]		: zeros;
				const Matrix3x3 fm	= i > 0			? arr[ind_m]		: zeros;
				const Matrix3x3 fmm	= i > 1 		? arr[ind_mm]		: zeros;

				const hcFloat x		= pos[ind][0];
				const hcFloat xp		= i < numR-1	? pos[ind_p][0]		: 0.0;
				const hcFloat xpp		= i < numR-2	? pos[ind_pp][0]	: 0.0;
				const hcFloat xm		= i > 0			? pos[ind_m][0]		: 0.0;
				const hcFloat xmm		= i > 1			? pos[ind_mm][0]	: 0.0;

				hcFloat dxp		= xp  - x;
				hcFloat dxm		= x   - xm;
				hcFloat dxpp 	= xpp - x;
				hcFloat dxmm	= x   - xmm;
#ifdef RSCALE
				dxp		/= r_sol;
				dxm		/= r_sol;
				dxpp 	/= r_sol;
				dxmm	/= r_sol;
#endif

				const hcFloat dxp2	= dxp*dxp;
				const hcFloat dxpp2	= dxpp*dxpp;
				const hcFloat dxm2	= dxm*dxm;
				const hcFloat dxmm2	= dxmm*dxmm;

				deriv[ind].loadZeroes();

				if(i==0)			static_cast<Matrix<3,3,hcFloat> &>(deriv[ind]) =  1/(dxp*dxpp2 - dxp2*dxpp) * (f*(-dxpp2+dxp2) + fp*dxpp2 - fpp*dxp2);
				else if(i==numR-1)	static_cast<Matrix<3,3,hcFloat> &>(deriv[ind]) = -1/(dxm*dxmm2 - dxm2*dxmm) * (f*(-dxmm2+dxm2) + fm*dxmm2 - fmm*dxm2);
				else				static_cast<Matrix<3,3,hcFloat> &>(deriv[ind]) =  1/(dxp*dxm2  + dxp2*dxm ) * (fm*(-dxp2) - f*(dxm2-dxp2) + fp*dxm2);
			}
}

void SphericalGrid::compDerivT(const Matrix3x3 *arr, Matrix3x3 *deriv)
{
	for(uint i=0; i<numR; ++i)
		for(uint j=0; j<numTheta; ++j)
		{
			Matrix3x3 poleN;
			Matrix3x3 poleS;

			if(j==0)
			{
				for(uint k2=0; k2<numPhi;++k2)
				{
					const uint indexN = getIndex(i, 0, k2);
					poleN		+= arr[indexN];
				}
				poleN /= numPhi;
			}
			else if(j==numTheta-1)
			{
				for(uint k2=0; k2<numPhi;++k2)
				{
					const uint indexS = getIndex(i, numTheta-1, k2);
					poleS		+= arr[indexS];
				}
				poleS /= numPhi;
			}

			for(uint k=0; k<numPhi; ++k)
			{
				const uint ind 		= getIndex(i,j,k);
				const uint ind_p 		= j==numTheta-1	? 0	: getIndex(i,j+1,k);
				const uint ind_m 		= j==0			? 0 : getIndex(i,j-1,k);

				const Matrix3x3 f		= arr[ind];
				const Matrix3x3 fp	= j < numTheta-1	? arr[ind_p]	: poleS;
				const Matrix3x3 fm	= j > 0				? arr[ind_m]	: poleN;

				const hcFloat x		= pos[ind][1];
				const hcFloat xp		= j < numTheta-1	? pos[ind_p][1]	: PI;
				const hcFloat xm		= j > 0				? pos[ind_m][1]	: 0.0;

				const hcFloat dxp		= xp  - x;
				const hcFloat dxm		= x   - xm;

				const hcFloat dxm2	= dxm*dxm;
				const hcFloat dxp2	= dxp*dxp;

				static_cast<Matrix<3,3,hcFloat> &>(deriv[ind]) =  1/(dxp*dxm2  + dxp2*dxm ) * (fm*(-dxp2) - f*(dxm2-dxp2) + fp*dxm2);
			}
		}
}

void SphericalGrid::compDerivP(const Matrix3x3 *arr, Matrix3x3 *deriv)
{
	for(uint i=0; i<numR; ++i)
		for(uint j=0; j<numTheta; ++j)
			for(uint k=0; k<numPhi; ++k)
			{
				const uint ind 		= getIndex(i,j,k);
				const uint ind_p 		= getIndex(i,j,(k==numPhi-1 ? 0 		: k+1));
				const uint ind_m 		= getIndex(i,j,(k==0		? numPhi-1	: k-1));

				const Matrix3x3 f		= arr[ind];
				const Matrix3x3 fp	= arr[ind_p];
				const Matrix3x3 fm	= arr[ind_m];

				const hcFloat x		= pos[ind][2];
				const hcFloat xp		= pos[ind_p][2];
				const hcFloat xm		= pos[ind_m][2];

				const hcFloat dxp		= k==numPhi-1 	? 2*PI - x + xp : xp -x;
				const hcFloat dxm		= k==0			? x + 2*PI - xm : x  - xm;

				const hcFloat a		= 1 / (dxp*dxm*dxm + dxp*dxp*dxm);

				static_cast<Matrix<3,3,hcFloat> &>(deriv[ind]) =
					fm * a * (-dxp*dxp) - f * a * (dxm*dxm - dxp*dxp) + fp * a * dxm*dxm;
			}
}

Vec3D SphericalGrid::getBFromPsi(uint i, uint j, uint k) const
{
	const uint ind_ijk 	= getIndex(i,j,k);
	const uint ind_imjk 	= i > 0				? getIndex(i-1,j,k)	: 0;
	const uint ind_immjk 	= i > 1				? getIndex(i-2,j,k)	: 0;
	const uint ind_ipjk 	= i < numR-1		? getIndex(i+1,j,k)	: 0;
	const uint ind_ippjk 	= i < numR-2		? getIndex(i+2,j,k)	: 0;

	const uint ind_ijmk 	= j > 0				? getIndex(i,j-1,k)	: 0;
	const uint ind_ijpk 	= j < numTheta-1	? getIndex(i,j+1,k)	: 0;

	const uint ind_ijkm	= getIndex(i,j,(k==0		? numPhi-1	: k-1));
	const uint ind_ijkp 	= getIndex(i,j,(k==numPhi-1 ? 0 		: k+1));

	const hcFloat f		= psi[ind_ijk];
	const hcFloat fr_m	= i > 0				? psi[ind_imjk]		: 0.0;
	const hcFloat fr_mm	= i > 1 			? psi[ind_immjk]	: 0.0;
	const hcFloat fr_p	= i < numR-1		? psi[ind_ipjk]		: 0.0;
	const hcFloat fr_pp	= i < numR-2		? psi[ind_ippjk]	: 0.0;

	hcFloat poleN	= 0.0;
	hcFloat poleS	= 0.0;
	for(uint k2=0; k2<numPhi;++k2)
	{
		poleN		+= psi[getIndex(i, 0,          k2)];
		poleS		+= psi[getIndex(i, numTheta-1, k2)];
	}
	poleN /= numPhi;
	poleS /= numPhi;

	const hcFloat ft_m	= j > 0				? psi[ind_ijmk]		: poleN;
	const hcFloat ft_p	= j < numTheta-1	? psi[ind_ijpk]		: poleS;

	const hcFloat fp_p	= psi[ind_ijkp];
	const hcFloat fp_m	= psi[ind_ijkm];

	const Vec3D position	= pos[ind_ijk];
	hcFloat r		= position[0];
	const hcFloat t		= position[1];
	const hcFloat ph	= position[2];

	hcFloat rm		= i > 0			? pos[ind_imjk][0]	: 0.0;
	hcFloat rmm		= i > 1			? pos[ind_immjk][0]	: 0.0;
	hcFloat rp		= i < numR-1	? pos[ind_ipjk][0]	: 0.0;
	hcFloat rpp		= i < numR-2	? pos[ind_ippjk][0]	: 0.0;

	const hcFloat tm		= j > 0			? pos[ind_ijmk][1]	: 0.0;
	const hcFloat tp		= j < numTheta-1? pos[ind_ijpk][1]	: PI;

	const hcFloat pm		= pos[ind_ijkm][2];
	const hcFloat pp		= pos[ind_ijkp][2];

#ifdef RSCALE
	r				/= r_sol;
	rm 				/= r_sol;
	rmm 			/= r_sol;
	rp 				/= r_sol;
	rpp 			/= r_sol;
#endif

	const hcFloat drm		= r    - rm;
	const hcFloat drmm	= r    - rmm;
	const hcFloat drp		= rp   - r;
	const hcFloat drpp	= rpp  - r;
	const hcFloat drp2	= drp  * drp;
	const hcFloat drm2	= drm  * drm;
	const hcFloat drpp2	= drpp * drpp;
	const hcFloat drmm2	= drmm * drmm;

	const hcFloat dtm		= t    - tm;
	const hcFloat dtp		= tp   - t;
	const hcFloat dtm2	= dtm  * dtm;
	const hcFloat dtp2	= dtp  * dtp;

	const hcFloat dpm		= k==0			? ph + 2*PI - pm : ph  - pm;
	const hcFloat dpp		= k==numPhi-1 	? 2*PI - ph + pp : pp - ph;
	const hcFloat dpm2	= dpm*dpm;
	const hcFloat dpp2	= dpp*dpp;

	const hcFloat del_r = (i==0 		?  	1.0/(drp*drpp2 - drp2*drpp) * (f*(-drpp2+drp2) + fr_p*drpp2    - fr_pp*drp2) :
					(i==numR-1 	?  -1.0/(drm*drmm2 - drm2*drmm) * (f*(-drmm2+drm2) + fr_m*drmm2    - fr_mm*drm2) :
									1.0/(drp*drm2  + drp2*drm ) * (fr_m*(-drp2)    - f*(drm2-drp2) + fr_p*drm2)));
	const hcFloat del_t =  				1.0/(dtp*dtm2  + dtp2*dtm ) * (ft_m*(-dtp2)    - f*(dtm2-dtp2) + ft_p*dtm2);
	const hcFloat del_p =  				1.0/(dpp*dpm2  + dpp2*dpm ) * (fp_m*(-dpp2)    - f*(dpm2-dpp2) + fp_p*dpm2);

	Vec3D retval;
#ifdef SPHERICUNITVEC
	if(!isElliptical())
		retval			= Vec3D(-del_r, -1/r * del_t, -1/(r*sin(t)) * del_p);
	else
#endif
		retval			= Vec3D(-del_r, -del_t, -del_p);

	return retval;
}

bool SphericalGrid::isElliptical() const
{
	return false;
}

Vec3D SphericalGrid::getPos(uint index, bool /*computationalCoords*/) const
{
	if (index < numGridPoints)
		return pos[index];
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds + " + to_string(numGridPoints) + "\n");
		return Vec3D(0.0, 0.0, 0.0);
	}
}

Vec3D* SphericalGrid::getBArray() const
{
	return B;
}

Vec3D SphericalGrid::getB(uint index, bool /*ellipticCoords*/) const
{
	if (index < numGridPoints) return B[index];
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds + " + to_string(numGridPoints) + "\n");
		return Vec3D(0.0, 0.0, 0.0);
	}
}

void SphericalGrid::setB(uint index, const Vec3D &value, bool /*ellipticCoords*/)
{
	if (index < numGridPoints)
		B[index] = value;
	else
		PRINTERR("index " + to_string(index) + " out of bounds + " + to_string(numGridPoints) + "\n");
}

hcFloat* SphericalGrid::getRelErrorArray() const
{
	return this->relError;
}

hcFloat SphericalGrid::getRelError(uint index) const
{
	if (index < numGridPoints)
		return relError[index];
	else
	{
		PRINTERR("index " + to_string(index) + " out of bounds + " + to_string(numGridPoints) + "\n");
		return 0.0;
	}
}

hcFloat* SphericalGrid::getTempArray() const
{
	return this->temp;
}

uint SphericalGrid::getIndexPhiPlus(uint ind) const
{
    uint i,j,k;
    getIndicesFromIndex(ind, i, j, k);
    k = (k + 1) % numPhi;
    return getIndex(i,j,k);
}

void SphericalGrid::printGridIndicesFromIndex(uint ind) const
{
    uint i,j,k;
    uint ind1;

    i		= ind%numR;
    ind1 	= (ind-i)/numR;

    j 		= ind1%numTheta;
    k 		= (ind1-j)/numTheta;

    printf("ind: %u, i: %u, j: %u, k: %u\n", ind, i,j,k);
}


bool SphericalGrid::exportEntireGrid(const std::string &filename) const
{
	static_assert(std::is_trivially_copyable_v<Vec3D>, "positions and fields are written as raw bytes");

    if(sizeofFloat != sizeof(hcFloat))							// refused before the file is touched
    {
    	PRINTERR("the grid was read in another precision than this build's: written again, it would claim an accuracy "
    			 "it does not have");
    	return false;
    }

    createFolderStructureTo(filename);

    std::ofstream solutionFile(filename, std::ios::out | std::ios::binary);
    solutionFile.write(reinterpret_cast<const char*>(&sizeofFloat), sizeof(uint));
    solutionFile.write(reinterpret_cast<const char*>(vectorStorage.data()),	// pos, then B: the file's order
    				   static_cast<std::streamsize>(vectorStorage.size() * sizeof(Vec3D)));
    solutionFile.close();

    if(!solutionFile)
    {
    	PRINTERR("'" + filename + "' could not be written");
    	return false;
    }

    return true;
}

namespace {

// the positions and fields of a file in another precision, converted
template<class T>
void readConverted(std::ifstream &file, std::vector<Vec3D> &into)
{
	static_assert(std::is_trivially_copyable_v<Vec<3, T>>, "read as raw bytes");
	std::vector<Vec<3, T>> values(into.size());
	file.read(reinterpret_cast<char*>(values.data()), static_cast<std::streamsize>(values.size() * sizeof(Vec<3, T>)));
	std::copy(values.begin(), values.end(), into.begin());
}

}	// namespace

bool SphericalGrid::importEntireGrid(const std::string &filename)
{
    if(!checkFileEx(filename, "SphericalGrid::importEntireGrid")) return false;

    std::ifstream solutionFile;
    solutionFile.open(filename, std::ios::in | std::ios::binary);

    uint precision = 0;											// the grid's own until the file is read
    solutionFile.read(reinterpret_cast<char*>(&precision), sizeof(uint));
    if(!solutionFile || (precision != 4 && precision != 8))
    {
    	PRINTERR("'" + filename + "': floats of " + to_string(precision) + " bytes are not supported");
    	return false;
    }

    // the file holds no dimensions: it must be this grid's size, the positions and fields in its precision
    const uintmax_t expected	= sizeof(uint) + 2 * static_cast<uintmax_t>(numGridPoints) * 3 * precision;
    const uintmax_t size		= std::filesystem::file_size(filename);
    if(size != expected)
    {
    	PRINTERR("'" + filename + "' holds " + to_string(size) + " bytes, a grid of " + to_string(numGridPoints)
    			 + " points " + to_string(expected));
    	return false;
    }

    if(precision == sizeof(hcFloat))							// pos, then B: the storage's order
    	solutionFile.read(reinterpret_cast<char*>(vectorStorage.data()),
    					  static_cast<std::streamsize>(vectorStorage.size() * sizeof(Vec3D)));
    else if(precision == sizeof(float))
    	readConverted<float>(solutionFile, vectorStorage);
    else
    	readConverted<double>(solutionFile, vectorStorage);
    solutionFile.close();

    if(!solutionFile)
    {
    	PRINTERR("'" + filename + "' could not be read");
    	return false;
    }

    sizeofFloat = precision;
    return true;
}

void SphericalGrid::diff(const SphericalGrid &other)
{
	if(this->numR != other.numR || this->numTheta != other.numTheta || this->numPhi != other.numPhi)
	{
		PRINTERR("the dimensions do not match: " + to_string(numR) + "/" + to_string(numTheta) + "/" + to_string(numPhi)
				 + " and " + to_string(other.numR) + "/" + to_string(other.numTheta) + "/" + to_string(other.numPhi));
		return;
	}

	for(uint i=0; i<numR; ++i)
		for(uint j=0; j<numTheta; ++j)
			for(uint k=0; k<numPhi; ++k)
			{
				const uint ind	= getIndex(i, j, k);
				psi[ind]	= fabs(psi[ind] - other.psi[ind]);
			}
}

hcFloat SphericalGrid::maxSpacingR(uint &index) const
{
	hcFloat maxDist	= 0.0;
	const bool ell		= isElliptical();

	for(uint r=0; r<numR; ++r)
		for(uint theta=0; theta<numTheta; ++theta)
			for(uint phi=0; phi<numPhi; ++phi)
			{
				const uint ind 	= getIndex(r, theta, phi);
				const uint ind_p	= r < numR-1 	? getIndex(r+1, theta, phi) : getIndex(r, theta, phi);
				const uint ind_m	= r > 0			? getIndex(r-1, theta, phi) : getIndex(r, theta, phi);

				const Vec3D pos_h	= getPos(ind, ell).convCoordSpher2Cart();
				const Vec3D pos_p = getPos(ind_p, ell).convCoordSpher2Cart();
				const Vec3D pos_m = getPos(ind_m, ell).convCoordSpher2Cart();

				const hcFloat dist_p	= pos_p.dist(pos_h);
				const hcFloat dist_m	= pos_m.dist(pos_h);

				if(dist_p > maxDist)
				{
					maxDist = dist_p;
					index	= ind;
				}

				if(dist_m > maxDist)
				{
					maxDist	= dist_m;
					index	= ind;
				}
			}

	return maxDist;
}

hcFloat SphericalGrid::maxSpacingTheta(uint &index) const
{
	hcFloat maxDist	= 0.0;
	const bool ell		= isElliptical();

	for(uint r=0; r<numR; ++r)
		for(uint theta=0; theta<numTheta; ++theta)
			for(uint phi=0; phi<numPhi; ++phi)
			{
				const uint ind 	= getIndex(r, theta, phi);
				const uint ind_p	= theta < numTheta - 1	? getIndex(r, theta+1, phi) : getIndex(r, theta, phi);
				const uint ind_m	= theta > 0				? getIndex(r, theta-1, phi) : getIndex(r, theta, phi);

				const Vec3D pos_h	= getPos(ind, ell).convCoordSpher2Cart();
				const Vec3D pos_p = getPos(ind_p, ell).convCoordSpher2Cart();
				const Vec3D pos_m = getPos(ind_m, ell).convCoordSpher2Cart();

				const hcFloat dist_p	= pos_p.dist(pos_h);
				const hcFloat dist_m	= pos_m.dist(pos_h);

				if(dist_p > maxDist)
				{
					maxDist = dist_p;
					index	= ind;
				}

				if(dist_m > maxDist)
				{
					maxDist	= dist_m;
					index	= ind;
				}
			}

	return maxDist;
}

hcFloat SphericalGrid::maxSpacingPhi(uint &index) const
{
	hcFloat maxDist	= 0.0;
	const bool ell		= isElliptical();

	for(uint r=0; r<numR; ++r)
		for(uint theta=0; theta<numTheta; ++theta)
			for(uint phi=0; phi<numPhi; ++phi)
			{
				const uint ind 	= getIndex(r, theta, phi);
				const uint ind_p	= phi < numPhi - 1	? getIndex(r, theta, phi+1) : getIndex(r, theta, 0);
				const uint ind_m	= phi > 0			? getIndex(r, theta, phi-1) : getIndex(r, theta, numPhi-1);

				const Vec3D pos_h	= getPos(ind, ell).convCoordSpher2Cart();
				const Vec3D pos_p = getPos(ind_p, ell).convCoordSpher2Cart();
				const Vec3D pos_m = getPos(ind_m, ell).convCoordSpher2Cart();

				const hcFloat dist_p	= pos_p.dist(pos_h);
				const hcFloat dist_m	= pos_m.dist(pos_h);

				if(dist_p > maxDist)
				{
					maxDist = dist_p;
					index	= ind;
				}

				if(dist_m > maxDist)
				{
					maxDist	= dist_m;
					index	= ind;
				}
			}

	return maxDist;
}

bool SphericalGrid::evaluateCSSS(const std::string &filename)
{
	CSSS_magfield csss(filename.c_str());

	for(uint i=0; i<numR; ++i)
		for(uint j=0; j<numTheta; ++j)
			for(uint k=0; k<numPhi; ++k)
			{
				const uint ind = getIndex(i, j, k);
				csss.eval(pos[ind], B[ind]);
			}

	return true;
}

void SphericalGrid::dump() const
{
	cout << "Dumping SphericalGrid:\n";
	cout << "floating point prec.: " << (sizeofFloat==4?"single\n":(sizeofFloat==8?"double\n":"unknown\n"));
    cout << "numR:                 " << numR 			<< "\n";
    cout << "numTheta:             " << numTheta		<< "\n";
    cout << "numPhi:               " << numPhi			<< "\n";
    cout << "numGridPoints:        " << numGridPoints 	<< "\n";
    cout << "sinLatGrid:           " << sinLatGrid		<< "\n";
    cout << "maxSinLat:            " << maxSinLat		<< "\n";
    cout << "minSinLat:            " << minSinLat		<< "\n";
    cout << "lowerR:               " << lowerR			<< "\n";
    cout << "upperR:               " << upperR			<< "\n";
    cout << "geometricFactor:      " << geometricFactor	<< "\n";
#ifdef CUDA
    printf("OnDevice: %u\n", onDevice);
#endif
}

void SphericalGrid::dumpCoords(uint fixed, bool /*ellipticCoords*/) const
{
	printf("----- Dumping coords of Spherical Grid in spherical coords and converted to cartesian\n");
	printf("ind\ti\tj\tk\tr\ttheta\tphi\tx\ty\tz\n");
	for(uint i = (fixed != 4 ? 0 : numR - 1); i < (fixed != 1 ? numR : 1); ++i)
	{
		for(uint j = 0; j < (fixed != 2 ? numTheta : 1); ++j)
		{
			for(uint k = 0; k < (fixed != 3 ? numPhi : 1); ++k)
			{
				const uint ind 	= k * numR * numTheta + j * numR + i;
				const Vec3D Pos 	= getPos(ind, false);
				const Vec3D cPos 	= Pos.convCoordSpher2Cart();
				printf("%u\t%u\t%u\t%u\t%E\t%E\t%E\t%E\t%E\t%E\n", ind, i, j, k, Pos[0], Pos[1], Pos[2], cPos[0], cPos[1], cPos[2]);
			}
		}
	}
}


static void getOptimalGridParameters_hi(uint numR, hcFloat lowerR, hcFloat upperR, hcFloat &geometricFactor, uint &numT, uint &numP)
{
	hcFloat q		= 1.0000;
	const hcFloat delta	= 0.000001;
	bool eval		= false;

	do																	// this is the condition for the same ratio dr/dtheta at photosphere
	{																	// and source surface
		q 			+= delta;
		const hcFloat lhs	= (q-1.0)/(pow(q, numR-1)-pow(q, numR-2));
		const hcFloat rhs	= lowerR/upperR;
		eval		= lhs > rhs;
	}
	while(eval);

	geometricFactor = q;
	numT			= static_cast<uint>(PI*lowerR/(upperR-lowerR)*(1-pow(q, numR-1))/(1-q)+1);	// the same spacing in theta and r at the photosphere, roughly
	numP 			= 2*numT;
}

static void getOptimalGridParameters_lo(uint numR, hcFloat lowerR, hcFloat upperR, hcFloat &geometricFactor, uint &numT, uint &numP)
{
	hcFloat q		= 1.0000;
	const hcFloat delta	= 0.000001;
	bool eval		= false;

	do																	// this is the condition for the same ratio dr/dtheta at photosphere
	{																	// and source surface
		q 			+= delta;
		const hcFloat lhs	= (q-1.0)/(pow(q, numR-1)-pow(q, numR-2));
		const hcFloat rhs	= lowerR/upperR;
		eval		= lhs > rhs;
	}
	while(eval);

	geometricFactor = q;
	numT	 		= static_cast<uint>(2.5*numR);
	numP			= 5*numR;
}

void SphericalGrid::getOptimalGridParameters(uint shells, hcFloat innerR, hcFloat outerR, hcFloat &factor,
		uint &numT, uint &numP, bool high)
{
	if(high)	getOptimalGridParameters_hi(shells, innerR, outerR, factor, numT, numP);
	else		getOptimalGridParameters_lo(shells, innerR, outerR, factor, numT, numP);
}

unsigned char SphericalGrid::getNearestNeighbors(Vec3D &position, std::array<uint, 8> &indices) const
{
	const hcFloat eps = 1E-4;

    while(position[2] < 0.0) 		position(2) += 2 * PI;
    while(position(2) >= 2 * PI)	position(2) -= 2 * PI;

    if(position[1] < 0.0)
    {
        if(fabs(position[1]) > PI)	return (1 << 7);

        position(1) = -position[1];
        position(2)-= PI;

        if(position[2] < 0.0)		position(2) += 2 * PI;
    }

    if(position[1] > PI)
    {
        if(position[1] >= 2 * PI)	return (1 << 7);

        position(1) = PI - (position[1] - PI);
        position(2) -= PI;

        if(position[2] < 0)			position(2) += 2 * PI;
    }

    indices.fill(0);

    uint i = 0;
    uint j = 0;
    uint k = 0;

    // the first shell, latitude and longitude beyond the position, compared in its coordinates, the computational
    // ones: an elliptical grid's own (a spherical grid's getPos() ignores the flag)
    const bool computational = true;
	while(i < numR		&& getPos(getIndex(i, 0, 0), computational)[0] <= position[0])	++i;
	while(j < numTheta	&& getPos(getIndex(0, j, 0), computational)[1] <= position[1])	++j;
	while(k < numPhi	&& getPos(getIndex(0, 0, k), computational)[2] <= position[2])	++k;

    if(k==numPhi)
        k = 0;

    if(i==numR && (        position[0] <= getPos(getIndex(numR-1, 0, 0), computational)[0]
                   || fabs(position[0] -  getPos(getIndex(numR-1, 0, 0), computational)[0])/position[0] < eps))
    	i -= 1;															// on the top shell, within eps: in

    const unsigned char retval = static_cast<unsigned char>(  (i==0			? 1 << 0 : 0)
    														| (i==numR		? 1 << 1 : 0)
    														| (j==0			? 1 << 2 : 0)
    														| (j==numTheta	? 1 << 3 : 0));

    if(i>0 && i<numR)
	{
		const uint kk 		= k==0 ? numPhi-1 : k-1;
		const uint phi_mm 	= kk;
		const uint phi_mp 	= j==0 || j==numTheta ? (kk + 1) 			  % numPhi	: k;
		const uint phi_pm 	= j==0 || j==numTheta ? (kk + numPhi / 2)     % numPhi	: kk;
		const uint phi_pp 	= j==0 || j==numTheta ? (kk + numPhi / 2 + 1) % numPhi	: k;
		const uint theta_m 	= j==0 ? 0 	: (j==numTheta ? numTheta-1 : j-1);
		const uint theta_p	= j==0 ? 0 	: (j==numTheta ? numTheta-1 : j  );

		indices[0] = getIndex(i-1, theta_m, phi_mm);
		indices[1] = getIndex(i  , theta_m, phi_mm);
		indices[2] = getIndex(i-1, theta_p, phi_pm);
		indices[3] = getIndex(i  , theta_p, phi_pm);
		indices[4] = getIndex(i-1, theta_m, phi_mp);
		indices[5] = getIndex(i  , theta_m, phi_mp);
		indices[6] = getIndex(i-1, theta_p, phi_pp);
		indices[7] = getIndex(i  , theta_p, phi_pp);

		//if(debug)
		if(false)
		{
			const Vec3D n0 = getPos(indices[0], computational);
			const Vec3D n1 = getPos(indices[1], computational);
			const Vec3D n2 = getPos(indices[2], computational);
			const Vec3D n3 = getPos(indices[3], computational);
			const Vec3D n4 = getPos(indices[4], computational);
			const Vec3D n5 = getPos(indices[5], computational);
			const Vec3D n6 = getPos(indices[6], computational);
			const Vec3D n7 = getPos(indices[7], computational);

			const Vec3D m0 = getB(indices[0], computational);
			const Vec3D m1 = getB(indices[1], computational);
			const Vec3D m2 = getB(indices[2], computational);
			const Vec3D m3 = getB(indices[3], computational);
			const Vec3D m4 = getB(indices[4], computational);
			const Vec3D m5 = getB(indices[5], computational);
			const Vec3D m6 = getB(indices[6], computational);
			const Vec3D m7 = getB(indices[7], computational);

			uint i0,j0,k0,i1,j1,k1,i2,j2,k2,i3,j3,k3,i4,j4,k4,i5,j5,k5,i6,j6,k6,i7,j7,k7;
			getIndicesFromIndex(indices[0], i0, j0, k0);
			getIndicesFromIndex(indices[1], i1, j1, k1);
			getIndicesFromIndex(indices[2], i2, j2, k2);
			getIndicesFromIndex(indices[3], i3, j3, k3);
			getIndicesFromIndex(indices[4], i4, j4, k4);
			getIndicesFromIndex(indices[5], i5, j5, k5);
			getIndicesFromIndex(indices[6], i6, j6, k6);
			getIndicesFromIndex(indices[7], i7, j7, k7);

			printf("getNN: position: %E/%E/%E\n", position[0], position[1], position[2]);
			printf("getNN: 0: %u/%u/%u %E/%E/%E %E/%E/%E\n", i0, j0, k0, n0[0], n0[1], n0[2], m0[0], m0[1], m0[2]);
			printf("getNN: 1: %u/%u/%u %E/%E/%E %E/%E/%E\n", i1, j1, k1, n1[0], n1[1], n1[2], m1[0], m1[1], m1[2]);
			printf("getNN: 2: %u/%u/%u %E/%E/%E %E/%E/%E\n", i2, j2, k2, n2[0], n2[1], n2[2], m2[0], m2[1], m2[2]);
			printf("getNN: 3: %u/%u/%u %E/%E/%E %E/%E/%E\n", i3, j3, k3, n3[0], n3[1], n3[2], m3[0], m3[1], m3[2]);
			printf("getNN: 4: %u/%u/%u %E/%E/%E %E/%E/%E\n", i4, j4, k4, n4[0], n4[1], n4[2], m4[0], m4[1], m4[2]);
			printf("getNN: 5: %u/%u/%u %E/%E/%E %E/%E/%E\n", i5, j5, k5, n5[0], n5[1], n5[2], m5[0], m5[1], m5[2]);
			printf("getNN: 6: %u/%u/%u %E/%E/%E %E/%E/%E\n", i6, j6, k6, n6[0], n6[1], n6[2], m6[0], m6[1], m6[2]);
			printf("getNN: 7: %u/%u/%u %E/%E/%E %E/%E/%E\n", i7, j7, k7, n7[0], n7[1], n7[2], m7[0], m7[1], m7[2]);

			fflush(stdout);
		}
	}

    return retval;
}

bool SphericalGrid::getInterpolatedB(Vec3D &B_out, Vec3D &position, unsigned char &error, bool debug) const
{
	if(debug)
	{
		std::stringstream sstream;
		sstream << __FILE__ << ":" << __LINE__ << " pos: " << position[0] << "/" << position[1] << "/" << position[2] << "\n";
		std::cout << sstream.str();
	}

    std::array<uint, 8> ind{};
    unsigned char retval;

    if(!position.isValid() || fabs(position[1]) > 20 || fabs(position[2]) > 20)
    {
        PRINTERR("you supplied an invalid position (" + std::to_string(position[0]) + "/" + std::to_string(position[1]) + "/" + std::to_string(position[2]) + ")\n");
        return false;
    }

    retval 	= getNearestNeighbors(position, ind);
    error 	= retval;

    if(error & (1<<7))
	{
		PRINTERR("no neighbours found (" + to_string(error) + ") at " + to_string(position[0]) + "/" + to_string(position[1])
				 + "/" + to_string(position[2]) + ": should not happen");
		return false;
	}

    if(error & ((1<<1) + (1<<0)))  	// position above/below upper/lower boundary
    {
    	if(debug) std::cout << "getInterpolated: pos above/below grid, return false\n";
		return false;
    }

    const bool elliptical		= isElliptical();
    const EllipticalGrid *egrid	= elliptical ? static_cast<const EllipticalGrid *>(this) : nullptr;	// read only when elliptical

    const uint ind_000 	= ind[0];
	const uint ind_100 	= ind[1];
	const uint ind_010 	= ind[2];
	const uint ind_110 	= ind[3];
	const uint ind_001 	= ind[4];
	const uint ind_101 	= ind[5];
	const uint ind_011 	= ind[6];
	const uint ind_111 	= ind[7];

	Vec3D pos_000	= getPos(ind_000, elliptical);
	Vec3D pos_100	= getPos(ind_100, elliptical);
	const Vec3D pos_010	= getPos(ind_010, elliptical);
	const Vec3D pos_110	= getPos(ind_110, elliptical);
	Vec3D pos_001	= getPos(ind_001, elliptical);
	Vec3D pos_101	= getPos(ind_101, elliptical);
	const Vec3D pos_011	= getPos(ind_011, elliptical);
	const Vec3D pos_111	= getPos(ind_111, elliptical);

	Vec3D B_000		= getB(ind_000, elliptical);
	Vec3D B_100		= getB(ind_100, elliptical);
	Vec3D B_010		= getB(ind_010, elliptical);
	Vec3D B_110		= getB(ind_110, elliptical);
	Vec3D B_001		= getB(ind_001, elliptical);
	Vec3D B_101		= getB(ind_101, elliptical);
	Vec3D B_011		= getB(ind_011, elliptical);
	Vec3D B_111		= getB(ind_111, elliptical);

    if(error)
    {
    	if(debug)
    	{
    		std::stringstream sstream;
    		sstream << __FILE__ << ":" << __LINE__ << " Error " << error << "encountered\n";
    		std::cout << sstream.str();
    	}
        if(error & ((1<<2) + (1<<3)))   // position lies outside of theta boundaries, this can be remedied by utilizing
        {                               // polar boundaries

			const hcFloat dr    	=  pos_100[0]	- pos_000[0];
			const hcFloat drm 	= (pos_100[0]	- position[0]) / dr;

            const hcFloat dt 		= error & (1<<2) 				? pos_000[1]  						:  PI - pos_000[1];
            const hcFloat dtm		= error & (1<<2) 				? position[1] / dt 					: (PI - position[1]) / dt;

            const hcFloat dp		= pos_000[2] 	> pos_001[2] 	? 2*PI - pos_000[2]  + pos_001[2] 	: pos_001[2] - pos_000[2];
            const hcFloat dpm		= (position[2] 	> pos_001[2] 	? 2*PI - position[2] + pos_001[2] 	: pos_001[2] - position[2]) / dp;

            const hcFloat thetaPole	= error & (1<<2) ? 0.0 : PI;
            const hcFloat zero		= 0.0;
            Vec3D pos_plow(pos_000[0],  thetaPole, zero);
            Vec3D pos_phigh(pos_100[0], thetaPole, zero);

            pos_000			= pos_000.convCoordSpher2Cart();
            pos_100			= pos_100.convCoordSpher2Cart();
            pos_001			= pos_001.convCoordSpher2Cart();
            pos_101			= pos_101.convCoordSpher2Cart();

            pos_plow		= pos_plow.convCoordSpher2Cart();
            pos_phigh		= pos_phigh.convCoordSpher2Cart();

            B_000			= B_000.convVecSpher2Cart(pos_000);
            B_100			= B_100.convVecSpher2Cart(pos_100);
            B_001			= B_001.convVecSpher2Cart(pos_001);
            B_101			= B_101.convVecSpher2Cart(pos_101);

			Vec3D B_plow;
			Vec3D B_phigh;
			const uint theta_ind = error & (1<<2) ? 0 : numTheta - 1;

			uint x, y, z;
			getIndicesFromIndex(ind_000, x, y, z);

            for(uint l=0;l<numPhi;++l)
            {
                const uint index_low 	= getIndex(x, theta_ind, l);
                const uint index_high = getIndex(x+1, theta_ind, l);
                Vec3D poslow	= getPos(index_low, elliptical);
				Vec3D poshigh	= getPos(index_high, elliptical);
                Vec3D Blow		= getB(index_low, elliptical);
                Vec3D Bhigh		= getB(index_high, elliptical);

                poslow			= poslow.convCoordSpher2Cart();
                poshigh			= poshigh.convCoordSpher2Cart();

                Blow			= Blow.convVecSpher2Cart(poslow);
                Bhigh			= Bhigh.convVecSpher2Cart(poshigh);

                B_plow  += Blow;
                B_phigh += Bhigh;
            }

            B_plow  /= numPhi;
            B_phigh /= numPhi;

            const Vec3D B_mid_r0 		= B_000  	* drm + B_100    	* (1 - drm);
            const Vec3D B_mid_r2 		= B_001  	* drm + B_101    	* (1 - drm);
            const Vec3D B_mid_pole 	= B_plow 	* drm + B_phigh  	* (1 - drm);

            const Vec3D B_mid_t0 		= B_mid_r0 	* dtm + B_mid_pole 	* (1 - dtm);
            const Vec3D B_mid_t1 		= B_mid_r2 	* dtm + B_mid_pole 	* (1 - dtm);

            B_out  				= B_mid_t0 	* dpm + B_mid_t1 	* (1 - dpm);

            B_out				= B_out.convVecCart2Spher(position.convCoordSpher2Cart());

            if(harmSolution != nullptr)  	harmSolution->eval(position, B_out);	// a harmonic solution, when set, gives the field
            if(error & (1<<2))			error -= (1<<2);
            if(error & (1<<3))			error -= (1<<3);

            return true;
        }

        PRINTERR("an error flag no branch handles (" + to_string(error) + "): should not be reachable");
        return false;
    }

    B_000	= elliptical ? convVecEll2Cart(B_000, convCoordEll2Cart(pos_000, *egrid), *egrid) : B_000.convVecSpher2Cart(pos_000.convCoordSpher2Cart());
	B_100	= elliptical ? convVecEll2Cart(B_100, convCoordEll2Cart(pos_100, *egrid), *egrid) : B_100.convVecSpher2Cart(pos_100.convCoordSpher2Cart());
	B_010	= elliptical ? convVecEll2Cart(B_010, convCoordEll2Cart(pos_010, *egrid), *egrid) : B_010.convVecSpher2Cart(pos_010.convCoordSpher2Cart());
	B_110	= elliptical ? convVecEll2Cart(B_110, convCoordEll2Cart(pos_110, *egrid), *egrid) : B_110.convVecSpher2Cart(pos_110.convCoordSpher2Cart());
	B_001	= elliptical ? convVecEll2Cart(B_001, convCoordEll2Cart(pos_001, *egrid), *egrid) : B_001.convVecSpher2Cart(pos_001.convCoordSpher2Cart());
	B_101	= elliptical ? convVecEll2Cart(B_101, convCoordEll2Cart(pos_101, *egrid), *egrid) : B_101.convVecSpher2Cart(pos_101.convCoordSpher2Cart());
	B_011	= elliptical ? convVecEll2Cart(B_011, convCoordEll2Cart(pos_011, *egrid), *egrid) : B_011.convVecSpher2Cart(pos_011.convCoordSpher2Cart());
	B_111	= elliptical ? convVecEll2Cart(B_111, convCoordEll2Cart(pos_111, *egrid), *egrid) : B_111.convVecSpher2Cart(pos_111.convCoordSpher2Cart());

	const hcFloat drm = (pos_100[0]	- position[0]) / (pos_100[0]	- pos_000[0]);
	const hcFloat dtm = (pos_010[1] 	- position[1]) / (pos_010[1]	- pos_000[1]);
	const hcFloat dpm	= (position[2] 	> pos_001[2] 	? 2*PI - position[2] + pos_001[2] 	: pos_001[2] - position[2])
			    / (pos_000[2] 	> pos_001[2] 	? 2*PI - pos_000[2]  + pos_001[2] 	: pos_001[2] - pos_000[2]);

    const Vec3D B_mid_r0 	= B_000    * drm + B_100    * (1 - drm);
    const Vec3D B_mid_r1 	= B_010    * drm + B_110    * (1 - drm);
    const Vec3D B_mid_r2 	= B_001    * drm + B_101    * (1 - drm);
    const Vec3D B_mid_r3 	= B_011    * drm + B_111    * (1 - drm);

    const Vec3D B_mid_t0 	= B_mid_r0 * dtm + B_mid_r1 * (1 - dtm);
    const Vec3D B_mid_t1 	= B_mid_r2 * dtm + B_mid_r3 * (1 - dtm);

	if(false)
	{
		const std::streamsize precision = std::cout.precision(4);			// this dump's, not the program's
		std::cout << "elliptical: " << elliptical << "\n";
		std::cout << "drm: " << drm << " dtm: " << dtm << " dpm: " << dpm << "\n";
		std::cout << "position: " << position[0] << "/" << position[1] << "/" << position[2] << "\n\n";
		std::cout << "pos_000: " << pos_000[0] << "/" << pos_000[1] << "/" << pos_000[2] << "\n";
		std::cout << "pos_100: " << pos_100[0] << "/" << pos_100[1] << "/" << pos_100[2] << "\n";
		std::cout << "pos_010: " << pos_010[0] << "/" << pos_010[1] << "/" << pos_010[2] << "\n";
		std::cout << "pos_110: " << pos_110[0] << "/" << pos_110[1] << "/" << pos_110[2] << "\n";
		std::cout << "pos_001: " << pos_001[0] << "/" << pos_001[1] << "/" << pos_001[2] << "\n";
		std::cout << "pos_101: " << pos_101[0] << "/" << pos_101[1] << "/" << pos_101[2] << "\n";
		std::cout << "pos_011: " << pos_011[0] << "/" << pos_011[1] << "/" << pos_011[2]	<< "\n";
		std::cout << "pos_111: " << pos_111[0] << "/" << pos_111[1] << "/" << pos_111[2]	<< "\n\n";
		std::cout << "B_000: " << B_000[0] << "/" << B_000[1] << "/" << B_000[2] << "\n";
		std::cout << "B_100: " << B_100[0] << "/" << B_100[1] << "/" << B_100[2] << "\n";
		std::cout << "B_010: " << B_010[0] << "/" << B_010[1] << "/" << B_010[2] << "\n";
		std::cout << "B_110: " << B_110[0] << "/" << B_110[1] << "/" << B_110[2] << "\n";
		std::cout << "B_001: " << B_001[0] << "/" << B_001[1] << "/" << B_001[2] << "\n";
		std::cout << "B_101: " << B_101[0] << "/" << B_101[1] << "/" << B_101[2] << "\n";
		std::cout << "B_011: " << B_011[0] << "/" << B_011[1] << "/" << B_011[2]	<< "\n";
		std::cout << "B_111: " << B_111[0] << "/" << B_111[1] << "/" << B_111[2]	<< "\n\n";
		std::cout << "B_mid_r0: " << B_mid_r0[0] << "/" << B_mid_r0[1] << "/" << B_mid_r0[2] << "\n";
		std::cout << "B_mid_r1: " << B_mid_r1[0] << "/" << B_mid_r1[1] << "/" << B_mid_r1[2] << "\n";
		std::cout << "B_mid_r2: " << B_mid_r2[0] << "/" << B_mid_r2[1] << "/" << B_mid_r2[2] << "\n";
		std::cout << "B_mid_r3: " << B_mid_r3[0] << "/" << B_mid_r3[1] << "/" << B_mid_r3[2] << "\n";
		std::cout << "B_mid_t0: " << B_mid_t0[0] << "/" << B_mid_t0[1] << "/" << B_mid_t0[2] << "\n";
		std::cout << "B_mid_t1: " << B_mid_t1[0] << "/" << B_mid_t1[1] << "/" << B_mid_t1[2] << "\n";
		std::cout << "B_out:    " << B_out[0]   << "/" << B_out[1] 	<< "/" << B_out[2] 		<< "\n\n";
		std::cout.precision(precision);
	}

    B_out  			= B_mid_t0 * dpm + B_mid_t1 * (1 - dpm);

    B_out			= elliptical ? convVecCart2Ell(B_out, convCoordEll2Cart(position, *egrid), *egrid) : B_out.convVecCart2Spher(position.convCoordSpher2Cart());

    if(harmSolution != nullptr)  	harmSolution->eval(position, B_out);	// a harmonic solution, when set, gives the field

    error = retval;
    if(debug)
    {
    	std::stringstream sstream;
    	sstream << __FILE__ << ":" << __LINE__ << " returning true, error: " << static_cast<uint>(error) << ", mag: " << B_out[0] << "/" << B_out[1] <<  "/" << B_out[2] << "\n";
    	std::cout << sstream.str();
    }
    return true;
}
