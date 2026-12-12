#include "src/magline.h"
#include "src/ellipticalGrid.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include "engine/math/hcFunction.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcSphere.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <utility>
#include <cstdio>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Magline
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// the defaulted moves emptied the vectors and copied numSamples and the flags: a moved-from line claimed samples it
// no longer had
Magline::Magline(Magline &&other) noexcept :
	numSamples(std::exchange(other.numSamples, 0)),
	magdata(std::move(other.magdata)),
	posdata(std::move(other.posdata)),
	closed(std::exchange(other.closed, false)),
	valid(std::exchange(other.valid, false)),
	polarity(std::exchange(other.polarity, false))
{}

Magline &Magline::operator=(Magline &&other) noexcept
{
	if(this != &other)
	{
		numSamples	= std::exchange(other.numSamples, 0);
		magdata		= std::move(other.magdata);
		posdata		= std::move(other.posdata);
		closed		= std::exchange(other.closed, false);
		valid		= std::exchange(other.valid, false);
		polarity	= std::exchange(other.polarity, false);
		other.magdata.clear();
		other.posdata.clear();
	}
	return *this;
}

void Magline::init()
{
	clear();

	magdata.assign(maxNumPointsPerMagline, Vec3D());
	posdata.assign(maxNumPointsPerMagline, Vec3D());
}

void Magline::clear()
{
	magdata.clear();
	posdata.clear();
	closed 		= false;
	valid 		= false;
	polarity	= false;
	numSamples 	= 0;
}
namespace {

bool createMaglineOnTheFly_RKF45(Vec3D &pos, const SphericalGrid &grid,	unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction, bool debug, hcFloat epsMin, hcFloat epsMax);
bool maglineTracingHandler(Vec3D &B, Vec3D &pos, Vec3D &pos_cart, Vec3D pos_old, unsigned char &error, const SphericalGrid &grid);

/*! follows the magnetic field line at supplied position pos to some boundary and stores positional and magnetic
 * 	information in the arrays poslines and maglines respectively
 *
 * \param pos           Position through which the field line traverses (spherical/computational coordinates)
 * \param grid          Spherical grid which holds the magnetic field strength
 * \param error         return value stating the problem if something goes awry (see getNearestNeighbor)
 * \param createMagline should the array entries be created or is only the final position of interest?
 * \param poslines      array containing positional data
 * \param maglines      array containing magnetic field strength data
 * \param numSamples    number of entries created in these arrays
 * \param direction     up - outward in r at the start, whichever the field's sign (true) - or down
 * \param debug         flag for debugging output
 * \param epsMin        the step doubles while the integrator's two orders differ by less, m
 * \param epsMax        the step halves while they differ by more, m
 *
 * \return validity of magnetic field line
 *
 * error code:
 *
 * (1 << 0)		magnetic field line contains only starting point (might be valid if tracking starts at source surface)
 * (1 << 1)		magnetic field line contains too many samples
 * (1 << 2)		invalid starting position
 * (1 << 3)		loopcounter reached, maybe a circular line?
 *
 */
bool createMaglineOnTheFly(Vec3D &pos, const SphericalGrid &grid,
		unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction,
		bool debug, hcFloat epsMin, hcFloat epsMax)
{
	// parked (kept at the gate): the other integrators - declared in magline.h, never defined
	//return createMaglineOnTheFly_RKF12(pos, grid, error, createMagline, poslines, maglines, numSamples, direction, debug);
	//return createMaglineOnTheFly_RKF23(pos, grid, error, createMagline, poslines, maglines, numSamples, direction, debug);
	return createMaglineOnTheFly_RKF45(pos, grid, error, createMagline, poslines, maglines, numSamples, direction, debug, epsMin, epsMax);
	//return createMaglineOnTheFly_RK5(pos, grid, error, createMagline, poslines, maglines, numSamples, direction, debug);
	//return createMaglineOnTheFly_RK4(pos, grid, error, createMagline, poslines, maglines, numSamples, direction, debug);
}


bool createMaglineOnTheFly_RKF45(Vec3D &pos, const SphericalGrid &grid,	unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction, bool debug, hcFloat epsMin, hcFloat epsMax)
{
	Vec3D B;
	const hcFloat upperR 			= grid.upperR;
	const hcFloat lowerR			= grid.lowerR;
	unsigned char errorInt 	= 0;
	error					= 0;
	const bool elliptic			= grid.isElliptical();
	// ML1: every grid was cast to EllipticalGrid, a plain one too - undefined (UBSan); taken only when it is one
	const EllipticalGrid *egr	= elliptic ? static_cast<const EllipticalGrid *>(&grid) : nullptr;
	bool valid	 			= grid.getInterpolatedB(B, pos, errorInt, debug);

	if(!valid)
	{
		if(errorInt & 240)	// non-recoverable error
		{
			PRINTERR("the field line's start is not valid (" + to_string(errorInt) + "), pos(r/theta/phi): " + toStr(pos[0]) + "/" + toStr(pos[1]) + "/" + toStr(pos[2]));
			return false;
		}

		if(errorInt & 3)	// position above/below outer/inner boundary
		{
			const bool upperBoundaryViolated 	= errorInt & (1<<1);
			const hcFloat dist 				= upperBoundaryViolated ? fabs(pos[0] - upperR) / upperR : fabs(pos[0] - lowerR) / lowerR;

			if(dist < 1E-9)
			{
				const hcFloat r_bu 	= pos[0];
				pos.content[0]	= upperBoundaryViolated ? upperR * 0.99999 : lowerR * 1.0000001;
				valid			= grid.getInterpolatedB(B, pos, errorInt, debug); 	// Try slightly different position
				pos.content[0]	= r_bu;
			}
		}
	}

	if (!valid||errorInt)
	{
		PRINTERR("the field line cannot be followed from its start (valid " + to_string(valid) + ", error " + to_string(errorInt) + "), pos(r/theta/phi): " + toStr(pos[0]) + "/" + toStr(pos[1]) + "/" + toStr(pos[2]));
		error = (1<<2);
		return false;
	}

	if( createMagline )
	{
		poslines[0] 	= pos;
		maglines[0]		= B;
	}

	const float step 			= grid.getStepSize();
	uint i 				= 1;
	const bool startFromLower	= fabs(pos[0] - lowerR) / lowerR < 1E-5;
	const bool startFromUpper	= fabs(pos[0] - upperR) / upperR < 1E-5;
	const int sign			=    (createMagline && ((direction && !(B[0] > 0.0)) || (!direction && (B[0] > 0.0))))
						  || (!createMagline && !(B[0] > 0.0)) ? -1 : 1;

	if((startFromLower && !direction) || (startFromUpper && direction))
	{
		*numSamples = 1;
		return true;
	}

	Vec3D pos_old 		= pos;
	Vec3D pos_old_cart 	= elliptic ? convCoordEll2Cart(pos, *egr) : pos.convCoordSpher2Cart();
	maglineTracingHandler(B, pos, pos_old_cart, pos_old, errorInt, grid);	// for pos_old_cart; the loop asks again
	bool validNextPoint	= false;
	pos_old				= pos;
	const hcFloat hMin		= step / 10;		// the smaller this value, the less invalid maglines will be produced as the interpolation
	hcFloat h			= hMin;				// will be more accurate at the equatorial region where the magnetic polarity changes
	uint counter 		= 0;
	const uint maxLoop		= 10*maxNumPointsPerMagline;

	while (++counter<=maxLoop)
	{
		validNextPoint 	= maglineTracingHandler(B, pos, pos_old_cart, pos_old, errorInt, grid);
		pos_old			= pos;

		while(validNextPoint)
		{
			Vec3D pos_cart, k1, k2, k3, k4, k5, k6;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 1
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old;
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			pos_old_cart	= elliptic ? convCoordEll2Cart(pos, *egr) : pos.convCoordSpher2Cart();
			k1 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 2
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart + 1.0 / 4.0 * k1;
			pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			k2 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 3
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart + 3.0/32.0 * k1 + 9.0/32.0 * k2;
			pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			k3 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 4
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart + 1932.0/2197.0 * k1 - 7200.0/2197.0 * k2 + 7296.0/2197.0 * k3;
			pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			k4 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 5
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart + 439.0/216 * k1 - 8.0 * k2 + 3680.0/513.0 * k3 - 845.0/4104.0 * k4;
			pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			k5 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// ----------------------------------------------------------------------------------------------------  RKF45 - step 6
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart - 8.0/27.0 * k1 + 2.0 * k2 - 3544.0/2565.0 * k3 + 1859.0/4104.0 * k4 - 11.0/40.0 * k5;
			pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
			validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);
			k6 				= sign*(elliptic ? convVecEll2Cart(B, pos_cart, *egr) : B.convVecSpher2Cart(pos_cart))*h/B.length();
			if(!validNextPoint)	break;
			// --------------------------------------------------------------------------------------------------------------------
			// -------------------------------------------------------------------------------------------------  RKF45 - iteration
			// --------------------------------------------------------------------------------------------------------------------
			pos 			= pos_old_cart;
			const Vec3D dirY 		= 16.0/135.0 * k1 + 6656.0/12825.0 * k3 + 28561.0/56430.0 * k4 - 9.0/50.0 * k5 + 2.0/55.0 * k6;
			const Vec3D dirZ		= 25.0/216.0 * k1 + 1408.0/2565.0  * k3 + 2197.0/4104.0   * k4 - 1.0/5.0  * k5;
			Vec3D posZ		= pos_old_cart;
			posZ			+= dirZ;
			pos 			+= dirY;
			const Vec3D distVec	= posZ - pos;
			const hcFloat dist	= distVec.length();

			if(dist < epsMax || h < hMin)							// accuracy demand met
			{
				pos 			= elliptic ? convCoordCart2Ell(pos, *egr) : pos.convCoordCart2Spher();
				validNextPoint	= maglineTracingHandler(B, pos, pos_cart, pos_old, errorInt, grid);

				if((dist < epsMin || h < hMin) && validNextPoint)	// accuracy is so high that we can increase stepsize
					h = h * 2.0;

				break;
			}
			else
				h = h / 2.0;
		}

		if(!validNextPoint && h > hMin)	// next point lies outside of grid, try reducing step size and recomputing
		{
			h 	= h/2.0;
			pos = pos_old;
			continue;
		}

		if (createMagline)
		{
			if (i < maxNumPointsPerMagline)
			{
				maglines[i] = B;
				poslines[i] = pos;
				++i;
				*numSamples = i;
			}
			else
			{
				error 		+= (1 << 1);
				*numSamples = maxNumPointsPerMagline;
				valid 		= false;
				break;
			}
		}

		if(!validNextPoint)
		{
			valid = true;
			break;
		}
	}

	if(i == 1)
	{
		PRINTERR("magnetic field line empty");
		error += (1 << 0);
	}

	if(counter >= maxLoop)
	{
		PRINTERR("loopcounter reached, circular magline?");
		error += (1 << 3);
		valid = false;
	}

	return valid;
}

/*!
 *  \param B 		(in/out) 	magnetic vector as returned by getInterpolatedB (spherical/computational coordinate system)
 *  \param pos		(in/out) 	position as returned by getInterpolatedB	    (spherical/computational coordinate system)
 *  \param pos_cart	(out)		position										(cartesian/physical coordinate system)
 *  \param pos_old  (in)		last valid position of magline					(spherical/computational coordinate system)
 *  \param error	(in/out) 	error returned by getInterpolatedB
 *
 *  \return true -> everything is fine, nothing to be done, false -> magnetic field requested outside of grid
 */
bool maglineTracingHandler(Vec3D &B, Vec3D &pos, Vec3D &pos_cart, Vec3D pos_old,
						unsigned char &error, const SphericalGrid &grid)
{
	bool valid			= grid.getInterpolatedB(B, pos, error);
	// ML9: the grid counts a point up to 1e-4 above its top shell as inside - a step landing there was kept as a
	// sample, the boundary point appended after it, lower. Above the top shell is the boundary crossed.
	if (!(error & 240) && pos[0] > grid.getPos(grid.getIndex(grid.numR - 1, 0, 0), true)[0])
		error |= (1 << 1);
	const bool elliptic		= grid.isElliptical();
	const EllipticalGrid *egr	= elliptic ? static_cast<const EllipticalGrid *>(&grid) : nullptr;	// ML1
	pos_cart			= elliptic ? convCoordEll2Cart(pos, *egr) : pos.convCoordSpher2Cart();	// cartesian/physical coordinates

	if (error)
	{
		if (error & 240) //  pos is outside of grid, not just below lower / above upper boundary
		{
			PRINTERR("the field requested at an invalid position (valid " + to_string(valid) + ", error " + to_string(error) + "), pos(r/theta/phi): " + toStr(pos[0]) + "/" + toStr(pos[1]) + "/" + toStr(pos[2]));
			return false;
		}

		if(error & 3)	// if the instruction flow reaches this it means that the magline has reached some boundary
		{				// compute intersection of magline with boundary sphere and return this position as last
						// point for magline.
			/*! \todo the boundary intersection is computed in spherical coordinates, an elliptical grid's too (not shown;
			 * 	refactor/units/src/magline/plan.md, deferred) */
			pos_cart				= pos.convCoordSpher2Cart();	// now it is in cartesian/computational coordinates
			const bool hitUpperBoundary 	= error & (1 << 1);
			pos_old 				= pos_old.convCoordSpher2Cart();
			const hcLine3D line(pos_old, pos_cart);	// line connecting the last two positions in magline
			hcSphere<3> sphere;
			sphere.init(Vec3D(0.0, 0.0, 0.0), static_cast<float>(hitUpperBoundary ? grid.upperR : grid.lowerR));	// hcSphere's radius is a float

			Vec3D res0, res1;					// find the intersection of magline with boundary sphere
			if (line.getIntersectionsWithSphere(sphere, res0, res1, hitUpperBoundary) != 2)
			{
				PRINTERR("magline intersects photosphere, though no intersection point could be found (might be low numerical accuracy, ignore this message if it is rare)");
				return false;
			}
			// get the nearest of two (line-sphere) intersection points
			pos 	= pos_old.dist(res0) < pos_old.dist(res1) ? res0 : res1;
			pos 	= pos.convCoordCart2Spher();
			valid 	= grid.getInterpolatedB(B, pos, error);

			if (!valid || error)
			{
				PRINTERR("Last step searching for inside point failed, valid: " + to_string(valid) + ", error: " + to_string(error) + ", upperR: " + toStr(grid.upperR) + ", lowerR: " + toStr(grid.lowerR) + ", pos(r/theta/phi): " + toStr(pos[0]) + "/" + toStr(pos[1]) + "/" + toStr(pos[2]));
				return false;
			}
			return false;
		}
	}

	return true;
}

}	// namespace

bool Magline::getValuesAtHeight(hcFloat height, Vec3D &posData, Vec3D &magData) const
{
	const hcFloat eps = 1E-2;	// a height this far below the first sample or above the last, relatively, still reads it

	if (numSamples == 0)	// ML7: the first sample was read first - a line never traced segfaulted
		return false;

	if (height < this->posdata[0][0])
	{
		if (fabs(height - this->posdata[0][0]) / this->posdata[0][0] > eps)
		{
			PRINTERR("height " + toStr(height) + " requested, below the field line's lowest sample (" + toStr(posdata[0][0]) + ")");
			return false;
		}
		else
		{
			posData = this->posdata[0];
			magData = this->magdata[0];
			return true;
		}
	}

	for (uint i = 0; i < numSamples; ++i)
	{
		if (this->posdata[i][0] == height)
		{
			const hcFloat r 		= this->posdata[i][0];
			const hcFloat theta 	= this->posdata[i][1];
			const hcFloat phi 	= this->posdata[i][2];

			const hcFloat br 		= this->magdata[i][0];
			const hcFloat btheta 	= this->magdata[i][1];
			const hcFloat bphi 	= this->magdata[i][2];

			posData			= Vec3D(r, theta, phi);
			magData			= Vec3D(br, btheta, bphi);

			return true;
		}

		if (this->posdata[i][0] > height)
		{
			const hcFloat frac 	= (this->posdata[i][0] - height)	/ (this->posdata[i][0] - this->posdata[i - 1][0]);
			hcFloat phi_i 	= this->posdata[i][2];
			hcFloat phi_im 	= this->posdata[i - 1][2];

			if (fabs(phi_i - phi_im) > PI)
			{
				if (phi_i > phi_im)	phi_i  -= 2 * PI;
				else				phi_im -= 2 * PI;
			}

			const hcFloat r 		= frac * this->posdata[i - 1][0] 	+ (1 - frac) * this->posdata[i][0];
			const hcFloat theta 	= frac * this->posdata[i - 1][1] 	+ (1 - frac) * this->posdata[i][1];
			hcFloat phi 	= frac * phi_im 					+ (1 - frac) * phi_i;

			if (phi < 0)phi += 2 * PI;

			const hcFloat br 		= frac * this->magdata[i - 1][0] + (1 - frac) * this->magdata[i][0];
			const hcFloat btheta 	= frac * this->magdata[i - 1][1] + (1 - frac) * this->magdata[i][1];
			const hcFloat bphi 	= frac * this->magdata[i - 1][2] + (1 - frac) * this->magdata[i][2];

			posData			= Vec3D(r, theta, phi);
			magData			= Vec3D(br, btheta, bphi);

			return true;
		}
	}

	// ML10: as below the first sample - a traced line ends a hair inside the grid's top shell
	const uint last = numSamples - 1;
	if ((height - this->posdata[last][0]) / this->posdata[last][0] <= eps)
	{
		posData = this->posdata[last];
		magData = this->magdata[last];
		return true;
	}

	return false;
}

int Magline::getAllValuesAtHeight(hcFloat height, Vec3D *posData, Vec3D *magData) const
{
	const hcFloat eps = 1E-2;	// as getValuesAtHeight()
	int retval	= 0;

	if (numSamples == 0)	// ML7
		return 0;

	if (height < this->posdata[0][0])
	{
		if (fabs(height - this->posdata[0][0]) / this->posdata[0][0] > eps)
		{
			PRINTERR("height " + toStr(height) + " requested, below the field line's lowest sample (" + toStr(posdata[0][0]) + ")");
			return 0;
		}
		else
		{
			posData[0] = this->posdata[0];
			magData[0] = this->magdata[0];
			++retval;
		}
	}

	if (this->posdata[0][0] == height)
	{
		const hcFloat r 		= this->posdata[0][0];
		const hcFloat theta 	= this->posdata[0][1];
		const hcFloat phi 	= this->posdata[0][2];

		const hcFloat br 		= this->magdata[0][0];
		const hcFloat btheta 	= this->magdata[0][1];
		const hcFloat bphi 	= this->magdata[0][2];

		posData[0]		= Vec3D(r, theta, phi);
		magData[0]		= Vec3D(br, btheta, bphi);

		++retval;
	}

	for (uint i = 1; i < numSamples; ++i)
	{
		const Vec3D &pos 	= this->posdata[i];
		const Vec3D &pos_m 	= this->posdata[i-1];
		const Vec3D &mag 	= this->magdata[i];
		const Vec3D &mag_m	= this->magdata[i-1];

		const bool pierced = ((pos_m[0] < height && pos[0] >= height) || (pos_m[0] > height && pos[0] <= height));
		if (pierced)
		{
			if(retval >= static_cast<int>(MAGLINE_NUM_POSITIONS))
				break;

			const hcFloat frac 	= (pos[0] - height)	/ (pos[0] - pos_m[0]);
			hcFloat phi_i 	= pos[2];
			hcFloat phi_im 	= pos_m[2];

			if (fabs(phi_i - phi_im) > PI)
			{
				if (phi_i > phi_im)
					phi_i -= 2 * PI;
				else
					phi_im -= 2 * PI;
			}

			const hcFloat r 		= frac * pos_m[0] 	+ (1 - frac) * pos[0];
			const hcFloat theta 	= frac * pos_m[1] 	+ (1 - frac) * pos[1];
			hcFloat phi 	= frac * phi_im 					+ (1 - frac) * phi_i;

			if (phi < 0)
				phi += 2 * PI;

			const hcFloat br 		= frac * mag_m[0] + (1 - frac) * mag[0];
			const hcFloat btheta 	= frac * mag_m[1] + (1 - frac) * mag[1];
			const hcFloat bphi 	= frac * mag_m[2] + (1 - frac) * mag[2];

			posData[retval]	= Vec3D(r, theta, phi);
			magData[retval]	= Vec3D(br, btheta, bphi);

			++retval;
		}
	}

	return retval;
}

unsigned char Magline::createMaglineThroughPos(	const SphericalGrid &grid, const Vec3D &posParam,
												bool debug, hcFloat epsMin, hcFloat epsMax)
{
	init();
	const hcFloat eps 		= 1E-5;

	if (!posParam.isValid())
	{
		PRINTERR("posParam is not valid: ");
		PRINTERR(to_string(posParam[0]) + "/" + to_string(posParam[1]) + "/" + to_string(posParam[2]));
		return (1 << 7);
	}

	Vec3D pos = posParam;

	if (pos[0] < grid.lowerR)
	{
		if (fabs(pos[0] - grid.lowerR) / grid.lowerR < eps)	pos(0) = grid.lowerR;
		else
		{
			PRINTERR("a field line outside of the grid requested (below lower boundary): r " + toStr(pos[0]) + ", lower boundary " + toStr(grid.lowerR));
			return (1 << 7);
		}
	}

	if (pos[0] > grid.upperR)
	{
		if (fabs(pos[0] - grid.upperR) / grid.upperR < eps)	pos(0) = grid.upperR;
		else
		{
			PRINTERR("a field line outside of the grid requested (above upper boundary): r " + toStr(pos[0]) + ", upper boundary " + toStr(grid.upperR));
			return (1 << 7);
		}
	}

	bool validator 			= true;
	Vec3D startPos_down 	= pos;
	Vec3D startPos_up 		= pos;
	std::vector<Vec3D> positions_down(maxNumPointsPerMagline);
	std::vector<Vec3D> mags_down(maxNumPointsPerMagline);
	std::vector<Vec3D> positions_up(maxNumPointsPerMagline);
	std::vector<Vec3D> mags_up(maxNumPointsPerMagline);
	uint num_down			= 0;
	uint num_up				= 0;
	unsigned char retval	= 0;
	unsigned char error 	= 0;

	if(debug)
		cout << "createMagline through pos " << pos[0] << "/" << pos[1] << "/" << pos[2] << "\n";

	validator &= createMaglineOnTheFly(startPos_down, grid, error, true, positions_down.data(), mags_down.data(), &num_down, false, false, epsMin, epsMax);
	if (error)
	{
		retval += ((error & (1 << 0) ? 1 : 0) << 0);
		retval += ((error & (1 << 1) ? 1 : 0) << 1);

		if(debug)	cout << "Magline::createMaglineThroughPos: Tracking fieldline DOWN yielded error " << error << "\n";
	}

	error = 0;
	validator &= createMaglineOnTheFly(startPos_up,   grid, error, true, positions_up.data(),   mags_up.data(),   &num_up,   true,  false, epsMin, epsMax);
	if (error)
	{
		retval += ((error & (1 << 0) ? 1 : 0) << 2);
		retval += ((error & (1 << 1) ? 1 : 0) << 3);

		if(debug)	cout << "Magline::createMaglineThroughPos: Tracking fieldline UP yielded error " << error << "\n";
	}

	if(static_cast<int>(num_down) + static_cast<int>(num_up) - 1 > static_cast<int>(maxNumPointsPerMagline))
	{
		PRINTERR("the field line's halves hold " + to_string(num_down + num_up - 1) + " samples together, more than " + to_string(maxNumPointsPerMagline) + ": not kept");
		retval 		+= (1 << 5);
		this->valid = false;
		// ML2: numSamples kept the sum and the sort read past the arrays - the line came out valid, the code 64
		numSamples	= 0;
		return retval;
	}
	else if(static_cast<int>(num_down) + static_cast<int>(num_up) - 1 < 0)	// ML3: both halves failed at their first point - this ended the program
	{
		PRINTERR("the field line is empty: neither half could start");
		retval		+= (1 << 4) + (1 << 7);
		this->valid = false;
		numSamples	= 0;
		return retval;
	}
	else
	{
		for(uint i=0; i<num_down;++i)
		{
			this->posdata[i] 	= positions_down[num_down-1-i];
			this->magdata[i]	= mags_down[num_down-1-i];
		}
		for(uint i=1; i<num_up; ++i)
		{
			this->posdata[num_down+i-1]	= positions_up[i];
			this->magdata[num_down+i-1]	= mags_up[i];
		}
	}


	numSamples = (num_down + num_up) < 1 ? 1 : num_down + num_up - 1;

	if(!validator)
	{
		this->valid = false;
		return retval;
	}

	// sort entries of magline from lowest to highest entry
	if(posdata[0][0] > posdata[numSamples-1][0])
	{
		std::reverse(posdata.begin(), posdata.begin() + numSamples);
		std::reverse(magdata.begin(), magdata.begin() + numSamples);
	}

	this->valid 		= true;
	const bool startFromLower	= fabs(posdata[0][0] 					- grid.lowerR) / grid.lowerR < eps;
	const bool endAtLower 		= fabs(posdata[this->numSamples-1][0] 	- grid.lowerR) / grid.lowerR < eps;
	closed						= startFromLower == endAtLower;	// both feet on the photosphere - or neither, refused below

	// ML4: both returns gave error - the upward half's own flags, another encoding - not the documented code
	if(!startFromLower && !endAtLower)
	{
		this->valid	= false;
		retval 		+= (1<<6);
		return retval;
	}

	polarity = magdata[0][0] > 0.0;
	return retval;		// here data is still stored in computational coordinates
}

Vec3D Magline::getMagVec(uint num) const
{
	if (num < numSamples) return magdata[num];

	PRINTERR("sample " + to_string(num) + " requested, out of bounds (" + to_string(numSamples) + " samples)");
	return {0.0, 0.0, 0.0};
}

Vec3D Magline::getPosVec(uint num) const
{
	if (num < numSamples) return posdata[num];

	PRINTERR("sample " + to_string(num) + " requested, out of bounds (" + to_string(numSamples) + " samples)");
	return {0.0, 0.0, 0.0};
}

bool Magline::lowerDistLTupperDist(const Magline &other) const
{
	const float eps = 1E-5f;

	if (!this->valid || !other.valid)
	{
		PRINTERR("at least one field line is invalid (this " + to_string(this->valid) + ", other " + to_string(other.valid) + "): not compared");
		return false;
	}

	if (this->closed || other.closed)
	{
		PRINTERR("at least one field line is closed (this " + to_string(this->closed) + ", other " + to_string(other.closed) + "): not compared");
		return false;
	}

	if (   fabs(posdata[0][0] - other.posdata[0][0]) / posdata[0][0] > eps
		|| fabs(posdata[numSamples - 1][0]- other.posdata[other.numSamples - 1][0])	/ posdata[numSamples - 1][0] > eps)
	{
		PRINTERR("the field lines' ends are not at the same heights (lower " + toStr(posdata[0][0]) + " / " + toStr(other.posdata[0][0])
				 + ", upper " + toStr(posdata[numSamples - 1][0]) + " / " + toStr(other.posdata[other.numSamples - 1][0]) + "): not compared");
		return false;
	}

	return distOnUnitSphere(posdata[0], other.posdata[0])
			< distOnUnitSphere(posdata[numSamples - 1], other.posdata[other.numSamples - 1]);
}

bool Magline::isInSameFluxtubeAs(const Magline &other) const {

	return lowerDistLTupperDist(other);
}


bool Magline::exportBinary(std::ofstream &stream) const
{
	const uint sizeofFloat	= sizeof(hcFloat);
	stream.write(reinterpret_cast<const char*>(&sizeofFloat),	sizeof(uint));
	stream.write(reinterpret_cast<const char*>(&numSamples),	sizeof(uint));
	stream.write(reinterpret_cast<const char*>(&valid),		sizeof(bool));
	stream.write(reinterpret_cast<const char*>(&closed),		sizeof(bool));
	stream.write(reinterpret_cast<const char*>(&polarity),	sizeof(bool));

	for (uint i=0; i<numSamples; ++i)
		for (uint k=0; k<3; ++k)
		{
			const hcFloat pos = posdata[i][k];
			const hcFloat mag = magdata[i][k];
			stream.write(reinterpret_cast<const char*>(&pos), sizeofFloat);
			stream.write(reinterpret_cast<const char*>(&mag), sizeofFloat);
		}

	return true;
}

bool Magline::importBinary(std::ifstream &stream)
{
	init();

	uint sizeoffloat	= 0;
	stream.read(reinterpret_cast<char*>(&sizeoffloat),	sizeof(uint));
	if(sizeoffloat != 4 && sizeoffloat != 8) return false;
	stream.read(reinterpret_cast<char*>(&numSamples),	sizeof(uint));
	stream.read(reinterpret_cast<char*>(&valid),		sizeof(bool));
	stream.read(reinterpret_cast<char*>(&closed),		sizeof(bool));
	stream.read(reinterpret_cast<char*>(&polarity),		sizeof(bool));

	// ML6: the count was taken unchecked - written past the arrays - and the stream never asked
	if(!stream || numSamples > maxNumPointsPerMagline)
	{
		PRINTERR("a stored field line of " + to_string(numSamples) + " samples (at most " + to_string(maxNumPointsPerMagline) + "), or its header cut off: not read");
		numSamples	= 0;
		valid		= false;
		return false;
	}

	// ML5: each value was read into a float or a double and then through an hcFloat pointer - a file of floats read
	// as garbage, past its buffer, and the buffer deleted through a char *
	const auto value = [&stream, sizeoffloat]() -> hcFloat
	{
		if(sizeoffloat == 4)
		{
			float single = 0.0f;
			stream.read(reinterpret_cast<char*>(&single), sizeof(float));
			return single;
		}
		double twice = 0.0;
		stream.read(reinterpret_cast<char*>(&twice), sizeof(double));
		return static_cast<hcFloat>(twice);
	};

	for (uint i=0; i<numSamples; ++i)
		for (uint k=0; k<3; ++k)
		{
			posdata[i](k) = value();
			magdata[i](k) = value();
		}

	if(!stream)
	{
		PRINTERR("a stored field line cut off after its header: not read");
		numSamples	= 0;
		valid		= false;
		return false;
	}
	return true;
}

void Magline::dump() const
{
	cout << "Magline::dump():\n";
	// parked (kept at the gate): the samples' dump, one line each
	//for (uint i = 0; i < numSamples; ++i)
	//	cout << "i: " << i << ", pos: " << posdata[i][0] << "/" << posdata[i][1] << "/" << posdata[i][2] << "\n";
	cout << "Number of samples: " << numSamples 				<< "\n";
	cout << "Magline valid:     " << valid 						<< "\n";
	cout << "Magline closed:    " << closed 					<< "\n";
	cout << "Position at lower boundary:\n";
	if (numSamples > 0)	posdata[0].dump();
	else				cout << "No data\n";
	cout << "Magnetic field at lower boundary:\n";
	if (numSamples > 0) magdata[0].dump();
	else				cout << "No data\n";

	for(uint i=0; i<numSamples; ++i)
	{
		cout << i << " " << posdata[i][0] << "/" <<  posdata[i][1] << "/" << posdata[i][2] << " " << magdata[i][0] << "/" <<  magdata[i][1] << "/" << magdata[i][2] << "\n";
	}
}

void Magline::initStaticMembers()
{
#ifdef PRESENTATION
	colorInvalid	= char2RGBA8(0,0,0,255);
#else
	colorInvalid	= char2RGBA8(255,255,255,255);
#endif
	colorClosed 	= char2RGBA8(0,255,255,255);
	colorPositive 	= char2RGBA8(0,0,255,255);
	colorNegative 	= char2RGBA8(255,0,0,255);
}
