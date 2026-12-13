// Characterization tests for engine/hcDFragment2D — the 2D fragments: a point's cross, a line segment, a circle, a
// rectangle, a frame and a segment of a hyperbolic line in the Poincaré disc, each made as vertices, indices, draw
// options and a transformation, and uploaded. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcDFragment2D/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (F2D1–F2D4; the plan and refactor/BUGS.md): all fixed. The last tests pin the
// contract the refactoring gave the classes.
//
// The makers upload what they make: the tests run in a GL context without a display (tests/support/headlessGL.h),
// and are skipped where there is none. The number of segments of a circle or an arc depends on the window's height:
// the tests' is 1024 (tests/support/globals.cpp).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDFragment2D.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include <GL/glew.h>
#include "engine/hcWindowState.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// a 2D vertex's slots: position, texture coordinates, and the colour's bits
struct Vertex
{
	float x, y, u, v;
	uint colour;
};

Vertex vertexOf(const hcDFragment2D &frag, uint i)
{
	const VecVertexData2D &vertex = frag.vbo_frag_data[i];
	Vertex out{vertex[0], vertex[1], vertex[2], vertex[3], 0};
	std::memcpy(&out.colour, &vertex.content[4], sizeof out.colour);
	return out;
}

std::vector<uint> indicesOf(const hcDFragment2D &frag)
{
	return {frag.ibo_frag_data, frag.ibo_frag_data + frag.numIndices};
}

// a buffer's content as the GPU holds it
template<class T>
std::vector<T> fromGPU(GLenum target, GLuint buffer, size_t count)
{
	std::vector<T> content(count);
	glBindBuffer(target, buffer);
	glGetBufferSubData(target, 0, static_cast<GLsizeiptr>(count * sizeof(T)), content.data());
	glBindBuffer(target, 0);
	return content;
}

// all of a fragment's vertex floats, as bits
std::vector<uint> vertexBits(const hcDFragment2D &frag)
{
	std::vector<uint> bits(frag.numVertices * 5);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * 5], frag.vbo_frag_data[i].content, 5 * sizeof(float));
	return bits;
}

std::vector<uint> bitsOf(const std::vector<float> &floats)
{
	std::vector<uint> bits(floats.size());
	std::memcpy(bits.data(), floats.data(), floats.size() * sizeof(float));
	return bits;
}

// what the fragment is on the GPU: its own vertex array, and buffers holding its vertices and indices
void expectUploaded(const hcDFragment2D &frag)
{
	ASSERT_NE(frag.vao, 0u);
	ASSERT_NE(frag.vbo, 0u);
	ASSERT_NE(frag.ibo, 0u);
	EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, frag.vbo, frag.numVertices * 5)), vertexBits(frag));
	EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, frag.ibo, frag.numIndices), indicesOf(frag));
}

void expectTransformation(const hcDFragment2D &frag, const float (&expected)[3][3])
{
	for (uint i = 0; i < 3; ++i)
		for (uint j = 0; j < 3; ++j)
			EXPECT_EQ(frag.TFfrag(i, j), expected[i][j])									<< "TFfrag(" << i << ", " << j << ")";
}

constexpr float identity[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

// where the transformation puts a vertex (the 2D shader: transformation * (x, y, 1), then x and y)
Vec2D placed(const hcDFragment2D &frag, uint i)
{
	const Vertex v = vertexOf(frag, i);
	const MatrixNxN<3, float> &tf = frag.TFfrag;
	return {tf(0, 0) * v.x + tf(0, 1) * v.y + tf(0, 2), tf(1, 0) * v.x + tf(1, 1) * v.y + tf(1, 2)};
}

// a list of GL_LINES indices joining the vertices 0 … n-1 in order: 0, 1,1, 2,2, … — closed back to 0 or not
std::vector<uint> polyline(uint n, bool closed)
{
	std::vector<uint> indices{0};
	for (uint k = 1; k < n; ++k)
	{
		indices.push_back(k);
		indices.push_back(k);
	}
	if (closed)
		indices.push_back(0);
	return indices;
}

std::string firstLineOf(const std::string &text)
{
	return text.substr(0, text.find('\n'));
}

template<class F>
std::string printedBy(const F &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

// the window height the segment counts are computed for, for one test
class WindowHeight
{
public:
	explicit WindowHeight(int height) : saved(windowState().height)	{ windowState().height = height; }
	~WindowHeight()											{ windowState().height = saved; }
	WindowHeight(const WindowHeight &) = delete;
	WindowHeight &operator=(const WindowHeight &) = delete;
private:
	int saved;
};

const uint lightGrey = char2RGBA8(233, 233, 233, 255);

class hcDFragment2D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the makers

TEST_F(hcDFragment2D_, APointIsACrossOfTwoLines)
{
	const hcDPoint2D point(Vec2D(0.25, -0.5));
	EXPECT_EQ(point[0], 0.25);
	EXPECT_EQ(point[1], -0.5);

	ASSERT_EQ(point.numVertices, 4u);
	const float x = 0.25, y = -0.5;
	const float ends[4][2] = {	{static_cast<float>(0.25 - 0.01), static_cast<float>(-0.5 - 0.01)},	// the diagonals
								{static_cast<float>(0.25 + 0.01), static_cast<float>(-0.5 + 0.01)},	// ±(0.01, 0.01)
								{static_cast<float>(0.25 - 0.01), static_cast<float>(-0.5 + 0.01)},	// and ±(0.01, -0.01)
								{static_cast<float>(0.25 + 0.01), static_cast<float>(-0.5 - 0.01)}};
	const float tex[4][2] = {{0, 0}, {1, 1}, {0, 1}, {1, 0}};
	for (uint i = 0; i < 4; ++i)
	{
		const Vertex v = vertexOf(point, i);
		EXPECT_EQ(v.x, ends[i][0])																<< "vertex " << i;
		EXPECT_EQ(v.y, ends[i][1])																<< "vertex " << i;
		EXPECT_EQ(v.u, tex[i][0])																<< "vertex " << i;
		EXPECT_EQ(v.v, tex[i][1])																<< "vertex " << i;
		EXPECT_EQ(v.colour, i == 0 ? 0u : char2RGBA8(30, 200, 100, 255))						<< "vertex " << i;
	}
	EXPECT_NEAR(vertexOf(point, 0).x + vertexOf(point, 1).x, 2 * x, 1E-6)						<< "centred on the point";
	EXPECT_NEAR(vertexOf(point, 2).y + vertexOf(point, 3).y, 2 * y, 1E-6);

	EXPECT_EQ(indicesOf(point), (std::vector<uint>{0, 1, 2, 3}))								<< "two lines: 0-1 and 2-3";
	EXPECT_EQ(point.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_TRUE(point.drawOptions.computeLighting);
	EXPECT_TRUE(point.drawOptions.useTexColor);
	EXPECT_EQ(point.drawOptions.color, char2RGBA8(50, 233, 50, 255));
	EXPECT_EQ(point.texturePointer, 0u);
	expectTransformation(point, identity);
	expectUploaded(point);
}

TEST_F(hcDFragment2D_, ALineSegmentJoinsItsTwoParameters)
{
	const hcLine2D line(Vec2D(0.1, 0.2), Vec2D(0.5, -0.25));
	const hcDLineSeg2D segment(line, 0.25f, 0.75f);
	EXPECT_EQ(segment.pos, line.pos);
	EXPECT_EQ(segment.dir, line.dir);

	ASSERT_EQ(segment.numVertices, 2u);
	const Vec2D start = line.getPos(0.25), end = line.getPos(0.75);
	const Vertex v0 = vertexOf(segment, 0), v1 = vertexOf(segment, 1);
	EXPECT_EQ(v0.x, static_cast<float>(start[0]));
	EXPECT_EQ(v0.y, static_cast<float>(start[1]));
	EXPECT_EQ(v1.x, static_cast<float>(end[0]));
	EXPECT_EQ(v1.y, static_cast<float>(end[1]));
	EXPECT_EQ(v0.u, 0.0f);
	EXPECT_EQ(v0.v, 0.0f);
	EXPECT_EQ(v1.u, 1.0f);
	EXPECT_EQ(v1.v, 0.0f);
	EXPECT_EQ(v0.colour, char2RGBA8(30, 200, 100, 255));
	EXPECT_EQ(v1.colour, char2RGBA8(30, 200, 100, 255));

	EXPECT_EQ(indicesOf(segment), (std::vector<uint>{0, 1}));
	EXPECT_EQ(segment.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_FALSE(segment.drawOptions.computeLighting);
	EXPECT_TRUE(segment.drawOptions.useTexColor);
	EXPECT_EQ(segment.drawOptions.color, lightGrey);
	expectTransformation(segment, identity);
	expectUploaded(segment);
}

TEST_F(hcDFragment2D_, ACircleIsAClosedLoopOfSegmentsAPixelOrTwoLong)
{
	// the unit circle at the origin, where its vertices and its place agree (F2D1 below: elsewhere they do not):
	// a segment spans the angle asin(2 / (r * windowState().height)) — two pixels of 1024 — so 2 pi / asin(2 / 1024)
	// = 3216.99 → 3216 of them
	const hcDCircle2D circle(Vec2D(0.0, 0.0), 1.0f);
	EXPECT_EQ(circle.radius, 1.0f);
	ASSERT_EQ(circle.numVertices, 3216u);
	ASSERT_EQ(circle.numIndices, 2 * 3216u);

	const double step = 2 * PI / 3216;
	for (uint k = 0; k < circle.numVertices; ++k)
	{
		const Vertex v = vertexOf(circle, k);
		EXPECT_NEAR(v.x, -std::sin(k * step), 2E-4)												<< "vertex " << k;	// from (0, 1),
		EXPECT_NEAR(v.y, std::cos(k * step), 2E-4)												<< "vertex " << k;	// anticlockwise
		EXPECT_EQ(v.u, v.x)																		<< "vertex " << k;
		EXPECT_EQ(v.v, v.y)																		<< "vertex " << k;
		EXPECT_EQ(v.colour, 0u)																	<< "vertex " << k;
	}
	EXPECT_EQ(vertexOf(circle, 0).x, 0.0f);
	EXPECT_EQ(vertexOf(circle, 0).y, 1.0f);

	EXPECT_EQ(indicesOf(circle), polyline(3216, true))											<< "segment by segment, closed";
	EXPECT_EQ(circle.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_FALSE(circle.drawOptions.computeLighting);
	EXPECT_EQ(circle.drawOptions.color, lightGrey);
	expectTransformation(circle, identity);
	expectUploaded(circle);
}

TEST_F(hcDFragment2D_, ARectangleIsTwoTrianglesOfTheUnitSquareScaledToItsSize)
{
	const hcDRectangle2D rectangle(1.5f, 0.5f);
	EXPECT_EQ(rectangle.width, 1.5f);
	EXPECT_EQ(rectangle.height, 0.5f);

	ASSERT_EQ(rectangle.numVertices, 4u);
	const float corners[4][4] = {{-0.5f, 0.5f, 0, 1}, {-0.5f, -0.5f, 0, 0}, {0.5f, 0.5f, 1, 1}, {0.5f, -0.5f, 1, 0}};
	for (uint i = 0; i < 4; ++i)
	{
		const Vertex v = vertexOf(rectangle, i);
		EXPECT_EQ(v.x, corners[i][0])															<< "vertex " << i;
		EXPECT_EQ(v.y, corners[i][1])															<< "vertex " << i;
		EXPECT_EQ(v.u, corners[i][2])															<< "vertex " << i;
		EXPECT_EQ(v.v, corners[i][3])															<< "vertex " << i;
		EXPECT_EQ(v.colour, char2RGBA8(50, 10, 180, 255))										<< "vertex " << i;
	}
	EXPECT_EQ(indicesOf(rectangle), (std::vector<uint>{0, 1, 2, 2, 1, 3}));
	EXPECT_EQ(rectangle.drawOptions.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
	EXPECT_FALSE(rectangle.drawOptions.computeLighting);
	EXPECT_TRUE(rectangle.drawOptions.useTexColor);
	EXPECT_EQ(rectangle.drawOptions.color, lightGrey);
	const float scaled[3][3] = {{1.5f, 0, 0}, {0, 0.5f, 0}, {0, 0, 1}};
	expectTransformation(rectangle, scaled);
	expectUploaded(rectangle);
}

TEST_F(hcDFragment2D_, AFrameIsFourQuadsAlongTheUnitSquaresEdges)
{
	const hcDFrame2D frame(2.0f, 1.0f, 0.1f);
	EXPECT_EQ(frame.width, 2.0f);
	EXPECT_EQ(frame.height, 1.0f);

	// half the border either side of each edge of the unit square; each quad's texture coordinates the same
	const double b = 0.1f / 2;
	const auto at = [](double x, double y) { return std::vector<float>{static_cast<float>(x), static_cast<float>(y)}; };
	const std::vector<float> corners[16] = {
		at(-0.5 - b,  0.5 + b), at(-0.5 - b, -0.5 - b), at(-0.5 + b, -0.5 - b), at(-0.5 + b,  0.5 + b),	// left
		at(-0.5 - b, -0.5 - b), at( 0.5 + b, -0.5 - b), at( 0.5 + b, -0.5 + b), at(-0.5 - b, -0.5 + b),	// bottom
		at( 0.5 - b, -0.5 - b), at( 0.5 + b, -0.5 - b), at( 0.5 + b,  0.5 + b), at( 0.5 - b,  0.5 + b),	// right
		at( 0.5 + b,  0.5 - b), at( 0.5 + b,  0.5 + b), at(-0.5 - b,  0.5 + b), at(-0.5 - b,  0.5 - b)};	// top
	const float tex[4][2] = {{0, 1}, {0, 0}, {1, 1}, {1, 0}};

	ASSERT_EQ(frame.numVertices, 16u);
	for (uint i = 0; i < 16; ++i)
	{
		const Vertex v = vertexOf(frame, i);
		EXPECT_EQ(v.x, corners[i][0])															<< "vertex " << i;
		EXPECT_EQ(v.y, corners[i][1])															<< "vertex " << i;
		EXPECT_EQ(v.u, tex[i % 4][0])															<< "vertex " << i;
		EXPECT_EQ(v.v, tex[i % 4][1])															<< "vertex " << i;
		EXPECT_EQ(v.colour, char2RGBA8(200, 200, 20, 255))										<< "vertex " << i;
	}
	EXPECT_EQ(indicesOf(frame), (std::vector<uint>{0, 1, 2, 0, 2, 3,  4, 5, 6, 4, 6, 7,  8, 9, 10, 8, 10, 11,
												   12, 13, 14, 14, 15, 12}));
	EXPECT_EQ(frame.drawOptions.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
	EXPECT_FALSE(frame.drawOptions.computeLighting);
	EXPECT_EQ(frame.drawOptions.color, lightGrey);
	const float scaled[3][3] = {{2.0f, 0, 0}, {0, 1.0f, 0}, {0, 0, 1}};
	expectTransformation(frame, scaled);
	expectUploaded(frame);
}

TEST_F(hcDFragment2D_, AHyperbolicArcRunsFromOneEndToTheOther)
{
	// (0.5, 0) and (0, 0.5): the geodesic is the circle about (1.25, 1.25) of radius sqrt(2.125), orthogonal to the
	// unit circle. The vertices are on the unit circle; the transformation scales and moves them onto the arc
	const Vec2D a(0.5, 0.0), b(0.0, 0.5);
	const hcDHypLineSeg2D arc(a, b);
	EXPECT_NEAR(arc.pos[0], 1.25, 1E-5);
	EXPECT_NEAR(arc.pos[1], 1.25, 1E-5);
	EXPECT_NEAR(arc.radius, std::sqrt(2.125), 1E-5);

	// the arc between the ends' angles about the centre, 28.07°, in steps of two pixels: 365.7 → 366 vertices
	const float r = arc.radius;
	const double span = std::atan2(a[1] - arc.pos[1], a[0] - arc.pos[0]) - std::atan2(b[1] - arc.pos[1], b[0] - arc.pos[0]);
	ASSERT_EQ(arc.numVertices, static_cast<uint>(std::fabs(span) / std::asin(2 / (r * 1024.0f)) + 1));
	ASSERT_EQ(arc.numVertices, 366u);
	EXPECT_EQ(indicesOf(arc), polyline(366, false))												<< "open: 2 * 366 - 1 indices";

	for (uint k = 0; k < arc.numVertices; ++k)
	{
		const Vertex v = vertexOf(arc, k);
		EXPECT_NEAR(std::hypot(v.x, v.y), 1.0, 1E-5)												<< "vertex " << k;
		EXPECT_EQ(v.u, v.x)																		<< "vertex " << k;
		EXPECT_EQ(v.v, v.y)																		<< "vertex " << k;
		EXPECT_EQ(v.colour, char2RGBA8(30, 200, 40, 255))										<< "vertex " << k;
	}
	const float onto[3][3] = {{r, 0, static_cast<float>(arc.pos[0])}, {0, r, static_cast<float>(arc.pos[1])}, {0, 0, r}};
	expectTransformation(arc, onto);

	const Vec2D first = placed(arc, 0), last = placed(arc, arc.numVertices - 1);
	const bool forwards = (first - a).length() < (first - b).length();
	EXPECT_NEAR(((forwards ? a : b) - first).length(), 0.0, 1E-4)								<< "one end";
	EXPECT_NEAR(((forwards ? b : a) - last).length(), 0.0, 1E-4)								<< "the other";

	EXPECT_EQ(arc.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_FALSE(arc.drawOptions.computeLighting);
	EXPECT_EQ(arc.drawOptions.color, lightGrey);
	expectUploaded(arc);
}

TEST_F(hcDFragment2D_, AStraightHyperbolicSegmentIsItsTwoEnds)
{
	// points in line with the origin: the geodesic is a diameter, drawn as the segment between them (scene 0's)
	const Vec2D a(0.55, 0.55), b(0.5, 0.5);
	const hcDHypLineSeg2D segment(a, b);
	EXPECT_EQ(segment.radius, 0.0f)																<< "hcHLineFlat's sign of a straight line";

	ASSERT_EQ(segment.numVertices, 2u);
	const Vertex v0 = vertexOf(segment, 0), v1 = vertexOf(segment, 1);
	EXPECT_NEAR(v0.x, 0.55, 1E-6);
	EXPECT_NEAR(v0.y, 0.55, 1E-6);
	EXPECT_NEAR(v1.x, 0.5, 1E-6);
	EXPECT_NEAR(v1.y, 0.5, 1E-6);
	EXPECT_EQ(v0.u, 0.0f);
	EXPECT_EQ(v1.u, 1.0f);
	EXPECT_EQ(v0.colour, char2RGBA8(200, 30, 50, 255));
	EXPECT_EQ(v1.colour, char2RGBA8(200, 30, 50, 255));
	EXPECT_EQ(indicesOf(segment), (std::vector<uint>{0, 1}));
	expectTransformation(segment, identity);
	expectUploaded(segment);
}

//------------------------------------------------------------------------------------------------------------
// copies

namespace {

// the same mesh, draw options and transformation, uploaded to buffers of its own
void expectSameFragment(const hcDFragment2D &copy, const hcDFragment2D &original)
{
	EXPECT_EQ(vertexBits(copy), vertexBits(original));
	EXPECT_EQ(indicesOf(copy), indicesOf(original));
	EXPECT_EQ(copy.drawOptions.renderingMode, original.drawOptions.renderingMode);
	EXPECT_EQ(copy.drawOptions.color, original.drawOptions.color);
	EXPECT_EQ(copy.texturePointer, original.texturePointer);
	for (uint i = 0; i < 3; ++i)
		for (uint j = 0; j < 3; ++j)
			EXPECT_EQ(copy.TFfrag(i, j), original.TFfrag(i, j));
	EXPECT_NE(copy.vao, original.vao);
	EXPECT_NE(copy.vbo, original.vbo);
	expectUploaded(copy);
}

}	// namespace

TEST_F(hcDFragment2D_, ACopyIsTheSameShapeInBuffersOfItsOwn)
{
	// hcDPoint2D's copy constructor is declared and not defined: its copy is tested once it exists (pass F)
	const hcDLineSeg2D segment(hcLine2D(Vec2D(0.1, 0.2), Vec2D(0.5, -0.25)), 0.25f, 0.75f);
	const hcDLineSeg2D segmentCopy(segment);
	expectSameFragment(segmentCopy, segment);
	EXPECT_EQ(segmentCopy.pos, segment.pos);
	EXPECT_EQ(segmentCopy.dir, segment.dir);

	const hcDCircle2D circle(Vec2D(0.5, -0.25), 0.25f);
	const hcDCircle2D circleCopy(circle);
	expectSameFragment(circleCopy, circle);
	EXPECT_EQ(circleCopy.pos, circle.pos);
	EXPECT_EQ(circleCopy.radius, circle.radius);

	const hcDRectangle2D rectangle(1.5f, 0.5f);
	const hcDRectangle2D rectangleCopy(rectangle);
	expectSameFragment(rectangleCopy, rectangle);
	EXPECT_EQ(rectangleCopy.width, rectangle.width);

	const hcDFrame2D frame(2.0f, 1.0f, 0.1f);
	const hcDFrame2D frameCopy(frame);
	expectSameFragment(frameCopy, frame);
	EXPECT_EQ(frameCopy.height, frame.height);

	const hcDHypLineSeg2D arc(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	const hcDHypLineSeg2D arcCopy(arc);
	expectSameFragment(arcCopy, arc);
	EXPECT_EQ(arcCopy.pos, arc.pos);
	EXPECT_EQ(arcCopy.radius, arc.radius);
}

TEST_F(hcDFragment2D_, AnAssignedFragmentIsACopy)
{
	const hcDPoint2D point(Vec2D(0.25, -0.5));
	hcDPoint2D pointAssigned(Vec2D(-0.75, 0.0));
	pointAssigned = point;
	expectSameFragment(pointAssigned, point);
	EXPECT_EQ(pointAssigned[0], 0.25);

	const hcDCircle2D circle(Vec2D(0.5, -0.25), 0.25f);
	hcDCircle2D circleAssigned(Vec2D(0.0, 0.0), 1.0f);
	circleAssigned = circle;
	expectSameFragment(circleAssigned, circle);
	EXPECT_EQ(circleAssigned.radius, 0.25f);

	const hcDHypLineSeg2D arc(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	hcDHypLineSeg2D arcAssigned(Vec2D(0.55, 0.55), Vec2D(0.5, 0.5));
	arcAssigned = arc;
	expectSameFragment(arcAssigned, arc);
	EXPECT_EQ(arcAssigned.radius, arc.radius);
}

//------------------------------------------------------------------------------------------------------------
// dump

TEST_F(hcDFragment2D_, EachDumpNamesItsClass)
{
	EXPECT_EQ(firstLineOf(printedBy([] { hcDPoint2D(Vec2D(0.25, -0.5)).dump(); })), "Dumping hcDPoint2D:");
	EXPECT_EQ(firstLineOf(printedBy([] { hcDLineSeg2D(hcLine2D(), 0.0f, 1.0f).dump(); })), "Dumping hcDLineSeg2D:");
	EXPECT_EQ(firstLineOf(printedBy([] { hcDCircle2D(Vec2D(0.0, 0.0), 1.0f).dump(); })), "Dumping hcDCircle2D:");
	EXPECT_EQ(firstLineOf(printedBy([] { hcDRectangle2D(1.0f, 1.0f).dump(); })), "Dumping hcDRectangle2D:");
	EXPECT_EQ(firstLineOf(printedBy([] { hcDFrame2D(1.0f, 1.0f, 0.01f).dump(); })), "Dumping hcDFrame2D:");
	EXPECT_EQ(firstLineOf(printedBy([] { hcDHypLineSeg2D(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5)).dump(); })),
			  "Dumping hcDHypLineSeg2D:");
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(hcDFragment2D_, ACircleIsWhereItsCentreAndRadiusSay)
{
	// F2D1: the vertices were the unit circle at the origin, and the transformation the identity
	const Vec2D centre(0.5, -0.25);
	const hcDCircle2D circle(centre, 0.25f);
	for (uint k = 0; k < circle.numVertices; ++k)
		EXPECT_NEAR((placed(circle, k) - centre).length(), 0.25, 1E-4)						<< "vertex " << k;
	EXPECT_NEAR((placed(circle, 0) - Vec2D(0.5, 0.0)).length(), 0.0, 1E-6)				<< "from the top, as before";
}

TEST_F(hcDFragment2D_, ACircleUnderTwoPixelsStillHasSegments)
{
	// F2D2: asin(2 / (r * windowState().height)) of an argument above 1 was NaN: no vertices, and writes past them
	const auto expectSquare = [](const hcDCircle2D &circle)
	{
		ASSERT_EQ(circle.numVertices, 4u)															<< "quarter turns: 2 pi / asin(1)";
		EXPECT_EQ(indicesOf(circle), polyline(4, true));
		for (uint k = 0; k < 4; ++k)
			EXPECT_NEAR(std::hypot(vertexOf(circle, k).x, vertexOf(circle, k).y), 1.0, 1E-6)	<< "vertex " << k;
	};
	expectSquare(hcDCircle2D(Vec2D(0.0, 0.0), 0.001f));										// a radius of one pixel
	{
		const WindowHeight unsized(0);															// no window yet
		expectSquare(hcDCircle2D(Vec2D(0.0, 0.0), 1.0f));
	}
}

TEST_F(hcDFragment2D_, AHyperbolicArcUnderTwoPixelsStillHasAVertex)
{
	// F2D2: the arc's count, likewise NaN: 0 vertices and 2 * 0 - 1 indices
	const WindowHeight unsized(0);
	const hcDHypLineSeg2D arc(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	ASSERT_EQ(arc.numVertices, 1u)																<< "28° in quarter turns, plus one";
	EXPECT_EQ(indicesOf(arc), polyline(1, false));
}

TEST_F(hcDFragment2D_, AHyperbolicSegmentMadeAgainDoesNotCompoundItsTransformation)
{
	// F2D3: init() scaled and moved the transformation it had, not the identity. Since the refactoring's pass A a
	// segment is made once, by its constructor, and made again by assigning a new one
	const hcDHypLineSeg2D fresh(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	hcDHypLineSeg2D again(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	again = hcDHypLineSeg2D(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	for (uint i = 0; i < 3; ++i)
		for (uint j = 0; j < 3; ++j)
			EXPECT_EQ(again.TFfrag(i, j), fresh.TFfrag(i, j))									<< "TFfrag(" << i << ", " << j << ")";

	again = hcDHypLineSeg2D(Vec2D(0.55, 0.55), Vec2D(0.5, 0.5));								// straight after an arc
	expectTransformation(again, identity);
}

TEST_F(hcDFragment2D_, PointsOutsideTheDiscMakeASegmentOfLengthZero)
{
	// F2D3: hcHLineFlat::init failed and the ends stayed unset: vertices from indeterminate floats
	const hcDHypLineSeg2D nothing(Vec2D(1.5, 0.0), Vec2D(0.0, 1.5));
	ASSERT_EQ(nothing.numVertices, 2u);
	const Vertex v0 = vertexOf(nothing, 0), v1 = vertexOf(nothing, 1);
	EXPECT_EQ(v0.x, v1.x);
	EXPECT_EQ(v0.y, v1.y);
}

TEST_F(hcDFragment2D_, AnAssignedFrameIsACopy)
{
	// F2D4: the assignment made the frame anew from the other's size and border
	hcDFrame2D frame(2.0f, 1.0f, 0.1f);
	frame.drawOptions.color	= char2RGBA8(1, 2, 3, 4);
	frame.texturePointer	= 3;
	frame.TFfrag(0, 2)		= 0.25f;
	hcDFrame2D assigned(1.0f, 1.0f, 0.01f);
	assigned = frame;
	expectSameFragment(assigned, frame);
}

TEST_F(hcDFragment2D_, AFragmentsDumpNamesItsClass)
{
	// F2D4: hcDFragment2D::dump() said hcDFragment3D
	EXPECT_EQ(firstLineOf(printedBy([] { hcDFragment2D().dump(); })), "Dumping hcDFragment2D:");
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring: constructors that construct, copies and moves generated

TEST_F(hcDFragment2D_, APointCopiesSinceItsCopyConstructorExists)
{
	const hcDPoint2D point(Vec2D(0.25, -0.5));
	const hcDPoint2D copy(point);															// declared, never defined before
	expectSameFragment(copy, point);
	EXPECT_EQ(copy[0], 0.25);
	EXPECT_EQ(copy[1], -0.5);
}

TEST_F(hcDFragment2D_, AMoveTakesTheMeshAndTheGLObjects)
{
	hcDCircle2D circle(Vec2D(0.5, -0.25), 0.25f);
	const std::vector<uint> bits = vertexBits(circle);
	const GLuint vao = circle.vao, vbo = circle.vbo;

	const hcDCircle2D moved(std::move(circle));
	EXPECT_EQ(moved.vao, vao);
	EXPECT_EQ(moved.vbo, vbo);
	EXPECT_EQ(vertexBits(moved), bits);
	EXPECT_EQ(moved.radius, 0.25f);
	EXPECT_EQ(circle.numVertices, 0u)															<< "the source left empty";
	EXPECT_EQ(circle.vao, 0u);

	hcDHypLineSeg2D arc(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5));
	const GLuint arcVao = arc.vao;
	hcDHypLineSeg2D assigned(Vec2D(0.55, 0.55), Vec2D(0.5, 0.5));
	assigned = std::move(arc);
	EXPECT_EQ(assigned.vao, arcVao);
	EXPECT_EQ(assigned.numVertices, 366u);
	expectUploaded(assigned);
}

TEST_F(hcDFragment2D_, AMeshIsItsVerticesAndIndicesAsGivenInOneColourDrawnInOrder)
{
	const std::vector<float> xy{-0.5f, -0.25f, 0.5f, -0.25f, 0.0f, 0.75f};
	const std::vector<uint> indices{0, 1, 2};
	const uint colour = char2RGBA8(10, 20, 30, 255);
	const hcDMesh2D mesh(xy, indices, GL_TRIANGLES, colour);

	ASSERT_EQ(mesh.numVertices, 3u);
	for (uint i = 0; i < 3; ++i)
	{
		const Vertex v = vertexOf(mesh, i);
		EXPECT_EQ(v.x, xy[2 * i])																<< "vertex " << i;
		EXPECT_EQ(v.y, xy[2 * i + 1])															<< "vertex " << i;
		EXPECT_EQ(v.u, 0.5f)																	<< "the colour texture's one texel";
		EXPECT_EQ(v.v, 0.5f);
	}
	EXPECT_EQ(indicesOf(mesh), indices);
	EXPECT_EQ(mesh.drawOptions.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
	EXPECT_EQ(mesh.drawOptions.color, colour);
	EXPECT_FALSE(mesh.drawOptions.depthTest)													<< "drawn over what was drawn before";
	EXPECT_FALSE(mesh.drawOptions.backfaceCulling)												<< "both faces";
	EXPECT_FALSE(mesh.drawOptions.computeLighting);
	expectTransformation(mesh, identity);
	expectUploaded(mesh);

	const hcDMesh2D lines({0.0f, 0.0f, 1.0f, 1.0f}, {0, 1}, GL_LINES, colour);
	EXPECT_EQ(lines.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_EQ(firstLineOf(printedBy([&] { lines.dump(); })), "Dumping hcDMesh2D: 2 vertices, 2 indices");
}

TEST_F(hcDFragment2D_, TheDefaultsAreMadeToo)
{
	const hcDFragment2D empty;
	EXPECT_EQ(empty.numVertices, 0u)															<< "no mesh until a shape makes one";
	EXPECT_EQ(empty.vao, 0u);

	const hcDPoint2D origin;																	// the cross about the origin
	ASSERT_EQ(origin.numVertices, 4u);
	EXPECT_EQ(vertexOf(origin, 1).x, 0.01f);
	expectUploaded(origin);

	const hcDFrame2D frame;																		// the unit square's, 0.01 wide
	ASSERT_EQ(frame.numVertices, 16u);
	EXPECT_EQ(vertexOf(frame, 0).x, -0.5f - 0.01f / 2);
	expectUploaded(frame);
}

// constructors from one value are explicit: no shape made by accident from a point, a line or a number
static_assert(!std::is_convertible_v<Vec2D, hcDPoint2D>);
static_assert(!std::is_convertible_v<hcLine<2>, hcDLineSeg2D>);
static_assert(!std::is_convertible_v<Vec2D, hcDCircle2D>);
static_assert(!std::is_convertible_v<float, hcDRectangle2D>);
static_assert(!std::is_convertible_v<float, hcDFrame2D>);
static_assert(!std::is_convertible_v<Vec2D, hcDHypLineSeg2D>);

// copies and moves generated for every shape (rule of zero), moves that cannot throw
static_assert(std::is_copy_constructible_v<hcDPoint2D> && std::is_copy_assignable_v<hcDPoint2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDPoint2D> && std::is_nothrow_move_assignable_v<hcDPoint2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDLineSeg2D> && std::is_nothrow_move_assignable_v<hcDLineSeg2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDCircle2D> && std::is_nothrow_move_assignable_v<hcDCircle2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDRectangle2D> && std::is_nothrow_move_assignable_v<hcDRectangle2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDFrame2D> && std::is_nothrow_move_assignable_v<hcDFrame2D>);
static_assert(std::is_nothrow_move_constructible_v<hcDHypLineSeg2D> && std::is_nothrow_move_assignable_v<hcDHypLineSeg2D>);
// hcDObject2D owns its fragments and deletes them through the base
static_assert(std::has_virtual_destructor_v<hcDFragment2D>);
