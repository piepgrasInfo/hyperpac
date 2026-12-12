// Characterization tests for engine/math/hcVec — the fixed-size vector every math type is built on.
// They pin today's behaviour before the refactoring starts.
//
// Expected values are worked out independently of the code under test: by hand for the arithmetic,
// from the textbook formulas for the coordinate conversions (spherical = (r, theta, phi), theta the
// polar angle from +z, phi the azimuth from +x), and from the right-handed rotation matrices in
// engine/math/hcMatrix.cpp for the rotations. Where the code is its own reference — the vector
// conversions solve a linear system — the tests check a round trip instead of a value.
//
// The build defines RSCALE (Makefile DEFINES): getSphericGradientVectors() then measures the radius
// in solar radii, so positions for it are given as multiples of r_sol.

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <type_traits>

#include "engine/hcConstants.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"

namespace {

constexpr double tol = 1E-12;

// every component within tolerance, with the vectors printed on failure
template<uint dim, class T>
::testing::AssertionResult near(const Vec<dim, T> &actual, const Vec<dim, T> &expected, double eps = tol)
{
	for (uint i = 0; i < dim; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
		{
			auto r = ::testing::AssertionFailure() << "component " << i << ": " << actual[i]
			                                        << " vs expected " << expected[i] << " (";
			for (uint j = 0; j < dim; ++j)	r << actual[j] << (j + 1 < dim ? ", " : ")");
			return r;
		}
	return ::testing::AssertionSuccess();
}

class TempFile
{
public:
	TempFile()
	{
		const auto base = std::filesystem::temp_directory_path() / "hcVec_test";
		for (int i = 0; ; ++i)
		{
			path = base.string() + "_" + std::to_string(i);
			if (!std::filesystem::exists(path))	break;
		}
	}
	~TempFile() { std::error_code ec; std::filesystem::remove(path, ec); }
	TempFile(const TempFile &)				= delete;
	TempFile &operator=(const TempFile &)	= delete;

	std::string path;
};

}	// namespace

//____construction and access____________________________________________________________

TEST(hcVec, DefaultConstructionIsZero)
{
	const Vec<4, double> v;
	for (uint i = 0; i < 4; ++i)	EXPECT_EQ(v[i], 0.0);

	const Vec3D w;
	EXPECT_EQ(w[0], 0.0);	EXPECT_EQ(w[1], 0.0);	EXPECT_EQ(w[2], 0.0);
}

TEST(hcVec, ComponentConstructorsFillInOrder)
{
	const Vec2D a(1.0, 2.0);
	EXPECT_EQ(a[0], 1.0);	EXPECT_EQ(a[1], 2.0);

	const Vec3D b(1.0, 2.0, 3.0);
	EXPECT_EQ(b[0], 1.0);	EXPECT_EQ(b[1], 2.0);	EXPECT_EQ(b[2], 3.0);

	const Vec4D c(1.0, 2.0, 3.0, 4.0);
	EXPECT_EQ(c[3], 4.0);

	const Vec5D d(1.0, 2.0, 3.0, 4.0, 5.0);
	EXPECT_EQ(d[4], 5.0);

	const Vec3D f(1.0f, 2.0f, 3.0f);								// float and long double are instantiated too
	const Vec3D l(1.0L, 2.0L, 3.0L);
	EXPECT_TRUE(near(f, b));
	EXPECT_TRUE(near(l, b));
}

TEST(hcVec, ParenthesesGiveAWritableElement)
{
	Vec3D v;
	v(1) = 7.0;
	EXPECT_EQ(v[1], 7.0);
}

TEST(hcVec, OutOfRangeAccessFallsBackToElementZero)
{
	// V4, pinned as it is: an index past the end prints an error and answers element 0 — and
	// operator() returns a *reference* to it, so an out-of-range write lands in content[0].
	// Device-callable, so it cannot throw; left as found, documented.
	Vec3D v(1.0, 2.0, 3.0);
	testing::internal::CaptureStdout();
	EXPECT_EQ(v[5], 1.0);
	v(5) = 9.0;
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(v[0], 9.0)	<< "the write went to element 0";
}

TEST(hcVec, ConversionBetweenElementTypes)
{
	const Vec<3, float> f = Vec3D(1.5, 2.5, 3.5);				// double -> float
	EXPECT_FLOAT_EQ(f[1], 2.5f);

	const Vec3D d = f;											// float -> the hcFloat Vec3D
	EXPECT_DOUBLE_EQ(d[2], 3.5);

	const Vec2D e = Vec<2, long double>();						// Vec2D from any Vec<2, S>
	EXPECT_EQ(e[0], 0.0);
}

TEST(hcVec, Vec4DFromVec3DIsHomogeneous)
{
	const Vec4D h(Vec3D(1.0, 2.0, 3.0));
	EXPECT_TRUE(near(h, Vec<4, hcFloat>(Vec4D(1.0, 2.0, 3.0, 1.0))))	<< "w = 1";

	Vec<4, hcFloat> g;
	g.loadHom(Vec<3, hcFloat>(Vec3D(4.0, 5.0, 6.0)));
	EXPECT_TRUE(near(g, Vec<4, hcFloat>(Vec4D(4.0, 5.0, 6.0, 1.0))));
}

TEST(hcVec, SettersAndTheVertexHelpers)
{
	Vec2D a;	a.set(3.0, 4.0);
	EXPECT_TRUE(near(a, Vec2D(3.0, 4.0)));

	Vec4D b;	b.set(1.0, 2.0, 3.0, 4.0);
	EXPECT_TRUE(near(b, Vec4D(1.0, 2.0, 3.0, 4.0)));
	// V8: setPos and setTex were templates defined in hcVec.cpp and instantiated for no type, so
	// nothing could link against them. They are defined in the header now.
	b.setPos(7.0f, 8.0f);										// (x, y) are the position...
	b.setTex(0.25f, 0.75f);										// ...(z, w) the texture coordinates
	EXPECT_TRUE(near(b, Vec4D(7.0, 8.0, 0.25, 0.75)));

	Vec5D c;	c.set(1.0, 2.0, 3.0, 4.0, 5.0);
	EXPECT_EQ(c[4], 5.0);
}

//____arithmetic_________________________________________________________________________

TEST(hcVec, ArithmeticOperators)
{
	const Vec3D a(1.0, 2.0, 3.0);
	const Vec3D b(4.0, -5.0, 6.0);

	EXPECT_TRUE(near(Vec3D(a + b), Vec3D(5.0, -3.0, 9.0)));
	EXPECT_TRUE(near(Vec3D(a - b), Vec3D(-3.0, 7.0, -3.0)));
	EXPECT_TRUE(near(Vec3D(a * 2.0), Vec3D(2.0, 4.0, 6.0)));
	EXPECT_TRUE(near(Vec3D(2.0 * a), Vec3D(2.0, 4.0, 6.0)));
	EXPECT_TRUE(near(Vec3D(a / 2.0), Vec3D(0.5, 1.0, 1.5)));
	EXPECT_DOUBLE_EQ(a * b, 4.0 - 10.0 + 18.0)	<< "vector * vector is the scalar product";

	Vec3D c(a);
	Vec3D minus = -c;
	EXPECT_TRUE(near(minus, Vec3D(-1.0, -2.0, -3.0)));
	EXPECT_TRUE(near(c, a))	<< "unary minus leaves its operand alone";
}

TEST(hcVec, CompoundAssignment)
{
	Vec3D v(1.0, 2.0, 3.0);
	v += Vec3D(1.0, 1.0, 1.0);	EXPECT_TRUE(near(v, Vec3D(2.0, 3.0, 4.0)));
	v -= Vec3D(2.0, 2.0, 2.0);	EXPECT_TRUE(near(v, Vec3D(0.0, 1.0, 2.0)));
	v *= 3.0;					EXPECT_TRUE(near(v, Vec3D(0.0, 3.0, 6.0)));
	v /= 2.0;					EXPECT_TRUE(near(v, Vec3D(0.0, 1.5, 3.0)));
	v.scale(2.0);				EXPECT_TRUE(near(v, Vec3D(0.0, 3.0, 6.0)));
	v.zero();					EXPECT_TRUE(near(v, Vec3D()));
	v = Vec3D(1.0, 1.0, 1.0);
	v.loadZeroes();				EXPECT_TRUE(near(v, Vec3D()));
}

TEST(hcVec, EqualityIsExactAndAlmostEqualIsNot)
{
	Vec3D a(1.0, 2.0, 3.0);
	const Vec3D b(1.0, 2.0, 3.0 + 1E-9);
	EXPECT_TRUE (a == Vec3D(1.0, 2.0, 3.0));
	EXPECT_FALSE(a == b);
	EXPECT_TRUE (a.isAlmostEqual(b));							// default eps 1E-6
	EXPECT_FALSE(a.isAlmostEqual(b, 1E-12));
}

TEST(hcVec, ScalarProductLengthAndDistance)
{
	Vec3D a(3.0, 4.0, 0.0);
	const Vec3D b(0.0, 0.0, 12.0);
	EXPECT_DOUBLE_EQ(a.sp(b), 0.0);
	EXPECT_DOUBLE_EQ(a.sp(a), 25.0);
	EXPECT_DOUBLE_EQ(a.sp_double(a), 25.0);
	EXPECT_DOUBLE_EQ(a.length(), 5.0);
	EXPECT_DOUBLE_EQ(a.dist(b), 13.0)	<< "3-4-12-13";
}

TEST(hcVec, NormalizeMakesAUnitVectorAndRefusesTheNullVector)
{
	Vec3D a(3.0, 0.0, 4.0);
	a.normalize();
	EXPECT_TRUE(near(a, Vec3D(0.6, 0.0, 0.8)));

	Vec3D zero;
	testing::internal::CaptureStdout();
	zero.normalize();											// reported, left as it is
	EXPECT_NE(testing::internal::GetCapturedStdout().find("length of vector is 0"), std::string::npos);
	EXPECT_TRUE(near(zero, Vec3D()));
}

TEST(hcVec, NullVectorAndValidity)
{
	EXPECT_TRUE (Vec3D(1E-8, -1E-8, 0.0).isNullVector())	<< "below num_eps = 1E-7";
	EXPECT_FALSE(Vec3D(1E-6, 0.0, 0.0).isNullVector());

	EXPECT_TRUE (Vec3D(1.0, 2.0, 3.0).isValid());
	EXPECT_FALSE(Vec3D(1.0, std::nan(""), 3.0).isValid());
	EXPECT_FALSE(Vec3D(std::numeric_limits<double>::infinity(), 0.0, 0.0).isValid());
	EXPECT_FALSE(Vec3D(0.0, 0.0, -std::numeric_limits<double>::infinity()).isValid());
}

//____Vec2D and Vec3D geometry___________________________________________________________

TEST(hcVec, Vec2DRotatesCounterclockwise)
{
	Vec2D a(1.0, 0.0);
	a.rotate(PI / 2);
	EXPECT_TRUE(near(a, Vec2D(0.0, 1.0)));
}

TEST(hcVec, Vec3DRotationsAreRightHanded)
{
	Vec3D x(1.0, 0.0, 0.0);	x.rotateZ(PI / 2);	EXPECT_TRUE(near(x, Vec3D(0.0, 1.0, 0.0)))	<< "z: x -> y";
	Vec3D y(0.0, 1.0, 0.0);	y.rotateX(PI / 2);	EXPECT_TRUE(near(y, Vec3D(0.0, 0.0, 1.0)))	<< "x: y -> z";
	Vec3D z(0.0, 0.0, 1.0);	z.rotateY(PI / 2);	EXPECT_TRUE(near(z, Vec3D(1.0, 0.0, 0.0)))	<< "y: z -> x";
}

TEST(hcVec, CrossProductInBothForms)
{
	const Vec3D ex(1.0, 0.0, 0.0), ey(0.0, 1.0, 0.0);
	EXPECT_TRUE(near(ex.cp(ey), Vec3D(0.0, 0.0, 1.0)));
	EXPECT_TRUE(near(ey.cp(ex), Vec3D(0.0, 0.0, -1.0)));

	Vec3D res;
	Vec3D(2.0, 3.0, 4.0).cp(Vec3D(5.0, 6.0, 7.0), res);
	EXPECT_TRUE(near(res, Vec3D(3.0*7 - 4.0*6, 4.0*5 - 2.0*7, 2.0*6 - 3.0*5)));
}

TEST(hcVec, CrossProductIntoOneOfItsOperands)
{
	// the out-parameter form used to take a pointer and write it component by component while
	// still reading the operands, so a.cp(b, &a) was wrong; it goes through a temporary now
	Vec3D a(2.0, 3.0, 4.0);
	const Vec3D b(5.0, 6.0, 7.0);
	const Vec3D expected = a.cp(b);
	a.cp(b, a);
	EXPECT_TRUE(near(a, expected));
}

TEST(hcVec, AnglesBetweenVectors)
{
	const Vec3D ex(1.0, 0.0, 0.0), ey(0.0, 2.0, 0.0), diag(1.0, 1.0, 0.0);
	EXPECT_NEAR(ex.getAngle(ey),   PI / 2, tol);
	EXPECT_NEAR(ex.getAngle(diag), PI / 4, tol);
	EXPECT_NEAR(ex.getAngle2(diag), PI / 4, tol);
	EXPECT_NEAR(ex.getAngle(Vec3D(-1.0, 0.0, 0.0)), PI, tol);
}

TEST(hcVec, GetAngleOfParallelVectors)
{
	// V3: the cosine is a.b / (|a||b|), and rounding can put it just outside [-1, 1] for parallel
	// vectors — 3 / (sqrt(3) * sqrt(3)) = 3 / 2.9999999999999996 — where acos is NaN. It is clamped.
	const Vec3D v(1.0, 1.0, 1.0);
	EXPECT_EQ(v.getAngle(v), 0.0)							<< "was NaN";
	EXPECT_EQ(v.getAngle(2.0 * v), 0.0);
	EXPECT_NEAR(v.getAngle(-1.0 * v), PI, tol)				<< "antiparallel";
	EXPECT_NEAR(v.getAngle2(v), 0.0, tol)					<< "the atan2 form never had the edge";

	for (const Vec3D w : {Vec3D(1.0, 2.0, 3.0), Vec3D(0.1, 0.7, -0.3), Vec3D(1E5, 3E-4, 7.0)})
		EXPECT_FALSE(std::isnan(w.getAngle(w)))				<< w[0] << " " << w[1] << " " << w[2];
}

TEST(hcVec, GetAngleWithTheNullVectorIsStillUndefined)
{
	// the clamp must not turn 0/0 into an angle: a NaN cosine passes through it
	EXPECT_TRUE(std::isnan(Vec3D(1.0, 0.0, 0.0).getAngle(Vec3D())));
}

TEST(hcVec, StereographicProjectionFixesItsTangentPoint)
{
	Vec3D p(1.0, 0.0, 0.0);
	p.stereoProjUnitSphere(Vec2D(0.0, 0.0));					// tangent at (1, 0, 0)
	EXPECT_TRUE(near(p, Vec3D(1.0, 0.0, 0.0)));
}

//____coordinate conversions_____________________________________________________________

TEST(hcVec, SphericalToCartesianAtKnownPoints)
{
	EXPECT_TRUE(near(Vec3D(2.0, PI / 2, 0.0).convCoordSpher2Cart(),    Vec3D(2.0, 0.0, 0.0)));
	EXPECT_TRUE(near(Vec3D(1.0, PI / 2, PI / 2).convCoordSpher2Cart(), Vec3D(0.0, 1.0, 0.0)));
	EXPECT_TRUE(near(Vec3D(3.0, 0.0, 1.234).convCoordSpher2Cart(),     Vec3D(0.0, 0.0, 3.0)))	<< "north pole, any phi";
	EXPECT_TRUE(near(Vec3D(1.0, PI, 0.0).convCoordSpher2Cart(),        Vec3D(0.0, 0.0, -1.0)));
	EXPECT_TRUE(near(Vec3D(0.0, 1.0, 2.0).convCoordSpher2Cart(),       Vec3D()))	<< "the origin";
}

TEST(hcVec, CartesianToSphericalAtKnownPoints)
{
	EXPECT_TRUE(near(Vec3D(0.0, 0.0, 1.0).convCoordCart2Spher(),  Vec3D(1.0, 0.0, 0.0)));
	EXPECT_TRUE(near(Vec3D(0.0, 2.0, 0.0).convCoordCart2Spher(),  Vec3D(2.0, PI / 2, PI / 2)));
	EXPECT_TRUE(near(Vec3D(0.0, -1.0, 0.0).convCoordCart2Spher(), Vec3D(1.0, PI / 2, 3 * PI / 2)))
		<< "phi is wrapped into [0, 2 pi)";
	EXPECT_TRUE(near(Vec3D().convCoordCart2Spher(),               Vec3D()))	<< "the origin is (0, 0, 0)";
}

TEST(hcVec, SphericalCartesianRoundTrip)
{
	for (const Vec3D s : {Vec3D(1.0, 0.3, 0.2), Vec3D(5.0, 2.9, 6.1), Vec3D(0.7, PI / 2, PI)})
	{
		const Vec3D back = s.convCoordSpher2Cart().convCoordCart2Spher();
		EXPECT_TRUE(near(back, s, 1E-12));
	}
}

TEST(hcVec, EllipticalConversionsScaleOneAxis)
{
	Vec3D p(2.0, PI / 2, 0.0);									// spherical
	p.convertEllipticalCoordsToCartesian(3.0, false);			// oblate: x and y stretched
	EXPECT_TRUE(near(p, Vec3D(6.0, 0.0, 0.0)));
	p.convertCartesianCoordsToElliptical(3.0, false);
	EXPECT_TRUE(near(p, Vec3D(2.0, PI / 2, 0.0)));

	Vec3D q(2.0, 0.0, 0.0);										// the north pole
	q.convertEllipticalCoordsToCartesian(3.0, true);			// prolate: z stretched
	EXPECT_TRUE(near(q, Vec3D(0.0, 0.0, 6.0)));
}

TEST(hcVec, CartesianFrameChangeIsTheDirectionCosineMatrix)
{
	const Vec3D ex(1.0, 0.0, 0.0), ey(0.0, 1.0, 0.0), ez(0.0, 0.0, 1.0);
	const Vec3D v(1.0, 2.0, 3.0);
	EXPECT_TRUE(near(v.convCoordCart2Cart(ex, ey, ez, ex, ey, ez), v))	<< "the same frame";
	// the destination axes are the source's (y, z, x): the components come out in that order,
	// and the axes need not be unit length
	EXPECT_TRUE(near(v.convCoordCart2Cart(ex, ey, ez, 2.0 * ey, ez, ex), Vec3D(2.0, 3.0, 1.0)));
}

TEST(hcVec, SphericalBasisVectorsOnTheEquator)
{
	// RSCALE: r is divided by r_sol, so a point one solar radius out has r = 1
	Vec3D er, et, ep;
	getSphericGradientVectors(Vec3D(r_sol, 0.0, 0.0), er, et, ep);
	EXPECT_TRUE(near(er, Vec3D(1.0, 0.0, 0.0)));
	EXPECT_TRUE(near(et, Vec3D(0.0, 0.0, -1.0)));				// 1/r (cos t cos p, cos t sin p, -sin t)
	EXPECT_TRUE(near(ep, Vec3D(0.0, 1.0, 0.0)));				// 1/(r sin t) (-sin p, cos p, 0)
}

TEST(hcVec, VectorConversionSphericalCartesianRoundTrip)
{
	const Vec3D pos(1.2 * r_sol, -0.4 * r_sol, 0.9 * r_sol);
	const Vec3D vCart(0.3, -2.0, 1.1);

	Vec3D copy(vCart);
	const Vec3D vSpher	= copy.convVecCart2Spher(pos);
	const Vec3D back	= vSpher.convVecSpher2Cart(pos);
	EXPECT_TRUE(near(back, vCart, 1E-9));

	// a radial vector at a point on the x axis has only an r component
	Vec3D radial(5.0, 0.0, 0.0);
	EXPECT_TRUE(near(radial.convVecCart2Spher(Vec3D(r_sol, 0.0, 0.0)), Vec3D(5.0, 0.0, 0.0), 1E-12));
}

TEST(hcVec, TransformSphericalCoordSystemIsUndoneByBackWithNegatedAngles)
{
	// transformSphericalCoordSystemBack() is the inverse when called with the *negated* angles,
	// which is how its one caller (engine/math/hcFunction.cpp:121) calls it
	const Vec3D original(2.5, 1.1, 0.7);
	const double theta = 0.4, phi = 1.3;

	Vec3D p(original);
	p.transformSphericalCoordSystem(theta, phi);
	EXPECT_NEAR(p[0], 2.5, tol)	<< "the radius is kept";
	EXPECT_FALSE(near(p, original, 1E-6))	<< "the angles changed";

	p.transformSphericalCoordSystemBack(-theta, -phi);
	EXPECT_TRUE(near(p, original, 1E-12));
}

TEST(hcVec, TransformSphericalCoordSystemMovesTheNewPoleToTheOldOne)
{
	// rotating by theta about y after shifting phi puts the direction (theta, phi) on the pole
	Vec3D p(1.0, 0.4, 1.3);
	p.transformSphericalCoordSystem(0.4, 1.3);
	EXPECT_NEAR(p[1], 0.0, 1E-7);
}

//____binary I/O_________________________________________________________________________

TEST(hcVec, BinaryRoundTripThroughAFile)
{
	TempFile f;
	{
		std::ofstream out(f.path, std::ios::binary);
		Vec3D v(1.5, -2.25, 3.125);
		EXPECT_TRUE(v.exportBinary(out));
	}
	EXPECT_EQ(std::filesystem::file_size(f.path), 3 * sizeof(hcFloat))	<< "raw components, native layout";

	std::ifstream in(f.path, std::ios::binary);
	Vec3D w;
	EXPECT_TRUE(w.importBinary(in, sizeof(hcFloat)));
	EXPECT_TRUE(near(w, Vec3D(1.5, -2.25, 3.125), 0.0));
}

TEST(hcVec, BinaryImportRefusesAnotherFloatSize)
{
	TempFile f;
	{ std::ofstream out(f.path, std::ios::binary); Vec3D(1.0, 2.0, 3.0).exportBinary(out); }

	std::ifstream in(f.path, std::ios::binary);
	Vec3D w;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(w.importBinary(in, 4));						// the default, 0, is refused too
	testing::internal::GetCapturedStderr();
	EXPECT_TRUE(near(w, Vec3D()));
}

TEST(hcVec, BinaryRoundTripThroughAStream)
{
	std::stringstream buffer;
	Vec3D v(1.0, -2.0, 0.5);
	EXPECT_TRUE(v.exportBinary(buffer));
	EXPECT_EQ(buffer.str().size(), 3 * sizeof(hcFloat));

	Vec3D w;
	EXPECT_TRUE(w.importBinary(buffer, sizeof(hcFloat)));
	EXPECT_TRUE(near(w, v, 0.0));
}

TEST(hcVec, BinaryIOUsesTheElementSize)
{
	// V2: both directions moved sizeof(hcFloat) bytes per component whatever T was, so a
	// Vec<3, float> — 4-byte components, hcFloat = double — read 8 bytes out of each: past the end
	// of the object for the last one. No caller did it; nothing stopped one.
	std::stringstream buffer;
	Vec<3, float> v;
	v(0) = 1.5f;	v(1) = -2.5f;	v(2) = 4.0f;
	EXPECT_TRUE(v.exportBinary(buffer));
	EXPECT_EQ(buffer.str().size(), 3 * sizeof(float));

	Vec<3, float> w;
	EXPECT_TRUE(w.importBinary(buffer, sizeof(float)));
	EXPECT_TRUE(near(w, v, 0.0));
}

//____second round: what the refactoring must not have moved______________________________

TEST(hcVec, AFileOfRawComponentsAsTheOldCodeWroteItIsRead)
{
	// the format did not change: three hcFloat in native byte order, nothing else
	std::stringstream buffer;
	const hcFloat raw[3] = {0.125, -8.0, 1E10};
	buffer.write(reinterpret_cast<const char *>(raw), sizeof raw);

	Vec3D v;
	EXPECT_TRUE(v.importBinary(buffer, sizeof(hcFloat)));
	EXPECT_TRUE(near(v, Vec3D(0.125, -8.0, 1E10), 0.0));
}

TEST(hcVec, IsValidAcceptsAFiniteValueBeyondFloatRange)
{
	// the old test went through a (float) cast before isnan; 1E300 became inf as a float but was
	// never NaN, and not equal to INFINITY as a double — valid then, valid under isfinite now
	EXPECT_TRUE(Vec3D(1E300, -1E300, 0.0).isValid());
	EXPECT_TRUE(Vec3D(std::numeric_limits<double>::denorm_min(), 0.0, 0.0).isValid());
}

TEST(hcVec, ArithmeticResultsConvertToTheDerivedTypes)
{
	const Vec2D a(1.0, 2.0), b(3.0, 5.0);
	const Vec2D c = a + b;										// Vec<2, hcFloat> -> Vec2D, implicitly
	EXPECT_TRUE(near(c, Vec2D(4.0, 7.0)));

	const Vec4D d = Vec4D(1.0, 1.0, 1.0, 1.0) * 3.0;
	EXPECT_TRUE(near(d, Vec4D(3.0, 3.0, 3.0, 3.0)));

	const Vec<3, float> f = Vec3D(1.0, 2.0, 3.0) - Vec3D(0.5, 0.5, 0.5);	// and across element types
	EXPECT_FLOAT_EQ(f[2], 2.5f);
}

TEST(hcVec, DumpsPrintTheComponents)
{
	testing::internal::CaptureStdout();
	Vec3D(1.0, 2.0, 3.0).dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("3-dimensional"), std::string::npos)	<< out;
	EXPECT_NE(out.find("2: 3.000000E+00"), std::string::npos)	<< out;

	testing::internal::CaptureStdout();
	Vec3D(2 * r_sol, PI / 2, PI).dumpSphericalCoords();			// r in solar radii, angles in pi
	const std::string sph = testing::internal::GetCapturedStdout();
	EXPECT_EQ(sph, "2.000000E+00 r_sol\n5.000000E-01 PI\n1.000000E+00 PI\n\n");
}

static_assert(std::is_same_v<decltype(num_eps), const hcFloat>, "a typed constant, not a macro");

//____the contract_______________________________________________________________________

// the layout: nothing but the components — src/grids.cpp reads Vec<3,float> arrays raw from a file
static_assert(sizeof(Vec3D) == 3 * sizeof(hcFloat));
static_assert(sizeof(Vec<3, float>) == 3 * sizeof(float));
static_assert(std::is_standard_layout_v<Vec3D>);

// rule of zero: trivially copyable, so a bitwise copy — cudaMemcpy, a binary read — is a copy
static_assert(std::is_trivially_copyable_v<Vec<3, float>>);
static_assert(std::is_trivially_copyable_v<Vec2D>);
static_assert(std::is_trivially_copyable_v<Vec3D>);
static_assert(std::is_trivially_copyable_v<Vec4D>);
static_assert(std::is_trivially_copyable_v<Vec5D>);
static_assert(std::is_trivially_destructible_v<Vec3D>);
static_assert(std::is_nothrow_move_constructible_v<Vec3D>);

// constexpr: the null vector and the component constructors run at compile time
constexpr Vec3D constexprAxis(0.0, 0.0, 1.0);
static_assert(constexprAxis.content[2] == 1.0 && constexprAxis.content[0] == 0.0);
static_assert(Vec<4, double>().content[3] == 0.0);
static_assert(Vec4D(Vec3D(1.0, 2.0, 3.0)).content[3] == 1.0);
static_assert(Vec2D(1, 2).content[1] == 2.0, "any arithmetic component type");

// conversions: between element types and from the base, implicit on purpose — the arithmetic
// operators return Vec<n, hcFloat>, and `Vec3D c = a + b;` needs exactly this conversion...
static_assert(std::is_convertible_v<Vec<3, hcFloat>, Vec3D>);
static_assert(std::is_convertible_v<Vec<3, float>, Vec3D>);
static_assert(std::is_convertible_v<Vec<2, hcFloat>, Vec2D>);
// ...but not the homogeneous one, which appends a component
static_assert( std::is_constructible_v<Vec4D, Vec3D>);
static_assert(!std::is_convertible_v<Vec3D, Vec4D>, "explicit: it silently appends w = 1");

TEST(hcVec, TheCartesianAxesAreConstantInitialised)
{
	// engine/hcConstants.cpp defines them constinit, which compiles only with constexpr constructors
	EXPECT_TRUE(near(e3x.cp(e3y), e3z));
}
