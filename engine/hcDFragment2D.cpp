#include "engine/hcDFragment2D.h"
#include "engine/math/hcCircle.h"
#include "engine/hcDrawOptions.h"
#include <GL/glew.h>
#include "engine/hcWindowState.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"

#include <algorithm>
#include <utility>

// Each maker builds its mesh in arrays from new[] and hands them to createFragmentByArrayTF(), which takes them
// over (the storage is open by decision: refactor/BUGS.md, hcDFragmentND). That fails only without vertices, and
// every maker makes some — a circle four at least, an arc one — so its result is not checked.

namespace {

// the angle a segment about two pixels long spans on a circle of this radius, a quarter turn at most:
// asin(2 / (r * windowHeight)) has no value when r * windowHeight < 2 — a circle under two pixels, radius 0,
// or a window not sized yet (height 0)
double segmentAngle(float radius)
{
    return asin(std::min(2 / (radius * static_cast<float>(windowState().height)), 1.0f));
}

// turns a point about the origin by the angle whose sine and cosine are given; x is rounded to float before it
// turns y, as it always was
void turn(Vec2D &point, float sine, float cosine)
{
    const auto x    = static_cast<float>(point[0]);
    point(0)        = point[0] * cosine - point[1] * sine;
    point(1)        = x * sine + point[1] * cosine;
}

// the GL_LINES indices joining vertices 0 … n-1 in order — 0, 1,1, 2,2, …, n-1,n-1 — and, closed, back to 0:
// 2n - 1 indices, or 2n
void joinInOrder(uint *indices, uint n, bool closed)
{
    uint next = 0;
    indices[next++] = 0;
    for(uint k = 1; k < n; ++k)
    {
        indices[next++] = k;
        indices[next++] = k;
    }
    if(closed)
        indices[next] = 0;
}

// the draw options of the makers: coloured by the object's texture, unlit, in light grey
hcDrawOptions flatOptions(GLuint mode)
{
    hcDrawOptions draw;
    draw.computeLighting    = false;
    draw.useTexColor        = true;
    draw.renderingMode      = mode;
    draw.color              = char2RGBA8(233, 233, 233, 255);
    return draw;
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFragment2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcDFragment2D::dump() const{

    printf("Dumping hcDFragment2D:\n");
    hcDFragmentND<2, 5>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDPoint2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDPoint2D::hcDPoint2D(const Vec2D &point) :
    Vec2D(point)
{
    makeMesh();
}

void hcDPoint2D::makeMesh(){

    const uint numVert  = 4;
    const uint numInd   = 4;
    auto *vertices      = new VecVertexData2D[numVert];
    auto *indices       = new uint[numInd]{0, 1, 2, 3};                    // two lines: 0-1 and 2-3

    const Vec2D &point = *this;                                             // the diagonals of a square 0.02 wide
    const Vec2D diagonal(0.01, 0.01);
    const Vec2D antidiagonal(0.01, -0.01);
    const Vec<2, hcFloat> ends[numVert] = {point - diagonal, point + diagonal, point - antidiagonal, point + antidiagonal};
    const float tex[numVert][2]         = {{0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}, {1.0f, 0.0f}};

    for(uint i = 0; i < numVert; ++i)
    {
        vertices[i].setPos(Vec<2, float>(ends[i]));
        vertices[i].setTex(tex[i][0], tex[i][1]);
    }
    for(uint i = 1; i < numVert; ++i)                                       // the first never was: the 2D shader
        vertices[i].setColor(30, 200, 100, 255);                           // reads no vertex colour

    hcDrawOptions draw      = flatOptions(GL_LINES);
    draw.computeLighting    = true;
    draw.color              = char2RGBA8(50, 233, 50, 255);
    createFragmentByArrayTF(vertices, indices, numVert, numInd, draw);
}

void hcDPoint2D::dump() const{

    printf("Dumping hcDPoint2D:\n");
    Vec2D::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDLineSeg2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDLineSeg2D::hcDLineSeg2D(const hcLine<2> &line, float lambdaStart, float lambdaEnd) :
    hcLine<2>(line),
    lambda_i(lambdaStart),
    lambda_f(lambdaEnd)
{
    makeMesh();
}

void hcDLineSeg2D::makeMesh(){

    const uint numVert  = 2;
    const uint numInd   = 2;
    auto *vertices      = new VecVertexData2D[numVert];
    auto *indices       = new uint[numInd]{0, 1};

    vertices[0].setPos(Vec<2, float>(getPos(lambda_i)));
    vertices[0].setTex(0.0f, 0.0f);
    vertices[1].setPos(Vec<2, float>(getPos(lambda_f)));
    vertices[1].setTex(1.0f, 0.0f);
    for(uint i = 0; i < numVert; ++i)
        vertices[i].setColor(30, 200, 100, 255);

    createFragmentByArrayTF(vertices, indices, numVert, numInd, flatOptions(GL_LINES));
}

void hcDLineSeg2D::dump() const{

    printf("Dumping hcDLineSeg2D:\n");
    printf("v1: ");
    pos.dump();
    printf("v2: ");
    dir.dump();
    printf("lambda_i: %E, lambda_f: %E\n", lambda_i, lambda_f);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDCircle2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCircle2D::hcDCircle2D(const Vec2D &centre, float r) :
    hcCircleFlat<2>(centre, r)
{
    makeMesh();
}

void hcDCircle2D::makeMesh(){

    // the unit circle from the top, anticlockwise, in segments about two pixels long at the circle's size
    const auto numVert  = static_cast<uint>(2 * PI / segmentAngle(radius));
    const uint numInd   = 2 * numVert;
    auto *vertices      = new VecVertexData2D[numVert];
    auto *indices       = new uint[numInd];

    const auto dphi     = static_cast<float>(2 * PI / static_cast<float>(numVert));
    const float sine    = sinf(dphi);
    const float cosine  = cosf(dphi);
    Vec2D onCircle(0.0, 1.0);
    for(uint k = 0; k < numVert; ++k)
    {
        if(k > 0)
            turn(onCircle, sine, cosine);
        const Vec<2, float> vertex(onCircle);
        vertices[k].setPos(vertex);
        vertices[k].setTex(vertex[0], vertex[1]);
    }
    joinInOrder(indices, numVert, true);

    createFragmentByArrayTF(vertices, indices, numVert, numInd, flatOptions(GL_LINES));

    TFfrag.scaleAxis(0, radius);                    // the unit circle made, put where the circle is
    TFfrag.scaleAxis(1, radius);
    TFfrag.translate(pos);
}

void hcDCircle2D::dump() const{

    printf("Dumping hcDCircle2D:\n");
    printf("Circle-dump:\nradius:\t%E\npos:\t", radius);
    pos.dump();
    printf("# of Vertices: %u\n", numVertices);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDRectangle2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDRectangle2D::hcDRectangle2D(float w, float h) :
    hcRectangleFlat(w, h)
{
    makeMesh();
}

void hcDRectangle2D::makeMesh(){

    // the unit square about the origin, as two triangles
    const uint numVert  = 4;
    const uint numInd   = 6;
    auto *vertices      = new VecVertexData2D[numVert];
    auto *indices       = new uint[numInd]{0, 1, 2, 2, 1, 3};

    const float corners[numVert][4] = {{-0.5f,  0.5f, 0.0f, 1.0f}, {-0.5f, -0.5f, 0.0f, 0.0f},     // x, y, u, v
                                       { 0.5f,  0.5f, 1.0f, 1.0f}, { 0.5f, -0.5f, 1.0f, 0.0f}};
    for(uint i = 0; i < numVert; ++i)
    {
        vertices[i].setPos(corners[i][0], corners[i][1]);
        vertices[i].setTex(corners[i][2], corners[i][3]);
        vertices[i].setColor(50, 10, 180, 255);
    }

    createFragmentByArrayTF(vertices, indices, numVert, numInd, flatOptions(GL_TRIANGLES));

    TFfrag.scaleAxis(0, width);                     // scaled to the rectangle's size
    TFfrag.scaleAxis(1, height);
}

void hcDRectangle2D::dump() const{

    printf("Dumping hcDRectangle2D:\n");
    hcRectangleFlat::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFrame2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDMesh2D::hcDMesh2D(const std::vector<float> &xy, const std::vector<uint> &indices, GLuint mode, uint color)
{
    const auto numVert  = static_cast<uint>(xy.size() / 2);
    const auto numInd   = static_cast<uint>(indices.size());
    auto *vertices      = new VecVertexData2D[numVert];
    auto *index         = new uint[numInd];
    for(uint i = 0; i < numVert; ++i)
    {
        vertices[i].setPos(xy[2 * i], xy[2 * i + 1]);
        vertices[i].setTex(0.5f, 0.5f);                 // the one texel of the object's colour texture
    }
    std::copy(indices.begin(), indices.end(), index);

    hcDrawOptions draw      = flatOptions(mode);
    draw.depthTest          = false;
    draw.backfaceCulling    = false;
    draw.color              = color;
    createFragmentByArrayTF(vertices, index, numVert, numInd, draw);
}

void hcDMesh2D::dump() const{

    printf("Dumping hcDMesh2D: %u vertices, %u indices\n", numVertices, numIndices);
}

hcDFrame2D::hcDFrame2D(float w, float h, float border) :
    hcRectangleFlat(w, h),
    borderWidth(border)
{
    makeMesh();
}

void hcDFrame2D::makeMesh(){

    // four quads, each the border's width across one edge of the unit square about the origin
    const uint numVert  = 16;
    const uint numInd   = 24;
    auto *vertices      = new VecVertexData2D[numVert];
    auto *indices       = new uint[numInd]{ 0,  1,  2,  0,  2,  3,              // left
                                            4,  5,  6,  4,  6,  7,              // bottom
                                            8,  9, 10,  8, 10, 11,              // right
                                           12, 13, 14, 14, 15, 12};             // top

    const float e = 0.5f;                           // the edges' distance from the centre
    const float b = borderWidth / 2;                // half the border either side of an edge
    const float corners[numVert][2] = {{-e - b,  e + b}, {-e - b, -e - b}, {-e + b, -e - b}, {-e + b,  e + b},
                                       {-e - b, -e - b}, { e + b, -e - b}, { e + b, -e + b}, {-e - b, -e + b},
                                       { e - b, -e - b}, { e + b, -e - b}, { e + b,  e + b}, { e - b,  e + b},
                                       { e + b,  e - b}, { e + b,  e + b}, {-e - b,  e + b}, {-e - b,  e - b}};
    const float tex[4][2] = {{0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};    // each quad's the same
    for(uint i = 0; i < numVert; ++i)
    {
        vertices[i].setPos(corners[i][0], corners[i][1]);
        vertices[i].setTex(tex[i % 4][0], tex[i % 4][1]);
        vertices[i].setColor(200, 200, 20, 255);
    }

    createFragmentByArrayTF(vertices, indices, numVert, numInd, flatOptions(GL_TRIANGLES));

    TFfrag.scaleAxis(0, width);                     // scaled to the frame's size, the border with it
    TFfrag.scaleAxis(1, height);
}

void hcDFrame2D::dump() const{

    printf("Dumping hcDFrame2D:\n");
    hcRectangleFlat::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDHypLineSeg2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDHypLineSeg2D::hcDHypLineSeg2D(const Vec2D &a, const Vec2D &b){

    makeMesh(a, b);
}

void hcDHypLineSeg2D::makeMesh(const Vec2D &a, const Vec2D &b){

    const int kind = hcHLineFlat::init(a, b);

    if (kind == 2)                              // a diameter: the ends as parameters of the line through them
    {
        const hcLine2D straightline(pos, pos);
        lambda_i = straightline.pointProjection(a);
        lambda_f = straightline.pointProjection(b);
    }
    else if (kind == 1)                         // an arc: the ends' angles about its centre
    {
        Vec2D tempvec 	= a;
        tempvec 		-= pos;
        const Vec2D east(1.0, 0.0);

        if (tempvec[1] < 0)
            lambda_i = static_cast<float>(2 * PI - acos(tempvec.sp(east) / (radius + num_eps)));
        else
            lambda_i = static_cast<float>(acos(tempvec.sp(east) / (radius + num_eps)));

        tempvec = b;
        tempvec -= pos;

        if (tempvec[1] < 0)
            lambda_f = static_cast<float>(2 * PI - acos(tempvec.sp(east) / (radius + num_eps)));
        else
            lambda_f = static_cast<float>(acos(tempvec.sp(east) / (radius + num_eps)));

        orderLambda();
    }
    else                                        // the points determine no line: a segment of length zero
    {
        lambda_i = 0.0f;
        lambda_f = 0.0f;
        radius   = 0.0f;                        // hcHLineFlat's sign of a straight line: drawn between the ends
    }

    uint numVert                = 0;
    uint numInd                 = 0;
    VecVertexData2D *vertices   = nullptr;
    uint *indices               = nullptr;
    getHypLine2DArrays(&vertices, &indices, numVert, numInd);
    createFragmentByArrayTF(vertices, indices, numVert, numInd, flatOptions(GL_LINES));

    if(radius >= num_eps)                       // an arc: the unit circle's, scaled and moved onto the geodesic's circle
    {
        TFfrag.scale(radius);
        TFfrag.translate(pos);
    }
}

void hcDHypLineSeg2D::getHypLine2DArrays(VecVertexData2D **vboArrayIn, uint **iboArrayIn, uint &vertexCount, uint &indexCount){

    if(radius < num_eps)                        // a diameter, or no line: the segment between the ends
    {
        vertexCount                 = 2;
        indexCount                  = 2;
        VecVertexData2D *vertices   = *vboArrayIn = new VecVertexData2D[vertexCount];
        *iboArrayIn                 = new uint[indexCount]{0, 1};

        const hcLine2D straightline(pos, pos);
        vertices[0].setPos(Vec<2, float>(straightline.getPos(lambda_i)));
        vertices[0].setTex(0.0f, 0.0f);
        vertices[1].setPos(Vec<2, float>(straightline.getPos(lambda_f)));
        vertices[1].setTex(1.0f, 0.0f);
        for(uint i = 0; i < vertexCount; ++i)
            vertices[i].setColor(200, 30, 50, 255);
        return;
    }

    // an arc of the unit circle from lambda_i anticlockwise to lambda_f (ordered by makeMesh), in segments about
    // two pixels long at the geodesic's size
    vertexCount                 = detNumberOfSegments();
    indexCount                  = vertexCount * 2 - 1;
    VecVertexData2D *vertices   = *vboArrayIn = new VecVertexData2D[vertexCount];
    uint *indices               = *iboArrayIn = new uint[indexCount];

    const float dlambda = lambda_i < lambda_f ? (lambda_f - lambda_i) / static_cast<float>(vertexCount - 1)
                                              : static_cast<float>((lambda_f + (2 * PI - lambda_i)) / (vertexCount - 1));
    const float sine    = sinf(dlambda);
    const float cosine  = cosf(dlambda);
    Vec2D onCircle(cosf(lambda_i), sinf(lambda_i));
    for(uint k = 0; k < vertexCount; ++k)
    {
        if(k > 0)
            turn(onCircle, sine, cosine);
        const Vec<2, float> vertex(onCircle);
        vertices[k].setPos(vertex);
        vertices[k].setTex(vertex[0], vertex[1]);
        vertices[k].setColor(30, 200, 40, 255);
    }
    joinInOrder(indices, vertexCount, false);
}

void hcDHypLineSeg2D::orderLambda(){

    const bool shortArcFirst = (lambda_i < lambda_f && lambda_f < PI + lambda_i) || lambda_f + PI < lambda_i;
    if (!shortArcFirst)
        std::swap(lambda_i, lambda_f);
}

uint hcDHypLineSeg2D::detNumberOfSegments() const{

    if (lambda_i < lambda_f)
        return static_cast<uint>((lambda_f - lambda_i) / segmentAngle(radius) + 1);
    else
        return static_cast<uint>((lambda_f + (2 * PI - lambda_i)) / segmentAngle(radius) + 1);
}

void hcDHypLineSeg2D::dump() const{

    printf("Dumping hcDHypLineSeg2D:\n");
    for(uint i=0; i<numVertices;++i)
        printf("i: %u, x: %E, y: %E\n", i, vbo_frag_data[i][0], vbo_frag_data[i][1]);

    hcHLineFlat::dump();
}
