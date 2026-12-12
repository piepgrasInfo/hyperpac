#include "engine/hcStarSystem.h"
#include "engine/hcTools.h"
#include "engine/math/hcVecConstants.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>

using namespace std;

namespace {

// a body's rotation by the IAU's elements: its axial tilt (informative), its north pole in the Earth's equatorial frame
// of J2000, its prime meridian W at J2000, all in degrees, and W's rate in degrees a day, negative for a retrograde
// body. hcObliquity takes the period in hours
hcObliquity iauRotation(double tilt, double poleRightAscension, double poleDeclination, double w0, double degreesPerDay)
{
    return hcObliquity(tilt * deg2rad, poleRightAscension * deg2rad, poleDeclination * deg2rad, w0 * deg2rad,
                       360.0 / degreesPerDay * 24);
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcStarSystem
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcStarSystem::hcStarSystem(const std::string &systemPath) :
	path(systemPath),
	ssObjects(32)
{
    if(!directoryExists(path) && !createDir(path))
		PRINTERR("path " + path + " could not be created");

    hcScene3D::init();
    camera = hcCamera3D();                              // a camera of its own
    const Vec3D campos(0.0, 0.0, 300.0);
    this->camera.setPos(campos);
    this->camera.lookat(origin3D);

    // a dim directional light at the Sun, its shadow camera along x: a placeholder, as an earlier note here said
    testlight.setPos(Vec3D(0.0, 0.0, 0.0));
    testlight.setColor(0.005f, 0.005f, 0.005f);
    testlight.shadowCam.lookat(e3x);
    setLight(testlight);

    keys.onPress(GLFW_KEY_P, "play or pause the animation", [this]{ animationPlaying = !animationPlaying; });
    keys.onPress(GLFW_KEY_INSERT, "speed the animation up: Shift more, Caps Lock less", [this](const InputEvent &event)
    {
        if(     glfwGetKey(event.window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)	animationSpeed += 1E6;
        else if(glfwGetKey(event.window, GLFW_KEY_CAPS_LOCK)  == GLFW_PRESS)	animationSpeed += 1E4;
        else												                animationSpeed += 1E5;
    });
    keys.onPress(GLFW_KEY_DELETE, "slow the animation down: Shift more, Caps Lock less", [this](const InputEvent &event)
    {
        if(     glfwGetKey(event.window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)	animationSpeed -= 1E6;
        else if(glfwGetKey(event.window, GLFW_KEY_CAPS_LOCK)  == GLFW_PRESS)	animationSpeed -= 1E4;
        else															    animationSpeed -= 1E5;
    });
}

/*! \brief appends an element to the starsystem and to the scene
 * 	WARNING: This function transfers ownership IFF successful
 */
int hcStarSystem::appendObject(hcSSobject &object){

	ssObjects.appendElement(object);

    const int retval = hcScene3D::appendObject(object);
	if(retval == -1)
	{
        ssObjects.extractElement(object);
		PRINTERR("the scene took no more objects");
		return -1;
	}

	return retval;
}

int hcStarSystem::removeElement(hcDObjectND<3, 9> & /*element*/)
{
	throw std::runtime_error("hcStarSystem::removeElement(hcDObjectND<3, 9> &element is disabled. Use removeElement(hcSSobject &element) instead.");
}

int hcStarSystem::removeElement(hcSSobject &element)
{

    int retval = hcScene3D::removeObject(element);
	if(retval == -1)
	{
		PRINTERR("the scene does not hold the body");
		return -1;
	}

	retval = ssObjects.removeElement(element);
	if(retval == -1)
	{
		PRINTERR("the system does not hold the body");
		return -1;
	}

	return retval;
}

//-------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------
//
// 			draw / control / dump
//
//-------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------

void hcStarSystem::update()
{
    for(uint i=0; i<=ssObjects.lastOccSlot; ++i)
		if(ssObjects.isSlotOccupied(i))
            ssObjects[i].update(date, minimumBodySize, &camera);
}

void hcStarSystem::draw(GLuint /*programID*/)
{
	throw std::runtime_error("hcStarSystem::draw(GLuint programID) is disabled. Use draw(float timediff, GLuint ProgramID) instead.");
}

void hcStarSystem::draw(float /*timediff*/, GLuint programID)
{
    update();
    hcScene3D::draw(programID);
}

void hcStarSystem::control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera)
{
    double speed            = 10.0;                     // the camera's, a second
    const double rollSpeed  = 1.0;

    if(glfwGetKey (window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)	speed *= 10;
    if(glfwGetKey (window, GLFW_KEY_CAPS_LOCK)  == GLFW_PRESS)	speed /= 10;

    const double seconds    = static_cast<double>(dt) / static_cast<double>(hcDate::facSec);
    if(updateCamera)
        camera.control(static_cast<float>(speed * seconds), static_cast<float>(rollSpeed * seconds), scrollX, scrollY,
                       window);

    if(animationPlaying)
        date += static_cast<int128>(static_cast<double>(dt) * animationSpeed);
}

bool hcStarSystem::handle(const InputEvent &event)
{
    return keys.dispatch(event);
}

void hcStarSystem::dump() const
{
	printf("Dumping hcStarSystem %s:\n", path.c_str());
	printf("# ssObjects:\t%u\n", ssObjects.numOccupiedSlots);

    for(uint i=0;i<=lastOccSlot();++i){
        if(isOccupied(i))
        {
            printf("Dumping object %u\n", i);
            objectAt(i).dump();
        }
    }
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSolarSystem
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcSolarSystem::hcSolarSystem(const std::string &systemPath) :
    hcStarSystem(systemPath)
{

    const hcOrbit sunOrbit;

    // the following data for orbital elements of the planets are courtesy of NASA:
    // http://ssd.jpl.nasa.gov/txt/aprx_pos_planets.pdf

    const hcOrbit mercuryOrbit(  0.38709927 * AU,  0.20563593,  7.00497902 * deg2rad,  252.25032350   * deg2rad, 77.45779628  * deg2rad, 48.33076593 	* deg2rad,
                           0.00000037 * AU,  0.00001906, -0.00594749 * deg2rad, 149472.67411175 * deg2rad, 0.16047689   * deg2rad, -0.12534081 	* deg2rad, 0);

    const hcOrbit venusOrbit(    0.72333566 * AU,  0.00677672,  3.39467605 * deg2rad, 181.97909950    * deg2rad, 131.60246718 * deg2rad, 76.67984255	* deg2rad,
                           0.00000390 * AU, -0.00004107, -0.00078890 * deg2rad, 58517.81538729  * deg2rad, 0.00268329   * deg2rad, -0.27769418	* deg2rad, 0);

    const hcOrbit earthOrbit(    1.00000261 * AU,  0.01671123, -0.00001531 * deg2rad, 100.46457166    * deg2rad, 102.93768193 * deg2rad, 0,
                           0.00000562 * AU, -0.00004392, -0.01294668 * deg2rad, 35999.37244981  * deg2rad, 0.32327364   * deg2rad, 0, 0);

    const hcOrbit marsOrbit(     1.52371034 * AU,  0.09339410,  1.84969142 * deg2rad, -4.55343205     * deg2rad, -23.94362959 * deg2rad, 49.55953891  * deg2rad,
                           0.00001847 * AU,  0.00007882, -0.00813131 * deg2rad, 19140.30268499  * deg2rad, 0.44441088   * deg2rad, -0.29257343  * deg2rad, 0);

    const hcOrbit jupiterOrbit(  5.20288700 * AU,  0.04838624,  1.30439695 * deg2rad, 34.39644051     * deg2rad, 14.72847983  * deg2rad, 100.47390909 * deg2rad,
                          -0.00011607 * AU, -0.00013253, -0.00183714 * deg2rad, 3034.74612775   * deg2rad, 0.21252668   * deg2rad, 0.20469106   * deg2rad, 0);

    const hcOrbit saturnOrbit(   9.53667594 * AU,  0.05386179,  2.48599187 * deg2rad, 49.95424423     * deg2rad, 92.59887831  * deg2rad, 113.66242448 * deg2rad,
                          -0.00125060 * AU, -0.00050991,  0.00193609 * deg2rad, 1222.49362201   * deg2rad, -0.41897216  * deg2rad, -0.28867794  * deg2rad, 0);

    const hcOrbit uranusOrbit(  19.18916464 * AU,  0.04725744,  0.77263783 * deg2rad, 313.23810451    * deg2rad, 170.95427630 * deg2rad, 74.01692503  * deg2rad,
                          -0.00196176 * AU, -0.00004397, -0.00242939 * deg2rad, 428.48202785    * deg2rad, 0.40805281   * deg2rad, 0.04240589   * deg2rad, 0);

    const hcOrbit neptuneOrbit( 30.06992276 * AU,  0.00859048,  1.77004347 * deg2rad, -55.12002969    * deg2rad, 44.96476227  * deg2rad, 131.78422574 * deg2rad,
                           0.00026291 * AU,  0.00005105,  0.00035372 * deg2rad, 218.45945325    * deg2rad, -0.32241464  * deg2rad, -0.00508664  * deg2rad, 0);

    const hcOrbit plutoOrbit(   39.48211675 * AU,  0.24882730, 17.14001206 * deg2rad, 238.92903833    * deg2rad, 224.06891629 * deg2rad, 110.30393684 * deg2rad,
                          -0.00031596 * AU,  0.00005170,  0.00004818 * deg2rad, 145.20780515    * deg2rad, -0.04062942  * deg2rad, -0.01183482  * deg2rad, 0);

    // the masses (kg) and radii (m) are NASA's fact sheets'. The Sun turns by hcConstants' values, the planets by the
    // IAU's elements as SPICE has them (pck00010, IAU 2009), each planet's frame then SPICE's IAU frame. Left out: the
    // poles' slow precession (the Earth's 0.06 degrees by 2010) and, but for Neptune's evaluated at J2000, the small
    // nutation terms. Neptune's pole and meridian nod by 0.70, -0.51 and -0.48 times sin N, cos N and sin N
    const double neptuneN = 357.85 * deg2rad;                   // N at J2000
    /*!	\brief one body of the solar system: what its planet is made of, and which pointer names it	*/
    const struct Body{
        hcPlanet *hcSolarSystem::*pointer;  /*!< \brief the member that points at it		*/
        const char *name;                   /*!< \brief its name, and its map's				*/
        const hcOrbit &orbit;               /*!< \brief its orbit, one of the above			*/
        double mass;                        /*!< \brief kg									*/
        double radius;                      /*!< \brief metres								*/
        hcObliquity axis;                   /*!< \brief its rotation						*/
    } bodies[] = {
        {&hcSolarSystem::sun,     "Sun",     sunOrbit,     1.98855E30, r_sol,
         hcObliquity(solarEquatorInclination, sunPoleRightAscension, sunPoleDeclination, sunRotationAtJ2000,
                     2 * PI / sunRotationRate * 24)},
        {&hcSolarSystem::mercury, "Mercury", mercuryOrbit, 3.3022E23,  2439700,  iauRotation(0.03,   281.0097,   61.4143,   329.5469, 6.1385025)},
        {&hcSolarSystem::venus,   "Venus",   venusOrbit,   4.8676E24,  6051800,  iauRotation(177.36, 272.76,     67.16,     160.20,   -1.4813688)},
        {&hcSolarSystem::earth,   "Earth",   earthOrbit,   5.97219E24, 6371000,
         hcObliquity(eclipObliquity, 0.0, 90.0 * deg2rad, 190.147 * deg2rad, 360.0 / 360.9856235 * 24)},
        {&hcSolarSystem::mars,    "Mars",    marsOrbit,    6.4185E23,  3389500,  iauRotation(25.19,  317.68143,  52.88650,  176.630,  350.89198226)},
        {&hcSolarSystem::jupiter, "Jupiter", jupiterOrbit, 1.8986E27,  69911000, iauRotation(3.13,   268.056595, 64.495303, 284.95,   870.5360000)},
        {&hcSolarSystem::saturn,  "Saturn",  saturnOrbit,  5.6846E26,  58232000, iauRotation(26.73,  40.589,     83.537,    38.90,    810.7939024)},
        {&hcSolarSystem::uranus,  "Uranus",  uranusOrbit,  8.6810E25,  25362000, iauRotation(97.77,  257.311,    -15.175,   203.81,   -501.1600928)},
        {&hcSolarSystem::neptune, "Neptune", neptuneOrbit, 1.0243E26,  24622000,
         iauRotation(28.32, 299.36 + 0.70 * std::sin(neptuneN), 43.46 - 0.51 * std::cos(neptuneN),
                     253.18 - 0.48 * std::sin(neptuneN), 536.3128492)},
        {&hcSolarSystem::pluto,   "Pluto",   plutoOrbit,   1.305E22,   1184000,  iauRotation(122.53, 132.993,    -6.163,    302.695,  56.3625225)},
    };

    // each body handed to the system, which owns it from then on: the pointers are the bodies themselves
    for(const Body &body : bodies)
    {
        auto planet = std::make_unique<hcPlanet>(body.orbit, body.mass, body.radius, body.axis, body.name);
        if(appendObject(*planet) == -1)                         // not taken: the planet goes, and no pointer is set
        {
            PRINTERR("the system took not all of its planets");
            for(const Body &each : bodies)
                this->*each.pointer = nullptr;
            return;
        }
        this->*body.pointer = planet.release();
    }

    // each one's map: path/textures/, named for it in lower case
    for(const Body &body : bodies)
    {
        std::string file = body.name;
        std::transform(file.begin(), file.end(), file.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
        (this->*body.pointer)->addTexture(path + "/textures/" + file + ".jpg");
    }
}

void hcSolarSystem::dump() const
{
    printf("Dump hcSolarSystem:\n");
    hcStarSystem::dump();
}

