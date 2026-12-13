#include "engine/math/hcMatrix.h"
#include "engine/application.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcConstants.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"
#include "engine/hcImageFITS.h"

#include "src/helioMagfield.h"

#include <cmath>
#include <fstream>
#include <utility>
#include <vector>
#include <iostream>



using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Application
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


Application::Application(const std::string &appTitle, GLuint program, GLFWwindow *appWindow) :
    title(appTitle),
    programID(program),
    window(appWindow)
{}



//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          test2Dapp
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void test2Dapp::init(){

    initialized = true;
}

void test2Dapp::bindKeys()
{
    // the arrows and WASD steer by the screen: 0 right, 1 up, 2 left, 3 down
    const std::array<std::array<int, 3>, 4> steering{{{GLFW_KEY_RIGHT, GLFW_KEY_D, 0}, {GLFW_KEY_UP, GLFW_KEY_W, 1},
                                                      {GLFW_KEY_LEFT, GLFW_KEY_A, 2}, {GLFW_KEY_DOWN, GLFW_KEY_S, 3}}};
    const std::array<const char *, 4> names{"right", "up", "left", "down"};
    for(const auto &[arrow, letter, way] : steering)
    {
        const std::string what = std::string("steer ") + names[static_cast<std::size_t>(way)];
        keys.onPress(arrow,  what, [this, way = way]{ chase.steer(way); });
        keys.onPress(letter, what, [this, way = way]{ chase.steer(way); });
    }
    keys.onPress(GLFW_KEY_ENTER,    "start a game",                         [this]{ chase.start(); });
    keys.onPress(GLFW_KEY_KP_ENTER, "start a game",                         [this]{ chase.start(); });
    keys.onPress(GLFW_KEY_P,        "pause the game, or go on",             [this]{ chase.togglePause(); });
    keys.onPress(GLFW_KEY_V,        "follow the player, or show the maze about its house",
                 [this]{ chase.following = !chase.following; });
    keys.onPress(GLFW_KEY_G,        "show or hide the tiling under the floor",  [this]{ chase.showGrid = !chase.showGrid; });
    keys.onPress(GLFW_KEY_T,        "show or hide the first test figures",  [this]{ showFigures = !showFigures; });

    // the zoom: + and - where a US keyboard has them and where a German one does, and the keypad's; the wheel in
    // control()
    for(const int key : {GLFW_KEY_EQUAL, GLFW_KEY_RIGHT_BRACKET, GLFW_KEY_KP_ADD})
        keys.onPress(key, "zoom in, up to the closest view",                [this]{ chase.zoomIn(); });
    for(const int key : {GLFW_KEY_MINUS, GLFW_KEY_SLASH, GLFW_KEY_KP_SUBTRACT})
        keys.onPress(key, "zoom out, until the whole maze is in sight",     [this]{ chase.zoomOut(); });
    keys.onPress(GLFW_KEY_HOME,     "the closest view",                     [this]{ chase.zoom = 1.0; });
}

void test2Dapp::drawFigures(float timediff){

    const float d_phi = 1E0;
    v2.rotate(d_phi * timediff);
    //static_cast<hcLine<2>*>(static_cast<hcDLineSeg2D*>(static_cast<hcDFragment2D*>(&l_seg2[0])))->set(origin, v2);

    hypP2.init(fragmentForAnObject<hcDPoint2D>(v2));

    test.appendObject(hyperbolicplane);
    test.appendObject(l_seg1);
    test.appendObject(hypP1);
    test.appendObject(testkreis);
    test.appendObject(testkreis2);

    dickertest.init(fragmentForAnObject<hcDHypLineSeg2D>(v1, v2));
    test.appendObject(dickertest);
    Matrix3x3 identity2D;
    identity2D.loadIdentity();
    test.appendObject(l_seg2, identity2D);
    test.appendObject(hypP2, identity2D);

    degline.init(fragmentForAnObject<hcDHypLineSeg2D>(v5, v6));

    test.appendObject(degline);
    //test.appendObject(rectangle);
    test.appendObject(frame);
}

void test2Dapp::drawFunc(float timediff){

    if(!initialized)
        init();
    test.init();

    // the disc as large as the window's shorter side allows, round in normalized device coordinates
    const hcWindowState &state  = windowState();
    const double aspect         = state.viewAspectRatio > 0.0f ? state.viewAspectRatio : 1.0;
    constexpr double size       = 0.96;
    const double scaleX         = aspect >= 1.0 ? size / aspect : size;
    const double scaleY         = aspect >= 1.0 ? size : size * aspect;

    std::size_t used = 0;
    for(const hcMazeLayer &layer : chase.draw(scaleX, scaleY))
    {
        if(layer.indices.empty())
            continue;
        if(used == chaseLayers.size())
            chaseLayers.push_back(std::make_unique<hcDObject2D>());
        hcDObject2D &object = *chaseLayers[used++];
        object.init(fragmentForAnObject<hcDMesh2D>(layer.xy, layer.indices,
                                                   layer.triangles ? GL_TRIANGLES : GL_LINES,
                                                   char2RGBA8(layer.colour[0], layer.colour[1], layer.colour[2], layer.colour[3])));
        test.appendObject(object);
    }

    if(showFigures)
        drawFigures(timediff);

    test.draw(programID);

    updateHud();
    hud.draw();
}

void test2Dapp::updateHud()
{
    const hcWindowState &state  = windowState();
    const std::string status    = chase.statusText();
    const std::string message   = chase.messageText();
    if(status == hudStatus && message == hudMessage
       && state.framebufferWidth == hudWidth && state.framebufferHeight == hudHeight)
        return;
    hudStatus   = status;
    hudMessage  = message;
    hudWidth    = state.framebufferWidth;
    hudHeight   = state.framebufferHeight;

    // as the overlay prints them: 14 points, in its font; a box two pixels larger, for the rounding
    const Fonthandler font("../data/Roboto-Regular.ttf", 14);
    hud.init();
    const auto place = [&](const std::string &text, bool top)
    {
        if(text.empty())
            return;
        uint width = 0, height = 0;
        font.getImgDim(text, 0, 0, width, height);
        const float w = state.relWidth(width + 2);
        const float h = state.relHeight(height + 2);
        const float margin = state.relHeight(10);
        const Vec2D centre = top ? Vec2D(-1.0f + state.relWidth(10) + w / 2.0f, 1.0f - margin - h / 2.0f)
                                 : Vec2D(0.0f, -1.0f + margin + h / 2.0f + state.relHeight(20));
        const int screen = hud.createTextScreen(centre, w, h);
        if(screen >= 0)
            (void)hud.addTextTexture(text, h, w, static_cast<uint>(screen));
    };
    place(status, true);
    place(message, false);
}

void test2Dapp::control(float timediff, int128 /*dt*/, double /*scrollX*/, double scrollY, bool /*updateCamera*/){

    // the wheel zooms, a step a notch: away from the user in, towards the user out
    for(int notch = 0; notch < static_cast<int>(std::lround(std::fabs(scrollY))); ++notch)
        scrollY > 0.0 ? chase.zoomIn() : chase.zoomOut();
    chase.update(timediff);
}//*/

namespace {

// every basic plane of dim-dimensional space: each pair of axes, in order — 3 in 3D, 6 in 4D, 10 in 5D
std::vector<std::pair<uint, uint>> basicPlanes(uint dim)
{
    std::vector<std::pair<uint, uint>> planes;
    for(uint a=0; a<dim; ++a)
        for(uint b=a+1; b<dim; ++b)
            planes.emplace_back(a, b);
    return planes;
}

// the rotation by an angle in the plane of axes a and b, from rest: a turn computed afresh, not accumulated
template<uint n>
MatrixNxN<n, hcFloat> planeRotation(uint a, uint b, hcFloat angle)
{
    MatrixNxN<n, hcFloat> rotation;
    rotation.loadIdentity();
    rotation.rotatePlane(a, b, angle);
    return rotation;
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          test3Dapp
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

//*
void test3Dapp::init(){

    // the fragments are made for objects to take over: placed below, each in an object of the app's
    sphere      = &fragmentForAnObject<hcDSphere3D>(Vec3D(0.0, 0.0, 0.0), 0.5);
    cubeSimple  = &fragmentForAnObject<hcDCubeSimple3D>();
    cube        = std::make_unique<hcDCube3D>();                   // made, never placed
    cylinder    = &fragmentForAnObject<hcDCylinder3D>();
    vector      = &fragmentForAnObject<hcDVector3D>();
    orthotope   = &fragmentForAnObject<hcDOrthotope3D>(2.0, 2.0, 0.001);
    plane       = &fragmentForAnObject<hcDPlane3D>(Vec3D(0.7, 1.0, 0.5), 5.0);
    lineSeg     = &fragmentForAnObject<hcDLineSeg3D>(hcLine<3>(Vec3D(1.0, 1.0, 1.0), Vec3D(1.0, 0.0, 0.0)), 0.0, 2.0);

    // an object of a fragment, the app's, in the scene at a place
    const auto place = [this](hcDFragment3D &fragment, const Matrix4x4 &where) -> hcDObject3D &
    {
        objects.push_back(std::make_unique<hcDObject3D>(fragment));
        scene.appendObject(*objects.back(), where);
        return *objects.back();
    };
    //falcon      = new hcDObject3D;

    const hcPerspectiveProjection4D cam4proj(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0, 1.0, 100.0, "12");
    const Vec4D campos(0.0, 0.0, 0.0, -2.0);
    const hcCamera4D camera4(cam4proj, campos);
    const CubeSimple4D tesseract(1.0);
    cout << "Tesseract created\n";fflush(stdout);

    projTesseract = &fragmentForAnObject<hcDProjected4DObject>(tesseract, camera4);
    tesseractTF   = projTesseract->original.TFfrag;

    printf("3D projected Tesseract created\n");fflush(stdout);

    // the penteract: projected along its fifth axis into 4D, that 4D shadow through the tesseract's camera into 3D.
    // x, y, z and w within ±0.5 make the shadow about as wide as the tesseract
    const hcPerspectiveProjection5D cam5proj(-0.5, 0.5, -0.5, 0.5, -0.5, 0.5, -0.5, 0.5, 1.0, 100.0);
    projPenteract5  = std::make_unique<hcDProjected5DObject>(CubeSimple5D(1.0), cam5proj);
    penteractTF     = projPenteract5->original.TFfrag;
    projPenteract   = &fragmentForAnObject<hcDProjected4DObject>(*projPenteract5, camera4);

    std::vector<Vec3D> stripPosData(100);
    for(uint i=0; i<100; ++i)
        stripPosData[i] = Vec3D(cos(2*PI * i / 50.0), sin(2*PI * i / 30.0), cos(2*PI * i / 100.0));

    lineStrip   = &fragmentForAnObject<hcDLineStrip3D>(100, stripPosData.data());
    pointCloud  = &fragmentForAnObject<hcDPointCloud3D>(100, stripPosData.data());

    //falcon->loadMesh("../data/3Dmodels/astroBoy_walk_Max.DAE");

    startView();

    Matrix4x4 tf;
    //scene.appendObject(*(new hcDObject3D(*cube)));

    tf.loadIdentity();
    tf.translate(1.0,1.0,0.0);
    place(*sphere, tf);

    tf.loadIdentity();
    tf.translate(3.0,1.0,0.0);
    place(*orthotope, tf);

    tf.loadIdentity();
    tf.translate(3.0,3.0,-1.0);
    place(*plane, tf);

    tf.loadIdentity();
    tf.translate(1.0,3.0,0.0);
    place(*cubeSimple, tf);

    tf.loadIdentity();
    tf.translate(1.0,6.0,1.0);
    place(*cylinder, tf);

    tf.loadIdentity();
    tf.translate(3.0,6.0,1.0);
    place(*vector, tf);

    tf.loadIdentity();
    tf.translate(0.0,0.0,0.0);
    place(*lineSeg, tf);

    tf.loadIdentity();
    tf.translate(1.0, 1.0, 2.0);
    tessi = &place(*projTesseract, tf);

    tf.loadIdentity();
    tf.translate(-0.25, 1.0, 2.0);                  // next to the tesseract, on its left
    penteracti = &place(*projPenteract, tf);

    // a cube turning in each basic plane of its space, in a wall at z = 0 left of the other objects, 2 apart:
    // the 3 of 3D in a column at x = -14, the 6 of 4D in two columns right of them, the 10 of 5D in three more
    uint n = 0;
    for(const auto &[a, b] : basicPlanes(3))
    {
        // coloured as the tesseracts and penteracts: each corner by where it is, mostly transparent, seen through
        auto &turning = fragmentForAnObject<hcDCubeSimple3D>(Vec3D(0.0, 0.0, 0.0), 0.8f);
        for(uint i=0; i<turning.numVertices; ++i)
            turning.vbo_frag_data[i].setColor(nCubeCornerColour(i));
        turning.drawOptions.depthTest = false;
        turning.createVBOGPUdata();
        turning.pushToGPU();
        tf.loadIdentity();
        tf.translate(-14.0, 6.0 - 2.0 * n++, 0.0);
        planeCubes3D.push_back({&place(turning, tf), a, b});
    }

    n = 0;
    for(const auto &[a, b] : basicPlanes(4))
    {
        auto &projection = fragmentForAnObject<hcDProjected4DObject>(CubeSimple4D(1.0), camera4);
        tf.loadIdentity();
        tf.translate(-11.5 + 2.0 * (n % 2), 6.0 - 2.0 * (n / 2), 0.0);
        ++n;
        place(projection, tf);
        planeCubes4D.push_back({&projection, a, b});
    }

    n = 0;
    for(const auto &[a, b] : basicPlanes(5))
    {
        auto shadow         = std::make_unique<hcDProjected5DObject>(CubeSimple5D(1.0), cam5proj);
        auto &projection    = fragmentForAnObject<hcDProjected4DObject>(*shadow, camera4);
        tf.loadIdentity();
        tf.translate(-7.0 + 2.0 * (n % 3), 7.0 - 2.0 * (n / 3), 0.0);
        ++n;
        place(projection, tf);
        planeCubes5D.push_back({std::move(shadow), &projection, a, b});
    }

    tf.loadIdentity();
    tf.translate(2.0, 3.0, 1.0);
    place(*lineStrip, tf);

    tf.loadIdentity();
    tf.translate(2.0, 3.0, 1.0);
    place(*pointCloud, tf);

    tf.loadIdentity();
    tf.translate(4.0, 6.0, 1.0);
    //scene.appendElement(*falcon, tf);

    //sphere->exportObj("../hyperpac/fragExport");

    initialized = true;
}

void test3Dapp::startView()
{
    // the wall of turning cubes (init()) spans x from -14.8 to -2.3 and y from 0.3 to 7.7 at z = 0: seen from in
    // front of its middle, y up, from where it fills the window's width
    constexpr double wallMiddleX = -8.55;
    constexpr double wallMiddleY = 4.0;
    constexpr double distance    = 7.4;
    scene.camera.setPos(Vec3D(wallMiddleX, wallMiddleY, distance));
    scene.camera.lookat(Vec3D(wallMiddleX, wallMiddleY, 0.0), Vec3D(0.0, 1.0, 0.0));
}

void test3Dapp::drawFunc(float timediff){

    if(!initialized)
        init();

    const float d_phi = 1E0;
    tesseractTF.rotateZW(d_phi * timediff);
    tesseractTF.rotateXY(d_phi * timediff);
    projTesseract->original.TFfrag = tesseractTF;
    projTesseract->update();
    tessi->actual = false;

    // the penteract turns in two planes at once, as the tesseract does, which fixes one of its five axes: the
    // rotation axis, the next one every 10 seconds
    penteractClock += timediff;
    rotateFixingAxis(penteractTF, static_cast<uint>(penteractClock / 10.0f) % 5, d_phi * timediff);
    projPenteract5->original.TFfrag = penteractTF;
    projPenteract5->update();
    projPenteract->original = static_cast<const hcDFragment4D &>(*projPenteract5);
    projPenteract->update();
    penteracti->actual = false;

    // the cubes of the basic planes: each turned from rest by the angle so far, one radian a second
    planeClock += timediff;
    const hcFloat angle = d_phi * planeClock;
    for(const TurningCube3D &turning : planeCubes3D)
        turning.object->TFmodel = planeRotation<4>(turning.a, turning.b, angle);
    for(const TurningCube4D &turning : planeCubes4D)
    {
        turning.projection->original.TFfrag = planeRotation<5>(turning.a, turning.b, angle);
        turning.projection->update();
    }
    for(const TurningCube5D &turning : planeCubes5D)
    {
        turning.shadow->original.TFfrag = planeRotation<6>(turning.a, turning.b, angle);
        turning.shadow->update();
        turning.projection->original = static_cast<const hcDFragment4D &>(*turning.shadow);
        turning.projection->update();
    }

    scene.draw(programID);
}

void test3Dapp::control(float /*timediff*/, int128 dt, double scrollX, double scrollY, bool updateCamera)
{
    double speed                = 10.0;
    const double rollConstant   = 1.0;

    if(glfwGetKey (window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)	speed *= 10;
    if(glfwGetKey (window, GLFW_KEY_CAPS_LOCK)  == GLFW_PRESS)	speed /= 10;

    const double seconds  = static_cast<double>(dt) / hcDate::facSec;
    const double delta    = speed        * seconds;
    const double rollang  = rollConstant * seconds;

    if(updateCamera)	scene.camera.control(static_cast<float>(delta), static_cast<float>(rollang), scrollX, scrollY, window);
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          laplaceSolverApp
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*
void laplaceSolverApp::init(){

    outerCam = &laplaceSolver.camera;
    initialized = true;
}

void laplaceSolverApp::drawFunc(float timediff){
    if(!initialized)
        init();

    laplaceSolver.draw(timediff, programID);
}

void laplaceSolverApp::control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera){

    laplaceSolver.control(window, dt, scrollX, scrollY, updateCamera);
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcStarSystemApp
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

//*
void starSystemApp::init(){

    starSystem.loadStoredSolutions();
    starSystem.startView();
    initialized = true;
}

void starSystemApp::drawFunc(float timediff){

    if(!initialized)	init();
    starSystem.draw(timediff, programID);
}

void starSystemApp::control(float /*timediff*/, int128 dt, double scrollX, double scrollY, bool updateCamera){

    (static_cast<HelioMagfield*>(starSystem.sun))->control(window);
    starSystem.control(window, dt, scrollX, scrollY, updateCamera);

}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          bulletWorld
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*
void bulletWorld::init(){

    Vec3D campos(-3.0, -3.0, 10.0);
    //Vec3D campos(380, -10, 120);
    scene.camera.setPos(campos);
    scene.camera.lookat(origin3D);
    //scene.camera.lookat(Vec3D(384, 0, 128));

    tfMat.loadIdentity();
    tfMat.translate(-1.5, 0.0, 7.0);
    scene3D = &scene;
    testsphere.physObj.mass = 1;
    testsphere.physObj.restitution = 0.8;
    testsphere.physObj.friction = 1.0;
    testsphere.physObj.linDamping = 0.15;
    testsphere.physObj.angDamping = 0.15;
    //uint sphereSceneID = scene3D->appendObject(testsphere, tfMat);
    scene3D->appendElement(testsphere, tfMat);
    testsphere.texContainer.rmTexture();
    testsphere.texContainer.loadTexFromFile("../hyperpac/textures/spicules_sst_big.jpg");

    tfMat.loadIdentity();
    tfMat.translate(-1.8, 0.0, 10.0);
    scene3D->appendInstance(testsphere.myIDInScene, tfMat);

    testlight.setPos(Vec3D(3.5, 2.9, 7.0));
    testlight.setColor(0.5, 0.5, 0.5);
    testlight.shadowCam.lookat(origin3D);
    scene3D->lightsources[0] = &testlight;
    scene3D->numLightsources = 1;

    tfMat.loadIdentity();
    tfMat.translate(0.5, 0.5, 4.0);
    tfMat.rotatex(0.5);
    tfMat.rotatey(0.6);
    testcube.texContainer.rmTexture();
    testcube.texContainer.loadTexFromFile("../hyperpac/textures/img_test.png");
    testcube.physObj.mass = 10;
    testcube.physObj.restitution = 0.3;
    testcube.physObj.friction = 1.0;
    testcube.physObj.linDamping = 0.001;
    testcube.physObj.angDamping = 0.15;
    scene3D->appendElement(testcube, tfMat);

    tfMat.loadIdentity();
    tfMat.translate(0.0, 0.0, -1.0);

    printf("Create plane...\n");
    fflush(stdout);
    plane.physObj.mass = 0.0;
    plane.physObj.restitution = 1.0;
    plane.physObj.friction = 1.0;
    plane.physObj.linDamping = 0.001;
    plane.physObj.angDamping = 0.015;
    plane.texContainer.rmTexture();
    plane.texContainer.loadTexFromFile("../hyperpac/textures/metalTextureNo7417_1024x768.jpg", true);
    plane.setTextureScale(1.0, 1.0);
    scene.appendElement(plane, tfMat);
    printf("Plane created!\n");
    fflush(stdout);


    tfMat.loadIdentity();
    tfMat.rotatey(2*PI/7);
    tfMat.rotatex(PI/3);
    tfMat.translate(-500.0, -5.0, 0.0);
    falcon.loadMesh("../hyperpac/data/3Dmodels/3dm-flacon.3ds");
    scene.appendElement(falcon, tfMat);

    outerCam = &scene3D->camera;
    initialized = true;

}

void bulletWorld::drawFunc(float timediff){
    if(!initialized)
        init();
    scene.stepPhysicalWorld(timediff);
    scene.draw(programID);
}

void bulletWorld::control(float timediff){

    static bool key_pressed;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !key_pressed)
        key_pressed = true;
    else if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE && key_pressed)
    {
        Vec4D mousePosFront, mousePosBack;
        Vec4D mousePosFrontWC, mousePosBackWC;
        btVector3 rayStart, rayDir, rayEnd, normal;
        double mouseX, mouseY;  // TODO: here double instead of int
        //glfwGetMousePos(window, &mouseX, &mouseY);
        glfwGetCursorPos(window, &mouseX, &mouseY);
        mousePosFront.content[0] = ((float)mouseX / windowState().width - 0.5) * 2.0;
        mousePosFront.content[1] = (1-(float)mouseY / windowState().height - 0.5) * 2.0;
        mousePosFront.content[2] = -1.0;
        mousePosFront.content[3] = 1.0;
        mousePosBack.copy(mousePosFront);
        mousePosBack.content[2] = 1.0;

        Matrix4x4 viewProj;
        viewProj.copy(scene3D->camera);
        viewProj.leftmult(camera.projection);
        viewProj.invert();

        viewProj.mult(mousePosFront, &mousePosFrontWC);
        viewProj.mult(mousePosBack, &mousePosBackWC);

        mousePosBackWC.scale(1/mousePosBackWC[3]);
        mousePosFrontWC.scale(1/mousePosFrontWC[3]);

        rayStart.setX(mousePosFrontWC[0]);
        rayStart.setY(mousePosFrontWC[1]);
        rayStart.setZ(mousePosFrontWC[2]);

        rayEnd.setX(mousePosBackWC[0]);
        rayEnd.setY(mousePosBackWC[1]);
        rayEnd.setZ(mousePosBackWC[2]);

        rayDir.setX(mousePosBackWC[0] - mousePosFrontWC[0]);
        rayDir.setY(mousePosBackWC[1] - mousePosFrontWC[1]);
        rayDir.setZ(mousePosBackWC[2] - mousePosFrontWC[2]);
        rayDir.normalize();

        btCollisionWorld::ClosestRayResultCallback rayCallback(rayStart, rayEnd);
        scene3D->physicalWorld.dynamicsWorld->rayTest(rayStart, rayEnd, rayCallback);

        if(rayCallback.hasHit()){
            rayEnd = rayCallback.m_hitPointWorld;
            normal = rayCallback.m_hitNormalWorld;

            ThreeUints *ind = (ThreeUints*)rayCallback.m_collisionObject->getUserPointer();
            btVector3 ansatz;
            ansatz = rayEnd - scene3D->physicalWorld.rigidBodies[ind->i][ind->j][ind->k]->getCenterOfMassPosition();
            scene3D->physicalWorld.rigidBodies[ind->i][ind->j][ind->k]->activate(true);
            //scene3D->physicalWorld.rigidBodies[ind->i][ind->j][ind->k]->applyImpulse(10*rayDir, ansatz);
            scene3D->physicalWorld.rigidBodies[ind->i][ind->j][ind->k]->applyForce(500*rayDir, ansatz);
            //scene3D->physicalWorld.rigidBodies[ind->i][ind->j][ind->k]->applyCentralImpulse(rayDir);
        }

        key_pressed = false;
    }
}//*/


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Delaunay
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

//*
void Delaunay::drawFunc(float /*timediff*/)
{
    if(!initialized)
        init();
    test3D.draw(programID);
}

void Delaunay::control(float /*timediff*/, int128 /*dt*/, double /*scrollX*/, double /*scrollY*/, bool /*updateCamera*/){

}

namespace {

// the six seed points of the Delaunay application: spherical, on the solar surface
std::vector<Vec3D> sixSeeds()
{
    return {Vec3D(r_sol, 0.359  * PI, 1.2445 * PI), Vec3D(r_sol, 0.38   * PI, 1.213  * PI),
            Vec3D(r_sol, 0.3761 * PI, 1.242  * PI), Vec3D(r_sol, 0.37328* PI, 1.2712 * PI),
            Vec3D(r_sol, 0.37152* PI, 1.3    * PI), Vec3D(r_sol, 0.403  * PI, 1.1794 * PI)};
}

}   // namespace

void Delaunay::morePoints()
{
    ++numPoints;
    //MyContainerStorage<DelPoint> newTriangulationPointStorage;

    std::vector<Vec3D> posData = sixSeeds();
    dataStorage.init(1000);
    for(Vec3D &pos : posData)
        dataStorage.appendElement(*std::make_unique<DelPoint>(pos).release());     // the storage's

    triang.createTriangulation(dataStorage);
    //triangDebug = true;
    DelPoint::resetID();
    DelVert::resetID();
    triang.subdivideTriangulation(dataStorage, 1E-5f, numPoints);
    triang.exportTriangulation(triangulationSurf, triangulationWire, voronoiVertices, drawScale);
}

void Delaunay::fewerPoints()
{
    if(numPoints > 4)
        --numPoints;
    //MyContainerStorage<DelPoint> newTriangulationPointStorage;

    std::vector<Vec3D> posData{Vec3D(r_sol, PI/2-0.5, 1.0), Vec3D(r_sol, PI/2-0.5 - 0.1 , 1.1),
                               Vec3D(r_sol, PI/2-0.5 - 0.1 , 1.0)};
    dataStorage.init(1000);
    for(Vec3D &pos : posData)
        dataStorage.appendElement(*std::make_unique<DelPoint>(pos).release());     // the storage's
    triang.createTriangulation(dataStorage);
    //triangDebug = true;
    DelPoint::resetID();
    DelVert::resetID();
    triang.subdivideTriangulation(dataStorage, 1E-5f, numPoints);
    triang.exportTriangulation(triangulationSurf, triangulationWire, voronoiVertices, drawScale);
    printf("Retriangulation successfull\n");
    //triangDebug = false;
    /*
    triangSub.createTriangulation(dataStorage);
    triangSub.insertDataPointsFromStorage(newTriangulationPointStorage);
    triangSub.exportTriangulation(triangulationSurf, triangulationWire, voronoiVertices, drawScale);//TODO: here end comment//*/
}

void Delaunay::init(){

    const auto scale = static_cast<float>(1 / (1.5 * r_sol));    // the global drawScale's value

    numPoints = 1300;

    testmat.loadIdentity();
    testmat.translate(-1.0, 0.0, -3.0);
    scene3D = &test3D;

    testlight.pos	= Vec3D(0.5, 1.0, 1.2);
    testlight.setColor(0.5, 0.5, 0.5);
    //scene3D->lightsources[0] = &testlight;
    //scene3D->numLightsources = 1;

    testmat.loadIdentity();
    //testsphere.set(origin3D, r_sol * drawScale);
    testsphere.init(origin3D, static_cast<float>(r_sol * scale));
    //scene3D->appendElement(testsphere, testmat);

    const Vec3D temp(5.0, 0.0, 0.0);
    camera.setPos(temp);
    //scene3D->camera.copy(camera);
    scene3D->camera = camera;
    scene3D->camera.lookat(origin3D);


    std::vector<Vec3D> posData = sixSeeds();
    std::vector<Vec3D> posCartData;
    for(const Vec3D &pos : posData)
    {
        posCartData.push_back(pos.convCoordSpher2Cart());
        posCartData.back().scale(scale);
    }
    const auto wp = static_cast<uint>(posData.size());

    gridVis.clear();
    gridVis.init(wp, posCartData.data());
    //scene3D->appendElement(gridVis);
    // the seeds in the scene: an object of a cloud of its own, as an object owns its fragment and gridVis is a member
    gridObject = std::make_unique<hcDObject3D>(fragmentForAnObject<hcDPointCloud3D>(wp, posCartData.data()));
    scene3D->appendObject(*gridObject);

    dataStorage.init(1000);

    for(Vec3D &pos : posData)
        dataStorage.appendElement(*std::make_unique<DelPoint>(pos).release());     // the storage's

    //triang.createTriangulation(dataStorage);
    triang.createTriangulation_proj(dataStorage);
    triang.exportTriangulation(triangulationSurf, triangulationWire, voronoiVertices, scale);
    //triang->exportTriangulation(triangulationSurf, triangulationWire, voronoiVertices, drawScale);
    //scene3D->appendElement(triangulationWire);
    //scene3D->appendObject(gridVis);
    //scene3D->appendObject(triangulationSurf);
    //scene3D->appendObject(voronoiVertices);
    //TODO: here end comment

    initialized = true;
}//*/
