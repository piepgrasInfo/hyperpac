#include "engine/math/hcVec.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcConstants.h"		// r_sol, PI
#include "engine/math/hcMath.h"		// cyclicPhi

#include <cmath>
#include <cstdio>

void getSphericGradientVectors(const Vec3D &cartPos, Vec3D &er, Vec3D &et, Vec3D &ep)
{
	const Vec3D posS		= cartPos.convCoordCart2Spher();

	hcFloat r		= posS[0];
#ifdef RSCALE
	r /= r_sol;
#endif
	const hcFloat t 		= posS[1];
	const hcFloat p 		= posS[2];

	const auto st		= static_cast<hcFloat>(sinl(t));		// long double trigonometry, as it always was
	const auto sp 		= static_cast<hcFloat>(sinl(p));
	const auto ct		= static_cast<hcFloat>(cosl(t));
	const auto cp		= static_cast<hcFloat>(cosl(p));

#ifdef SPHERICUNITVEC
	er 		= Vec3D(												   			 st*cp, 		 st*sp, 		 ct);
	et 		= r<num_eps 				? Vec3D(1.0, 0.0, 0.0) : Vec3D(			 ct*cp,			 ct*sp, 		-st);
	ep 		= r<num_eps || st<num_eps 	? Vec3D(0.0, 1.0, 0.0) : Vec3D(			-sp, 			 cp, 	hcFloat{0});
#else
	er 		= Vec3D(												   			 st*cp, 		 st*sp, 		 ct);
	et 		= r<num_eps 				? Vec3D(1.0, 0.0, 0.0) : Vec3D( 1/r		*ct*cp,	1/r		*ct*sp, 	-1/r*st);
	ep 		= r<num_eps || st<num_eps 	? Vec3D(0.0, 1.0, 0.0) : Vec3D(-1/(r*st)*sp, 	1/(r*st)*cp, 	hcFloat{0});
#endif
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

template<class S>
void Vec2D::rotate(S phi)
{
    const hcFloat temp 	= content[0];
    const auto sine 	= static_cast<hcFloat>(std::sin(phi));
    const auto cosine 	= static_cast<hcFloat>(std::cos(phi));

    content[0] = cosine * content[0] - sine * content[1];
    content[1] = sine * temp         + cosine * content[1];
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

template<class S>
void Vec3D::rotateX(S angle)
{
    Matrix4x4 rotmat;
    rotmat.loadIdentity();
    rotmat.rotatex(angle);

    Vec4D tempvec, resultvec;
    for(uint i=0;i<3;++i)
        tempvec(i) = content[i];
    tempvec(3) = 1.0;
    resultvec = rotmat * tempvec;

    for(uint i=0;i<3;++i)
        content[i] = resultvec[i];
}

template<class S>
void Vec3D::rotateY(S angle)
{
    Matrix4x4 rotmat;
    rotmat.loadIdentity();
    rotmat.rotatey(angle);

    Vec4D tempvec, resultvec;
    for(uint i=0;i<3;++i)
        tempvec(i) = content[i];
    tempvec(3) = 1.0;
    resultvec = rotmat * tempvec;

    for(uint i=0;i<3;++i)
        content[i] = resultvec[i];
}

template<class S>
void Vec3D::rotateZ(S angle)
{
    Matrix4x4 rotmat;
    rotmat.loadIdentity();
    rotmat.rotatez(angle);

    Vec4D tempvec, resultvec;
    for(uint i=0;i<3;++i)
        tempvec(i) = content[i];
    tempvec(3) = 1.0;
    resultvec = rotmat * tempvec;

    for(uint i=0;i<3;++i)
        content[i] = resultvec[i];
}

// --------------------------------------------------------------------------------------------------------
// in-situ conversion functions
// --------------------------------------------------------------------------------------------------------

void Vec3D::convertEllipticalCoordsToCartesian(hcFloat a, bool prolate)
{
	*this = this->convCoordSpher2Cart();
	if(prolate)
	{
		content[2] *= a;
	}
	else
	{
		content[0] *= a;
		content[1] *= a;
	}
}

void Vec3D::convertCartesianCoordsToElliptical(hcFloat a, bool prolate)
{
	if(prolate)
	{
		content[2] /= a;
	}
	else
	{
		content[0] /= a;
		content[1] /= a;
	}
	*this = this->convCoordCart2Spher();
}

// --------------------------------------------------------------------------------------------------------
// in-situ conversion functions end
// --------------------------------------------------------------------------------------------------------

// --------------------------------------------------------------------------------------------------------
// conversion functions
// --------------------------------------------------------------------------------------------------------

Vec3D Vec3D::convCoordSpher2Cart() const
{
	const long double r = content[0];
	const long double t = content[1];
	const long double p = content[2];

	const long double x = std::fabs(r) < num_eps ? 0.0 : r * sinl(t) * cosl(p);
	const long double y = std::fabs(r) < num_eps ? 0.0 : r * sinl(t) * sinl(p);
	const long double z = std::fabs(r) < num_eps ? 0.0 : r * cosl(t);

	return Vec3D(x, y, z);						// computed in long double, narrowed to hcFloat here
}

Vec3D Vec3D::convCoordCart2Spher() const
{
	const long double x = content[0];
	const long double y = content[1];
	const long double z = content[2];

	const long double r = std::fabs(x)<num_eps && std::fabs(y)<num_eps && std::fabs(z)<num_eps ? 0.0 : sqrtl(x*x + y*y + z*z);
	const long double t = std::fabs(x)<num_eps && std::fabs(y)<num_eps && std::fabs(z)<num_eps ? 0.0 : acosl(z/r);
	long double p = std::fabs(x)<num_eps && std::fabs(y)<num_eps && std::fabs(z)<num_eps ? 0.0 : atan2l(y, x);

	while (p < 0)
		p += 2 * PI;

	return Vec3D(r, t, p);
}

Vec3D Vec3D::convVecCart2Spher(const Vec3D &cartPos) const
{
	Vec3D er, et, ep;
	getSphericGradientVectors(cartPos, er, et, ep);

	const Vec3D vecCart = *this;

	Matrix<3,4,double> M;
	M(0,0) = er[0];	M(0,1) = et[0];	M(0,2) = ep[0]; M(0,3) = vecCart[0];
	M(1,0) = er[1];	M(1,1) = et[1];	M(1,2) = ep[1]; M(1,3) = vecCart[1];
	M(2,0) = er[2];	M(2,1) = et[2];	M(2,2) = ep[2]; M(2,3) = vecCart[2];

	// solveSLE's count of solutions is not checked: getSphericGradientVectors substitutes unit
	// vectors at the origin and on the axis, so the basis is never degenerate
	Vec3D retval;
	(void)M.solveSLE(retval);

	return retval;
}

Vec3D Vec3D::convVecSpher2Cart(const Vec3D &cartPos) const
{
	Vec3D er, et, ep;
	getSphericGradientVectors(cartPos, er, et, ep);

	Vec3D retval 	= er * content[0] + et * content[1] + ep * content[2];
	return retval;
}

Vec3D Vec3D::convCoordCart2Cart(Vec3D e1x, Vec3D e1y, Vec3D e1z, Vec3D e2x, Vec3D e2y, Vec3D e2z) const
{
	e1x.scale(1.0/e1x.length());
	e1y.scale(1.0/e1y.length());
	e1z.scale(1.0/e1z.length());

	e2x.scale(1.0/e2x.length());
	e2y.scale(1.0/e2y.length());
	e2z.scale(1.0/e2z.length());



	const hcFloat cos_11	= e2x * e1x;
	const hcFloat cos_12	= e2x * e1y;
	const hcFloat cos_13	= e2x * e1z;

	const hcFloat cos_21	= e2y * e1x;
	const hcFloat cos_22	= e2y * e1y;
	const hcFloat cos_23	= e2y * e1z;

	const hcFloat cos_31	= e2z * e1x;
	const hcFloat cos_32	= e2z * e1y;
	const hcFloat cos_33	= e2z * e1z;

	Matrix3x3 rotmat;

	rotmat(0,0)		= cos_11;
	rotmat(0,1)		= cos_12;
	rotmat(0,2)		= cos_13;

	rotmat(1,0)		= cos_21;
	rotmat(1,1)		= cos_22;
	rotmat(1,2)		= cos_23;

	rotmat(2,0)		= cos_31;
	rotmat(2,1)		= cos_32;
	rotmat(2,2)		= cos_33;

	return rotmat * *this;
}

// --------------------------------------------------------------------------------------------------------
// conversion functions end
// --------------------------------------------------------------------------------------------------------

void Vec3D::stereoProjUnitSphere(const Vec2D &tangent)
{
    Vec3D cartTangentPoint;
    cartTangentPoint(0) = 1.0;
    cartTangentPoint(1) = tangent[0];
    cartTangentPoint(2) = tangent[1];

    Vec3D pPlusT;
    pPlusT = *this;
    pPlusT += cartTangentPoint;

    const double s = 2.0  / cartTangentPoint.sp(pPlusT);
    cartTangentPoint.scale(s-1);
    this->scale(s);
    *this += cartTangentPoint;
}

template<class S>
void Vec3D::transformSphericalCoordSystem(S theta, S phi)
{
    Matrix4x4 rotmat;
    rotmat.loadIdentity();
    rotmat.rotatey(-theta);

    const hcFloat radius 	= content[0];
	content[0] 		= 1.0;
    content[2] 		= cyclicPhi(static_cast<hcFloat>(content[2] - phi));
    *this 			= this->convCoordSpher2Cart();

    Vec4D t1, t2;

    for(uint j=0;j<3;++j)
        t1.content[j] = content[j];

    t1.content[3] 	= 1.0;
    t2 				= rotmat * t1;

    for(uint j=0;j<3;++j)
        content[j] = t2[j];

    *this 			= this->convCoordCart2Spher();
    content[0] 		= radius;
}

template<class S>
void Vec3D::transformSphericalCoordSystemBack(S theta, S phi)
{
    Matrix4x4 rotmat;
    rotmat.loadIdentity();
    rotmat.rotatey(-theta);

    Vec4D temp1, temp2;

    const hcFloat radius = content[0];
    content[0] = 1.0;

    *this = this->convCoordSpher2Cart();

    for(uint j=0;j<3;++j)
        temp1.content[j] = content[j];
    temp1.content[3] = 1.0;
    temp2 = rotmat * temp1;
    for(uint j=0;j<3;++j)
        content[j] = temp2[j];

    *this = this->convCoordCart2Spher();

    content[2] = static_cast<hcFloat>(content[2] - phi);
    if(content[2] < 0)
        content[2] += 2 * PI;
    if(content[2] >= 2 * PI)
        content[2] -= 2 * PI;

    content[0] = radius;
}


void Vec3D::cp(const Vec3D &v, Vec3D &res) const
{
    res = cp(v);								// through a temporary, so res may be *this or v
}


Vec3D Vec3D::cp(const Vec3D &other) const
{
    Vec3D retval;
    retval(0) = content[1] * other[2] - content[2] * other[1];
    retval(1) = content[2] * other[0] - content[0] * other[2];
    retval(2) = content[0] * other[1] - content[1] * other[0];

    return retval;
}


hcFloat Vec3D::getAngle(const Vec3D &other) const
{
	// rounding can put the cosine of parallel vectors just outside [-1, 1], where acos is NaN;
	// comparisons rather than fmin/fmax, so that the NaN of a null vector still passes through
	hcFloat cosine = sp(other) / (this->length() * other.length());
	if(cosine > 1.0)	cosine = 1.0;
	if(cosine < -1.0)	cosine = -1.0;
	return acos(cosine);
}

hcFloat Vec3D::getAngle2(const Vec3D &other) const
{
    return atan2(this->cp(other).length(), (*this) * other);
}


void Vec3D::dumpSphericalCoords() const
{
	  printf("%E r_sol\n%E PI\n%E PI\n\n", content[0] / r_sol, content[1] / PI, content[2] / PI);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Explicit template instantiation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template void Vec2D::rotate<float>(float phi);
template void Vec2D::rotate<double>(double phi);
template void Vec2D::rotate<long double>(long double phi);

template void Vec3D::rotateX<float>(float angle);
template void Vec3D::rotateY<float>(float angle);
template void Vec3D::rotateZ<float>(float angle);
template void Vec3D::transformSphericalCoordSystem<float>(float theta, float phi);
template void Vec3D::transformSphericalCoordSystemBack<float>(float theta, float phi);

template void Vec3D::rotateX<double>(double angle);
template void Vec3D::rotateY<double>(double angle);
template void Vec3D::rotateZ<double>(double angle);
template void Vec3D::transformSphericalCoordSystem<double>(double theta, double phi);
template void Vec3D::transformSphericalCoordSystemBack<double>(double theta, double phi);

template void Vec3D::rotateX<long double>(long double angle);
template void Vec3D::rotateY<long double>(long double angle);
template void Vec3D::rotateZ<long double>(long double angle);
template void Vec3D::transformSphericalCoordSystem<long double>(long double theta, long double phi);
template void Vec3D::transformSphericalCoordSystemBack<long double>(long double theta, long double phi);
