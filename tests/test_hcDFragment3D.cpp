// Characterization tests for engine/hcDFragment3D — the 3D fragments: a cube made from the n-cube, a sphere, a cube of
// six faces, a cylinder, a vector, a line segment, a line strip, a point cloud, a cuboid (orthotope), a plane, and a
// 4D fragment's projection into 3D. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcDFragment3D/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (B3D1–B3D7; the plan and refactor/BUGS.md).
//
// The makers upload what they make: the tests run in a GL context without a display (tests/support/headlessGL.h),
// and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDFragment3D.h"
#include "engine/hcDFragment4D.h"
#include "engine/hcDObjectND.h"
#include "engine/hcTools.h"

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using Fragment = hcDFragmentND<3, 9>;

Vec3D positionOf(const Fragment &frag, uint i)
{
	return Vec3D(frag.vbo_frag_data[i][0], frag.vbo_frag_data[i][1], frag.vbo_frag_data[i][2]);
}

Vec3D normalOf(const Fragment &frag, uint i)
{
	return Vec3D(frag.vbo_frag_data[i][5], frag.vbo_frag_data[i][6], frag.vbo_frag_data[i][7]);
}

uint colourOf(const Fragment &frag, uint i)
{
	return std::bit_cast<uint>(frag.vbo_frag_data[i][8]);
}

std::vector<uint> indicesOf(const Fragment &frag)
{
	return {frag.ibo_frag_data, frag.ibo_frag_data + frag.numIndices};
}

std::vector<uint> vertexBits(const Fragment &frag)
{
	std::vector<uint> bits(frag.numVertices * 9);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * 9], frag.vbo_frag_data[i].content, 9 * sizeof(float));
	return bits;
}

// FNV-1a over the vertices' floats, bit for bit
unsigned long long checksum(const Fragment &frag)
{
	unsigned long long h = 1469598103934665603ULL;
	for (uint b : vertexBits(frag))
	{
		h ^= b;
		h *= 1099511628211ULL;
	}
	return h;
}

unsigned long long indexChecksum(const Fragment &frag)
{
	unsigned long long h = 1469598103934665603ULL;
	for (uint k = 0; k < frag.numIndices; ++k)
	{
		h ^= frag.ibo_frag_data[k];
		h *= 1099511628211ULL;
	}
	return h;
}

unsigned long long transformationChecksum(const Fragment &frag)
{
	unsigned long long h = 1469598103934665603ULL;
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
		{
			h ^= std::bit_cast<uint>(frag.TFfrag(i, j));
			h *= 1099511628211ULL;
		}
	return h;
}

template<class T>
std::vector<T> fromGPU(GLenum target, GLuint buffer, size_t count)
{
	std::vector<T> content(count);
	glBindBuffer(target, buffer);
	glGetBufferSubData(target, 0, static_cast<GLsizeiptr>(count * sizeof(T)), content.data());
	glBindBuffer(target, 0);
	return content;
}

std::vector<uint> bitsOf(const std::vector<float> &floats)
{
	std::vector<uint> bits(floats.size());
	std::memcpy(bits.data(), floats.data(), floats.size() * sizeof(float));
	return bits;
}

// on the GPU, as it is in memory
void expectUploaded(const Fragment &frag)
{
	ASSERT_NE(frag.vao, 0u);
	EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, frag.vbo, frag.numVertices * 9)), vertexBits(frag));
	EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, frag.ibo, frag.numIndices), indicesOf(frag));
}

void expectIndicesInRange(const Fragment &frag)
{
	for (uint k = 0; k < frag.numIndices; ++k)
		ASSERT_LT(frag.ibo_frag_data[k], frag.numVertices)												<< "index " << k;
}

// where the fragment's transformation puts a point: dehomogenised
Vec3D placed(const Fragment &frag, const Vec3D &p)
{
	const Vec<4, float> h = frag.TFfrag * Vec<4, float>(Vec4D(p[0], p[1], p[2], 1.0));
	return Vec3D(h[0] / h[3], h[1] / h[3], h[2] / h[3]);
}

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double eps = 1e-6)
{
	if ((a - b).length() <= eps)
		return ::testing::AssertionSuccess();
	return ::testing::AssertionFailure() << "(" << a[0] << ", " << a[1] << ", " << a[2] << ") vs ("
										 << b[0] << ", " << b[1] << ", " << b[2] << ")";
}

template<class F>
std::string firstLineOf(const F &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	const std::string all = testing::internal::GetCapturedStdout();
	return all.substr(0, all.find('\n'));
}

const uint lightGrey = char2RGBA8(233, 233, 233, 255);

// scene 1's 4D camera: two units back along w, looking along it
hcCamera4D sceneCamera()
{
	const hcPerspectiveProjection4D projection(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0, 1.0, 100.0, "12");
	return hcCamera4D(projection, Vec4D(0.0, 0.0, 0.0, -2.0));
}

class hcDFragment3D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the makers

TEST_F(hcDFragment3D_, TheSimpleCubeIsTheUnitThreeCube)
{
	const hcDCubeSimple3D cube(Vec3D(0.0, 0.0, 0.0), 1.0f);
	EXPECT_EQ(cube.sideLength, 1.0f);

	Vec3D corners[8];
	uint indices[36];
	createSimpleNCube<3>(corners, indices);
	ASSERT_EQ(cube.numVertices, 8u);
	for (uint i = 0; i < 8; ++i)
	{
		EXPECT_TRUE(near(positionOf(cube, i), corners[i]))												<< "corner " << i;
		EXPECT_EQ(colourOf(cube, i), char2RGBA8(200, 0, 0, 255))										<< "corner " << i;
	}
	EXPECT_EQ(indicesOf(cube), (std::vector<uint>(indices, indices + 36)));
	EXPECT_TRUE(cube.drawOptions.computeLighting);
	EXPECT_FALSE(cube.drawOptions.useTexColor);
	EXPECT_FALSE(cube.drawOptions.backfaceCulling);
	EXPECT_TRUE(cube.drawOptions.seamlessTextures);
	EXPECT_EQ(cube.drawOptions.color, lightGrey);
	expectUploaded(cube);
}

TEST_F(hcDFragment3D_, TheSphereIsAUnitSphereScaledByItsRadius)
{
	// ten lines of latitude a hemisphere: 2 (los+1)(los+2) + 2 los (los+1) + 2 vertices, the triangles to match
	const hcDSphere3D sphere(Vec3D(0.0, 0.0, 0.0), 0.5f);
	EXPECT_EQ(sphere.los, 10u);
	EXPECT_EQ(sphere.radius, 0.5f);
	ASSERT_EQ(sphere.numVertices, 2u * 11 * 12 + 2 * 10 * 11 + 2);
	ASSERT_EQ(sphere.numIndices, 2u * (10 * 36 + 10 * 9 * 12 + 12));
	expectIndicesInRange(sphere);
	for (uint i = 0; i < sphere.numVertices; ++i)
	{
		EXPECT_NEAR(positionOf(sphere, i).length(), 1.0, 1e-6)										<< "vertex " << i;
		EXPECT_TRUE(near(normalOf(sphere, i), positionOf(sphere, i)))								<< "vertex " << i;
	}
	EXPECT_TRUE(sphere.drawOptions.useTexColor);
	EXPECT_EQ(sphere.drawOptions.color, char2RGBA8(100, 233, 233, 255));
	EXPECT_TRUE(near(placed(sphere, Vec3D(1.0, 0.0, 0.0)), Vec3D(0.5, 0.0, 0.0)))					<< "scaled by the radius";
	expectUploaded(sphere);
}

TEST_F(hcDFragment3D_, TheCubeIsSixFacesOfFourVerticesEach)
{
	const hcDCube3D cube(1.0f);
	ASSERT_EQ(cube.numVertices, 24u);
	for (uint i = 0; i < 24; ++i)
	{
		const Vec3D p = positionOf(cube, i), n = normalOf(cube, i);
		for (uint k = 0; k < 3; ++k)
			EXPECT_EQ(std::fabs(p[k]), 0.5)																<< "vertex " << i;
		EXPECT_NEAR(n.length(), 1.0, 1e-12)																<< "vertex " << i;
		EXPECT_NEAR(p.sp(n), 0.5, 1e-12)																<< "vertex " << i << ": its face's normal";
	}
	EXPECT_EQ(indicesOf(cube), (std::vector<uint>{0, 3, 9,  9, 3, 6,  7, 5, 18,  18, 5, 16,  15, 4, 1,  1, 12, 15,
												   19, 17, 14,  14, 22, 19,  23, 11, 8,  8, 20, 23,  2, 10, 13,  13, 10, 21}));
	EXPECT_EQ(checksum(cube), 0xad8d28c6c6a8f6afULL)																	<< "the table, bit for bit";
	EXPECT_TRUE(cube.drawOptions.useTexColor);
	EXPECT_EQ(cube.sideLength, 1.0f);
	expectUploaded(cube);
}

TEST_F(hcDFragment3D_, TheCylinderIsTwoRingsAndTheirCaps)
{
	const uint blue = char2RGBA8(0, 0, 255, 255);
	const hcDCylinder3D cylinder(0.5f, 2.0f, 10, blue);
	EXPECT_EQ(cylinder.los, 10u);
	ASSERT_EQ(cylinder.numVertices, 20u);
	ASSERT_EQ(cylinder.numIndices, 3u * 20 + 2 * 3 * 8);
	expectIndicesInRange(cylinder);
	for (uint i = 0; i < 20; ++i)
	{
		const Vec3D p = positionOf(cylinder, i);
		EXPECT_NEAR(std::hypot(p[0], p[1]), 1.0, 1e-6)												<< "vertex " << i;
		EXPECT_EQ(p[2], i < 10 ? 0.0 : 1.0)															<< "vertex " << i;
		EXPECT_EQ(colourOf(cylinder, i), blue)														<< "vertex " << i;
	}
	EXPECT_TRUE(near(placed(cylinder, Vec3D(1.0, 0.0, 1.0)), Vec3D(0.5, 0.0, 2.0)))				<< "radius and height";
	expectUploaded(cylinder);
}

TEST_F(hcDFragment3D_, TheVectorIsAThinCylinderTurnedOntoIt)
{
	const hcDVector3D vector(Vec3D(0.0, 2.0, 0.0));
	EXPECT_EQ(vector[1], 2.0);
	EXPECT_EQ(vector.numVertices, 20u);
	EXPECT_TRUE(near(placed(vector, Vec3D(0.0, 0.0, 1.0)), Vec3D(0.0, 2.0, 0.0), 1e-5))			<< "the axis's end at the tip";
	EXPECT_NEAR((placed(vector, Vec3D(1.0, 0.0, 0.0)) - placed(vector, Vec3D(0.0, 0.0, 0.0))).length(), 0.02, 1e-6);
}

TEST_F(hcDFragment3D_, TheLineSegmentJoinsTwoParameters)
{
	const hcLine<3> line(Vec3D(1.0, 1.0, 1.0), Vec3D(1.0, 0.0, 0.0));
	const hcDLineSeg3D segment(line, 0.0f, 2.0f);
	ASSERT_EQ(segment.numVertices, 2u);
	EXPECT_TRUE(near(positionOf(segment, 0), Vec3D(1.0, 1.0, 1.0)));
	EXPECT_TRUE(near(positionOf(segment, 1), Vec3D(3.0, 1.0, 1.0)));
	EXPECT_EQ(indicesOf(segment), (std::vector<uint>{0, 1}));
	EXPECT_EQ(segment.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));

	const hcDLineSeg3D unit(line);																	// from 0 to 1
	EXPECT_TRUE(near(positionOf(unit, 1), Vec3D(2.0, 1.0, 1.0)));
	expectUploaded(segment);
}

TEST_F(hcDFragment3D_, TheLineStripIsItsPositionsInOrder)
{
	const Vec3D positions[3] = {Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 1.0, 0.0)};
	const uint green = char2RGBA8(0, 255, 0, 255);
	const hcDLineStrip3D strip(3, positions, green);
	ASSERT_EQ(strip.numVertices, 3u);
	for (uint i = 0; i < 3; ++i)
	{
		EXPECT_TRUE(near(positionOf(strip, i), positions[i]))											<< "vertex " << i;
		EXPECT_EQ(colourOf(strip, i), green);
	}
	EXPECT_EQ(indicesOf(strip), (std::vector<uint>{0, 1, 2}));
	EXPECT_EQ(strip.drawOptions.renderingMode, static_cast<GLuint>(GL_LINE_STRIP));
	EXPECT_FALSE(strip.drawOptions.computeLighting);
	expectUploaded(strip);
}

TEST_F(hcDFragment3D_, ThePointCloudIsItsPositions)
{
	const Vec3D positions[2] = {Vec3D(0.5, 0.0, 0.0), Vec3D(0.0, 0.5, 0.0)};
	const hcDPointCloud3D cloud(2, positions);
	ASSERT_EQ(cloud.numVertices, 2u);
	EXPECT_TRUE(near(positionOf(cloud, 1), positions[1]));
	EXPECT_EQ(colourOf(cloud, 0), char2RGBA8(200, 250, 10, 255));
	EXPECT_EQ(cloud.drawOptions.renderingMode, static_cast<GLuint>(GL_POINTS));

	testing::internal::CaptureStderr();
	const hcDPointCloud3D none(0, positions);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no positions"), std::string::npos);
	EXPECT_EQ(none.numVertices, 0u)																		<< "the default fragment: empty";
	EXPECT_EQ(none.vao, 0u);
}

TEST_F(hcDFragment3D_, TheOrthotopeIsTheCubeScaledAndSeenThrough)
{
	const hcDOrthotope3D box(2.0f, 1.0f, 0.5f);
	const hcDCube3D cube(1.0f);
	EXPECT_EQ(vertexBits(box), vertexBits(cube))														<< "the same table";
	EXPECT_EQ(indicesOf(box), indicesOf(cube));
	EXPECT_EQ(box.width, 2.0f);
	EXPECT_EQ(box.depth, 0.5f);
	EXPECT_TRUE(near(placed(box, Vec3D(0.5, 0.5, 0.5)), Vec3D(1.0, 0.5, 0.25)));
	EXPECT_FALSE(box.drawOptions.depthTest);
	EXPECT_TRUE(box.drawOptions.useBlending);
	EXPECT_FALSE(box.drawOptions.useTexColor);
	expectUploaded(box);
}

TEST_F(hcDFragment3D_, ThePlaneIsAThinSquare)
{
	const hcDPlane3D plane(Vec3D(0.0, 0.0, 1.0), 3.0f);
	EXPECT_TRUE(near(plane.normal, Vec3D(0.0, 0.0, 1.0)));
	EXPECT_EQ(plane.width, 3.0f);
	EXPECT_EQ(plane.height, 3.0f);
	EXPECT_EQ(plane.depth, 1e-4f);
	EXPECT_EQ(plane.numVertices, 24u);
}

TEST_F(hcDFragment3D_, AProjectedTesseractIsItsSixteenCornersIn3D)
{
	const CubeSimple4D tesseract(1.0);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const hcDProjected4DObject projected(tesseract);
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();

	ASSERT_EQ(projected.numVertices, 16u);
	ASSERT_EQ(projected.numIndices, 144u);
	expectIndicesInRange(projected);
	for (uint i = 0; i < 16; ++i)
		EXPECT_EQ(colourOf(projected, i), std::bit_cast<uint>(tesseract.vbo_frag_data[i][6]))		<< "corner " << i;
	EXPECT_EQ(std::vector<uint>(projected.ibo_frag_data, projected.ibo_frag_data + 144),
			  std::vector<uint>(tesseract.ibo_frag_data, tesseract.ibo_frag_data + 144));
	EXPECT_FALSE(projected.drawOptions.depthTest)														<< "the original's draw options";
	expectUploaded(projected);
}

TEST_F(hcDFragment3D_, EveryMeshIsBitForBitAsBefore)
{
	// pinned after the fixes and pass B, which changed no vertex: the passes after them change none either
	const Vec3D positions[3] = {Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.5, 0.0), Vec3D(1.0, 1.0, 0.25)};
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const hcDCubeSimple3D cubeSimple(Vec3D(0.0, 0.0, 0.0), 0.8f);
	const hcDSphere3D sphere(Vec3D(0.0, 0.0, 0.0), 0.5f);
	const hcDCylinder3D cylinder(0.5f, 2.0f, 7);
	const hcDVector3D vector(Vec3D(1.0, 2.0, 0.5));
	const hcDLineSeg3D segment(hcLine<3>(Vec3D(1.0, 1.0, 1.0), Vec3D(0.0, 1.0, 0.0)), -0.5f, 2.0f);
	const hcDLineStrip3D strip(3, positions);
	const hcDPointCloud3D cloud(3, positions);
	const hcDPlane3D plane(Vec3D(0.7, 1.0, 0.5), 5.0f);
	const hcDProjected4DObject projected(CubeSimple4D(1.0), sceneCamera());
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();

	EXPECT_EQ(checksum(cubeSimple), 0x4eade13382695b63ULL);
	EXPECT_EQ(checksum(sphere), 0x5b0a9d08811eec5dULL);
	EXPECT_EQ(checksum(cylinder), 0x768740d12805ed5dULL);
	EXPECT_EQ(checksum(vector), 0xd8d9930dc9d8b1d7ULL);
	EXPECT_EQ(checksum(segment), 0x7d50ae8a5f257fbbULL);
	EXPECT_EQ(checksum(strip), 0x97a536a25786b429ULL);
	EXPECT_EQ(checksum(cloud), 0xf4e5218142053229ULL);
	EXPECT_EQ(checksum(plane), 0xad8d28c6c6a8f6afULL);
	EXPECT_EQ(checksum(projected), 0x483123c4dcb0337cULL);
	EXPECT_EQ(indexChecksum(sphere), 0xa86f9d055cbfad0fULL);
	EXPECT_EQ(indexChecksum(cylinder), 0xcf5d7288b8ba0c47ULL);
	EXPECT_EQ(transformationChecksum(vector), 0xf5ae7650c6a845f3ULL);
	EXPECT_EQ(transformationChecksum(plane), 0x8c7be9d1692dfe63ULL);
}

//------------------------------------------------------------------------------------------------------------
// copies

TEST_F(hcDFragment3D_, ACopyIsTheSameShapeInBuffersOfItsOwn)
{
	const hcDSphere3D sphere(Vec3D(0.0, 0.0, 0.0), 0.5f);
	const hcDSphere3D sphereCopy(sphere);
	EXPECT_EQ(vertexBits(sphereCopy), vertexBits(sphere));
	EXPECT_NE(sphereCopy.vao, sphere.vao);
	EXPECT_EQ(sphereCopy.los, 10u);

	const hcDCylinder3D cylinder(0.5f, 2.0f);
	hcDCylinder3D cylinderAssigned(1.0f, 1.0f, 6);
	cylinderAssigned = cylinder;
	EXPECT_EQ(vertexBits(cylinderAssigned), vertexBits(cylinder));
	EXPECT_EQ(cylinderAssigned.los, 10u);

	const hcDOrthotope3D box(2.0f, 1.0f, 0.5f);
	const hcDOrthotope3D boxCopy(box);
	EXPECT_EQ(boxCopy.width, 2.0f);
	EXPECT_NE(boxCopy.vbo, box.vbo);
	expectUploaded(boxCopy);
}

//------------------------------------------------------------------------------------------------------------
// remade and projected again: declared before, never defined

TEST_F(hcDFragment3D_, ASimpleCubeSetAnewIsTheCubeMadeSo)
{
	hcDCubeSimple3D cube(Vec3D(0.0, 0.0, 0.0), 1.0f);
	cube.set(Vec3D(1.0, 2.0, 3.0), 0.5f);
	const hcDCubeSimple3D made(Vec3D(1.0, 2.0, 3.0), 0.5f);
	EXPECT_EQ(cube.sideLength, 0.5f);
	EXPECT_EQ(vertexBits(cube), vertexBits(made));
	EXPECT_TRUE(near(placed(cube, Vec3D(0.5, 0.0, 0.0)), Vec3D(1.25, 2.0, 3.0)));
	expectUploaded(cube);
}

TEST_F(hcDFragment3D_, APlaneSetAnewIsThePlaneMadeSo)
{
	hcDPlane3D plane(Vec3D(0.0, 0.0, 1.0), 2.0f);
	plane.set(Vec3D(1.0, 0.0, 0.0), 4.0f);
	const hcDPlane3D made(Vec3D(1.0, 0.0, 0.0), 4.0f);
	EXPECT_TRUE(near(plane.normal, Vec3D(1.0, 0.0, 0.0)));
	EXPECT_EQ(plane.width, 4.0f);
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			EXPECT_EQ(plane.TFfrag(i, j), made.TFfrag(i, j))											<< "(" << i << ", " << j << ")";
}

TEST_F(hcDFragment3D_, AProjectionProjectsAgainInPlace)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	hcDProjected4DObject projected(CubeSimple4D(1.0), sceneCamera());
	CubeSimple4D turned(1.0);
	turned.TFfrag.rotatePlane(0, 3, static_cast<float>(PI / 3));									// x towards w
	const hcDProjected4DObject expected(turned, sceneCamera());
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	const std::vector<float> onGPU = fromGPU<float>(GL_ARRAY_BUFFER, projected.vbo, projected.numVertices * 9);
	const VecVertexData3D *vertices = projected.vbo_frag_data;

	projected.original.TFfrag = turned.TFfrag;
	projected.get3DprojArraysFrom4DFrag();
	EXPECT_EQ(projected.vbo_frag_data, vertices)														<< "in place";
	EXPECT_EQ(vertexBits(projected), vertexBits(expected));
	EXPECT_EQ(indicesOf(projected), indicesOf(expected));
	for (uint i = 0; i < projected.numVertices * 9; ++i)
		ASSERT_EQ(std::bit_cast<uint>(projected.vbo_GPU_data[i]), vertexBits(projected)[i])		<< "the float copy follows";
	EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, projected.vbo, projected.numVertices * 9)), bitsOf(onGPU))
																										<< "uploading is update()'s";
}

TEST_F(hcDFragment3D_, UpdatingProjectsInPlaceAndUploads)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	hcDProjected4DObject projected(CubeSimple4D(1.0), sceneCamera());
	CubeSimple4D turned(1.0);
	turned.TFfrag.rotatePlane(1, 3, static_cast<float>(PI / 5));									// y towards w
	const hcDProjected4DObject expected(turned, sceneCamera());
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	const VecVertexData3D *vertices = projected.vbo_frag_data;
	const GLuint vao = projected.vao, vbo = projected.vbo;

	projected.original.TFfrag = turned.TFfrag;
	projected.update();
	EXPECT_EQ(projected.vbo_frag_data, vertices)														<< "in place";
	EXPECT_EQ(projected.vao, vao)																		<< "the same GL objects";
	EXPECT_EQ(projected.vbo, vbo);
	EXPECT_EQ(vertexBits(projected), vertexBits(expected));
	expectUploaded(projected);
}

TEST_F(hcDFragment3D_, AMoveTakesTheMeshAndTheGLObjects)
{
	hcDSphere3D sphere(Vec3D(0.0, 0.0, 0.0), 0.5f);
	const GLuint vao = sphere.vao;
	const std::vector<uint> bits = vertexBits(sphere);
	const hcDSphere3D moved(std::move(sphere));
	EXPECT_EQ(moved.vao, vao);
	EXPECT_EQ(vertexBits(moved), bits);
	EXPECT_EQ(moved.radius, 0.5f);
	EXPECT_EQ(sphere.vao, 0u)																			<< "the moved-from is empty";
	EXPECT_EQ(sphere.numVertices, 0u);

	hcDLineStrip3D strip;
	const Vec3D positions[2] = {Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0)};
	strip = hcDLineStrip3D(2, positions);
	EXPECT_EQ(strip.numVertices, 2u);
	expectUploaded(strip);
}

TEST_F(hcDFragment3D_, TheDefaultsAreMade)
{
	const hcDCubeSimple3D cubeSimple;
	const hcDSphere3D sphere;
	const hcDCube3D cube;
	const hcDCylinder3D cylinder;
	const hcDLineSeg3D segment;
	const hcDOrthotope3D box;
	const hcDPlane3D plane;
	EXPECT_EQ(cubeSimple.numVertices, 8u);
	EXPECT_EQ(sphere.numVertices, 486u);
	EXPECT_EQ(cube.numVertices, 24u);
	EXPECT_EQ(cylinder.numVertices, 20u);
	EXPECT_EQ(segment.numVertices, 2u);
	EXPECT_EQ(box.numVertices, 24u);
	EXPECT_EQ(plane.width, 2.0f);
	for (const Fragment *frag : std::initializer_list<const Fragment *>{&cubeSimple, &sphere, &cube, &cylinder, &segment, &box, &plane})
		EXPECT_NE(frag->vao, 0u);

	const hcDFragment3D empty;
	EXPECT_EQ(empty.numVertices, 0u)																	<< "the base's default: empty";
	EXPECT_EQ(empty.vao, 0u);
	const hcDFragment3D sized(5, 6);																// sourceSurfShape's: arrays to fill
	EXPECT_EQ(sized.numVertices, 5u);
	EXPECT_EQ(sized.numIndices, 6u);
	EXPECT_EQ(sized.vao, 0u)																			<< "not on the GPU yet";
}

TEST_F(hcDFragment3D_, AScaledTextureCoversTheFrontFacesCorners)
{
	hcDOrthotope3D box(1.0f, 2.0f, 1.0f);
	box.setTextureScale(2.0f, 4.0f);
	const float corners[4][2] = {{0.0f, 0.0f}, {0.5f, 0.0f}, {0.5f, 0.5f}, {0.0f, 0.5f}};
	for (uint i = 0; i < 12; ++i)
	{
		EXPECT_EQ(box.vbo_frag_data[i][3], corners[i / 3][0])												<< "vertex " << i;
		EXPECT_EQ(box.vbo_frag_data[i][4], corners[i / 3][1])												<< "vertex " << i;
	}
	const hcDCube3D cube;
	for (uint i = 12; i < 24; ++i)
		EXPECT_EQ(box.vbo_frag_data[i][3], cube.vbo_frag_data[i][3])										<< "the rear corners as made";
}

TEST_F(hcDFragment3D_, ACylinderScaledIsItsSizeAlone)
{
	hcDVector3D vector(Vec3D(0.0, 0.0, 2.0));
	vector.hcDCylinder3D::scale(1.0, 3.0);
	EXPECT_EQ(vector.height, 3.0);
	EXPECT_TRUE(near(placed(vector, Vec3D(1.0, 0.0, 1.0)), Vec3D(1.0, 0.0, 3.0)))					<< "the scaling alone";

	hcDVector3D turned(Vec3D(0.0, 2.0, 0.0));
	turned.scale(2.0f);
	EXPECT_EQ(turned[1], 4.0);
	EXPECT_TRUE(near(placed(turned, Vec3D(0.0, 0.0, 1.0)), Vec3D(0.0, 4.0, 0.0), 1e-5))			<< "remade along it";
}

//------------------------------------------------------------------------------------------------------------
// dump

TEST_F(hcDFragment3D_, EachDumpNamesItsClass)
{
	hcDCubeSimple3D cube;
	hcDSphere3D sphere;
	hcDCylinder3D cylinder;
	hcDLineSeg3D segment;
	EXPECT_EQ(firstLineOf([&] { cube.dump(); }), "Dumping hcDCubeSimple:");
	EXPECT_EQ(firstLineOf([&] { sphere.dump(); }), "Dumping hcDSphere3D");
	EXPECT_EQ(firstLineOf([&] { cylinder.dump(); }), "Dumping hcDCylinder3D:");
	EXPECT_EQ(firstLineOf([&] { segment.dump(); }), "Dumping hcDLineSeg3D:");

	const hcDCube3D sixFaces(2.0f);
	const Vec3D positions[2] = {Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0)};
	const hcDPointCloud3D cloud(2, positions);
	EXPECT_EQ(firstLineOf([&] { sixFaces.dump(); }), "Dumping hcDCube3D: side 2.000000E+00");
	EXPECT_EQ(firstLineOf([&] { cloud.dump(); }), "Dumping hcDPointCloud3D: 2 points");
	EXPECT_EQ(firstLineOf([&] { static_cast<const hcDFragment3D &>(cloud).dump(); }), "Dumping hcDPointCloud3D: 2 points")
																										<< "virtual";
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(hcDFragment3D_, ACopiedSimpleCubeHasItsSide)
{
	// B3D1: the copy constructor and the assignment assigned sideLength to itself
	const hcDCubeSimple3D cube(Vec3D(0.0, 0.0, 0.0), 2.0f);
	const hcDCubeSimple3D copy(cube);
	EXPECT_EQ(copy.sideLength, 2.0f);
	hcDCubeSimple3D assigned(Vec3D(0.0, 0.0, 0.0), 1.0f);
	assigned = cube;
	EXPECT_EQ(assigned.sideLength, 2.0f);
}

TEST_F(hcDFragment3D_, AnAssignedPlaneIsACopy)
{
	// B3D2: the assignment called itself - a stack overflow
	const hcDPlane3D plane(Vec3D(0.0, 0.0, 1.0), 3.0f);
	hcDPlane3D assigned(Vec3D(1.0, 0.0, 0.0), 1.0f);
	assigned = plane;
	EXPECT_TRUE(near(assigned.normal, Vec3D(0.0, 0.0, 1.0)));
	EXPECT_EQ(assigned.width, 3.0f);
}

TEST_F(hcDFragment3D_, AScaledTextureReachesTheGPU)
{
	// B3D3: setTextureScale changed the vertices in memory only
	hcDOrthotope3D box(1.0f, 2.0f, 1.0f);
	box.setTextureScale(2.0f, 4.0f);
	EXPECT_EQ(box.vbo_frag_data[3][3], 0.5f)															<< "width / texture width";
	expectUploaded(box);
}

TEST_F(hcDFragment3D_, ALineStripTakesItsColour)
{
	// B3D4: hcDLineStrip3D::setColor printed TODO, hiding hcDFragmentND's
	const Vec3D positions[2] = {Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0)};
	hcDLineStrip3D strip(2, positions);
	const uint red = char2RGBA8(255, 0, 0, 255);
	strip.setColor(red);
	EXPECT_EQ(colourOf(strip, 0), red);
	EXPECT_EQ(colourOf(strip, 1), red);
	EXPECT_EQ(strip.drawOptions.color, red);
	expectUploaded(strip);
}

TEST_F(hcDFragment3D_, AnEmptyLineStripLeaksNothing)
{
	// B3D4: a strip without positions leaked the arrays createFragmentByArrayTF did not take
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)													<< "nothing leaked before";
	{
		testing::internal::CaptureStderr();
		const hcDLineStrip3D strip(0, nullptr);
		testing::internal::GetCapturedStderr();
		EXPECT_EQ(strip.numVertices, 0u);
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0)													<< "nor by an empty strip";
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

TEST_F(hcDFragment3D_, ASphereAndACubeAreWhereTheirCentreSays)
{
	// B3D5: scaled through the homogeneous entry after the translation, the centre was at radius times pos
	const hcDSphere3D sphere(Vec3D(2.0, 0.0, 0.0), 0.5f);
	EXPECT_TRUE(near(placed(sphere, Vec3D(0.0, 0.0, 0.0)), Vec3D(2.0, 0.0, 0.0)));
	EXPECT_TRUE(near(placed(sphere, Vec3D(1.0, 0.0, 0.0)), Vec3D(2.5, 0.0, 0.0)));
	const hcDCubeSimple3D cube(Vec3D(0.0, -1.0, 3.0), 2.0f);
	EXPECT_TRUE(near(placed(cube, Vec3D(0.0, 0.0, 0.0)), Vec3D(0.0, -1.0, 3.0)));
	EXPECT_TRUE(near(placed(cube, Vec3D(0.5, 0.0, 0.0)), Vec3D(1.0, -1.0, 3.0)));
}

TEST_F(hcDFragment3D_, APlaneLiesAcrossItsNormal)
{
	// B3D6: the plane was always drawn in the xy plane
	const Vec3D normal = Vec3D(0.7, 1.0, 0.5) / Vec3D(0.7, 1.0, 0.5).length();
	const hcDPlane3D plane(Vec3D(0.7, 1.0, 0.5), 3.0f);
	const Vec3D centre = placed(plane, Vec3D(0.0, 0.0, 0.0));
	const Vec3D across = placed(plane, Vec3D(0.0, 0.0, 1.0)) - centre;								// its thickness
	EXPECT_NEAR(across.sp(normal), across.length(), 1e-6)												<< "along the normal";
	for (const Vec3D &side : {Vec3D(1.0, 0.0, 0.0), Vec3D(0.0, 1.0, 0.0)})
		EXPECT_NEAR((placed(plane, side) - centre).sp(normal), 0.0, 1e-5)								<< "its sides across it";
	EXPECT_NEAR((placed(plane, Vec3D(1.0, 0.0, 0.0)) - centre).length(), 3.0, 1e-5)				<< "its size";
}

TEST_F(hcDFragment3D_, AnEmptyFragmentProjectsToAnEmptyOne)
{
	// B3D8: init() made the fragment from the sizes and arrays the projection left unset for an empty original
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	hcDProjected4DObject projected{hcDFragment4D()};
	projected.update();
	const std::string printed = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_NE(printed.find("no vertices"), std::string::npos);
	EXPECT_EQ(projected.numVertices, 0u);
	EXPECT_EQ(projected.numIndices, 0u);
	EXPECT_EQ(projected.vao, 0u)																		<< "nothing on the GPU";
}

TEST_F(hcDFragment3D_, ACylinderHasThreeSidesAtLeast)
{
	// B3D7: fewer than 3 sides made an index count that wrapped round, or too few for the caps
	for (const uint sides : {2u, 1u, 0u})
	{
		testing::internal::CaptureStderr();
		const hcDCylinder3D cylinder(1.0f, 1.0f, sides);
		testing::internal::GetCapturedStderr();
		EXPECT_EQ(cylinder.los, 3u)																		<< sides;
		EXPECT_EQ(cylinder.numVertices, 6u)																<< sides;
		EXPECT_EQ(cylinder.numIndices, 3u * 6 + 2 * 3)													<< sides;
		expectIndicesInRange(cylinder);
	}
}

// no shape made by accident from one value; no projection without its fragment
static_assert(!std::is_convertible_v<Vec3D, hcDCubeSimple3D>);
static_assert(!std::is_convertible_v<Vec3D, hcDSphere3D>);
static_assert(!std::is_convertible_v<float, hcDCube3D>);
static_assert(!std::is_convertible_v<float, hcDCylinder3D>);
static_assert(!std::is_convertible_v<Vec3D, hcDVector3D>);
static_assert(!std::is_convertible_v<hcLine<3>, hcDLineSeg3D>);
static_assert(!std::is_convertible_v<float, hcDOrthotope3D>);
static_assert(!std::is_convertible_v<Vec3D, hcDPlane3D>);
static_assert(!std::is_convertible_v<hcDFragment4D, hcDProjected4DObject>);
static_assert(!std::is_default_constructible_v<hcDProjected4DObject>);

// copies and nothrow moves generated for every shape; deleted through the base
static_assert(std::has_virtual_destructor_v<hcDFragment3D>);
static_assert(std::is_copy_constructible_v<hcDSphere3D> && std::is_copy_assignable_v<hcDSphere3D>);
static_assert(std::is_copy_constructible_v<hcDPlane3D> && std::is_copy_assignable_v<hcDPlane3D>);
static_assert(std::is_copy_constructible_v<hcDProjected4DObject> && std::is_copy_assignable_v<hcDProjected4DObject>);
static_assert(std::is_nothrow_move_constructible_v<hcDCubeSimple3D> && std::is_nothrow_move_assignable_v<hcDCubeSimple3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDSphere3D> && std::is_nothrow_move_assignable_v<hcDSphere3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDCylinder3D> && std::is_nothrow_move_assignable_v<hcDCylinder3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDVector3D> && std::is_nothrow_move_assignable_v<hcDVector3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDLineStrip3D> && std::is_nothrow_move_assignable_v<hcDLineStrip3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDPlane3D> && std::is_nothrow_move_assignable_v<hcDPlane3D>);
static_assert(std::is_nothrow_move_constructible_v<hcDProjected4DObject>);
