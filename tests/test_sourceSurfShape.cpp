// Tests for src/sourceSurfShape - a source surface drawn by marching cubes: a shape (an ellipsoid, a sphere) is
// evaluated at every point of a grid, and the cubes the shape's boundary crosses become triangles. Parked: the shapes
// are made nowhere, and DPFSSsolution's PFSS_surfaceShape is never set up. Characterization first, against the code as
// it was (refactor/units/src/sourceSurfShape/plan.md). The drawing uploads its fragment: the tests run in a GL context
// without a display (tests/support/headlessGL.h), and skip without one.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include "src/sourceSurfShape.h"
#include "engine/hcConstants.h"

#include <cmath>
#include <cstring>
#include <new>
#include <string>
#include <type_traits>
#include <vector>

namespace {

// a small grid: 9 shells from 1 to 2.5 r_sol, 22 latitudes, 45 longitudes
struct Grid
{
	SphericalGrid grid;
	Grid() { EXPECT_TRUE(grid.init(true, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 9)); }
};

uint insideOf(const PFSS_surfaceShape &shape)
{
	uint n = 0;
	for(uint i=0; i<shape.grid->numGridPoints; ++i)
		n += shape.surfaceShapeLookup[i];
	return n;
}

// the points inside a sphere and an ellipsoid, counted here
uint insideSphere(const SphericalGrid &grid, double radius)
{
	uint n = 0;
	for(uint i=0; i<grid.numGridPoints; ++i)
		n += grid.getPos(i, false)[0] < radius;
	return n;
}

uint insideEllipsoid(const SphericalGrid &grid, double a, double b, double c)
{
	uint n = 0;
	for(uint i=0; i<grid.numGridPoints; ++i)
	{
		const Vec3D p = Vec3D(grid.getPos(i, false)).convCoordSpher2Cart();
		n += p[0]*p[0]/(a*a) + p[1]*p[1]/(b*b) + p[2]*p[2]/(c*c) <= 1.0;
	}
	return n;
}

hcDFragment3D &fragmentOf(PFSS_surfaceShape &shape)
{
	return static_cast<hcDFragment3D &>(*shape.elements[0]);
}

}	// namespace

class SourceSurfShape : public HeadlessGL {};

TEST_F(SourceSurfShape, DefaultShapesHaveNoGridAndTheirIds)
{
	const PFSS_surfaceShape surface;
	EXPECT_EQ(surface.shapeID, 0u);
	EXPECT_EQ(surface.grid, nullptr);
	EXPECT_TRUE(surface.surfaceShapeLookup.empty());
	EXPECT_EQ(PFSS_ellipsoidShape().shapeID, 1u);
	EXPECT_EQ(PFSS_sphericalShape().shapeID, 2u);
}

TEST_F(SourceSurfShape, AShapeAnswersWhetherAPointIsInside)
{
	Grid g;
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	EXPECT_DOUBLE_EQ(sphere.radius, 1.5 * r_sol);
	uint inside = 0;
	for(uint i=0; i<g.grid.numGridPoints; ++i)
		inside += sphere.isInside(i);
	EXPECT_EQ(inside, insideSphere(g.grid, 1.5 * r_sol));
	EXPECT_EQ(inside, 3960u);

	PFSS_ellipsoidShape ellipsoid(&g.grid, 2.0 * r_sol, 2.0 * r_sol, 1.2 * r_sol);
	EXPECT_DOUBLE_EQ(ellipsoid.a2, 4.0 * r_sol * r_sol);
	EXPECT_DOUBLE_EQ(ellipsoid.c2, 1.44 * r_sol * r_sol);
	inside = 0;
	for(uint i=0; i<g.grid.numGridPoints; ++i)
		inside += ellipsoid.isInside(i);
	EXPECT_EQ(inside, insideEllipsoid(g.grid, 2.0 * r_sol, 2.0 * r_sol, 1.2 * r_sol));
	EXPECT_EQ(inside, 4770u);
	EXPECT_FALSE(PFSS_surfaceShape().isInside(0))							<< "the base's shape is empty";
}

TEST_F(SourceSurfShape, AConstructedShapeIsComputedWithItsParameters)
{
	// SS1 (refactor/BUGS.md): init evaluated the shape over the grid, then set its radius or axes - the lookups were
	// empty, and so was the surface drawn
	Grid g;
	testing::internal::CaptureStdout();
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	PFSS_ellipsoidShape ellipsoid(&g.grid, 2.0 * r_sol, 2.0 * r_sol, 1.2 * r_sol);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(insideOf(sphere), 3960u);
	EXPECT_EQ(insideOf(ellipsoid), 4770u);
	ASSERT_EQ(sphere.numOccupiedSlots, 1u);
	EXPECT_EQ(fragmentOf(sphere).numVertices, 11340u)						<< "945 cubes, as assigned";
	EXPECT_EQ(said, "")														<< "init's progress lines went (as asked)";
}

TEST_F(SourceSurfShape, AnAssignedShapeIsComputedWithItsParameters)
{
	// the assignment sets the parameters first, then recomputes - so it is the one way to a shape's lookup
	Grid g;
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	PFSS_sphericalShape assigned;
	assigned = sphere;
	EXPECT_EQ(assigned.grid, &g.grid);
	EXPECT_EQ(assigned.shapeID, 2u);
	EXPECT_DOUBLE_EQ(assigned.radius, 1.5 * r_sol);
	EXPECT_EQ(insideOf(assigned), 3960u);
	ASSERT_EQ(assigned.numOccupiedSlots, 1u)								<< "the drawing replaced, not added";
	EXPECT_EQ(fragmentOf(assigned).numVertices, 11340u)						<< "945 cubes, twelve vertices each";
	EXPECT_EQ(fragmentOf(assigned).numIndices, 5670u)						<< "two triangles each";
}

TEST_F(SourceSurfShape, TheCubesTheBoundaryCrossesBecomeTriangles)
{
	Grid g;
	PFSS_sphericalShape sphere;
	sphere = PFSS_sphericalShape(&g.grid, 1.5 * r_sol);
	hcDFragment3D &frag = fragmentOf(sphere);
	EXPECT_EQ(frag.numVertices % 12, 0u)									<< "twelve edge vertices per cube";
	const uint cubes = frag.numVertices / 12;
	// 1.5 r_sol lies between two shells: one layer of cubes, 21 latitude bands by 45 longitudes, each with its four
	// inner corners inside - the plane case, two triangles
	EXPECT_EQ(cubes, 21u * 45u);
	EXPECT_EQ(frag.numIndices, cubes * 6);
	for(uint i=0; i<frag.numIndices; ++i)
		ASSERT_LT(frag.ibo_frag_data[i], frag.numVertices);
	EXPECT_EQ(frag.numIndices % 3, 0u);
	const VecVertexData3D &v = frag.vbo_frag_data[frag.ibo_frag_data[0]];
	uint32_t colour = 0;
	std::memcpy(&colour, &v.content[8], 4);
	EXPECT_EQ(colour, (100u << 24) | (20u << 16) | (200u << 8) | 20u);
	const double r = Vec3D(v[0], v[1], v[2]).length() * 1.5 * r_sol;
	EXPECT_GT(r, 1.3 * r_sol);
	EXPECT_LT(r, 1.7 * r_sol)												<< "on the boundary, in units of 1.5 r_sol";
}

TEST_F(SourceSurfShape, AnEdgesVertexIsTheMeanOfItsEndsSphericalCoordinates)
{
	Grid g;
	PFSS_surfaceShape shape;
	shape.grid = &g.grid;
	const uint a = g.grid.getIndex(3, 11, 7);
	const uint b = g.grid.getIndex(4, 11, 8);
	const Vec3D pa(g.grid.getPos(a, false));
	const Vec3D pb(g.grid.getPos(b, false));
	const Vec3D expected = Vec3D(Vec3D(pa + pb) * 0.5).convCoordSpher2Cart() * (1.0 / (1.5 * r_sol));
	const Vec3D got = shape.interpolateVertexPositionOnEdge(a, b);
	for(uint k=0; k<3; ++k)
		EXPECT_NEAR(got[k], expected[k], 1E-6);

	shape.grid = nullptr;
}

TEST_F(SourceSurfShape, AnEdgeAcrossTheSeamHasItsVertexBetweenItsEnds)
{
	// SS4 (refactor/BUGS.md): the mean of phi = 6.14 and phi = 0 was 3.07 - the vertex on the far side of the Sun
	Grid g;
	PFSS_surfaceShape shape;
	shape.grid = &g.grid;
	const uint last = g.grid.getIndex(3, 11, g.grid.numPhi - 1);
	const uint first = g.grid.getIndex(3, 11, 0);
	const Vec3D seam = shape.interpolateVertexPositionOnEdge(last, first);
	const Vec3D a = Vec3D(g.grid.getPos(last, false)).convCoordSpher2Cart() * (1.0 / (1.5 * r_sol));
	const Vec3D b = Vec3D(g.grid.getPos(first, false)).convCoordSpher2Cart() * (1.0 / (1.5 * r_sol));
	const double gap = Vec3D(a - b).length();
	EXPECT_LT(Vec3D(seam - a).length(), gap);
	EXPECT_LT(Vec3D(seam - b).length(), gap);
	EXPECT_GT(seam[0], 0.9)													<< "both ends at x = +0.92";
	shape.grid = nullptr;
}

TEST_F(SourceSurfShape, AVertexsNormalIsItsTrianglesFace)
{
	// SS5: the normals were the cross products of three consecutive edge vertices - not the triangles', zero where an
	// edge is not cut, never normalised
	Grid g;
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	const hcDFragment3D &frag = fragmentOf(sphere);
	ASSERT_GT(frag.numIndices, 0u);
	const auto at = [&frag](uint index, uint slot)
	{
		const VecVertexData3D &v = frag.vbo_frag_data[frag.ibo_frag_data[index]];
		return Vec3D(v.content[slot], v.content[slot + 1], v.content[slot + 2]);
	};
	for(uint t=0; t<frag.numIndices; t+=3)
	{
		const Vec3D face = Vec3D(at(t + 1, 0) - at(t, 0)).cp(Vec3D(at(t + 2, 0) - at(t, 0)));
		for(uint k=0; k<3; ++k)
		{
			const Vec3D n = at(t + k, 5);
			ASSERT_NEAR(n.length(), 1.0, 1E-5)									<< "triangle " << t / 3;
			ASSERT_GT(n * face, 0.0)											<< "triangle " << t / 3;
		}
	}
}

TEST_F(SourceSurfShape, ACopyIsTheShapeAsItWas)
{
	// SS2 (refactor/BUGS.md): the spherical copy took its own radius, and both copies recomputed the lookup in the
	// base's copy constructor, where isInside is the base's - nothing inside, nothing drawn
	Grid g;
	const PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	alignas(PFSS_sphericalShape) unsigned char storage[sizeof(PFSS_sphericalShape)];
	std::memset(storage, 0xAB, sizeof storage);
	auto *copy = new (storage) PFSS_sphericalShape(sphere);
	EXPECT_DOUBLE_EQ(copy->radius, 1.5 * r_sol);
	EXPECT_EQ(copy->shapeID, 2u);
	EXPECT_EQ(copy->grid, &g.grid);
	EXPECT_EQ(insideOf(*copy), 3960u);
	EXPECT_NE(copy->surfaceShapeLookup.data(), sphere.surfaceShapeLookup.data())	<< "a lookup of its own";
	ASSERT_EQ(copy->numOccupiedSlots, 1u);
	EXPECT_EQ(fragmentOf(*copy).numVertices, 11340u)						<< "the drawing copied";
	copy->~PFSS_sphericalShape();

	const PFSS_ellipsoidShape ellipsoid(&g.grid, 2.0 * r_sol, 2.0 * r_sol, 1.2 * r_sol);
	const PFSS_ellipsoidShape copied(ellipsoid);
	EXPECT_DOUBLE_EQ(copied.b2, 4.0 * r_sol * r_sol);
	EXPECT_EQ(insideOf(copied), 4770u);
}

TEST_F(SourceSurfShape, ACopyOfADefaultShapeIsADefaultShape)
{
	// SS3: the copy recomputed the lookup through the null grid, and died
	const PFSS_surfaceShape shape;
	const PFSS_surfaceShape copy(shape);
	EXPECT_EQ(copy.grid, nullptr);
	EXPECT_TRUE(copy.surfaceShapeLookup.empty());
	PFSS_sphericalShape sphere;
	sphere = PFSS_sphericalShape();
	EXPECT_EQ(sphere.grid, nullptr);
}

TEST_F(SourceSurfShape, TheDumpsTellTheShape)
{
	// they printed "TODO!" (as asked: the console)
	Grid g;
	const PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	const PFSS_ellipsoidShape ellipsoid(&g.grid, 2.0 * r_sol, 2.0 * r_sol, 1.2 * r_sol);
	testing::internal::CaptureStdout();
	PFSS_surfaceShape().dump();
	sphere.dump();
	ellipsoid.dump();
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
			  "Dumping PFSS_surfaceShape:\n"
			  "  shape:   0\n"
			  "  grid:    none\n"
			  "Dumping PFSS_sphericalShape:\n"
			  "  shape:   2\n"
			  "  grid:    9x22x45\n"
			  "  inside:  3960 of 8910 points\n"
			  "  radius:  1.5 r_sol\n"
			  "Dumping PFSS_ellipsoidShape:\n"
			  "  shape:   1\n"
			  "  grid:    9x22x45\n"
			  "  inside:  4770 of 8910 points\n"
			  "  axes:    2 2 1.2 r_sol\n");
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_convertible_v<SphericalGrid *, PFSS_surfaceShape>,			"explicit: a grid is no shape");
static_assert(std::is_copy_constructible_v<PFSS_sphericalShape> && std::is_copy_assignable_v<PFSS_ellipsoidShape>,
			  "the copies are the generated ones");
static_assert(std::has_virtual_destructor_v<PFSS_surfaceShape>,					"deleted through hcDObject3D");

namespace {

// FNV-1a over a fragment's vertices and indices
unsigned long long hashOf(const hcDFragment3D &frag)
{
	unsigned long long h = 1469598103934665603ULL;
	const auto mix = [&h](const void *data, size_t size)
	{
		const auto *bytes = static_cast<const unsigned char *>(data);
		for(size_t i=0; i<size; ++i)
		{
			h ^= bytes[i];
			h *= 1099511628211ULL;
		}
	};
	mix(frag.vbo_frag_data, sizeof(VecVertexData3D) * frag.numVertices);
	mix(frag.ibo_frag_data, sizeof(uint) * frag.numIndices);
	return h;
}

}	// namespace

TEST_F(SourceSurfShape, TheDrawingIsTheFixedCodesByteForByte)
{
	// the hashes of what the code drew after its fixes and before the refactoring (5601a09): the passes moved nothing
	Grid g;
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	PFSS_ellipsoidShape ellipsoid(&g.grid, 2.0 * r_sol, 1.6 * r_sol, 1.2 * r_sol);
	EXPECT_EQ(fragmentOf(sphere).numVertices, 11340u);
	EXPECT_EQ(hashOf(fragmentOf(sphere)), 0xf044d32822f317a4ULL);
	EXPECT_EQ(fragmentOf(ellipsoid).numVertices, 16308u);
	EXPECT_EQ(fragmentOf(ellipsoid).numIndices, 8154u);
	EXPECT_EQ(hashOf(fragmentOf(ellipsoid)), 0x80b140c62644f9a8ULL);
}

TEST_F(SourceSurfShape, ACopiedShapeDrawsTheSameAndItsOwn)
{
	Grid g;
	PFSS_sphericalShape sphere(&g.grid, 1.5 * r_sol);
	PFSS_sphericalShape copy(sphere);
	EXPECT_EQ(hashOf(fragmentOf(copy)), hashOf(fragmentOf(sphere)));
	EXPECT_NE(fragmentOf(copy).vbo_frag_data, fragmentOf(sphere).vbo_frag_data)	<< "a fragment of its own";
	PFSS_sphericalShape smaller(&g.grid, 1.2 * r_sol);
	copy = smaller;
	EXPECT_DOUBLE_EQ(copy.radius, 1.2 * r_sol);
	EXPECT_EQ(insideOf(copy), insideSphere(g.grid, 1.2 * r_sol));
	ASSERT_EQ(copy.numOccupiedSlots, 1u);
	EXPECT_EQ(hashOf(fragmentOf(copy)), hashOf(fragmentOf(smaller)));
}
