#ifndef HCVEC_H
#define HCVEC_H

/*!	\file
 * 	\brief fixed-size vectors: the Vec template and its 2- to 5-component hcFloat specialisations
 *
 * 	Every other math type in engine/math is built on these, and about sixty files use them.
 *
 * 	\par Coordinates
 * 	A Vec3D holds whatever coordinates the caller says it holds; the conversions name both ends.
 * 	- **cartesian** (x, y, z), right-handed;
 * 	- **spherical** (r, theta, phi): theta the polar angle from +z in [0, pi], phi the azimuth from +x
 * 	  towards +y, in [0, 2 pi) as convCoordCart2Spher() returns it;
 * 	- **elliptical**, relative to a grid of src/ellipticalGrid.h, which converts them: the spherical
 * 	  coordinates of the point with the grid's ellipsoid squashed back into a sphere.
 *
 * 	The \c convCoord* functions convert a *point*. The \c convVec* functions convert a *vector at a
 * 	point* between cartesian components and the local basis there — for spherical coordinates the
 * 	gradient basis of getSphericGradientVectors(), not the unit vectors — so they take the point too.
 * 	The build defines \c RSCALE, under which that basis measures r in solar radii.
 *
 * 	\par CUDA
 * 	The header is compiled by nvcc as well: the members marked \c HC_HOST_DEVICE (engine/hcHostDevice.h)
 * 	are callable from kernels, and engine/math/hcVec.cpp is compiled with relocatable device code so
 * 	that the out-of-line ones are too. Hence the rules this file keeps: a raw array, not \c std::array
 * 	(whose accessors are not device code without \c --expt-relaxed-constexpr); no exceptions — an index
 * 	out of range is reported with \c printf and answered with component 0; no standard containers; and
 * 	trivially copyable types, so that \c cudaMemcpy and a binary read are copies.
 *
 * 	**Host only**: the coordinate conversions, the rotations and getSphericGradientVectors() compute in
 * 	long double, which CUDA does not have, so they carry no device annotation. The arithmetic, the
 * 	products, lengths and the accessors do.
 */

#include "engine/hcHostDevice.h"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <istream>
#include <ostream>
#include <type_traits>

class hcDate;

using uint = unsigned int;					/*!< \brief the project's spelling of unsigned int						*/

inline constexpr hcFloat num_eps = 1E-7;	/*!< \brief the absolute tolerance below which a coordinate counts as zero	*/


/*!	\brief a vector of \c dim components of type \c T
 * 	\tparam	dim		the number of components
 * 	\tparam	T		the component type; float, double or long double in this project
 *
 * 	A value type, and deliberately a plain one: the components are the public array \c content,
 * 	there is nothing else in the object (\c sizeof is \c dim times \c sizeof(T), which binary files
 * 	rely on), and the class follows the rule of zero, so it is trivially copyable and its
 * 	constructors are \c constexpr. A default-constructed Vec is the null vector.
 *
 * 	The derived classes add nothing to the data either. Nothing here is virtual: a Vec is never
 * 	deleted through a pointer to its base. The arithmetic operators return the base type, which the
 * 	derived classes convert from implicitly.
 */
template<uint dim, class T>
class Vec{
public:

      T content[dim]{};						/*!< \brief elements of the vector, zero unless set			*/

      Vec() = default;						/*!< \brief the null vector									*/

      /*!	\brief converts from another element type, component by component
       * 	\tparam	S		the other vector's element type
       * 	\param	other	the vector to convert
       * 	Implicit on purpose, like the conversions of the derived classes: see Vec2D.
       */
template<class S>
      HC_HOST_DEVICE constexpr Vec(const Vec<dim, S>& other);

      /*!	\brief a component, writable
       * 	\param	n	the index, 0 to dim-1
       * 	\return a reference to component \c n
       * 	\warning An index past the end prints an error and returns a reference to component 0, so a write
       * 			 lands there. Device-callable code cannot throw; checking is the caller's job.
       */
      HC_HOST_DEVICE T& operator()(uint n);

      /*!	\brief a component, by value
       * 	\param	n	the index, 0 to dim-1
       * 	\return component \c n; past the end, component 0 and an error printed, as for operator()
       */
      [[nodiscard]] HC_HOST_DEVICE T operator[](uint n) const;

	/*!	\brief assigns a vector of another element type, component by component
	 * 	\tparam	S		the other vector's element type
	 * 	\param	other	the vector to assign
	 * 	\return this vector
	 */
template<class S>
	HC_HOST_DEVICE Vec<dim, T> &operator=(const Vec<dim, S> &other);

      /*!	\brief multiplies every component by a scalar
       * 	\param	scale	the factor
       * 	\return this vector
       */
      HC_HOST_DEVICE Vec &operator*=(T scale);

      /*!	\brief divides every component by a scalar
       * 	\param	scale	the divisor; 0 gives infinities, unchecked
       * 	\return this vector
       */
      HC_HOST_DEVICE Vec &operator/=(T scale);

      /*!	\brief adds another vector component-wise
       * 	\param	other	the vector to add
       * 	\return this vector
       */
      HC_HOST_DEVICE Vec &operator+=(const Vec &other);

      /*!	\brief subtracts another vector component-wise
       * 	\param	other	the vector to subtract
       * 	\return this vector
       */
      HC_HOST_DEVICE Vec &operator-=(const Vec &other);

      /*!	\brief the negated vector
       * 	\return a copy with every component negated
       */
      [[nodiscard]] HC_HOST_DEVICE Vec operator-() const;

      /*!	\brief exact, component-wise equality
       * 	\param	other	the vector to compare with
       * 	\return true when every component compares equal; see isAlmostEqual() for a tolerance
       */
      [[nodiscard]] HC_HOST_DEVICE bool operator==(const Vec &other) const;

      /*!	\brief equality within an absolute tolerance
       * 	\param	other	the vector to compare with
       * 	\param	eps		the largest difference allowed in any component
       * 	\return true when no component differs by more than \c eps
       */
      [[nodiscard]] HC_HOST_DEVICE bool isAlmostEqual(const Vec<dim, T> &other, T eps=1E-6) const;

      /*!	\brief scales this vector to length 1
       * 	\return this vector, for chaining
       * 	\note	A vector shorter than 1E-10 is left unchanged and an error is printed.
       */
      HC_HOST_DEVICE Vec<dim, T> &normalize();

      /*!	\brief sets every component to 0; the same as zero()	*/
      HC_HOST_DEVICE void loadZeroes();

      /*!	\brief loads the homogeneous form of a vector one dimension shorter
       * 	\param	vec		the vector; its components are copied and the last one here is set to 1
       */
      HC_HOST_DEVICE void loadHom(const Vec<dim-1, T> &vec);

      /*!	\brief the scalar (dot) product
       * 	\param	v	the other vector
       * 	\return the sum of the component products, in \c T
       */
      [[nodiscard]] HC_HOST_DEVICE T sp(const Vec &v) const;

      /*!	\brief the scalar product, accumulated in double whatever \c T is
       * 	\param	other	the other vector
       * 	\return the sum of the component products
       */
      [[nodiscard]] HC_HOST_DEVICE double sp_double(const Vec &other) const;

      /*!	\brief the euclidean distance to another point
       * 	\param	other	the other point
       * 	\return the length of the difference
       */
      [[nodiscard]] HC_HOST_DEVICE T dist(const Vec &other) const;

      /*!	\brief the euclidean length
	 * 	\return the distance from the origin
	 */
      [[nodiscard]] HC_HOST_DEVICE T length() const;

      /*!	\brief multiplies every component by a factor; the same as operator*=()
       * 	\param	factor	the factor
       */
      HC_HOST_DEVICE void scale(T factor);

      /*!	\brief sets every component to 0; the same as loadZeroes()	*/
      HC_HOST_DEVICE void zero();

      /*!	\brief whether this is the null vector, within a tolerance
	 * 	\return true when every component is within num_eps of 0
	 */
      [[nodiscard]] HC_HOST_DEVICE bool isNullVector() const;

      /*!	\brief whether every component is a finite number
	 * 	\return false when any component is NaN or infinite
	 */
      [[nodiscard]] HC_HOST_DEVICE bool isValid() const;

      /*!	\brief writes the components as raw bytes
       * 	\param	stream	where to write; should be opened in binary mode
       * 	\return true, always — the stream's state is not checked
       * 	\note	The format: \c dim values of \c T, native size and byte order, no header. importBinary()
       * 			reads it back given the same \c sizeof(T).
       */
      [[nodiscard]] bool exportBinary(std::ostream &stream) const;

      /*!	\brief reads what exportBinary() wrote
       * 	\param	stream		where to read from; should be opened in binary mode
       * 	\param	sizeofFloat	the element size the data was written with; must equal \c sizeof(T)
       * 	\return false, with nothing read, when \c sizeofFloat is not \c sizeof(T) — including the
       * 			default 0; true otherwise, without checking the stream's state
       */
      [[nodiscard]] bool importBinary(std::istream &stream, uint sizeofFloat=0);

      /*!	\brief prints the components to stdout, with printf so that device code can call it	*/
      HC_HOST_DEVICE void dump() const;
};

/*!	\brief the component-wise sum
 * 	\param	lhs		the first summand, taken by value as the result
 * 	\param	rhs		the second summand
 * 	\return a Vec of the base type; the derived classes convert from it implicitly
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE Vec<dim, T> operator+(Vec<dim, T> lhs, const Vec<dim, T> &rhs);

/*!	\brief the component-wise difference
 * 	\param	lhs		the minuend, taken by value as the result
 * 	\param	rhs		the subtrahend
 * 	\return a Vec of the base type
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE Vec<dim, T> operator-(Vec<dim, T> lhs, const Vec<dim, T> &rhs);

/*!	\brief the vector scaled
 * 	\param	lhs		the vector
 * 	\param	scale	the factor
 * 	\return a Vec of the base type
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE Vec<dim, T> operator*(Vec<dim, T> lhs, double scale);

/*!	\brief the vector scaled, factor first
 * 	\param	scale	the factor
 * 	\param	lhs		the vector
 * 	\return a Vec of the base type
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE Vec<dim, T> operator*(double scale, Vec<dim, T> lhs);

/*!	\brief the vector divided by a scalar
 * 	\param	lhs		the vector
 * 	\param	scale	the divisor
 * 	\return a Vec of the base type
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE Vec<dim, T> operator/(Vec<dim, T> lhs, double scale);

/*!	\brief the scalar product, as an operator; see Vec::sp()
 * 	\param	lhs		the first vector
 * 	\param	rhs		the second vector
 * 	\return the scalar product
 */
template<uint dim, class T>
[[nodiscard]] HC_HOST_DEVICE T operator*(const Vec<dim, T> &lhs, const Vec<dim, T> &rhs);

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template<uint dim, class T>
template<class S>
constexpr Vec<dim, T>::Vec(const Vec<dim, S>& other)
{
  for(uint i=0;i<dim;++i)
	  content[i] = static_cast<T>(other.content[i]);
}

template<uint dim, class T>
T &Vec<dim, T>::operator()(uint n)
{
	if(n < dim)
		return(content[n]);
	else
	{
		printf("ERROR: Vec::operator(): Index for vector access out of bounds (n: %u, dim: %u)\n", n, dim);
		return(content[0]);
	}
}

template<uint dim, class T>
T Vec<dim, T>::operator[](uint n) const
{
	if(n < dim)
		return(content[n]);
	else
	{
		printf("ERROR: Vec::operator[]: Index for vector access out of bounds (n: %u, dim: %u)\n", n, dim);
		return(content[0]);
	}
}

template<uint dim, class T> template<class S>
Vec<dim, T> &Vec<dim, T>::operator=(const Vec<dim, S> &other)
{

	for(uint i=0; i<dim; ++i)
		content[i] = other.content[i];

	return *this;
}

template<uint dim, class T>
Vec<dim, T> &Vec<dim, T>::operator+=(const Vec<dim, T> &other)
{
	for(uint i=0; i<dim; ++i)
		content[i] 	+= other.content[i];

	return *this;
}

template<uint dim, class T>
Vec<dim, T> &Vec<dim, T>::operator-=(const Vec<dim, T> &other)
{
	for(uint i=0; i<dim; ++i)
		content[i] 	-= other.content[i];

	return *this;
}

template<uint dim, class T>
Vec<dim, T> Vec<dim, T>::operator-() const
{
  Vec<dim, T> retval(*this);

  for(uint i=0; i<dim; ++i)
	  retval(i) = -retval[i];

  return retval;
}

template<uint dim, class T>
Vec<dim, T> &Vec<dim, T>::operator*=(T scale)
{
	for(uint i=0; i<dim; ++i)
		content[i] 	*= scale;

	return *this;
}

template<uint dim, class T>
Vec<dim, T> &Vec<dim, T>::operator/=(T scale)
{
	for(uint i=0; i<dim; ++i)
		content[i] 	/= scale;

	return *this;
}

template<uint dim, class T>
Vec<dim, T> operator+(Vec<dim, T> lhs, const Vec<dim, T> &rhs)
{
	lhs += rhs;
	return lhs;
}

template<uint dim, class T>
Vec<dim, T> operator-(Vec<dim, T> lhs, const Vec<dim, T> &rhs)
{
	lhs -= rhs;
	return lhs;
}

template<uint dim, class T>
Vec<dim, T> operator*(Vec<dim, T> lhs, double scale)
{
	lhs *= scale;
	return lhs;
}

template<uint dim, class T>
Vec<dim, T> operator*(double scale, Vec<dim, T> lhs)
{
	lhs *= scale;
	return lhs;
}

template<uint dim, class T>
Vec<dim, T> operator/(Vec<dim, T> lhs, double scale)
{
	lhs /= scale;
	return lhs;
}

template<uint dim, class T>
T operator*(const Vec<dim, T> &lhs, const Vec<dim, T> &rhs)
{
	return lhs.sp(rhs);
}

template<uint dim, class T>
bool Vec<dim, T>::operator==(const Vec<dim, T> &other) const
{
  for(uint i=0; i<dim; ++i)
	  if(content[i] != other[i])
		  return false;

  return true;
}

template<uint dim, class T>
void Vec<dim, T>::loadHom(const Vec<dim-1, T> &vec)
{
	for(uint i=0;i<dim-1; ++i)
		content[i] = vec[i];

	this->content[dim-1] = 1.0;
}

template<uint dim, class T>
bool Vec<dim, T>::isAlmostEqual(const Vec<dim, T> &other, T eps) const
{
	for(uint i=0; i<dim; ++i)
		if(fabs(content[i] - other[i]) > eps)
			return false;

	return true;
}

template<uint dim, class T>
void Vec<dim, T>::dump() const
{
	printf("Dumping hcVec (%u-dimensional):\n", dim);

	for(uint i = 0; i<dim; ++i)
		printf("%u: %E\n", i, content[i]);
	printf("\n");
}

template<uint dim, class T>
Vec<dim, T> &Vec<dim, T>::normalize()
{
	T length = this->length();

	if(length < 1E-10)
	{
		printf("ERROR! Vec::normalize: length of vector is 0!\n");
		return *this;
	}

	for(uint i=0;i<dim;++i)
		this->content[i] = this->content[i] / length;

	return *this;
}

template<uint dim, class T>
void Vec<dim, T>::loadZeroes()
{
  for(uint i=0; i<dim; ++i)
	  content[i] = 0.0;
}

template<uint dim, class T>
T Vec<dim, T>::sp(const Vec<dim, T> &v) const
{
	T result = 0.0;
	for(uint i=0; i<dim; ++i)
		result += content[i] * v.content[i];
	return result;

}

template<uint dim, class T>
double Vec<dim, T>::sp_double(const Vec<dim, T> &other) const
{
	double result = 0.0;

	for(uint i=0; i<dim; ++i)
		result += static_cast<double>(content[i]) * static_cast<double>(other.content[i]);

	return result;
}

template<uint dim, class T>
T Vec<dim, T>::dist(const Vec<dim, T> &other) const
{
	T result = 0.0f;

	for(uint i=0; i<dim; ++i)
		result += (other[i] - content[i]) * (other[i] - content[i]);

	return sqrt(result);
}

template<uint dim, class T>
T Vec<dim, T>::length() const
{
	T temp = 0.0f;
	for(uint i=0; i<dim; ++i)
		temp += content[i] * content[i];
	return sqrt(temp);
}

template<uint dim, class T>
void Vec<dim, T>::scale(T factor)
{
	for(uint i=0; i<dim; ++i)
		content[i] *= factor;
	return;
}

template<uint dim, class T>
void Vec<dim, T>::zero()
{
	for(uint i=0; i<dim; ++i)
		content[i] = 0;
}

template<uint dim, class T>
bool Vec<dim, T>::isNullVector() const
{
	for(uint i=0; i<dim; ++i)
		if(fabs(content[i]) > num_eps)
			return false;
	return true;
}

template<uint dim, class T>
bool Vec<dim, T>::isValid() const
{
	for(uint i=0; i<dim; ++i)
		if(!std::isfinite(content[i]))
			return false;

	return true;
}

template<uint dim, class T>
bool Vec<dim, T>::exportBinary(std::ostream &stream) const
{
	static_assert(std::is_trivially_copyable_v<T>, "the components are written as raw bytes");

	for(uint i=0; i<dim; ++i)
		stream.write(reinterpret_cast<const char*>(&content[i]), sizeof(T));

	return true;
}

template<uint dim, class T>
bool Vec<dim, T>::importBinary(std::istream &stream, uint sizeofFloat)
{
	static_assert(std::is_trivially_copyable_v<T>, "the components are read as raw bytes");

	if(sizeofFloat==sizeof(T))
	{
		for(uint i=0; i<dim; ++i)
			stream.read(reinterpret_cast<char*>(&content[i]), sizeof(T));
	}
	else
	{
		std::cerr << __FILE__ << ":" << __LINE__ << " sizeofFloat (" << sizeofFloat << ") != sizeof(T) (" << sizeof(T) << ") not supported.\n";
		return false;
	}
	return true;
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a two-component hcFloat vector
 *
 * 	The conversions from any Vec<2, S> are implicit **on purpose**: the arithmetic operators return
 * 	the base type Vec<2, hcFloat>, so `Vec2D c = a + b;` needs exactly this conversion, and it changes
 * 	no value. The same holds for Vec3D and Vec4D; the one conversion that is explicit is Vec4D's
 * 	homogeneous one from a Vec3D, which appends a component.
 */
class Vec2D : public Vec<2, hcFloat>{
public:

    /*!	\brief the null vector	*/
    Vec2D() = default;

    /*!	\brief a vector from its components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec2D(S x, S y)
    {
    	set(x, y);
    }

    /*!	\brief converts from any two-component Vec; implicit, see the class documentation
     * 	\param	other	the vector to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec2D(const Vec<2, S> &other) : Vec<2, hcFloat>(other) {}

    /*!	\brief assigns any two-component Vec
     * 	\param	other	the vector to assign
     * 	\return this vector
     */
template<class S>
    HC_HOST_DEVICE Vec2D &operator=(const Vec<2, S> &other)
    {
    	Vec<2, hcFloat>::operator=(other);
    	return *this;
    }

    /*!	\brief rotates counterclockwise about the origin
     * 	\param	phi		the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void rotate(S phi);

    /*!	\brief sets both components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     */
template<class S>
    HC_HOST_DEVICE constexpr void set(S x, S y)
    {
    	content[0] = static_cast<hcFloat>(x);
    	content[1] = static_cast<hcFloat>(y);
    }
};


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a three-component hcFloat vector: a point or a vector in cartesian or spherical coordinates,
 * 		   with the conversions between them
 *
 * 	See the file documentation for the coordinate conventions. Three of the conversions are defined
 * 	in engine/math/hcCoordTransform.cpp, each marked where it is declared; the elliptical ones are
 * 	src/ellipticalGrid.h's.
 */
class Vec3D : public Vec<3, hcFloat>{
public:

    /*!	\brief the null vector	*/
    Vec3D() = default;

    /*!	\brief converts from any three-component Vec; implicit, see Vec2D
     * 	\param	other	the vector to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec3D(const Vec<3, S> &other) : Vec<3, hcFloat>(other) {}

    /*!	\brief a vector from its components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     * 	\param	z	the third component
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec3D(S x, S y, S z)
    {
    	content[0] = static_cast<hcFloat>(x);
    	content[1] = static_cast<hcFloat>(y);
    	content[2] = static_cast<hcFloat>(z);
    }

    /*!	\brief assigns any three-component Vec
     * 	\param	other	the vector to assign
     * 	\return this vector
     */
template<class S>
    HC_HOST_DEVICE Vec3D &operator=(const Vec<3, S> &other)
    {
    	Vec<3, hcFloat>::operator=(other);
    	return *this;
    }

    /*!	\brief rotates about the x axis, right-handed: a quarter turn takes y to z
     * 	\param	angle	in radians; instantiated for float, double and long double
     */
template<class S>
    void rotateX(S angle);

    /*!	\brief rotates about the y axis, right-handed: a quarter turn takes z to x
     * 	\param	angle	in radians; instantiated for float, double and long double
     */
template<class S>
    void rotateY(S angle);

    /*!	\brief rotates about the z axis, right-handed: a quarter turn takes x to y
     * 	\param	angle	in radians; instantiated for float, double and long double
     */
template<class S>
    void rotateZ(S angle);

    /*!	\brief stereographic projection of this cartesian point onto the plane tangent to the unit sphere
     * 	\param	tangent	the tangent point's second and third cartesian components; its first is taken as 1
     */
    HC_HOST_DEVICE void stereoProjUnitSphere(const Vec2D &tangent);

	/*!	\brief in place: elliptical coordinates of an ellipsoid of parameter \c a to cartesian
	 * 	\param	a		the ellipsoid's axis ratio
	 * 	\param	prolate	true: z is stretched by \c a; false (oblate): x and y are
	 */
	void convertEllipticalCoordsToCartesian(hcFloat a, bool prolate);

	/*!	\brief in place: the inverse of convertEllipticalCoordsToCartesian()
	 * 	\param	a		the ellipsoid's axis ratio
	 * 	\param	prolate	whether the ellipsoid is prolate
	 */
	void convertCartesianCoordsToElliptical(hcFloat a, bool prolate);

// --------------------------------------------------------------------------------------------------------
// conversion functions
// --------------------------------------------------------------------------------------------------------
/*!	\brief this point, given in spherical coordinates, in cartesian ones
 * 	\return (x, y, z); a radius below num_eps gives the origin. Computed in long double.
 */
[[nodiscard]] Vec3D convCoordSpher2Cart() const;

/*!	\brief this point, given in cartesian coordinates, in spherical ones
 * 	\return (r, theta, phi) with phi in [0, 2 pi); a point within num_eps of the origin gives (0, 0, 0)
 */
[[nodiscard]] Vec3D convCoordCart2Spher() const;

/*!	\brief this vector, given in the spherical basis at a point, in cartesian components
 * 	\param	cartPos	the point, cartesian
 * 	\return the vector; the basis is getSphericGradientVectors()'s
 */
[[nodiscard]] Vec3D convVecSpher2Cart(const Vec3D &cartPos) const;

/*!	\brief this cartesian vector in the spherical basis at a point; inverse of convVecSpher2Cart()
 * 	\param	cartPos	the point, cartesian
 * 	\return the components in getSphericGradientVectors()'s basis, by solving the 3x3 system
 */
[[nodiscard]] Vec3D convVecCart2Spher(const Vec3D &cartPos) const;

/*!	\brief this position vector from one cartesian frame to another
 * 	\param	e1x		the source frame's first axis
 * 	\param	e1y		its second axis
 * 	\param	e1z		its third axis
 * 	\param	e2x		the destination frame's first axis
 * 	\param	e2y		its second axis
 * 	\param	e2z		its third axis
 * 	\return the components in the destination frame, by the matrix of direction cosines
 * 	\note	The axes need not be unit length; they are normalised here, which is why they are taken
 * 			by value. Both frames should be orthogonal.
 */
[[nodiscard]] HC_HOST_DEVICE Vec3D convCoordCart2Cart(Vec3D e1x, Vec3D e1y, Vec3D e1z, Vec3D e2x, Vec3D e2y, Vec3D e2z) const;

/*!	\brief a vector from heliocentric Aries ecliptic (SPICE's ECLIPJ2000) to geocentric solar ecliptic
 * 	\param	date	the instant, which fixes the GSE frame
 * 	\return the vector in GSE
 * 	\note	Defined in engine/math/hcCoordTransform.cpp, through SPICE.
 */
[[nodiscard]] Vec3D convVecHAE2GSE(const hcDate &date) const;

/*!	\brief a vector from geocentric solar ecliptic to heliocentric Aries ecliptic; inverse of convVecHAE2GSE()
 * 	\param	date	the instant
 * 	\return the vector in HAE
 * 	\note	Defined in engine/math/hcCoordTransform.cpp.
 */
[[nodiscard]] Vec3D convVecGSE2HAE(const hcDate &date) const;

/*!	\brief a vector from HAE to the frame of a solar-wind parcel, following the Parker spiral
 * 	\param	pos_HAE_c	the parcel's position, HAE cartesian, in m
 * 	\param	swSpeed		the solar wind speed, in m/s
 * 	\param	lowerR		the radius it was emitted at (source surface or photosphere), in m
 * 	\param	date		the instant
 * 	\return the vector in the solar-wind frame
 * 	\note	Defined in engine/math/hcCoordTransform.cpp.
 */
[[nodiscard]] Vec3D convVecHAE2SW(const Vec3D &pos_HAE_c, hcFloat swSpeed, hcFloat lowerR, const hcDate &date) const;


// --------------------------------------------------------------------------------------------------------
// conversion functions end
// --------------------------------------------------------------------------------------------------------

    /*!	\brief in place: a spherical point in a rotated spherical system
     * 	\param	theta	polar angle of the new pole in the old system
     * 	\param	phi		its azimuth
     * 	The point's azimuth is shifted by \c -phi and the sphere turned by \c -theta about y, so that the
     * 	direction (theta, phi) becomes the new pole. The radius is kept. Instantiated for float, double and
     * 	long double.
     */
template<class S>
    void transformSphericalCoordSystem(S theta, S phi);

    /*!	\brief in place: the inverse of transformSphericalCoordSystem() — **given the negated angles**
     * 	\param	theta	the negated polar angle passed to the forward transform
     * 	\param	phi		the negated azimuth passed to it
     * 	\note	`p.transformSphericalCoordSystem(t, f); p.transformSphericalCoordSystemBack(-t, -f);`
     * 			restores \c p. With the angles as given to the forward transform it is not an inverse.
     */
template<class S>
    void transformSphericalCoordSystemBack(S theta, S phi);

    /*!	\brief the cross product this x v, into an existing vector
     * 	\param	v		the right-hand factor
     * 	\param	res		receives the product; may be this vector or \c v
     */
    HC_HOST_DEVICE void cp(const Vec3D &v, Vec3D &res) const;

    /*!	\brief the cross product this x other
     * 	\param	other	the right-hand factor
     * 	\return the product
     */
    [[nodiscard]] HC_HOST_DEVICE Vec3D cp(const Vec3D &other) const;

    /*!	\brief the angle between two vectors, from the arccosine of their normalised scalar product
     * 	\param	other	the other vector
     * 	\return the angle in [0, pi]; NaN if either vector is null
     * 	\note	The cosine is clamped to [-1, 1]: rounding would otherwise make it NaN for parallel vectors.
     * 			getAngle2() is better conditioned for small angles.
     */
    [[nodiscard]] HC_HOST_DEVICE hcFloat getAngle(const Vec3D &other) const;

    /*!	\brief the angle between two vectors, as atan2(|a x b|, a . b)
     * 	\param	other	the other vector
     * 	\return the angle in [0, pi]; accurate also for nearly parallel vectors
     */
    [[nodiscard]] HC_HOST_DEVICE hcFloat getAngle2(const Vec3D &other) const;

    /*!	\brief prints this spherical point to stdout: r in solar radii, theta and phi in units of pi	*/
    HC_HOST_DEVICE void dumpSphericalCoords() const;

};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
/*!	\brief a four-component hcFloat vector: a homogeneous 3D point, or a 2D vertex with its texture
 * 		   coordinates (see setPos() and setTex())
 */
class Vec4D : public Vec<4, hcFloat>{
public:

    /*!	\brief the null vector	*/
    Vec4D() = default;

    /*!	\brief the homogeneous form of a point: (x, y, z, 1)
     * 	\param	other	the point
     * 	Explicit, unlike the other conversions: it does not preserve the value, it appends to it.
     */
    HC_HOST_DEVICE constexpr explicit Vec4D(const Vec3D &other)
    {
    	set(other.content[0], other.content[1], other.content[2], static_cast<hcFloat>(1));
    }

    /*!	\brief converts from any four-component Vec; implicit, see Vec2D
     * 	\param	other	the vector to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec4D(const Vec<4, S> &other) : Vec<4, hcFloat>(other) {}

    /*!	\brief a vector from its components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     * 	\param	z	the third component
     * 	\param	w	the fourth component
     */
template<class S>
    HC_HOST_DEVICE constexpr Vec4D(S x, S y, S z, S w)
    {
    	set(x, y, z, w);
    }

    /*!	\brief assigns any four-component Vec
     * 	\param	other	the vector to assign
     * 	\return this vector
     */
template<class S>
    HC_HOST_DEVICE Vec4D &operator=(const Vec<4, S> &other)
    {
    	Vec<4, hcFloat>::operator=(other);
    	return *this;
    }

    /*!	\brief sets all four components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     * 	\param	z	the third component
     * 	\param	w	the fourth component
     */
template<class S>
    HC_HOST_DEVICE constexpr void set(S x, S y, S z, S w)
    {
    	content[0] = static_cast<hcFloat>(x);
    	content[1] = static_cast<hcFloat>(y);
    	content[2] = static_cast<hcFloat>(z);
    	content[3] = static_cast<hcFloat>(w);
    }

    /*!	\brief sets the first two components: a 2D vertex position
     * 	\param	x	the first component
     * 	\param	y	the second component
     */
template<class S>
    HC_HOST_DEVICE constexpr void setPos(S x, S y)
    {
    	content[0] = static_cast<hcFloat>(x);
    	content[1] = static_cast<hcFloat>(y);
    }

    /*!	\brief sets the last two components: a 2D vertex's texture coordinates
     * 	\param	u	the third component
     * 	\param	v	the fourth component
     */
template<class S>
    HC_HOST_DEVICE constexpr void setTex(S u, S v)
    {
    	content[2] = static_cast<hcFloat>(u);
    	content[3] = static_cast<hcFloat>(v);
    }
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Vec5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
/*!	\brief a five-component hcFloat vector	*/
class Vec5D : public Vec<5, hcFloat>{
public:

    /*!	\brief the null vector	*/
    Vec5D() = default;

    /*!	\brief a vector from its components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     * 	\param	z	the third component
     * 	\param	u	the fourth component
     * 	\param	v	the fifth component
     */
    template<class S>
    constexpr Vec5D(S x, S y, S z, S u, S v)
    {
    	set(x, y, z, u, v);
    }

    /*!	\brief sets all five components, converted to hcFloat
     * 	\param	x	the first component
     * 	\param	y	the second component
     * 	\param	z	the third component
     * 	\param	u	the fourth component
     * 	\param	v	the fifth component
     */
    template<class S>
    constexpr void set(S x, S y, S z, S u, S v)
    {
    	content[0] = static_cast<hcFloat>(x);
    	content[1] = static_cast<hcFloat>(y);
    	content[2] = static_cast<hcFloat>(z);
    	content[3] = static_cast<hcFloat>(u);
    	content[4] = static_cast<hcFloat>(v);
    }
};

/*!	\brief the spherical basis at a point: the gradients of r, theta and phi
 * 	\param	cartPos	the point, cartesian
 * 	\param	er		receives the radial unit vector
 * 	\param	et		receives grad theta = (1/r) e_theta
 * 	\param	ep		receives grad phi = 1/(r sin theta) e_phi
 * 	With \c RSCALE defined (the build defines it) r is measured in solar radii. On the axis and at the
 * 	origin, where the gradients are undefined, cartesian unit vectors stand in. With \c SPHERICUNITVEC
 * 	defined, all three are unit vectors instead.
 */
	void getSphericGradientVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep);


#endif
