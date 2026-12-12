#include "engine/math/hcFunction.h"
#include "engine/hcTools.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

long double max(long double a, long double b)
{
    return a > b ? a : b;
}

long double min(long double a, long double b)
{
    return a < b ? a : b;
}

double max(double a, double b)
{
    return a > b ? a : b;
}

double min(double a, double b)
{
    return a < b ? a : b;
}

uint max(uint a, uint b)
{
    return a > b ? a : b;
}

uint min(uint a, uint b)
{
    return a < b ? a : b;
}

double distOnSphere(const Vec3D &pos0, const Vec3D &pos1)
{
    constexpr float sameSphere = 1E-2f;     // radii within 1% of pos0's count as the same sphere

    if(std::fabs(pos0[0] - pos1[0]) / pos0[0] > sameSphere)
    {
        PRINTERR("the points lie on different spheres: r0 = " + toStr(pos0[0]) + ", r1 = " + toStr(pos1[0]));
        return std::numeric_limits<double>::quiet_NaN();
    }

    return pos0[0] * distOnUnitSphere(pos0, pos1);
}

double distOnUnitSphere(const Vec3D &pos0, const Vec3D &pos1)
{
    const double theta1   = pos0[1];
    const double theta2   = pos1[1];
    const double phi1     = pos0[2];
    const double phi2     = pos1[2];

    // the haversine formula
    const double h        = haversin(theta1-theta2) + std::sin(theta1) * std::sin(theta2) * haversin(phi2-phi1);
    return ahaversin(h);
}

void getPosOnGreatArc(const Vec3D &pos0, const Vec3D &pos1, float relPos, Vec3D &result)
{
    constexpr hcFloat sameSphere = 1E-5;    // relative to pos0's radius
    const hcFloat theta = pos0[1];
    const hcFloat phi   = pos0[2];

    if(std::fabs(pos0[0]-pos1[0]) > sameSphere * pos0[0])
    {
        PRINTERR("the points lie on different spheres: r0 = " + toStr(pos0[0]) + ", r1 = " + toStr(pos1[0]));
        return;
    }

    // turn the sphere so that pos0 is its pole: the arc is then a meridian, walked a fraction of the way down
    Vec3D pos1transform(pos1);
    pos1transform.transformSphericalCoordSystem(theta, phi);

    const hcFloat theta1 = pos1transform[1] * relPos;
    const hcFloat phi1   = pos1transform[2];

    result = Vec3D(pos0[0], theta1, phi1);
    result.transformSphericalCoordSystemBack(-theta, -phi);
}

double haversin(double theta)
{
    return (1 - std::cos(theta)) / 2.0;
}

double ahaversin(double h)
{
    return 2 * std::asin(std::sqrt(h));
}

double xsquared(double x)
{
    return x*x;
}

double xpown(double x, const double *params)
{
    return params[0] * std::pow(x, params[1]);
}

double func_identity(double x)
{
    return x;
}

double factorial(double n)
{
    if(n==0 || n==1 )
        return 1;
    else
        return(n*factorial(n-1));
}

hcFloat binomial(hcFloat n, uint k)
{
	hcFloat retval = 1.0;

	for(uint i=1; i<=k; ++i)
		retval *= (n+1.0-i) / i;

	return retval;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Polynomial
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Polynomial::Polynomial(uint order) :
    factor(order + 1, 0.0)
{}

Polynomial::Polynomial(std::span<const double> coefficients) :
    factor(coefficients.begin(), coefficients.end())
{
    if(factor.empty())
        factor.push_back(0.0);
}

uint Polynomial::order() const
{
    return static_cast<uint>(factor.size() - 1);
}

double Polynomial::operator()(double x) const
{
    double result = 0.0;

    for(uint i=0; i<=order(); ++i)
    {
        const double power = std::pow(x, static_cast<double>(i));
        if(std::isnan(factor[i]) || std::isnan(power))
        {
            PRINTERR("NaN in term " + std::to_string(i) + ": factor " + toStr(factor[i]) + ", x " + toStr(x));
            return std::numeric_limits<double>::quiet_NaN();
        }
        result += factor[i] * power;
    }

    return result;
}

void Polynomial::init(uint order)
{
    factor.assign(order + 1, 0.0);
}

void Polynomial::derivative(uint m)
{
    if (m>order())
    {
        init(0);
        return;
    }

    for(uint k=0; k<m; ++k)
    {
        for(uint i=0; i<order(); ++i)
            factor[i] = factor[i+1] * (i+1);
        factor.pop_back();
    }
}

void Polynomial::scale(double scale)
{
    for(double &f : factor)
        f *= scale;
}

void Polynomial::dump() const
{
    printf("Dumping polynomial of order %u:\nP(x) = ", order());
    for(uint i=0; i<=order(); ++i)
        printf("%E * x^%u + ", factor[i], i);
    printf("\n");
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          LegendrePoly
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


LegendrePoly::LegendrePoly() :
    LegendrePoly(0)
{}

LegendrePoly::LegendrePoly(uint order)
{
	init(order);
}

void LegendrePoly::init(uint order)
{
	Polynomial::init(order);

	for(uint i=0; i<=order/2; ++i)
	{
		const hcFloat sign 	= i%2==0 ? 1.0 : -1.0;
		factor[order-2*i] 	= sign * factorial(2*order-2*i) / (factorial(i) * factorial(order-i) * factorial(order-2*i));

		if(std::isnan(factor[order-2*i]))
			PRINTERR("coefficient " + std::to_string(order-2*i) + " of P_" + std::to_string(order)
					 + " is NaN: (2l)! = " + toStr(factorial(2*order-2*i)) + " has overflowed");
	}

	scale(1.0/std::pow(2.0,order));
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Associated Legendre Polynomials (conventional)
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


AssocLegendrePoly::AssocLegendrePoly() :
	AssocLegendrePoly(0, 0)
{}

AssocLegendrePoly::AssocLegendrePoly(uint degree, uint order)
{
    init(degree, order);
}

hcFloat AssocLegendrePoly::operator ()(hcFloat x) const
{
	return std::pow(1.0-x*x, m/2.0) * dmPl(x);
}

void AssocLegendrePoly::init(uint degree, uint order)
{
	dmPl.init(degree);
	dmPl.derivative(order);
	dm_1Pl = dmPl;
	dm_1Pl.derivative(1);
	l = degree;
	m = order;
}

hcFloat AssocLegendrePoly::getDeriv(hcFloat theta) const
{
	const auto mMinus1 = static_cast<hcFloat>(static_cast<int>(m) - 1);
	const auto mPlus1  = static_cast<hcFloat>(m + 1);
	return std::cos(theta) * m * std::pow(std::sin(theta), mMinus1) * dmPl(std::cos(theta))
		 - std::pow(std::sin(theta), mPlus1) * dm_1Pl(std::cos(theta));
}

void AssocLegendrePoly::dump() const
{
	printf("AssocLegendrePoly_conv::dump l: %u, m: %u, dmPl:\n", l, m);
	dmPl.dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Associated Legendre Polynomials (Sun)
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


hcFloat AssocLegendrePoly_sun::normalisation() const
{
	const hcFloat q = m==0 ? 1.0 : 2.0;
	return std::sqrt(q * factorial(l-m) / factorial(l+m));
}

hcFloat AssocLegendrePoly_sun::operator ()(hcFloat x) const
{
	return normalisation() * AssocLegendrePoly::operator ()(x);
}

hcFloat AssocLegendrePoly_sun::getDeriv(hcFloat theta) const
{
	const auto mMinus1 = static_cast<hcFloat>(static_cast<int>(m) - 1);
	const auto mPlus1  = static_cast<hcFloat>(m + 1);
	const hcFloat term1	  = m * std::cos(theta) * std::pow(std::sin(theta), mMinus1) * dmPl(std::cos(theta));
	const hcFloat term2	  = std::pow(std::sin(theta), mPlus1) * dm_1Pl(std::cos(theta));
	return normalisation() * (term1 - term2);
}
