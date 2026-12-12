#ifndef HCFUNCTION_H
#define HCFUNCTION_H

/*!	\file
 * 	\brief great-circle geometry, small numeric helpers, and the Legendre functions pfss's
 * 		   spherical-harmonic solutions are evaluated with
 *
 * 	Points on a sphere are Vec3D in spherical coordinates (r, theta, phi): theta the polar angle from the
 * 	+z pole, phi the azimuth, both in radians; r in whatever length unit the caller uses.
 */

#include "engine/math/hcVec.h"

#include <span>
#include <vector>

/*!	\brief the larger of two numbers
 * 	\param	a	the first
 * 	\param	b	the second
 * 	\return	\p a if it is greater, otherwise \p b
 */
double max(double a, double b);

/*!	\brief the smaller of two numbers
 * 	\param	a	the first
 * 	\param	b	the second
 * 	\return	\p a if it is less, otherwise \p b
 */
double min(double a, double b);

/*!	\copydoc max(double, double)	*/
uint max(uint a, uint b);

/*!	\copydoc min(double, double)	*/
uint min(uint a, uint b);

/*!	\copydoc max(double, double)	*/
long double max(long double a, long double b);

/*!	\copydoc min(double, double)	*/
long double min(long double a, long double b);

/*!	\brief x squared
 * 	\param	x	the argument
 * 	\return	x * x
 */
double xsquared(double x);

/*!	\brief a scaled power of x
 * 	\param	x		the argument
 * 	\param	params	two numbers: the factor, then the exponent
 * 	\return	params[0] * x^params[1]
 */
double xpown(double x, const double *params);

/*!	\brief the identity
 * 	\param	x	the argument
 * 	\return	\p x
 */
double func_identity(double x);

/*!	\brief the length of the great arc between two points on the same sphere
 * 	\param	pos0	the first point, spherical; its radius is the sphere's and must not be 0
 * 	\param	pos1	the second point, spherical
 * 	\return	pos0's radius times the angle between them; NaN, with an error reported, when the radii differ
 * 			by more than 1% of pos0's
 */
[[nodiscard]] double distOnSphere(const Vec3D &pos0, const Vec3D &pos1);

/*!	\brief the angle between two directions, by the haversine formula
 * 	\param	pos0	the first point, spherical; its radius is ignored
 * 	\param	pos1	the second point, spherical; its radius is ignored
 * 	\return	the central angle in radians, 0 to pi: the distance on the unit sphere
 */
[[nodiscard]] double distOnUnitSphere(const Vec3D &pos0, const Vec3D &pos1);

/*!	\brief a point on the great arc between two points on the same sphere
 * 	\param	pos0	the start, spherical
 * 	\param	pos1	the end, spherical; its radius must be within 1E-5 of pos0's, relatively
 * 	\param	relPos	how far along: 0 is pos0, 1 is pos1, 0.5 the midpoint; beyond 1 the arc continues
 * 	\param	result	set to the point, spherical, on pos0's sphere; left as it was, with an error reported,
 * 					when the radii differ
 */
void getPosOnGreatArc(const Vec3D &pos0, const Vec3D &pos1, float relPos, Vec3D &result);

/*!	\brief the haversine
 * 	\param	theta	an angle, in radians
 * 	\return	(1 - cos theta) / 2, which is sin^2(theta / 2)
 */
[[nodiscard]] double haversin(double theta);

/*!	\brief the inverse haversine
 * 	\param	h	a haversine, 0 to 1; NaN outside
 * 	\return	the angle in [0, pi] whose haversine it is: 2 asin(sqrt(h))
 */
[[nodiscard]] double ahaversin(double h);

/*!	\brief n!, in floating point
 * 	\param	n	a non-negative integer, as a double
 * 	\return	n!; infinite beyond 170!
 * 	\warning a negative or non-integer \p n never reaches 0 or 1, and the recursion does not end
 */
[[nodiscard]] double factorial(double n);

/*!	\brief the generalised binomial coefficient "n over k"
 * 	\param	n	any real number
 * 	\param	k	a non-negative integer
 * 	\return	n (n - 1) ... (n - k + 1) / k!, as a running product; 1 for k = 0
 */
[[nodiscard]] hcFloat binomial(hcFloat n, uint k);

/*!	\brief a polynomial by its coefficients: factor[i] multiplies x^i
 *
 * 	The coefficient vector is never empty — except in a moved-from polynomial, which may only be assigned to
 * 	or destroyed — and its size is the order plus one. A value type: rule of zero.
 * 	LegendrePoly derives from it without a virtual destructor, and nothing deletes one through a pointer
 * 	to Polynomial.
 */
class Polynomial{
public:

    std::vector<double> factor{0.0};	/*!< \brief the coefficients, of x^0 first; not to be emptied	*/

    Polynomial() = default;				/*!< \brief the zero polynomial of order 0	*/

    /*!	\brief the zero polynomial of an order
     * 	\param	order	the order: \p order + 1 coefficients, all 0
     */
    explicit Polynomial(uint order);

    /*!	\brief a polynomial from its coefficients
     * 	\param	coefficients	of x^0 first; an empty span gives the zero polynomial of order 0
     */
    explicit Polynomial(std::span<const double> coefficients);

    /*!	\brief the order
     * 	\return	the highest power with a coefficient, zero or not: the number of coefficients minus one
     */
    [[nodiscard]] uint order() const;

    /*!	\brief sets this to the zero polynomial of an order
     * 	\param	order	the order
     */
    void init(uint order);

    /*!	\brief the value at x
     * 	\param	x	the argument
     * 	\return	the sum of factor[i] * x^i, power by power; NaN, with an error reported, when a coefficient
     * 			or a power of \p x is NaN
     */
    [[nodiscard]] double operator()(double x) const;

    /*!	\brief replaces this polynomial by its m-th derivative
     * 	\param	m	how often to differentiate; beyond the order the result is the zero polynomial of order 0
     */
    void derivative(uint m);

    /*!	\brief multiplies every coefficient
     * 	\param	scale	the factor
     */
    void scale(double scale);

    /*!	\brief prints the order and the terms to stdout	*/
    void dump() const;
};

/*!	\brief the Legendre polynomial P_l, as its coefficients
 *
 * 	\warning The coefficients alternate in sign and grow like 2^l, so evaluating them cancels: against the
 * 			 three-term recurrence P_l is off by 1.5E-10 at l = 20, 1E-6 at 30, 6E-3 at 40 and 1E5 at 60,
 * 			 and past l = 85 the factorials behind the coefficients overflow (F2 in refactor/BUGS.md).
 */
class LegendrePoly : public Polynomial{
public:

    LegendrePoly();								/*!< \brief P_0 = 1	*/

    /*!	\brief P_l
     * 	\param	order	l, the degree
     */
    explicit LegendrePoly(uint order);

    /*!	\brief sets this to P_l — hiding Polynomial::init(), which would set the zero polynomial
     * 	\param	order	l, the degree; a coefficient the overflowing factorials make NaN is reported
     */
    void init(uint order);
};


/*!	\brief the associated Legendre function P_l^m(x) = (1 - x^2)^(m/2) d^m/dx^m P_l(x)
 *
 * 	**Without** the Condon-Shortley phase (-1)^m that many references, Wikipedia among them, include.
 * 	Kept as the m-th and (m+1)-th derivatives of P_l, as polynomials, for the value and the theta
 * 	derivative. m > l gives the zero function.
 *
 * 	\warning getDeriv() is NaN at the poles (theta = 0, pi) for m = 0 (F1 in refactor/BUGS.md), and the
 * 			 accuracy falls with the degree as LegendrePoly's does: relative to the function's size, 4E-14
 * 			 at l = 9, 3E-6 at 30, 4.4E-4 at 35 (F2).
 *
 * 	Polymorphic (AssocLegendrePoly_sun), with value semantics: copies are independent. \c l and \c m are
 * 	public to read; set them only through init(), which builds the polynomials to match.
 */
class AssocLegendrePoly{
public:

    uint l = 0;				/*!< \brief the degree						*/
    uint m = 0;				/*!< \brief the order, 0 to l					*/
    LegendrePoly dmPl;		/*!< \brief d^m/dx^m P_l						*/
    LegendrePoly dm_1Pl;	/*!< \brief d^(m+1)/dx^(m+1) P_l, for getDeriv()	*/

    AssocLegendrePoly();	/*!< \brief P_0^0 = 1	*/

    /*!	\brief P_l^m
     * 	\param	degree	l
     * 	\param	order	m
     */
    explicit AssocLegendrePoly(uint degree, uint order = 0);

    /*!	\brief a copy, independent of the original
     * 	\param	other	the function to copy
     */
    AssocLegendrePoly(const AssocLegendrePoly &other) = default;

    /*!	\brief a move
     * 	\param	other	the function to move from; afterwards only to be assigned to or destroyed
     */
    AssocLegendrePoly(AssocLegendrePoly &&other) noexcept = default;

    virtual ~AssocLegendrePoly() = default;	/*!< \brief virtual: a base class	*/

    /*!	\brief copy assignment
     * 	\param	other	the function to copy
     * 	\return	this function
     */
    AssocLegendrePoly &operator=(const AssocLegendrePoly &other) = default;

    /*!	\brief move assignment
     * 	\param	other	the function to move from
     * 	\return	this function
     */
    AssocLegendrePoly &operator=(AssocLegendrePoly &&other) noexcept = default;

    /*!	\brief the value
     * 	\param	x	the argument, cos(theta), in [-1, 1]
     * 	\return	P_l^m(x)
     */
    [[nodiscard]] virtual hcFloat operator()(hcFloat x) const;

    /*!	\brief sets this to P_l^m
     * 	\param	degree	l
     * 	\param	order	m
     */
    void init(uint degree, uint order);

    /*!	\brief the derivative with respect to theta
     * 	\param	theta	the polar angle, in radians
     * 	\return	d/dtheta P_l^m(cos theta) = m cos(theta) sin^(m-1)(theta) P_l^(m)(cos theta)
     * 			- sin^(m+1)(theta) P_l^(m+1)(cos theta); NaN at the poles for m = 0
     */
    [[nodiscard]] virtual hcFloat getDeriv(hcFloat theta) const;

    /*!	\brief prints l, m and the polynomial to stdout	*/
    void dump() const;
};

/*!	\brief the Schmidt semi-normalised associated Legendre function, Xudong Sun's convention for WSO data
 *
 * 	sqrt(q (l-m)! / (l+m)!) P_l^m, with q = 1 for m = 0 and 2 otherwise; value and derivative both scaled.
 * 	The functions the Wilcox Solar Observatory's harmonic coefficients are defined with.
 */
class AssocLegendrePoly_sun : public AssocLegendrePoly{
public:

    using AssocLegendrePoly::AssocLegendrePoly;

    /*!	\brief the value
     * 	\param	x	the argument, cos(theta), in [-1, 1]
     * 	\return	the normalised P_l^m(x)
     */
    [[nodiscard]] hcFloat operator()(hcFloat x) const override;

    /*!	\brief the derivative with respect to theta
     * 	\param	theta	the polar angle, in radians
     * 	\return	the normalised d/dtheta P_l^m(cos theta); NaN at the poles for m = 0
     */
    [[nodiscard]] hcFloat getDeriv(hcFloat theta) const override;

private:

    /*!	\brief sqrt(q (l-m)! / (l+m)!)	*/
    [[nodiscard]] hcFloat normalisation() const;
};

#endif
