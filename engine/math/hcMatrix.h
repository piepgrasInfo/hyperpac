#ifndef HCMATRIX_H
#define HCMATRIX_H

/*!	\file
 * 	\brief fixed-size matrices: the Matrix template, square MatrixNxN, and the 2x2 to 5x5 transforms
 *
 * 	\par Conventions
 * 	- entries are stored **row by row**: entry (i, j) is \c content[i*cols + j];
 * 	- a matrix acts on a **column vector** from the left, \c M * v;
 * 	- rotations are **right-handed**, the convention Vec3D::rotateX() and friends share;
 * 	- the transform-building members — rotatex(), translate(), scaleAllDim() — **premultiply**:
 * 	  the new transform is applied after the existing one;
 * 	- a homogeneous transform of n-dimensional space is (n+1)x(n+1), its translation in the last
 * 	  column and its last row 0 ... 0 1.
 *
 * 	\par CUDA
 * 	As engine/math/hcVec.h: the members marked \c HC_HOST_DEVICE are callable from kernels, and
 * 	engine/math/hcMatrix.cpp is compiled by nvcc with relocatable device code. The members that use
 * 	long double trigonometry — the rotations, the Euler and axis-angle matrices, the spherical basis
 * 	matrices, rotateAtoB() — are host only: CUDA has no long double math.
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcVec.h"

#ifdef GUI
#include <assimp/scene.h>
#endif

#include <cmath>
#include <cstdio>
#include <type_traits>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Matrix
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a matrix of \c rows x \c cols entries of type \c T
 * 	\tparam	rows	the number of rows
 * 	\tparam	cols	the number of columns
 * 	\tparam	T		the entry type; float, double or long double in this project
 *
 * 	A plain value type, like Vec: the public array \c content is the whole object, the class
 * 	follows the rule of zero and is trivially copyable, and a default-constructed Matrix is the
 * 	zero matrix. Nothing is virtual; a Matrix is never deleted through a pointer to a base.
 */
template<uint rows, uint cols, class T>
class Matrix{
public:

	/*!	\brief the entries, row by row: entry (i, j) is \c content[i*cols + j]	*/
	T content[rows * cols]{};

	/*!	\brief the zero matrix	*/
	Matrix() = default;

	/*!	\brief converts from another element type, entry by entry
	 * 	\tparam	S		the other matrix's element type
	 * 	\param	other	the matrix to convert
	 */
template<class S>
	HC_HOST_DEVICE constexpr Matrix(const Matrix<rows, cols, S> &other);

	/*!	\brief a matrix whose first two columns are the given vectors, the rest zero
	 * 	\param	v1	the first column
	 * 	\param	v2	the second column
	 */
	HC_HOST_DEVICE Matrix(const Vec<rows, T> &v1, const Vec<rows, T> &v2);


	/*!	\brief a matrix whose first three columns are the given vectors, the rest zero
	 * 	\param	v1	the first column
	 * 	\param	v2	the second column
	 * 	\param	v3	the third column
	 */
	HC_HOST_DEVICE Matrix(const Vec<rows, T> &v1, const Vec<rows, T> &v2, const Vec<rows, T> &v3);

	/*!	\brief assigns a matrix of another element type, entry by entry
	 * 	\tparam	S		the other matrix's element type
	 * 	\param	other	the matrix to assign
	 * 	\return this matrix
	 */
template<class S>
	HC_HOST_DEVICE Matrix<rows, cols, T> &operator=(const Matrix<rows, cols, S> &other);

    /*!	\brief multiplies every entry by a scalar
     * 	\param	scale	the factor
     * 	\return this matrix
     */
    HC_HOST_DEVICE Matrix &operator*=(T scale);

    /*!	\brief divides every entry by a scalar
     * 	\param	scale	the divisor
     * 	\return this matrix
     */
    HC_HOST_DEVICE Matrix &operator/=(T scale);

    /*!	\brief adds another matrix entry-wise
     * 	\param	other	the matrix to add
     * 	\return this matrix
     */
    HC_HOST_DEVICE Matrix &operator+=(const Matrix<rows, cols, T> &other);

    /*!	\brief subtracts another matrix entry-wise
     * 	\param	other	the matrix to subtract
     * 	\return this matrix
     */
    HC_HOST_DEVICE Matrix &operator-=(const Matrix<rows, cols, T> &other);

    /*!	\brief the matrix applied to a column vector
     * 	\param	vec		the vector
     * 	\return this * vec
     */
    [[nodiscard]] HC_HOST_DEVICE Vec<rows, T> operator*(const Vec<cols, T> &vec) const;

	/*!	\brief an entry, writable
	 * 	\param	i	the row
	 * 	\param	j	the column
	 * 	\return a reference to entry (i, j); the indices are not checked
	 */
	HC_HOST_DEVICE T  &operator()(uint i, uint j);

	/*!	\brief an entry, by value
	 * 	\param	i	the row
	 * 	\param	j	the column
	 * 	\return entry (i, j); the indices are not checked
	 */
	[[nodiscard]] HC_HOST_DEVICE T operator()(uint i, uint j) const;

	/*!	\brief an entry by its position in \c content
	 * 	\param	n	the row-major index, i*cols + j
	 * 	\return the entry; the index is not checked
	 */
	[[nodiscard]] HC_HOST_DEVICE T operator[](uint n) const;

	/*!	\brief an entry, by value; the same as the const operator()()
	 * 	\param	i	the row
	 * 	\param	j	the column
	 * 	\return entry (i, j)
	 */
	[[nodiscard]] HC_HOST_DEVICE T getElement(uint i, uint j) const;

	/*!	\brief loads the identity
	 * 	\note	A matrix that is not square is left unchanged and an error is printed.
	 */
	HC_HOST_DEVICE void loadIdentity();

	/*!	\brief loads the zero matrix	*/
	HC_HOST_DEVICE void loadZeroes();

	/*!	\brief loads the homogeneous translation by a vector: the identity with \c vec in the last column
	 * 	\param	vec		the translation
	 */
	HC_HOST_DEVICE void loadTransMat(const Vec<rows-1, T> &vec);

	/*!	\brief exchanges two rows
	 * 	\param	i	one row
	 * 	\param	j	the other
	 */
	HC_HOST_DEVICE void switchRows(uint i, uint j);

	/*!	\brief adds a multiple of one row to another
	 * 	\param	dest	the row that changes
	 * 	\param	source	the row added
	 * 	\param	scale	the multiple
	 */
	HC_HOST_DEVICE void addRow(uint dest, uint source, T scale);

	/*!	\brief multiplies every entry by a scalar; the same as operator*=()
	 * 	\param	scale	the factor
	 */
	HC_HOST_DEVICE void scale(T scale);

	/*!	\brief multiplies one row by a scalar
	 * 	\param	row		the row; one that does not exist is reported and nothing changes
	 * 	\param	scale	the factor
	 */
	HC_HOST_DEVICE void scaleRow(uint row, T scale);

	/*!	\brief solves the linear system this matrix is the augmented form of, by Gaussian elimination
	 * 	\param	result	receives the solution when there is exactly one
	 * 	\return 1 for a unique solution, in \c result; 2 for infinitely many; 0 for none. \c result
	 * 			is only meaningful for 1.
	 * 	\pre	The matrix is augmented: \c cols == \c rows + 1, the last column the right-hand side.
	 * 	\note	Pivots are swapped in only when they fall below an absolute 1E-6, without partial
	 * 			pivoting; a well-conditioned system of small entries can read as singular. The matrix
	 * 			itself is not changed.
	 */
	HC_HOST_DEVICE uint solveSLE(Vec<rows, hcFloat> &result) const;

	/*!	\brief premultiplies a homogeneous translation: this = T(vec) * this
	 * 	\param	vec		the translation
	 * 	\return 1, always
	 */
	HC_HOST_DEVICE int translate(const Vec<rows-1, T> &vec);

	/*!	\brief the transposed matrix
	 * 	\return a cols x rows matrix with entry (j, i) = this (i, j)
	 */
	[[nodiscard]] HC_HOST_DEVICE Matrix<cols, rows, T> transpose() const;

	/*!	\brief prints the matrix to stdout, one row per line	*/
	HC_HOST_DEVICE void dump() const;

	/*!	\brief prints the matrix to stdout four columns at a time
	 * 	\warning For a width that does not divide by four it reads past the end of the array (M2 in
	 * 			 refactor/BUGS.md, open).
	 */
	HC_HOST_DEVICE void subdump() const;
};
//---------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------
//---			Matrix end
//---------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------

/*!	\brief the matrix product
 * 	\param	lhs		the left factor, rows1 x cols
 * 	\param	rhs		the right factor, cols x cols2
 * 	\return lhs * rhs
 */
template<uint rows1, uint cols, uint cols2, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows1, cols2, T> operator*(const Matrix<rows1, cols, T> &lhs, const Matrix<cols, cols2, T> &rhs);

/*!	\brief the matrix scaled by any arithmetic scalar
 * 	\param	lhs		the matrix
 * 	\param	rhs		the factor, converted to T
 * 	\return lhs * rhs
 */
template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator*(Matrix<rows, cols, T> lhs, U rhs);

/*!	\brief the matrix scaled by any arithmetic scalar, factor first
 * 	\param	lhs		the factor, converted to T
 * 	\param	rhs		the matrix
 * 	\return lhs * rhs
 */
template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator*(U lhs, Matrix<rows, cols, T> rhs);

/*!	\brief the matrix divided by any arithmetic scalar
 * 	\param	lhs		the matrix
 * 	\param	rhs		the divisor, converted to T
 * 	\return lhs / rhs
 */
template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator/(Matrix<rows, cols, T> lhs, U rhs);

/*!	\brief **returns rhs / lhs**, not lhs / rhs (M6, kept by decision)
 * 	\param	lhs		a scalar
 * 	\param	rhs		a matrix
 * 	\return the matrix divided by the scalar
 */
template<uint rows, uint cols, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator/(float lhs, Matrix<rows, cols, T> rhs);

/*!	\brief **returns rhs / lhs**, as the float overload (M6)
 * 	\param	lhs		a scalar
 * 	\param	rhs		a matrix
 * 	\return the matrix divided by the scalar
 */
template<uint rows, uint cols, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator/(double lhs, Matrix<rows, cols, T> rhs);

/*!	\brief declared and **defined nowhere**: a call does not link (M7, kept by decision)
 * 	\param	lhs		a scalar
 * 	\param	rhs		a matrix
 * 	\return nothing, since it does not exist
 */
template<uint rows, uint cols, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator/(long double lhs, Matrix<rows, cols, T> rhs);

/*!	\brief the entry-wise sum
 * 	\param	lhs		the first summand, taken by value as the result
 * 	\param	rhs		the second
 * 	\return lhs + rhs
 */
template<uint rows, uint cols, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator+(Matrix<rows, cols, T> lhs, const Matrix<rows, cols, T> &rhs);

/*!	\brief the entry-wise difference
 * 	\param	lhs		the minuend, taken by value as the result
 * 	\param	rhs		the subtrahend
 * 	\return lhs - rhs
 */
template<uint rows, uint cols, class T>
[[nodiscard]] HC_HOST_DEVICE Matrix<rows, cols, T> operator-(Matrix<rows, cols, T> lhs, const Matrix<rows, cols, T> &rhs);

template<uint rows, uint cols, class T>
Matrix<rows, cols, T>::Matrix(const Vec<rows, T> &v1, const Vec<rows, T> &v2)
{
	static_assert(cols >= 2, "two columns do not fit");
	for(uint i = 0; i<rows; ++i)
	{
		content[i*cols] 	= v1[i];
		content[i*cols+1] 	= v2[i];
	}

}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T>::Matrix(const Vec<rows, T> &v1, const Vec<rows, T> &v2, const Vec<rows, T> &v3)
{
	static_assert(cols >= 3, "three columns do not fit");
	for(uint i = 0; i<rows; ++i)
	{
		content[i*cols] 	= v1[i];
		content[i*cols+1] 	= v2[i];
		content[i*cols+2] 	= v3[i];
	}
}

template<uint rows, uint cols, class T>
template<class S>
constexpr Matrix<rows, cols, T>::Matrix(const Matrix<rows, cols, S> &other)
{
	for(uint i = 0; i<rows*cols; ++i)
		content[i] = static_cast<T>(other.content[i]);
}

template<uint rows, uint cols, class T>
template<class S>
Matrix<rows, cols, T> &Matrix<rows, cols, T>::operator=(const Matrix<rows, cols, S> &other){

	for(uint i = 0; i<rows*cols; ++i)
		content[i] = static_cast<T>(other.content[i]);

	return *this;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> &Matrix<rows, cols, T>::operator*=(T scale)
{
    for(uint i=0; i<rows; ++i)
        for(uint j=0; j<cols; ++j)
            this->operator()(i, j) *= scale;
    return *this;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> &Matrix<rows, cols, T>::operator/=(T scale)
{
    for(uint i=0; i<rows; ++i)
        for(uint j=0; j<cols; ++j)
            this->operator()(i, j) /= scale;
    return *this;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> &Matrix<rows, cols, T>::operator+=(const Matrix<rows, cols, T> &other)
{
    Matrix &lhs = *this;

    for(uint i=0; i<rows; ++i)
        for(uint j=0; j<cols; ++j)
            lhs(i, j) += other[i * cols + j];

    return *this;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> &Matrix<rows, cols, T>::operator-=(const Matrix<rows, cols, T> &other)
{
    Matrix &lhs = *this;

    for(uint i=0; i<rows; ++i)
        for(uint j=0; j<cols; ++j)
            lhs(i, j) -= other[i * cols + j];
    return *this;
}

template<uint rows, uint cols, class T>
Vec<rows, T> Matrix<rows, cols, T>::operator*(const Vec<cols, T> &vec) const
{
    Vec<rows, T> retval;
    for(uint i=0; i<rows; ++i)
        for(uint j=0; j<cols; ++j)
            retval(i) += content[i*cols + j] * vec.content[j];
    return retval;
}

template<uint rows, uint cols, class T>
T &Matrix<rows, cols, T>::operator()(uint i, uint j)
{
	return(content[i*cols + j]);
}

template<uint rows, uint cols, class T>
T Matrix<rows, cols, T>::operator()(uint i, uint j) const
{
	return(content[i*cols + j]);
}

template<uint rows, uint cols, class T>
T Matrix<rows, cols, T>::operator[](uint n) const
{
	return(content[n]);
}

template<uint rows, uint cols, class T>
T Matrix<rows, cols, T>::getElement(uint i, uint j) const
{
	return(content[i*cols + j]);
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::loadIdentity()
{
    if (rows!=cols)
        printf("ERROR! MATRIX::loadIdentity: Row and column number not equal!\n");
    else
    {
        for(uint i=0;i<rows;++i)
            for(uint j=0;j<cols;++j)
            	content[i*cols+j] = i==j ? 1.0 : 0.0;
    }
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::loadZeroes()
{
    for(uint i=0;i<rows;++i)
        for(uint j=0;j<cols;++j)
            content[i*cols+j] = 0.0;
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::loadTransMat(const Vec<rows-1, T> &vec)
{
	this->loadIdentity();
	for(uint i=0;i<rows-1;++i)
		content[(i+1)*cols-1] = vec.content[i];
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::switchRows(uint i, uint j)
{
	for(uint k=0; k<cols; ++k)
	{
		T temp 			= content[i*cols + k];
		content[i*cols + k] = content[j*cols + k];
		content[j*cols + k] = temp;
	}
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::addRow(uint dest, uint source, T scale)
{
	for (uint i=0; i<cols; ++i)
		content[dest*cols + i] += scale * content[source*cols+i];
}


template<uint rows, uint cols, class T>
uint Matrix<rows, cols, T>::solveSLE(Vec<rows, hcFloat> &result) const
{
	const hcFloat numeps = 1E-6;

	Matrix A(*this);

	uint i = 0;
	uint j = 0;
	while (i<rows)                    		// create triangular matrix
	{
		if (fabs(A(i, i)) < numeps)		// pivot element to small, has to be substituted
		{
			j = i+1;
			while((j < rows) && (fabs(A(j, i)) < numeps))
				++j;

			if (j < rows)                   // find some row that can be exchanged with current row
				A.switchRows(i,j);
			else                           	// there is no such row, check if SLE is unsolvable
			{
				j = i;
				while(j<cols-1 && fabs(A(i, j)) < numeps)
					++j;

				if(j < cols-1)              // ok, there is no row to be exchanged, but maybe SLE is still solvable
					++i;
				else
				{
					if (fabs(A(i, cols-1)) < numeps)
						++i;
					else                    // SLE not solvable
						return 0;
				}
			}
		}
		else
		{
			j=i+1;							// Gauss step adding a scaled row to all the others that have non-0 elements in column i
			while(j<rows)
			{
				if(fabs(A(j, i)) > numeps)
					A.addRow(j, i, -A(j,i) / A(i,i));
				++j;
			}
			++i;
		}
	}

	i=rows-1;
	while(true)
	{
		if(fabs(A(i, i)) < numeps)
			return 2;						// SLE has infinitely many solutions
		else
		{
			result(i) = A(i, cols-1);

			for(j=rows-1; j>i; --j)
			{
				result(i) -= result[j] * A(i, j);
			}

			result(i) /= A(i, i);

			if (i == 0)
				return 1;					// unique solution found and stored in result

			--i;
		}
	}
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::scale(T scale)
{
    for(uint i=0;i<rows;++i)
        for(uint j=0;j<cols;++j)
            content[i*cols+j] *= scale;
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::scaleRow(uint row, T scale)
{
	if(row >= rows)
	{
		printf("ERROR! hcMatrix::scaleRow: Requested row (%u) outside scope (#rows: %u)\n", row, rows);
		return;
	}

    for(uint j=0;j<cols;++j)
        content[row * cols + j] *= scale;
}

template<uint rows, uint cols, class T>
int Matrix<rows, cols, T>::translate(const Vec<rows-1, T> &vec)
{
    Matrix<rows, cols, T> temp;
    temp.loadIdentity();

    for(uint i=0; i<rows-1; ++i)
        temp.content[(i+1)*cols - 1] = vec.content[i];

    *this = temp * *this;
    return 1;
}

template<uint rows, uint cols, class T>
Matrix<cols, rows, T> Matrix<rows, cols, T>::transpose() const
{
    Matrix<cols, rows, T> retval;

    for(uint i=0; i<rows; ++i)
    	for(uint j=0; j<cols; ++j)
    		retval(j,i) = this->operator ()(i, j);
    return retval;
}

template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::dump() const
{
    printf("Dumping (%u x %u)-hcMatrix:\n", rows, cols);
	for(uint i=0; i<rows; ++i)
	{
		for(uint j=0; j<cols; ++j)
			printf("%E\t",content[i*cols+j]);
		printf("\n");
	}
}

// TODO M2, left open by decision: the last block is not bounded by cols, so a width that does not divide
// by 4 reads past the end of the array on the last row. No caller.
template<uint rows, uint cols, class T>
void Matrix<rows, cols, T>::subdump() const
{
    const uint numEl 		= 4;
    uint lastCol 	= 0;
    uint i			= 0;

    while(lastCol < cols)
    {
        printf("Here comes a submatrix:\n");
        i=0;
        while(i<rows)
        {
            for(uint j=lastCol; j<lastCol+numEl; ++j)
                printf("%E\t", this->content[i*cols+j]);
            printf("\n");
            ++i;
        }
        printf("\n");
        lastCol = lastCol + numEl;
    }
}

template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
Matrix<rows, cols, T> operator*(Matrix<rows, cols, T> lhs, U rhs)
{
    lhs *= static_cast<T>(rhs);
    return lhs;
}

template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
Matrix<rows, cols, T> operator*(U lhs, Matrix<rows, cols, T> rhs)
{
    rhs *= static_cast<T>(lhs);
    return rhs;
}

template<uint rows, uint cols, class T, class U> requires std::is_arithmetic_v<U>
Matrix<rows, cols, T> operator/(Matrix<rows, cols, T> lhs, U rhs)
{
    lhs /= static_cast<T>(rhs);
    return lhs;
}

// TODO M6, kept by decision: this is lhs / rhs as rhs / lhs, the matrix divided by the scalar
template<uint rows, uint cols, class T>
Matrix<rows, cols, T> operator/(float lhs, Matrix<rows, cols, T> rhs)
{
    rhs /= lhs;
    return rhs;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> operator/(double lhs, Matrix<rows, cols, T> rhs)
{
    rhs /= lhs;
    return rhs;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> operator+(Matrix<rows, cols, T> lhs, const Matrix<rows, cols, T> &rhs){

    lhs += rhs;
    return lhs;
}

template<uint rows, uint cols, class T>
Matrix<rows, cols, T> operator-(Matrix<rows, cols, T> lhs, const Matrix<rows, cols, T> &rhs){

    lhs -= rhs;
    return lhs;
}

template<uint rows1, uint cols, uint cols2, class T>
Matrix<rows1, cols2, T> operator*(const Matrix<rows1, cols, T> &lhs, const Matrix<cols, cols2, T> &rhs){

	Matrix<rows1, cols2, T> retval;

	for(uint i=0; i<rows1; ++i)
		for(uint j=0; j<cols2; ++j)
			for(uint k=0; k<cols; ++k)
				retval(i, j) += lhs.getElement(i, k) * rhs.getElement(k, j);

	return retval;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          MatrixNxN
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


/*!	\brief a square matrix: adds the determinant, the inverse and the homogeneous transforms
 * 	\tparam	dim		the number of rows and columns
 * 	\tparam	T		the entry type
 */
template<uint dim, class T>
class MatrixNxN : public Matrix<dim, dim, T>{
public:

	/*!	\brief the zero matrix	*/
	MatrixNxN() = default;

	/*!	\brief converts from another element type
	 * 	\tparam	S		the other matrix's element type
	 * 	\param	other	the matrix to convert
	 */
template<class S>
	HC_HOST_DEVICE constexpr MatrixNxN(const MatrixNxN<dim, S> &other) : Matrix<dim, dim, T>(other) {}

	/*!	\brief the determinant, by Laplace expansion along the first column
	 * 	\return the determinant, accumulated in double whatever T is
	 */
	[[nodiscard]] HC_HOST_DEVICE double det() const;

	/*!	\brief replaces the matrix by its inverse, by Gauss–Jordan elimination
	 * 	\return 1 on success; 0 when no inverse is found, with a warning printed and the matrix unchanged
	 * 	\note	Pivots are swapped in only below an absolute num_eps, without partial pivoting.
	 */
	HC_HOST_DEVICE int invert();

	/*!	\brief loads the identity	*/
	HC_HOST_DEVICE void loadIdentity();
		/*!< \brief initializes matrix with ones on main diagonal								*/

    /*!	\brief premultiplies a scaling of every axis but the homogeneous one
     * 	\param	scale	the factor
     */
    HC_HOST_DEVICE void scaleAllDim(T scale);

	/*!	\brief scales a homogeneous transform isotropically, by dividing its last entry
	 * 	\param	scale	the factor
	 */
	HC_HOST_DEVICE void scaleHom(T scale);

	/*!	\brief multiplies row \c n: for a homogeneous transform, scales output axis \c n
	 * 	\param	n		the row; one that does not exist is reported and nothing changes
	 * 	\param	scale	the factor
	 */
	HC_HOST_DEVICE void scaleAxis(uint n, T scale);

	/*!	\brief premultiplies a rotation in one plane: axis \c a turned towards axis \c b, the other axes fixed
	 * 	\param	a		the axis turned towards \c b: afterwards (*this) e_a = cos(angle) e_a + sin(angle) e_b for the
	 * 					identity
	 * 	\param	b		the other axis of the plane
	 * 	\param	angle	in radians
	 *
	 * 	For any dimension — a homogeneous transform's plane among its first dim - 1 axes, or any other. Only rows
	 * 	\c a and \c b change. A plane that does not exist (an axis past the last, or \c a == \c b) is reported and
	 * 	nothing changes. The named rotations of Matrix5x5 are such rotations: rotateZW(phi) is rotatePlane(2, 3,
	 * 	phi), rotateXY(phi) is rotatePlane(1, 0, phi). Host only.
	 */
	void rotatePlane(uint a, uint b, T angle);

	/*!	\brief adds a translation to the last column of a homogeneous transform
	 * 	\param	v	the translation
	 * 	\note	For an affine transform (last row 0 ... 0 1) the same as Matrix::translate(), which
	 * 			premultiplies instead.
	 */
	HC_HOST_DEVICE void translate(const Vec<dim-1, T> &v);

    /*!	\brief prints the dimension, then the matrix	*/
    HC_HOST_DEVICE void dump() const;
};

/*!	\brief the product of two square matrices of possibly different element types
 * 	\param	lhs		the left factor
 * 	\param	rhs		the right factor
 * 	\return lhs * rhs, in the left factor's element type
 */
template<uint dim, class T, class S>
[[nodiscard]] HC_HOST_DEVICE MatrixNxN<dim, T> operator*(const MatrixNxN<dim, T> &lhs, const MatrixNxN<dim, S> &rhs);


template<uint dim, class T>
double MatrixNxN<dim, T>::det() const
{
    static_assert(dim >= 2, "the minor of a 1x1 matrix is a 1x1 matrix: the expansion would not end");
    if(dim == 2)
        return static_cast<double>(this->content[0]) * static_cast<double>(this->content[3])
             - static_cast<double>(this->content[1]) * static_cast<double>(this->content[2]);

    double result = 0.0;

    for(uint i = 0; i < dim; ++i)
    {
        const double sign = (i % 2 == 0) ? 1.0 : -1.0;

        // Build minor by removing row i and column 0
        MatrixNxN<dim - (dim > 2 ? 1 : 0), T> minor;
        uint c = 0;
        for(uint k = 0; k < dim; ++k)
            for(uint l = 1; l < dim; ++l)   // skip column 0
                if(k != i)
                    minor.content[c++] = this->content[k * dim + l];

        result += sign * static_cast<double>(this->content[i * dim]) * minor.det();
    }

    return result;
}


template<uint dim, class T>
int MatrixNxN<dim, T>::invert()
{
	Matrix<dim, 2*dim, T> workhorse;

	for(uint i=0;i<dim;++i)
		for(uint j=0;j<dim;++j)
			workhorse.content[i*(2*dim) + j] = this->content[i*dim+j];

	for(uint i=0;i<dim;++i)
		workhorse.content[i*(2*dim) + dim + i] = 1.0;

	uint j = 0;
	uint i = 0;
	while (i<dim)                            // create triangular matrix
	{
		if (fabs(workhorse.content[i*(2*dim) + i]) < num_eps)         // there is some diagonal element which is zero
		{
			j = i+1;
			while((j < dim) && (fabs(workhorse.content[j*(2*dim) + i]) < num_eps))
				++j;

			if (j < dim)                     // find some row that can be exchanged with current row
				workhorse.switchRows(i,j);
			else
			{
				printf("WARNING! MatrixNxN::invert: No inverse found!\n");
				return 0;
			}
		}
		else
		{
			j=0;
			while(j<dim)
			{
				if(j!=i)
				{
					if(fabs(workhorse.content[j*(2*dim) + i]) > num_eps)
						workhorse.addRow(j, i, -workhorse.content[j*(2*dim)+i] / workhorse.content[i*(2*dim)+i]);
				}
				else
					workhorse.scaleRow(i, 1 / workhorse.content[i*(2*dim)+i]);
				++j;
			}
			++i;
		}
	}

	for(i=0;i<dim;++i)
		for(j=0;j<dim;++j)
			this->content[i*dim+j] = workhorse.content[i*(2*dim) + dim + j];
	return 1;
}

template<uint dim, class T>
void MatrixNxN<dim, T>::loadIdentity(){

    for(uint i=0;i<dim;++i)
        for(uint j=0;j<dim;++j)
        {
            if(i==j)

                this->content[i*dim+j] = 1.0;
            else
                this->content[i*dim+j] = 0.0;
        }

}

template<uint dim, class T>
void MatrixNxN<dim, T>::scaleAxis(uint n, T scale){

	if(n >= dim)
        printf("ERROR! MatrixNxN::scaleAxis: Axis to be scaled (%u) does not exist (dim=%u)!\n", n, dim);
    else
        for(uint j=0; j<dim; ++j)
            this->content[n*dim+j] *= scale;
}

template<uint dim, class T>
void MatrixNxN<dim, T>::rotatePlane(uint a, uint b, T angle){

	if(a >= dim || b >= dim || a == b)
	{
		printf("ERROR! MatrixNxN::rotatePlane: plane (%u, %u) does not exist (dim=%u)!\n", a, b, dim);
		return;
	}

	const T c = static_cast<T>(std::cos(angle));
	const T s = static_cast<T>(std::sin(angle));
	for(uint j=0; j<dim; ++j)
	{
		const T rowA = this->content[a*dim+j];
		const T rowB = this->content[b*dim+j];
		this->content[a*dim+j] = c * rowA - s * rowB;
		this->content[b*dim+j] = s * rowA + c * rowB;
	}
}

template<uint dim, class T>
void MatrixNxN<dim, T>::scaleAllDim(T scale){

    MatrixNxN<dim, T> scaleMat;
    scaleMat.loadIdentity();
    for(uint i=0; i<dim-1; ++i)
        scaleMat(i, i) *= scale;

    *this = scaleMat * *this;
}

template<uint dim, class T>
void MatrixNxN<dim, T>::scaleHom(T scale){
    this->content[dim*dim-1] /= scale;
}

template<uint dim, class T>
void MatrixNxN<dim, T>::translate(const Vec<dim-1, T> &v){

	for(uint i=1; i<=dim-1; ++i)
		this->content[i*dim-1] += v.content[i-1];
}

template<uint dim, class T>
void MatrixNxN<dim, T>::dump() const{

    printf("Dumping MatrixNxN with dim %u:\n", dim);
    Matrix<dim, dim, T>::dump();
}

template<uint dim, class T, class S>
MatrixNxN<dim, T> operator*(const MatrixNxN<dim, T> &lhs, const MatrixNxN<dim, S> &rhs){

	MatrixNxN<dim, T> retval;

	for(uint i=0; i<dim; ++i)
		for(uint j=0; j<dim; ++j)
			for(uint k=0; k<dim; ++k)
				retval(i, j) += lhs.getElement(i, k) * rhs.getElement(k, j);

	return retval;
}


/*!	\brief a 2x2 hcFloat matrix, with axis scaling
 *
 * 	The conversions from any MatrixNxN of the same size are implicit **on purpose**: the product of
 * 	two square matrices is a MatrixNxN, and `Matrix2x2 m = a * b;` needs this conversion. The same
 * 	holds for the 3x3 to 5x5 classes.
 */
class Matrix2x2 : public MatrixNxN<2, hcFloat>{
public:

    /*!	\brief the zero matrix	*/
    Matrix2x2() = default;

    /*!	\brief converts from a MatrixNxN<2, S> of any element type; implicit, see the class documentation
     * 	\param	other	the matrix to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Matrix2x2(const MatrixNxN<2, S> &other) : MatrixNxN<2, hcFloat>(other) {}

    /*!	\brief assigns a MatrixNxN<2, S> of any element type
     * 	\param	other	the matrix to assign
     * 	\return this matrix
     */
template<class S>
    HC_HOST_DEVICE Matrix2x2 &operator=(const MatrixNxN<2, S> &other)
    {
    	MatrixNxN<2, hcFloat>::operator=(other);
    	return *this;
    }

    // TODO M7, kept by decision: declared, defined nowhere — a call does not link
    /*!	\brief declared and **defined nowhere**: a call does not link (M7, kept by decision)
     * 	\param	other	a 2x2 matrix
     * 	\return nothing, since it does not exist
     */
template<class S>
    HC_HOST_DEVICE Matrix2x2 &operator=(const Matrix<2, 2, S> &other);

    /*!	\brief multiplies row 0: scales output axis x
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalex(S scale)				{ scaleAxis(0, scale); }

    /*!	\brief multiplies row 1: scales output axis y
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scaley(S scale)				{ scaleAxis(1, scale); }

    /*!	\brief scales the two axes
     * 	\param	scalex	the factor for row 0
     * 	\param	scaley	the factor for row 1
     */
template<class S>
    HC_HOST_DEVICE void scale(S scalex, S scaley)	{ scaleAxis(0, scalex); scaleAxis(1, scaley); }

};

/*!	\brief a 3x3 hcFloat matrix: 3D rotations, the spherical basis, or a homogeneous 2D transform	*/
class Matrix3x3 : public MatrixNxN<3, hcFloat>{
public:

    /*!	\brief the zero matrix	*/
    Matrix3x3() = default;

    /*!	\brief converts from a MatrixNxN<3, S> of any element type; implicit, see the class documentation
     * 	\param	other	the matrix to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Matrix3x3(const MatrixNxN<3, S> &other) : MatrixNxN<3, hcFloat>(other) {}

    /*!	\brief a matrix from its three columns
     * 	\param	vec1	the first column
     * 	\param	vec2	the second column
     * 	\param	vec3	the third column
     */
template<class S>
    HC_HOST_DEVICE constexpr Matrix3x3(const Vec<3, S> &vec1, const Vec<3, S> &vec2, const Vec<3, S> &vec3)
    {
    	for(uint i=0;i<3;++i)
    	{
    		content[i*3 + 0] = static_cast<hcFloat>(vec1.content[i]);
    		content[i*3 + 1] = static_cast<hcFloat>(vec2.content[i]);
    		content[i*3 + 2] = static_cast<hcFloat>(vec3.content[i]);
    	}
    }

    /*!	\brief assigns a MatrixNxN<3, S> of any element type
     * 	\param	other	the matrix to assign
     * 	\return this matrix
     */
template<class S>
    HC_HOST_DEVICE Matrix3x3 &operator=(const MatrixNxN<3, S> &other)
    {
    	MatrixNxN<3, hcFloat>::operator=(other);
    	return *this;
    }

    /*!	\brief loads the matrix taking spherical *unit-vector* components at a point to cartesian ones
     * 	\param	cartPos	the point, cartesian
     * 	Its columns are e_r, e_theta and e_phi at the point. Unlike Vec3D::convVecSpher2Cart(), which
     * 	uses the gradient basis, these are unit vectors. Host only: it uses long double trigonometry.
     */
    void convertSphericalToCartesian(const Vec3D &cartPos);

    /*!	\brief loads the inverse — the transpose — of convertSphericalToCartesian()
     * 	\param	cartPos	the point, cartesian
     */
    void convertCartesianToSpherical(const Vec3D &cartPos);
    	/*! \brief loads the conversion matrix to convert from cartesian coords to spherical coords */

    /*!	\brief multiplies row 0: scales output axis x
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalex(S scale)								{ scaleAxis(0, scale); }

    /*!	\brief multiplies row 1: scales output axis y
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scaley(S scale)								{ scaleAxis(1, scale); }

    /*!	\brief multiplies row 2: scales output axis z
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalez(S scale)								{ scaleAxis(2, scale); }

    /*!	\brief scales the three axes
     * 	\param	scalex	the factor for row 0
     * 	\param	scaley	the factor for row 1
     * 	\param	scalez	the factor for row 2
     */
template<class S>
    HC_HOST_DEVICE void scale(S scalex, S scaley, S scalez)			{ scaleAxis(0, scalex); scaleAxis(1, scaley); scaleAxis(2, scalez); }

    /*!	\brief loads the rotation by an angle about the x axis, right-handed
     * 	\param	theta	the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void loadRotationX(S theta);

    /*!	\brief loads the rotation by an angle about the y axis, right-handed
     * 	\param	theta	the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void loadRotationY(S theta);

    /*!	\brief loads the rotation by an angle about the z axis, right-handed
     * 	\param	theta	the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void loadRotationZ(S theta);

	/*!	\brief loads the rotation by an angle about an axis (Rodrigues' formula), right-handed
	 * 	\param	axis	the axis; need not be unit length, a copy is normalised
	 * 	\param	angle	the angle in radians
	 */
template<class S>
	void rotateAroundAxis(Vec3D axis, S angle);

    /*!	\brief loads the Euler transformation of Fränz & Harper (2002), <phi, Z> * <theta, X> * <omega, Z>
     * 	\param	omega	the first angle, about z
     * 	\param	theta	the second, about x
     * 	\param	phi		the third, about z
     * 	The factors are *passive* rotations — they re-express a vector in the rotated frame — so the
     * 	result is the transpose of the active rotation Rz(phi) Rx(theta) Rz(omega). With theta = 0 it is
     * 	the rotation by -(phi + omega) about z.
     */
template<class S>
    void loadEulerTransform(S omega, S theta, S phi);

};


class hcQuaternion;
/*!	\brief a 4x4 hcFloat matrix: a homogeneous transform of 3D space	*/
class Matrix4x4 : public MatrixNxN<4, hcFloat>{
public:

    /*!	\brief the zero matrix	*/
    Matrix4x4() = default;

    /*!	\brief converts from a MatrixNxN<4, S> of any element type; implicit, see the class documentation
     * 	\param	other	the matrix to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Matrix4x4(const MatrixNxN<4, S> &other) : MatrixNxN<4, hcFloat>(other) {}

    /*!	\brief assigns a MatrixNxN<4, S> of any element type
     * 	\param	other	the matrix to assign
     * 	\return this matrix
     */
template<class S>
    HC_HOST_DEVICE Matrix4x4 &operator=(const MatrixNxN<4, S> &other)
    {
    	MatrixNxN<4, hcFloat>::operator=(other);
    	return *this;
    }

using MatrixNxN::scale;
using MatrixNxN::translate;

#ifdef GUI
    /*!	\brief copies an assimp matrix, which is row-major too
     * 	\param	mat		the matrix
     */
    HC_HOST_DEVICE void set(const aiMatrix4x4 &mat);
#endif

    /*!	\brief loads the transform of a frame: its axes as the first three columns, its origin as the last
     * 	\param	right	the frame's x axis
     * 	\param	up		its y axis
     * 	\param	back	its z axis
     * 	\param	pos		its origin
     */
    HC_HOST_DEVICE void loadTFMatrix(const Vec3D &right, const Vec3D &up, const Vec3D &back, const Vec3D &pos);

    /*!	\brief multiplies row 0: scales output axis x
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalex(S scale)								{ scaleAxis(0, scale); }

    /*!	\brief multiplies row 1: scales output axis y
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scaley(S scale)								{ scaleAxis(1, scale); }

    /*!	\brief multiplies row 2: scales output axis z
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalez(S scale)								{ scaleAxis(2, scale); }

    /*!	\brief multiplies row 3: scales output axis w
     * 	\param	scale	the factor
     */
template<class S>
    HC_HOST_DEVICE void scalew(S scale)								{ scaleAxis(3, scale); }

    /*!	\brief scales all four rows
     * 	\param	scalex	the factor for row 0
     * 	\param	scaley	the factor for row 1
     * 	\param	scalez	the factor for row 2
     * 	\param	scalew	the factor for row 3
     */
template<class S>
    HC_HOST_DEVICE void scale(S scalex, S scaley, S scalez, S scalew)
    {
    	scaleAxis(0, scalex);
    	scaleAxis(1, scaley);
    	scaleAxis(2, scalez);
    	scaleAxis(3, scalew);
    }

    /*!	\brief premultiplies the rotation about the x axis, right-handed: a quarter turn takes y to z
     * 	\param	phi		the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void rotatex(S phi);

    /*!	\brief premultiplies the rotation about the y axis, right-handed: a quarter turn takes z to x
     * 	\param	phi		the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void rotatey(S phi);

    /*!	\brief premultiplies the rotation about the z axis, right-handed: a quarter turn takes x to y
     * 	\param	phi		the angle in radians; instantiated for float, double and long double
     */
template<class S>
    void rotatez(S phi);

    /*!	\brief loads the rotation that turns the direction of a onto the direction of b
     * 	\param	a	the direction to turn from
     * 	\param	b	the direction to turn to
     * 	The identity when they are parallel; for antiparallel ones a half-turn about an axis
     * 	perpendicular to a.
     */
    void rotateAtoB(const Vec3D &a, const Vec3D &b);

    /*!	\brief premultiplies a translation, as Matrix::translate()
     * 	\param	x	the translation along x
     * 	\param	y	along y
     * 	\param	z	along z
     */
template<class S>
    HC_HOST_DEVICE void translate(S x, S y, S z)
    {
    	Matrix<4, 4, hcFloat>::translate(Vec3D(x, y, z));	// premultiplies a translation
    }

#ifdef GUI
    /*!	\brief loads scale, then rotation, then translation: T(trans) * R(rot) * S(scale)
     * 	\param	scale	the scale per axis
     * 	\param	rot		the rotation
     * 	\param	trans	the translation
     */
    HC_HOST_DEVICE void scaleRotTrans(const Vec3D &scale, const hcQuaternion &rot, const Vec3D &trans);
#endif
};


/*!	\brief a 5x5 hcFloat matrix: a homogeneous transform of 4D space, as the tesseract demo uses
 *
 * 	The six plane rotations do not share one orientation: a quarter turn in the XY, YZ and XW planes
 * 	takes the first axis to minus the second, in the XZ, YW and ZW planes to plus the second.
 */
class Matrix5x5 : public MatrixNxN<5, hcFloat>{
public:

    /*!	\brief the zero matrix	*/
    Matrix5x5() = default;

    /*!	\brief converts from a MatrixNxN<5, S> of any element type; implicit, see the class documentation
     * 	\param	other	the matrix to convert
     */
template<class S>
    HC_HOST_DEVICE constexpr Matrix5x5(const MatrixNxN<5, S> &other) : MatrixNxN<5, hcFloat>(other) {}

    /*!	\brief assigns a MatrixNxN<5, S> of any element type
     * 	\param	other	the matrix to assign
     * 	\return this matrix
     */
template<class S>
    HC_HOST_DEVICE Matrix5x5 &operator=(const MatrixNxN<5, S> &other)
    {
    	MatrixNxN<5, hcFloat>::operator=(other);
    	return *this;
    }

    /*!	\brief meant to load the transform of a 4D frame, as the 4x4 version does for 3D
     * 	\param	right	the frame's first axis
     * 	\param	up		its second
     * 	\param	back	its third
     * 	\param	over	its fourth
     * 	\param	pos		its origin
     * 	\warning It writes the last row into rows 2 and 3 and never sets row 4 (M5 in
     * 			 refactor/BUGS.md, open). No caller.
     */
    HC_HOST_DEVICE void loadTFMatrix(const Vec4D &right, const Vec4D &up, const Vec4D &back, const Vec4D &over, const Vec4D &pos);

    /*!	\brief premultiplies a rotation in the x-y plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateXY(S phi);

    /*!	\brief premultiplies a rotation in the x-z plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateXZ(S phi);

    /*!	\brief premultiplies a rotation in the y-z plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateYZ(S phi);

    /*!	\brief premultiplies a rotation in the x-w plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateXW(S phi);

    /*!	\brief premultiplies a rotation in the y-w plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateYW(S phi);

    /*!	\brief premultiplies a rotation in the z-w plane of 4D space
     * 	\param	phi		the angle in radians; instantiated for float and double
     */
template<class S>
    void rotateZW(S phi);

    // TODO M7, kept by decision: declared, defined nowhere — a call does not link
    /*!	\brief declared and **defined nowhere**: a call does not link (M7, kept by decision)
     * 	\param	x	unused
     * 	\param	y	unused
     * 	\param	z	unused
     */
template<class S>
    HC_HOST_DEVICE void translate(S x, S y, S z);
};

#endif
