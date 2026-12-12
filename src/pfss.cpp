#include "engine/hcImageFITS.h"
// parked (kept at the gate): the includes of a coordinate transform and SOIL's images, unused
//#include "engine/math/coordTransform.h"

#include "src/pfss.h"
#include "engine/hcWindowState.h"
#include "engine/math/hcVecConstants.h"

//#include "extern/soil/SOIL.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace {

// a block of coefficients as the files hold them: per order l a line "l c_l0 ... c_ll" - printf's %f, a blank after
// each - the first line marked with the block's name. They were sprintf'd into a 10000-byte buffer
void writeCoefficientBlock(std::ostream &out, const std::vector<std::vector<double>> &c, uint order, const char *name)
{
	for(uint l=0; l<=order; ++l)
	{
		out << l << " ";
		for(uint m=0; m<=l; ++m)
			out << std::fixed << std::setprecision(6) << c[l][m] << " ";
		if(l==0)
			out << "\t\t " << name;
		out << "\n";
	}
}

}	// namespace

// the mathematics: http://www.physicsinsights.org/dipole_field_1.html
Vec3D getDipoleField(Vec3D pos, hcFloat dipole, bool debug)
{
	const hcFloat r		= pos[0] / r_sol;
	const hcFloat theta	= pos[1];
	const hcFloat stheta	= sin(theta);
	const hcFloat ctheta	= cos(theta);
	const hcFloat fac		= dipole / (r * r * r);
	const hcFloat Br		= fac * 2 * ctheta;
	const hcFloat Bt		= fac * stheta;

	Vec3D retval(Br, Bt, 0.0);

	if(debug)
		printf("r: %E, t: %E, fac: %E, Br: %E, Bt: %E\n", r, theta, fac, Br, Bt);

	return retval;
}

// the mathematics: "The Model Magnetic Configuration of the Extended Corona in the Solar Wind Formation Region",
// Igor Veselovsky and Olga Panasenco
Vec3D getDipoleCurrentField(Vec3D pos, hcFloat dipole, bool debug)
{
	const hcFloat r		= pos[0] / r_sol;
	const hcFloat theta	= pos[1];
	const hcFloat stheta	= sin(theta);
	const hcFloat ctheta	= cos(theta);

	const hcFloat mu0		= 4*PI*1E-7;
	const hcFloat mu		= mu0 * dipole;
	const hcFloat r0		= 2.5;
	const hcFloat B0		= -1E-8;
	const hcFloat Ba		= (B0*r0*r0) * (B0*r0*r0) * (B0*r0*r0) / (4 * mu * mu);
	const hcFloat a		= 2 * mu / (B0*r0*r0);
	const hcFloat rho		= r / a;

	const hcFloat Br		= Ba / (rho * rho) * (ctheta / rho + (theta - PI/2.0 < 0 ? -1.0 : 1.0));
	const hcFloat Bt		= 1 / (2 * rho * rho * rho) * Ba * stheta;

	if(debug)
	{
		printf("r: %E, t: %E, Ba: %E, a: %E, rho: %E, Br: %E, Bt: %E\n", r, theta, Ba, a, rho, Br, Bt);
		// parked (kept at the gate): Ba's terms
		//printf("(B0*r0*r0): %E, ^3: %E, denom: %E, ba: %E\n", (B0*r0*r0), (B0*r0*r0) * (B0*r0*r0) * (B0*r0*r0), (4 * dipole * dipole), Ba);
	}

	Vec3D retval(Br, Bt, 0.0);

	return retval;
}

// the coefficients and polynomials up to an order, the coefficients unset; the source surface at a radius in m
void PFSSsolution_SHC::init(uint order, hcFloat r_ss)
{
	coeffOrder 			= order;
	sourceSurfaceFactor = r_ss/r_sol;
	g.assign(coeffOrder + 1, {});
	h.assign(coeffOrder + 1, {});
	assLegPoly.assign(coeffOrder + 1, {});

	for(uint i=0;i<=coeffOrder;++i)
	{
		g[i].assign(i + 1, 0.0);
		h[i].assign(i + 1, 0.0);
		for(uint j=0;j<=i;++j)
			assLegPoly[i].emplace_back(i, j);
	}
}

void PFSSsolution_SHC::determineCoefficientsFromPhotMagfield(uint order, hcFloat r_ss, SynPhotMagfield &photMagfield)
{
    init(order, r_ss);

    const uint width 			= photMagfield.width;
    const uint height 		= photMagfield.height;
    const hcFloat maxSinLat	= photMagfield.synInfo.maxSinLat;
    const hcFloat minSinLat	= -photMagfield.synInfo.maxSinLat;
    const hcFloat numerator 	= 1.0 / (width * height);

    for(uint l=0;l<=coeffOrder;++l)
        for(uint m=0;m<=l;++m)
        {
            g[l][m] = 0.0;
            h[l][m] = 0.0;
            for(uint y=0;y<height;++y)
            {
            	const hcFloat dSinTheta 	= (maxSinLat - minSinLat) / (height-1);
                const hcFloat theta		= PI / 2.0 - asin(maxSinLat - (height - 1 - y) * dSinTheta);
                const hcFloat legPolyEval = assLegPoly[l][m].operator ()(cos(theta));
                const hcFloat cosecans	= 1.0 / sin(theta);

                for(uint x=0;x<width;++x)
                {
                    const hcFloat phi		= m * (x+1.0/2.0) * 2.0 * PI / width;
					const hcFloat D_xy 	= photMagfield(x,y) * cosecans;
					const hcFloat gm		= D_xy * cos(phi) * legPolyEval;
					const hcFloat hm		= D_xy * sin(phi) * legPolyEval;
                    g[l][m] 		+= gm;
                    h[l][m] 		+= hm;
                }
            }

            // parked (kept at the gate): the normalisation according to Altschuler & Newkirk, for a source surface at
            // infinity
            //g[l][m] *= (2.0*l + 1) / (l + 1) * numerator;
            //h[l][m] *= (2.0*l + 1) / (l + 1) * numerator;

            // according to Xudong Sun:
            g[l][m] *= (2.0*l + 1) * numerator;
            h[l][m] *= (2.0*l + 1) * numerator;
        }
}

// the file as exportCoefficients writes it: per order a line "l g_l0 ... g_ll", a blank line, the h's the same way.
// The reader it replaces cut every h's last digit, read floats, overflowed a 100-byte buffer on a line of 101
// characters or more and died on a file without the blank line (PF2)
bool PFSSsolution_SHC::importCoefficients(const string &filename, bool WSOfile, hcFloat r_ss)
{
	if (!doesFileExist(filename))
	{
		PRINTERR("load input file '" + filename + "' does not exist");
		init(0, 2.5*r_sol);
		return false;
	}

	std::ifstream file(filename);
	std::vector<string> lines;
	for(string line; std::getline(file, line);)
		lines.push_back(line);

	const auto gEnd		= std::find(lines.begin(), lines.end(), string());
	const auto hBegin	= gEnd == lines.end() ? gEnd : gEnd + 1;
	const auto hEnd		= std::find(hBegin, lines.end(), string());

	uint highestOrder = 0;							// a line's first number; one that does not begin with one counts as 0
	for(auto line = lines.begin(); line != gEnd; ++line)
		highestOrder = std::max(highestOrder, static_cast<uint>(std::max(0, atoi(line->c_str()))));

	init(highestOrder, r_ss);						// the coefficients 0 until read

	bool retval = true;
	const auto readBlock = [this, &retval](auto first, auto last, std::vector<std::vector<hcFloat>> &coefficients)
	{
		for(auto line = first; line != last; ++line)
		{
			std::istringstream in(*line);
			int order = 0;
			if(!(in >> order) || order < 0 || static_cast<uint>(order) > coeffOrder)
			{
				PRINTERR("coefficient line '" + *line + "' has no order up to " + to_string(coeffOrder));
				retval = false;
				continue;
			}
			const auto l = static_cast<uint>(order);
			for(uint m=0; m<=l; ++m)
			{
				double value = 0.0;
				if(!(in >> value))
				{
					PRINTERR("coefficient line '" + *line + "' has fewer than " + to_string(l + 1) + " values");
					retval = false;
					break;
				}
				coefficients[l][m] = value;
			}
		}
	};
	readBlock(lines.begin(), gEnd, g);
	readBlock(hBegin, hEnd, h);

    if(WSOfile)				// WSO files employ microTesla as units
    {
    	for(uint l=0; l<=coeffOrder; ++l)
    		for(uint m=0; m<=l; ++m)
    		{
    			g[l][m] /= 100;
    			h[l][m] /= 100;
    		}
    }

    return retval;
}

void PFSSsolution_SHC::exportCoefficients(const char *filename) const
{
	std::ofstream out(filename);
	writeCoefficientBlock(out, g, coeffOrder, "g's");
	out << "\n";
	writeCoefficientBlock(out, h, coeffOrder, "h's");
}

//---------------------------------------------------------------------------------------------------------------
//---   PFSSsolution_SHC_sun
//---------------------------------------------------------------------------------------------------------------

PFSSsolution_SHC_sun PFSSsolution_SHC_sun::operator-(const PFSSsolution_SHC_sun &other) const
{
	PFSSsolution_SHC_sun retval;

	if(this->coeffOrder != other.coeffOrder || this->sourceSurfaceFactor != other.sourceSurfaceFactor)
	{
		PRINTERR("the solutions' orders (" + to_string(coeffOrder) + ", " + to_string(other.coeffOrder)
				 + ") or source surfaces do not match");
		retval.init(0, 2.5*r_sol);
	}
	else
	{
		retval.init(this->coeffOrder, this->sourceSurfaceFactor * r_sol);	// a radius: the factor went in (PF3)
		for(uint l=0; l<=coeffOrder; ++l)
			for(uint m=0; m<=l; ++m)
			{
				const hcFloat g1 		= fabs(this->g[l][m] - other.g[l][m]) / fabs(this->g[l][m]);
				const hcFloat g2 		= fabs(this->g[l][m] - other.g[l][m]) / fabs(other.g[l][m]);
				const hcFloat h1 		= fabs(this->h[l][m] - other.h[l][m]) / fabs(this->h[l][m]);
				const hcFloat h2 		= fabs(this->h[l][m] - other.h[l][m]) / fabs(other.h[l][m]);

				retval.g[l][m] 	= this->g[l][m]==0 ? 0.0 : g1 < g2 ? g1 : g2;
				retval.h[l][m] 	= this->h[l][m]==0 ? 0.0 : h1 < h2 ? h1 : h2;
			}
	}

	return retval;

}

void PFSSsolution_SHC_sun::eval(const Vec3D &pos, Vec3D &result) const
{
	const hcFloat r			= pos[0];
	const hcFloat theta		= pos[1];
	const hcFloat phi			= pos[2];

	const hcFloat r_ss 		= sourceSurfaceFactor * r_sol;     // source surface
	hcFloat retval_r 	= 0.0;
	hcFloat retval_t 	= 0.0;
	hcFloat retval_p 	= 0.0;

	for(uint l=0;l<=coeffOrder;++l)
		for(uint m=0;m<=l;++m)
		{   // equation 16 from Notes on PFSS Extrapolation, Xudong Sun
			retval_r += assLegPoly[l][m](cos(theta))
					  * ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
					  * pow(r_sol / r, static_cast<hcFloat>(l+2))
					  * (l+1+l*pow(r / r_ss, static_cast<hcFloat>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<hcFloat>(2*l+1)));

			// equation 17
			retval_t += -assLegPoly[l][m].getDeriv(theta)
					  * ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
					  * pow(r_sol / r, static_cast<hcFloat>(l+2))
					  * (1 - pow(r / r_ss, static_cast<hcFloat>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<hcFloat>(2*l+1)));

			// equation 18
			retval_p += assLegPoly[l][m](cos(theta))
					  * ( g[l][m] * sin(m*phi) - h[l][m] * cos(m*phi) )
					  * pow(r_sol / r, static_cast<hcFloat>(l+2))
					  * (1 - pow(r / r_ss, static_cast<hcFloat>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<hcFloat>(2*l+1)));
		}

	result(0) = retval_r;
	result(1) = retval_t;
	result(2) = retval_p;
}


//---------------------------------------------------------------------------------------------------------------
//---   PFSSsolution_SHC_hoek
//---------------------------------------------------------------------------------------------------------------

PFSSsolution_SHC_hoek PFSSsolution_SHC_hoek::operator-(const PFSSsolution_SHC_hoek &other) const
{
	PFSSsolution_SHC_hoek retval;

	if(this->coeffOrder != other.coeffOrder)
	{
		PRINTERR("the solutions' orders do not match (" + to_string(coeffOrder) + ", " + to_string(other.coeffOrder) + ")");
		retval.init(0, 2.5*r_sol);
	}
	else
	{
		retval.init(this->coeffOrder, this->sourceSurfaceFactor * r_sol);	// a radius (PF3)
		for(uint l=0; l<=coeffOrder; ++l)
			for(uint m=0; m<=l; ++m)
			{
				retval.g[l][m] = this->g[l][m]==0 ? 0.0 : (this->g[l][m] - other.g[l][m]) / this->g[l][m];
				retval.h[l][m] = this->h[l][m]==0 ? 0.0 : (this->h[l][m] - other.h[l][m]) / this->h[l][m];
			}
	}

	return retval;

}

void PFSSsolution_SHC_hoek::eval(const Vec3D &pos, Vec3D &result) const
{
	const hcFloat r			= pos[0];
	const hcFloat theta		= pos[1];
	const hcFloat phi			= pos[2];

	const hcFloat r_ss 		= sourceSurfaceFactor * r_sol;     // source surface
	hcFloat retval_r 	= 0.0;
	hcFloat retval_t 	= 0.0;
	hcFloat retval_p 	= 0.0;

	for(uint l=0;l<=coeffOrder;++l)
		for(uint m=0;m<=l;++m)
		{
			const hcFloat c	= -pow(r_sol / r_ss, static_cast<hcFloat>(l+2));

			retval_r += assLegPoly[l][m](cos(theta))
					  * ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
					  * ((l+1) * pow(r_sol / r, static_cast<hcFloat>(l+2)) - c * l * pow(r / r_ss, static_cast<hcFloat>(static_cast<int>(l)-1)));

			retval_t += -assLegPoly[l][m].getDeriv(theta)
					  * ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
					  * (pow(r_sol / r, static_cast<hcFloat>(l+2)) + c * pow(r / r_ss, static_cast<hcFloat>(static_cast<int>(l)-1)));

			retval_p += assLegPoly[l][m](cos(theta))
					  * ( g[l][m] * sin(m*phi) - h[l][m] * cos(m*phi) )
					  * (pow(r_sol / r, static_cast<hcFloat>(l+2)) + c * pow(r / r_ss, static_cast<hcFloat>(static_cast<int>(l)-1))) * m / sin(theta);
		}

	result(0) = retval_r;
	result(1) = retval_t;
	result(2) = retval_p;
}

//---------------------------------------------------------------------------------------------------------------
//---   CSSS
//---------------------------------------------------------------------------------------------------------------



CSSS_magfield::CSSS_magfield(const char *filename)
{
    if(!load(filename))
    	PRINTERR("the CSSS coefficients '" + string(filename) + "' could not be loaded");
}

void CSSS_magfield::init(uint highestOrder)
{
    order	= highestOrder;
    g.assign(order + 1, {});
    h.assign(order + 1, {});
    assLegPoly.assign(order + 1, {});

    for(uint l=0;l<=order;++l)
    {
        g[l].assign(l + 1, 0.0);
        h[l].assign(l + 1, 0.0);
        for(uint m=0;m<=l;++m)
            assLegPoly[l].emplace_back(l, m);
    }
}

void CSSS_magfield::exportCoefficients(const char *filename) const
{
	std::ofstream out(filename);
	writeCoefficientBlock(out, g, order, "g's");
	out << "\n";
	writeCoefficientBlock(out, h, order, "h's");
}

// parked (kept at the gate): CSSS's coefficients from a FITS magnetogram in sine latitude, the missing flux accounted
// for - it calls initArrays, long gone
/*
void CSSS_magfield::determineCoefficientsFromFITSsineLat(uint order, const char *FITS_filename,
		double maxSinLat, double minSinLat, bool accountForMissingFlux)
{

    uint x, y, l, m;
    initArrays(order);
    hcImageFITS fitsIMG(FITS_filename);
    uint width 	= fitsIMG.width;
    uint height = fitsIMG.height;

    double dTheta = PI / (2 * height);
    double dSinTheta = (maxSinLat - minSinLat) / (height-1);
    double dPhi = 2*PI/(width);

    // compute missing-flux-term
    double delta = 0.0;
    double tempB;
    double theta;
    double cosecans;
    double numerator = 0.0;

    for(y=0;y<height;++y)
    {
        tempB = 0.0;
        // this is for equally spaced theta
        //theta = (2.0*(height - 1 - y) + 1 ) * dTheta;
        // this is for equally spaced sin(latitude) -- theta = 180° - (lat + 90°)
        theta = PI / 2 - asin(maxSinLat - (height - 1- y) * dSinTheta);

        cosecans = 1.0 / sin(theta);
        numerator += cosecans;


        for(x=0;x<width;++x)
            if(!isnan(fitsIMG(x,y)) && !(fitsIMG(x,y) == -32768.0))
            {
                tempB += fitsIMG(x,y);
            }
        delta += tempB * cosecans;
    }

    delta /= (numerator * width);
    if(accountForMissingFlux == false)
        delta = 0;

    // now compute the coefficients
    numerator = 1.0 / (width * height);
    double legPolyEval;
    double phi;
    double D_xy;

    for(l=0;l<=coeffOrder;++l)
        for(m=0;m<=l;++m)
        {
            g[l][m] = 0.0;
            h[l][m] = 0.0;
            for(y=0;y<height;++y)
            {
                // this is for equally spaced theta
                //theta = (2*(height - 1 - y) + 1 ) * dTheta;
                //this is for equally spaced sin(latitude)
                theta 		= PI / 2 - asin(maxSinLat - (height - 1- y) * dSinTheta);

                legPolyEval = assLegPoly[l][m].operator ()(cos(theta));
                cosecans 	= 1 / sin(theta);

                for(x=0;x<width;++x)
                {
                    phi = m * x * dPhi;
                    if(!isnan(fitsIMG(x,y)) && !(fitsIMG(x,y) == -32768.0))
                        D_xy = fitsIMG(x,y) - delta;
                    else
                        D_xy = -delta;
                    g[l][m] += D_xy * cos(phi) * cosecans * legPolyEval;
                    h[l][m] += D_xy * sin(phi) * cosecans * legPolyEval;
                }
            }

            //according to Altschuler & Newkirk for source surf at inf
            //g[l][m] *= (2.0*l + 1) / (l + 1) * numerator;
            //h[l][m] *= (2.0*l + 1) / (l + 1) * numerator;

            //according to Xudong Sun:
            g[l][m] *= (2.0*l + 1) * numerator * 100;
            h[l][m] *= (2.0*l + 1) * numerator * 100;
        }
}
*/

bool CSSS_magfield::load(const char *filename)
{
	if(!doesFileExist(filename))
		return false;

	string line;
	ifstream file(filename);

	uint fileOrder = 0;

	// the order: the first line that is not a comment, its last three digits in a row - or two, or one. Compiled
	// once, not three times per line
	static const std::array<std::regex, 3> orderPatterns{std::regex(".*([0-9]{3}).*"), std::regex(".*([0-9]{2}).*"),
														 std::regex(".*([0-9]{1}).*")};
	while (!file.eof())
	{
		std::getline(file, line);

		if(!line.empty() && line[0] == '#')
			continue;

		smatch what;
		const auto found = std::find_if(orderPatterns.begin(), orderPatterns.end(),
										[&line, &what](const std::regex &re){ return regex_search(line, what, re); });
		if(found != orderPatterns.end())
		{
			fileOrder = static_cast<uint>(std::stoi(what[1].str()));
			break;
		}

		PRINTERR("the CSSS file '" + string(filename) + "' gives no order");
		return false;
	}

	init(fileOrder);

	string lstr, mstr, gstr, hstr;

	while(file >> lstr >> mstr >> gstr >> hstr)
	{
		const auto l 		= static_cast<uint>(atoi(lstr.c_str()));
		const auto m 		= static_cast<uint>(atoi(mstr.c_str()));
		const double gval = atof(gstr.c_str());
		const double hval	= atof(hstr.c_str());

		if((l>order) || (m>l))
		{
			PRINTERR("the CSSS file '" + string(filename) + "' has l " + to_string(l) + ", m " + to_string(m)
					 + " beyond its order " + to_string(order));
			return false;
		}

		g[l][m]	= gval;
		h[l][m]	= hval;
	}
	return true;
}

void CSSS_magfield::eval(const Vec3D &pos, Vec3D &result) const
{
	const hcFloat r			= pos[0];
	const hcFloat theta		= pos[1];
	const hcFloat phi			= pos[2];

    const double r_ss 		= sourceSurfaceFactor * r_sol;     // source surface
    double retval_r 	= 0.0;
    double retval_t 	= 0.0;
    double retval_phi 	= 0.0;

    for(uint l=0;l<=order;++l)
        for(uint m=0;m<=l;++m)
        {   // equation 16 from Notes on PFSS Extrapolation, Xudong Sun
            retval_r += assLegPoly[l][m](cos(theta))
                    	* ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
                    	* pow(r_sol / r, static_cast<double>(l+2))
                    	* (l+1+l*pow(r / r_ss, static_cast<double>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<double>(2*l+1)));

            // equation 17 (there has to be theta instead of cos(theta) below!)
            retval_t += -assLegPoly[l][m].getDeriv(theta)
                    	* ( g[l][m] * cos(m*phi) + h[l][m] * sin(m*phi) )
                    	* pow(r_sol / r, static_cast<double>(l+2))
                    	* (1 - pow(r / r_ss, static_cast<double>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<double>(2*l+1)));

            // equation 18
            retval_phi += assLegPoly[l][m](cos(theta))
                    	  * ( g[l][m] * sin(m*phi) - h[l][m] * cos(m*phi) )
                    	  * pow(r_sol / r, static_cast<double>(l+2))
                    	  * (1 - pow(r / r_ss, static_cast<double>(2*l+1))) / (l+1+l*pow(r_sol / r_ss, static_cast<double>(2*l+1)));

        }
    result(0) = retval_r;
    result(1) = retval_t;
    result(2) = retval_phi;
}

void CSSS_magfield::dump() const
{
	printf("CSSS harmonic coefficients (up to order %u):\n----------------------------------------------------------\n", order);
	for(uint l=0; l<=order; ++l)		// from 0, l and m under their own names: m was printed as l and l as m (PF6)
		for(uint m=0; m<=l; ++m)
			printf("l:\t%u, m:\t%u, g_lm:\t%E, h_lm:\t%E\n", l, m, g[l][m], h[l][m]);

}

//---------------------------------------------------------------------------------------------------------------
//---   PFSS_visualization
//---------------------------------------------------------------------------------------------------------------

#ifdef GUI

namespace {

constexpr uint maxNumPointsPerMagLine	= 1000;		// the steps a field line takes at most
constexpr uint outputwidth				= 800;		// the exported images, in pixels
constexpr uint outputheight				= 200;

}	// namespace

PFSS_visualization::PFSS_visualization(const char *filename){

    initFromCoeffFile(filename);
}

void PFSS_visualization::clear()
{
    magLines.reset();
}

void PFSS_visualization::init()
{
    clear();
    hcScene3D::init();
    accumulatedTimediff 	= 0.0;
    drawScale 				= 1 / (1.5 * r_sol);
    const double ssSize 			= magfield.sourceSurfaceFactor * r_sol * drawScale;
    const double sunSize			 = r_sol * drawScale;
    sun.init();											// emptied: each init appended another sphere (PF11)
    sources.init();
    sun.appendFragment(*std::make_unique<hcDSphere3D>(origin3D, 1.0).release());		// the objects take them over
    sources.appendFragment(*std::make_unique<hcDSphere3D>(origin3D, 1.0).release());
    sources.TFmodel.loadIdentity();
    sources.TFmodel.scaleHom(static_cast<float>(ssSize));
    sun.TFmodel.loadIdentity();
    sun.TFmodel.scaleHom(static_cast<float>(sunSize));
    animationPlaying = false;
}

void PFSS_visualization::initFromSynopticFITSsineLat(uint order, const char *filename)
{
    init();
    SynPhotMagfield synPhot;
    if(!synPhot.load(filename))		// an empty magnetogram's coefficients were NaN, drawn (PF10)
    {
        PRINTERR("the magnetogram '" + string(filename) + "' could not be loaded");
        return;
    }
    magfield.determineCoefficientsFromPhotMagfield(order, 2.5*r_sol, synPhot);

    sun.texContainer.rmTexture();
    sun.texContainer.addFITSTexFromFile(filename);

    sources.texContainer.rmTexture();
    sources.texContainer.addMonoTexture(char2RGBA8(255,255,255,50));

    initScene();

}

void PFSS_visualization::initFromSynopticWSO(uint order, const char *filename)
{
    std::ifstream in(filename);

    string header;
    std::getline(in, header);
    std::getline(in, header);

    const uint ntheta 		= 30;
    const uint nphi 			= 73;
    hcImageFITS img(nphi, ntheta);

    // a row: its label ("CT" and the rotation) and the 30 latitudes' values - all or none
    std::array<string, 31> row;
    const auto readRow = [&in, &row]
    {
        for(string &field : row)
            if(!(in >> field))
                return false;
        return true;
    };

    uint j=0;
    while(readRow())
    {
        if(row[0].compare(0, 2, "CT") != 0)		// reported, not exit(1) (PF9)
        {
            PRINTERR("data alignment mismatch in WSO file '" + string(filename) + "': row " + to_string(j)
                     + " begins with '" + row[0] + "', not CT");
            return;
        }
        if(j == nphi)							// a row more than the image has columns (PF9)
        {
            PRINTERR("WSO file '" + string(filename) + "' has more than " + to_string(nphi) + " rows");
            return;
        }

        for(uint i=0;i<ntheta;++i)
        {
            img(nphi - j - 1, ntheta - i - 1) = atof(row[i+1].c_str());
        }
        j++;
    }
    const string outfilename = string(filename) + ".FITS";

    img.save(outfilename);
    initFromSynopticFITSsineLat(order, outfilename.c_str());	// the loader knows WSO's bounds in sine latitude
}

void PFSS_visualization::initFromCoeffFile(const char *filename)
{
    init();
    magfield.importCoefficients(filename, true, 2.5*r_sol);

    sun.texContainer.rmTexture();
    // fetched by tools/fetch_external.sh textures; without the file the Sun is drawn plain
    sun.texContainer.addTexFromFile("../data/starSystem0/textures/sun.jpg");

    sources.texContainer.rmTexture();
    sources.texContainer.addMonoTexture(char2RGBA8(255,255,255,50));

    initScene();
}

void PFSS_visualization::compareCoeffFiles(const char *infile1, const char *infile2, const char *outfile)
{
    // read as importCoefficients reads: these were four more copies of its parser, the cut digits with them, in files
    // left open on the early returns (PF2)
    PFSSsolution_SHC_sun first, second;
    if(!first.importCoefficients(infile1, false, 2.5 * r_sol))
    {
        PRINTERR("the coefficient file '" + string(infile1) + "' could not be read");
        return;
    }
    if(!second.importCoefficients(infile2, false, 2.5 * r_sol))
    {
        PRINTERR("the coefficient file '" + string(infile2) + "' could not be read");
        return;
    }

    if(first.coeffOrder != second.coeffOrder)
    {
        PRINTERR("the coefficient files' orders do not match (" + to_string(first.coeffOrder) + ", "
                 + to_string(second.coeffOrder) + ")");
        return;
    }

    std::ofstream compFile(outfile);
    compFile << std::fixed << std::setprecision(6);

    double gAccum = 0.0;
    double hAccum = 0.0;
    const auto block = [&compFile, &first](const auto &c1, const auto &c2, double &accum)
    {
        for(uint i=0;i<=first.coeffOrder;++i)
        {
            compFile << i << " ";
            for(uint j=0;j<=i;++j)
            {
                const double error = fabs((c2[i][j]-c1[i][j])/c1[i][j]);
                compFile << error << "\t";
                if(!isnan(error))
                    accum += error;
            }
            compFile << "\n";
        }
    };
    block(first.g, second.g, gAccum);
    compFile << "\n";
    block(first.h, second.h, hAccum);

    compFile << "\nAccumulated error in g: " << gAccum << "\nAccumulated error in h: " << hAccum << "\n";
}

void PFSS_visualization::initScene()
{
    const uint numTheta 	= 10;
    const uint numPhi 	= 20;

    Vec3D temp;
    Vec3D pos;
    Vec3D temp_mag;
    Vec3D gridPos;

    appendObject(sun);

    magLines = std::make_unique<hcDObject3D[]>(1);
    magLines[0].init();
    magLines[0].texContainer.init(3);
    magLines[0].texContainer.addMonoTexture(char2RGBA8(255, 0, 0, 255)); //downward maglines
    magLines[0].texContainer.addMonoTexture(char2RGBA8(0, 255, 0, 255)); //upward maglines
    magLines[0].texContainer.addMonoTexture(char2RGBA8(255, 255, 255, 30)); //source surface


    for(uint j=0;j<=numTheta;++j)
        for(uint k=0;k<numPhi;++k)
        {
            if((j==0 || j==numTheta) && k > 0) 			// compute poles only for k=0
                break;
            bool upwards = true;
            const double theta 	= j * PI / numTheta;	// from pole to pole, the poles once: their lines are NaN (PF8)
            const double phi 	= k * 2 * PI / numPhi;
            gridPos.content[0] 	= r_sol;
            gridPos.content[1] 	= theta;
            gridPos.content[2] 	= phi;

            std::vector<Vec3D> posData(maxNumPointsPerMagLine);

            for(uint i=0;i<maxNumPointsPerMagLine;++i)
            {
                if(i==0)
                {
                    magfield.eval(gridPos, temp_mag);

                    upwards = !(temp_mag.content[0] < 0);		// a NaN field upwards, as before

                    pos = gridPos.convCoordSpher2Cart();

                    pos.scale(drawScale);
                    temp = temp_mag;
                    // parked (kept at the gate): the older form of the line below
                    //temp_mag.convertSphericalToCartesian(temp);
                    temp_mag = temp_mag.convVecSpher2Cart(gridPos.convCoordSpher2Cart());
                }
                else
                {
                    if((pos.length() / drawScale < r_sol - 1E7) || (pos.length() / drawScale > magfield.sourceSurfaceFactor * r_sol))
                    {
                        // a strip of its own for every line, from new: the object takes what it is given over, and
                        // one strip on this stack was given for every line - and freed with the object, long gone (PF7)
                        auto lineStrip = std::make_unique<hcDLineStrip3D>();
                        lineStrip->init(i, posData.data());
                        lineStrip->drawOptions.computeLighting = false;

                        const auto num = static_cast<uint>(magLines[0].appendFragment(*lineStrip.release()));
                        if(!upwards)
                            magLines[0][num].texturePointer = 0;
                        else
                            magLines[0][num].texturePointer = 1;
                        break;
                    }

                    temp = pos;
                    temp.scale(1/drawScale);
                    temp = temp.convCoordCart2Spher();
                    magfield.eval(temp, temp_mag);
                }

                if(!upwards)
                {
                    // parked (kept at the gate): the older form of the lines below
                    //temp.loadZeroes();
                    //temp.minus(temp_mag);
                    temp = -temp_mag;
                    temp_mag = temp;
                }

                posData[i] = pos;
                temp_mag.scale(0.01 / temp_mag.length());
                // parked (kept at the gate): the older form of the line below
                //pos.plus(temp_mag);
                pos	+= temp_mag;
            }
        }
    appendObject(magLines[0]);
    appendObject(sources);
}

int PFSS_visualization::loadAnimation(const char *path)
{
    numFrames 	= 1;
    lowerSS 	= 0;
    upperSS 	= 0;
    lowerOrder 	= 0;
    upperOrder 	= 0;

    std::ifstream config(string(path) + "config.cfg");

    string option, argument;
    while(config >> option >> argument)
    {
        if (option == "numFrames")
            numFrames = static_cast<uint>(atof(argument.c_str()));
        if (option == "lowerSS")
            lowerSS = atof(argument.c_str());
        if (option == "upperSS")
            upperSS = atof(argument.c_str());
        if (option == "fps")
            fps = static_cast<uint>(atof(argument.c_str()));
        if (option == "lowerOrder")
            lowerOrder = static_cast<uint>(atoi(argument.c_str()));
        if (option == "upperOrder")
            upperOrder = static_cast<uint>(atoi(argument.c_str()));
    }

    clear();
    hcScene3D::init();
    // parked (kept at the gate): the sun drawn with the animation
    //appendElement(sun);
    magLines = std::make_unique<hcDObject3D[]>(numFrames);

    for(uint i=0;i<numFrames;++i)
    {
        magLines[i].loadMesh((string(path) + "maglines" + to_string(i) + ".obj").c_str());
        magLines[i].visible = false;
        appendObject(magLines[i]);

    }

    overlay.init();
    const Vec2D ssMagScreenPos(0.38, 0.8);
    ssAnimScreenID = overlay.createAnimationScreen(ssMagScreenPos, 1.2f, 0.3f, numFrames);
    for(uint i=0;i<numFrames;++i)
    {
        overlay[static_cast<uint>(ssAnimScreenID)].texContainer.addTexFromFile((string(path) + "ssmagfield" + to_string(i) + ".fits.contour.BMP").c_str());
    }

    Fonthandler ftHandler;
    ftHandler.init("../data/Roboto-Regular.ttf", 20);

    // parked (kept at the gate): the text layer as a raw buffer, before hcImageRGBA
    //uint *textlayer;


    const float relHeight = 0.1f;
    const float relWidth = 0.5;
    const auto pixelHeight = static_cast<uint>(relHeight * windowState().heightPixelScale);
    const auto pixelWidth = static_cast<uint>(relWidth * windowState().widthPixelScale);

    const Vec2D textScreenPos(-0.65, 0.9);
    textScreenID = overlay.createAnimationScreen(textScreenPos, relWidth, relHeight, numFrames);

    // parked (kept at the gate): its allocation
    //textlayer = (uint*)malloc(sizeof(uint) * pixelHeight * pixelWidth);

    hcImageRGBA textlayer(pixelWidth, pixelHeight);

    for(uint i=0;i<numFrames;++i)
    {
        std::ostringstream label;
        if(upperSS == 0)    // animation is concerned with order of spherical functions
            label << "order: " << lowerOrder+i;
        else
            label << "R = " << std::fixed << std::setprecision(6) << lowerSS + static_cast<float>(i) * static_cast<float>(upperSS-lowerSS) / static_cast<float>(numFrames);
        const string text = label.str();

        uint reqWidth = 0;
        uint reqHeight = 0;
        ftHandler.getImgDim(text, 0, 0, reqWidth, reqHeight);
        const float reqRelHeight = static_cast<float>(reqHeight) / windowState().heightPixelScale;
        const float reqRelWidth = static_cast<float>(reqWidth) / windowState().heightPixelScale;		// the height's scale for a width (PF12, open)
        if(reqRelHeight > relHeight)
            PRINTERR("the window is too low for the label: " + to_string(relHeight) + " of " + to_string(reqRelHeight)
                     + " needed");
        if(reqRelWidth > relWidth)
            PRINTERR("the window is too narrow for the label: " + to_string(relWidth) + " of " + to_string(reqRelWidth)
                     + " needed");

        ftHandler.printTextToImage(text, char2RGBA8(255, 255, 255, 255), 0, 0, pixelWidth, pixelHeight, textlayer);
        overlay[static_cast<uint>(textScreenID)].texContainer.addTexture2D(textlayer, false);

    }
    // parked (kept at the gate): its release
    //free(textlayer);

    const Vec2D contourPosProj(0.38, 0.5);
    contourProjScreenID = overlay.createAnimationScreen(contourPosProj, 1.2f, 0.3f, numFrames);
    for(uint i=0;i<numFrames;++i)
    {
        overlay[static_cast<uint>(contourProjScreenID)].texContainer.addTexFromFile((string(path) + "magfield25" + to_string(i) + ".fits.contour.BMP").c_str());
    }

    return 1;
}

void PFSS_visualization::exportRadialMagfieldAtHeight(float r, const char *filename) const
{
	const hcFloat dPhi 		= 2 * PI / outputwidth;
    const hcFloat dTheta 		= PI / (outputheight-1);
    // parked (kept at the gate): the image as a raw buffer, before hcImageFITS
    //hcFloat *imageData 	= new hcFloat[outputwidth * outputheight];

    hcImageFITS img(outputwidth, outputheight);

    Vec3D pos, mag;
    pos.content[0] = r;

    for(uint x=0;x<outputwidth;++x)
        for(uint y=0;y<outputheight;++y)
        {
            pos.content[1] = PI - dTheta * y;	// the first row the south pole: a FITS image's first row is its bottom
            pos.content[2] = dPhi * x;
            magfield.eval(pos, mag);
            // parked (kept at the gate): the raw buffer's pixel
            //imageData[y * outputwidth + x] = mag[0];
            img(x, y) = mag[0];
        }

    img.save(filename);

    // parked (kept at the gate): the raw buffer's release
    //delete [] imageData;
}

void PFSS_visualization::exportRadialProjectedMagfieldAtHeight(float r, const char *filename) const
{
    const hcFloat dPhi 		= 2 * PI / outputwidth;
    const hcFloat dTheta 		= PI / (outputheight-1);
    // parked (kept at the gate): the image as a raw buffer, before hcImageFITS
    //hcFloat *imageData 	= new hcFloat[outputwidth * outputheight];
    hcImageFITS img(outputwidth, outputheight);

    Vec3D pos, mag;
    pos.content[0] = magfield.sourceSurfaceFactor * r_sol;

    for(uint x=0;x<outputwidth;++x)
        for(uint y=0;y<outputheight;++y)
        {
            pos.content[1] = PI - dTheta * y;	// the first row the south pole: a FITS image's first row is its bottom
            pos.content[2] = dPhi * x;
            magfield.eval(pos, mag);
            img(x,y) = mag[0] * pow(pos[0]/r, 2);
        }

    img.save(filename);

    // parked (kept at the gate): the raw buffer's release
    //delete [] imageData;
}

void PFSS_visualization::draw(GLuint programID)
{
    hcScene3D::draw(programID);
    overlay.draw();
}
#endif









