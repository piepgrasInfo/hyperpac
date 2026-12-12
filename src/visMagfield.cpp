/*!	\file
 * 	\brief VisMagfield's scene, flux-tube bundling and debugging, and keys
 */

#include "engine/hcTime.h"
#include "engine/hcImage.h"

#include "src/visMagfield.h"
#include "src/DMagline.h"
#include "engine/math/hcVecConstants.h"

#include <algorithm>
#include <fstream>
#include <vector>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          VisMagfield
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

VisMagfield::VisMagfield(const std::string &pathIn) :
    path(pathIn),
    helioMagfield(pathIn)
{
    hcScene3D::init();
    overlay.init();
    crInfo.init();

    this->camera = hcCamera3D();
    this->camera.setPos(Vec3D(0.0, -3.0, 0.0));
    this->camera.lookat(origin3D);
    this->camera.roll(static_cast<float>(-PI/2));

    testlight.setPos(Vec3D(-13.5, -20.9, 15.0));
    testlight.setColor(0.01f, 0.01f, 0.01f);
    testlight.shadowCam.lookat(origin3D);
    setLight(testlight);

    appendObject(helioMagfield);
    bindKeys();
}

VisMagfield::~VisMagfield(){

    deleteFluxtubes();
    // parked (refactored at the gate): the tube count's animation screen taken off the overlay
    //if(textFluxtubeID != -1)
    //    overlay.removeElementAt(textFluxtubeID);
}

void VisMagfield::deleteFluxtubes(){

    for(const std::unique_ptr<Fluxtube> &tube : fluxtubes)
        if(isAppended(*tube))                   // VM7: deleted while the scene listed them
            removeObject(*tube);
    fluxtubes.clear();
    testTube = nullptr;
}


/*! starting from a bunch of magnetic field lines this function determines which
 *  of them belong to the same fluxtube
 */
void VisMagfield::createFluxtubes(){

    if(helioMagfield.activeSolutionPtr == nullptr)
    {
        PRINTERR("there is no active solution");
        return;
    }

    if(!helioMagfield.activeSolutionPtr->solutionComputed())
    {
        PRINTERR("the active solution has not been computed");
        return;
    }

    DMagMapping &invMap  = *helioMagfield.activeSolutionPtr->invMap;
    const uint numTheta  = invMap.getNumTheta();
    const uint numPhi    = invMap.getNumPhi();

    PRINTMSG(3, "bundling the lines: the IDs cleared");
    fluxTubeID.assign(static_cast<size_t>(numTheta) * numPhi, -1);	// VM2's delete for new[] gone with the array

    // fist, index all magnetic field lines with the ID of the fluxtube they belong to
    PRINTMSG(3, "bundling the lines: the first guess");
    const uint fluxTubeCount = initialFluxtubeGuess();

    // now merge flux tubes which are actually just one fluxtube but
    // were identified by the first step as bein seperate entities
    PRINTMSG(3, "bundling the lines: the tubes merged");
    mergeFluxtubes(fluxTubeCount);

    // delete old fluxtubes
    deleteFluxtubes();

    // determine final number of fluxtubes
    numFluxtubes = 0;
    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        {
            const uint ind = j * numPhi + k;
            if(fluxTubeID[ind]+1 > static_cast<int>(numFluxtubes))
                numFluxtubes = static_cast<uint>(fluxTubeID[ind]+1);
        }
    PRINTMSG(2, std::to_string(numFluxtubes) + " flux tubes");

    for(uint i=0;i<numFluxtubes+1;++i)
        fluxtubes.push_back(std::make_unique<Fluxtube>(*helioMagfield.activeSolutionPtr->solver.grid));

    PRINTMSG(3, "bundling the lines: each line to its tube");

    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        {
            const uint ind        = j * numPhi + k;
            const Magline &magL   = invMap(j, k);

            Magline3D *newline = std::make_unique<Magline3D>(magL).release();	// the tube's (appendMagline)

            if(!newline->valid || fluxTubeID[ind] == -1)
            {
                newline->texturePointer = 3;        // make line white
                fluxtubes[numFluxtubes]->appendMagline(*newline);
            }
            else
            {
                if(newline->closed)
                    newline->texturePointer = 2;
                else
                {
                    if(newline->magdata[0][0] < 0)
                        newline->texturePointer = 0;
                    else
                        newline->texturePointer = 1;
                }
                fluxtubes[static_cast<size_t>(fluxTubeID[ind])]->appendMagline(*newline);
            }
        }

    PRINTMSG(3, "bundling the lines: the tubes drawn and appended to the scene");
    for(uint i = 0; i<numFluxtubes+1; ++i)
    {
        fluxtubes[i]->create3DObjects(TEX_NONE, PRIM_WIRE, MAGLINE_DRAW);
        appendObject(*fluxtubes[i]);
        fluxtubes[i]->visible = false;
    }
    PRINTMSG(3, "bundling the lines: done");
}

namespace {

/*!	\brief a pixel's neighbour in the lattice: its longitude wrapped, none past the poles, not the pixel itself
 * 	\return	whether there is one; then its row and column
 */
bool neighbour(uint j, uint k, int dj, int dk, uint numTheta, uint numPhi, uint &j2, uint &k2)
{
	const int jn = static_cast<int>(j) + dj;
	int kn = static_cast<int>(k) + dk;
	if(kn < 0)							kn += static_cast<int>(numPhi);
	if(kn >= static_cast<int>(numPhi))	kn -= static_cast<int>(numPhi);
	if(jn < 0 || jn >= static_cast<int>(numTheta) || (jn == static_cast<int>(j) && kn == static_cast<int>(k)))
		return false;
	j2 = static_cast<uint>(jn);
	k2 = static_cast<uint>(kn);
	return true;
}

}	// namespace

/*! takes a bunch of magnetic field lines and compares neighboring lines according to their (angular) distances
 *  at the source surface and at the photosphere. If the distance at the photosphere is less than at the
 *  source surface, the magnetic field lines are considered to be in the same fluxtube (sufficient, not necessary).
 *  This function will most probably create more fluxtubes than are actually in the solution as depending
 *  on the order of maglines to be checked, one and the same fluxtube might be created "from two sides", where
 *  each side will have a different ID. These split fluxtubes will be merged by the function mergeFluxtubes()
 */
uint VisMagfield::initialFluxtubeGuess(){

    if(helioMagfield.activeSolutionPtr == nullptr)
    {
        PRINTERR("there is no active solution");
        return 0;
    }

    if(!helioMagfield.activeSolutionPtr->solutionComputed())
    {
        PRINTERR("the active solution has not been computed");
        return 0;
    }

    DMagMapping &invMap = *helioMagfield.activeSolutionPtr->invMap;
    const uint numTheta = invMap.getNumTheta();
    const uint numPhi   = invMap.getNumPhi();
    uint fluxTubeCount  = 0;

    for(uint j=0;j<numTheta;++j)
        for(uint k=0;k<numPhi;++k)
        {
            const uint ind = j * numPhi + k;
            if(fluxTubeID[ind] != -1 || !invMap(j, k).valid)    // in a tube already, or no line
                continue;

            // a tube already in the neighbourhood the line belongs to
            bool found = false;
            for(int jj = -1; jj <= 1 && !found; ++jj)
                for(int kk = -1; kk <= 1 && !found; ++kk)
                {
                    uint j2 = 0, k2 = 0;
                    if(neighbour(j, k, jj, kk, numTheta, numPhi, j2, k2) && fluxTubeID[j2 * numPhi + k2] > -1
                       && invMap(j, k).isInSameFluxtubeAs(invMap(j2, k2)))
                    {
                        fluxTubeID[ind] = fluxTubeID[j2 * numPhi + k2];
                        found = true;
                    }
                }
            if(found)
                continue;

            // none: a neighbour of no tube that shares one with the line - a new tube
            for(int jj = -1; jj <= 1 && !found; ++jj)
                for(int kk = -1; kk <= 1 && !found; ++kk)
                {
                    uint j2 = 0, k2 = 0;
                    if(neighbour(j, k, jj, kk, numTheta, numPhi, j2, k2) && fluxTubeID[j2 * numPhi + k2] == -1
                       && invMap(j2, k2).valid													// VM5: (j, k) - the line itself
                       && invMap(j, k).isInSameFluxtubeAs(invMap(j2, k2)))
                    {
                        fluxTubeID[ind]                 = static_cast<int>(fluxTubeCount);
                        fluxTubeID[j2 * numPhi + k2]    = static_cast<int>(fluxTubeCount);
                        ++fluxTubeCount;
                        found = true;
                    }
                }
            if(!found)
                continue;

            // the new tube: the other neighbours of no tube that share it
            for(int jj = -1; jj <= 1; ++jj)
                for(int kk = -1; kk <= 1; ++kk)
                {
                    uint j2 = 0, k2 = 0;
                    if(neighbour(j, k, jj, kk, numTheta, numPhi, j2, k2) && fluxTubeID[j2 * numPhi + k2] == -1
                       && invMap(j2, k2).valid && invMap(j, k).isInSameFluxtubeAs(invMap(j2, k2)))
                        fluxTubeID[j2 * numPhi + k2] = fluxTubeID[ind];
                }
        }

    return fluxTubeCount;
}

void VisMagfield::mergeFluxtubes(uint fluxTubeCount){

    // VM3: the remapping was kept in a Vec2D's components through reinterpret_cast<float *> - Vec2D is double now, the
    // IDs came back as garbage, nothing merged and the loop never ended once two tubes needed merging
    std::vector<int> remap(fluxTubeCount);          // each tube's new ID

    DMagMapping &invMap  = *helioMagfield.activeSolutionPtr->invMap;
    const uint numTheta  = helioMagfield.activeSolutionPtr->invMap->getNumTheta();
    const uint numPhi    = helioMagfield.activeSolutionPtr->invMap->getNumPhi();

    bool resorted = true;
    while(resorted)
    {
        resorted = false;
        for(uint i=0;i<fluxTubeCount;++i)                       // the identity
            remap[i] = static_cast<int>(i);

        // tubes of one bundle with different IDs: the higher ID to the lower
        for(uint j=0;j<numTheta;++j)
            for(uint k=0;k<numPhi;++k)
            {
                if(!invMap(j, k).valid)
                    continue;

                for(int jj = -1; jj <= 1; ++jj)
                    for(int kk = -1; kk <= 1; ++kk)
                    {
                        uint j2 = 0, k2 = 0;
                        if(!neighbour(j, k, jj, kk, numTheta, numPhi, j2, k2))
                            continue;

                        const uint ind1 = j * numPhi + k;
                        const uint ind2 = j2 * numPhi + k2;
                        // VM4: `!fluxTubeID[ind]` - tube 0 counted as none, a line of none (-1) as a tube
                        if(!invMap(j2, k2).valid || fluxTubeID[ind1] == -1 || fluxTubeID[ind2] == -1)
                            continue;

                        if(invMap(j, k).isInSameFluxtubeAs(invMap(j2, k2)) && fluxTubeID[ind2] != fluxTubeID[ind1])
                        {
                            const int lower  = std::min(fluxTubeID[ind1], fluxTubeID[ind2]);
                            const int higher = std::max(fluxTubeID[ind1], fluxTubeID[ind2]);
                            remap[static_cast<uint>(higher)] = lower;
                            resorted = true;
                        }
                    }
            }

        // chains: a tube mapped to one that is mapped on, to where that one goes
        bool renumber = true;
        while(renumber)
        {
            renumber = false;
            for(uint i=0;i<fluxTubeCount;++i)
                if(remap[i] != static_cast<int>(i))
                {
                    const int further = remap[static_cast<uint>(remap[i])];
                    if(further != remap[i])
                    {
                        renumber = true;
                        remap[i] = further;
                    }
                }
        }

        // the IDs freed by mapping filled by the next tube that keeps its own
        for(uint i=0;i<fluxTubeCount;++i)
        {
            if(remap[i] == static_cast<int>(i))
                continue;

            uint j = i+1;
            while(j<fluxTubeCount)
            {
                if(remap[j] == static_cast<int>(j))
                {
                    for(uint k=0;k<fluxTubeCount;++k)
                        if(remap[k] == static_cast<int>(j))
                            remap[k] = static_cast<int>(i);
                    break;
                }
                ++j;
            }
            if(j==fluxTubeCount)
                break;
        }

        for(uint ind=0; ind<numTheta * numPhi; ++ind)
            if(fluxTubeID[ind] != -1)
                fluxTubeID[ind] = remap[static_cast<uint>(fluxTubeID[ind])];
    }
}

void VisMagfield::updateGridInfo(){

    const LaplaceSolver &solver	= helioMagfield.activeSolutionPtr->solver;
    const float relHeight		= 0.07f;
    const float relWidth		= 0.55f;

    const auto setText = [&](uint textID, const std::string &text)
    {
        overlay.objectAt(textID).texContainer.rmTexture();
        overlay.addTextTexture(text.c_str(), relHeight, relWidth, textID);
    };
    setText(textNumRID,          "numR: "          + std::to_string(solver.grid->numR));
    setText(textNumThetaID,      "numTheta: "      + std::to_string(solver.grid->numTheta));
    setText(textNumPhiID,        "numPhi: "        + std::to_string(solver.grid->numPhi));
    setText(textNumGridPointsID, "numGridPoints: " + std::to_string(solver.grid->numGridPoints));
    setText(textGeoFacID,        "geo Factor: "    + std::to_string(solver.grid->geometricFactor));
}

void VisMagfield::debugFluxtube(){

    DelPoint::resetID();
    DelVert::resetID();

    const uint ftNum = idConsideredFluxtube;

    if(numFluxtubes > 0)
    {
        if(ftNum < numFluxtubes+1 && ftNum > 0)
        {
            const uint tempID                     = fluxtubes[ftNum]->myIDInScene;
            fluxtubes[ftNum]->initFromContainer(0, 50);
            fluxtubes[ftNum]->myIDInScene   = tempID;
            testTube                        = fluxtubes[ftNum].get();
        }
        else
        {
            PRINTERR("tube " + std::to_string(ftNum) + " debugged: there are tubes 1 to " + std::to_string(numFluxtubes));
            return;
        }
    }
    else
    {
        PRINTERR("there are no flux tubes to debug");
        return;
    }

    // parked (refactored at the gate): the debugged tube refined at its lowest and highest shell, its area and flux,
    // grown, drawn and appended to the scene
    //testTube->refineTriangulationLevel(0, 0.001f, numTriangPoints);
    //testTube->refineTriangulationLevel(testTube->numHeightLevels - 1, 0.001f, numTriangPoints);
    //testTube->determineCharaceristics();
    //testTube->expandFluxtube();
    //redrawTestTube();
    //appendObject(*testTube);

}

bool VisMagfield::initMaglines(){

    if(helioMagfield.activeSolutionPtr == nullptr)
    {
        PRINTERR("no active solution: load the superconfig's solutions first (Y)");
        return false;
    }

    if(!helioMagfield.activeSolutionPtr->getSolver().solutionComputed)
    {
        PRINTERR("the active solution has not been computed");
        return false;
    }

    PRINTMSG(3, "mapping the active solution: the inverse map");
    helioMagfield.activeSolutionPtr->createInvMapping(path.c_str());
    // parked (refactored at the gate): the forward map and the lines bundled into tubes as well (the maps at 2.5, 1.5
    // and 1 solar radii, 60 x 120, were their own calls then)
    //helioMagfield.activeSolutionPtr->createForwMapping(path.c_str());
    //createFluxtubes();

    fluxTubePointer = -1;
    tFluxtubeAnimPtr = 1;

    // create fluxtube text animation screen
    const float relHeight = 0.1f;
    const float relWidth = 1.0f;
    const Vec2D textFluxtubeScreenPos(-0.0, -0.8);
    textFluxtubeID = overlay.createAnimationScreen(textFluxtubeScreenPos, relWidth, relHeight, numFluxtubes+3);

    PRINTMSG(3, "mapping the active solution: the tube count's screens");
    for(int i=-2;i<static_cast<int>(numFluxtubes)+1;++i)
    {
        const std::string text = "# Fluxtube: " + std::to_string(i) + " / " + std::to_string(numFluxtubes);
        overlay.addTextToAnimationScreen(static_cast<uint>(textFluxtubeID), relWidth, relHeight, text);
    }

    return true;
}


//-------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------
//
// 			draw / control
//
//-------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------


void VisMagfield::draw([[maybe_unused]] float timediff, GLuint programID)
{

    helioMagfield.update(date, 0.1, &camera);

    if(!fluxtubeActual)
    {
        debugFluxtube();
        fluxtubeActual = true;
    }

    if(textFluxtubeID != -1 && tFluxtubeAnimPtr <= numFluxtubes+2)
        overlay[static_cast<uint>(textFluxtubeID)][0].texturePointer = tFluxtubeAnimPtr;

    hcScene3D::draw(programID);
    overlay.draw();
}

void VisMagfield::draw([[maybe_unused]] GLuint programID)
{
	throw std::runtime_error("VisMagfield::draw(GLuint programID) is disabled. Use VisMagfield::draw(float timediff, GLuint programID) instead.");
}

void VisMagfield::control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera){

    double speed            = 1.0;		// the global speedConstant's name before: it shadowed it
    const double rollConstant     = 1.0;

    if(glfwGetKey (window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        speed *= 10;
    if(glfwGetKey (window, GLFW_KEY_CAPS_LOCK) == GLFW_PRESS)
        speed /= 10;

    const auto delta    = static_cast<float>(speed        * static_cast<double>(dt) / static_cast<double>(hcDate::facSec));
    const auto rollang  = static_cast<float>(rollConstant * static_cast<double>(dt) / static_cast<double>(hcDate::facSec));

    if(updateCamera)
        camera.control(delta, rollang, scrollX, scrollY, window);
    // the keys are bound (bindKeys()) and arrive through handle(): they were polled here, each with a static flag
}

bool VisMagfield::handle(const InputEvent &event)
{
    return keys.dispatch(event);
}

void VisMagfield::redrawTestTube()
{
    if(testTube != nullptr)
        testTube->create3DObjects(texID, primitiveID, maglineID);
}

void VisMagfield::bindKeys()
{
    // parked (refactored at the gate): O loaded one of these photosphere maps
    //keys.onPress(GLFW_KEY_O, "load a photosphere map", [this]{ helioMagfield.loadPhotMap("../data/photMaps/WSO/WSO.1912.F.txt", 2.5*r_sol, 50, 30, 72); });
    //   or "../data/photMaps/SOHOMDI/synop_Ml_0.1926.fits", "../data/photMaps/KPVT/m1891f.fits",
    //   "../data/photMaps/NSOGONG/mrbqs101122t0244c2103_001.fits"
    keys.onPress(GLFW_KEY_I, "compute the rotations in ../data/PFSS/laplaceSolver1/input",
                 []{ HelioMagfield::batchRotationComputing("../data/PFSS/laplaceSolver1/input"); });
    keys.onPress(GLFW_KEY_Y, "load the superconfig's solutions",    [this]{ helioMagfield.loadSolutionsFromSuperconfig(); });
    keys.onPress(GLFW_KEY_H, "map the active solution",             [this]{ (void)initMaglines(); });
    keys.onPress(GLFW_KEY_T, "show or hide the overlay",            [this]{ overlay.visible = !overlay.visible; });
    keys.onPress(GLFW_KEY_INSERT, "the next flux tube alone, then all", [this]
    {
        if(fluxTubePointer >= static_cast<int>(numFluxtubes))
            return;
        if(fluxTubePointer >= 0)
        {
            fluxtubes[static_cast<uint>(fluxTubePointer)]->visible = false;
            fluxtubes[static_cast<uint>(++fluxTubePointer)]->visible = true;
        }
        else if(fluxTubePointer == -1)
        {
            for(const std::unique_ptr<Fluxtube> &tube : fluxtubes)
                tube->visible = false;
            fluxtubes[static_cast<uint>(++fluxTubePointer)]->visible = true;
        }
        else    // -2: none shown
        {
            for(const std::unique_ptr<Fluxtube> &tube : fluxtubes)
                tube->visible = true;
            ++fluxTubePointer;
        }
        ++tFluxtubeAnimPtr;
    });
    keys.onPress(GLFW_KEY_DELETE, "the previous flux tube alone, all, then none", [this]
    {
        if(fluxTubePointer < -1)
            return;
        if(fluxTubePointer > 0)
        {
            fluxtubes[static_cast<uint>(fluxTubePointer)]->visible = false;
            fluxtubes[static_cast<uint>(--fluxTubePointer)]->visible = true;
        }
        else if(fluxTubePointer == 0)
        {
            fluxtubes[static_cast<uint>(fluxTubePointer--)]->visible = false;
            for(const std::unique_ptr<Fluxtube> &tube : fluxtubes)
                tube->visible = true;
        }
        else    // -1: all shown
        {
            for(const std::unique_ptr<Fluxtube> &tube : fluxtubes)
                tube->visible = false;
            --fluxTubePointer;
        }
        --tFluxtubeAnimPtr;
    });
    keys.onPress(GLFW_KEY_KP_DIVIDE,   "one more point for the debugged tube", [this]{ ++numTriangPoints; debugFluxtube(); });
    keys.onPress(GLFW_KEY_KP_MULTIPLY, "one point less for the debugged tube", [this]{ --numTriangPoints; debugFluxtube(); });
    keys.onPress(GLFW_KEY_0, "the debugged tube uncoloured",              [this]{ texID = TEX_NONE;          redrawTestTube(); });
    keys.onPress(GLFW_KEY_9, "the debugged tube coloured by its flux",    [this]{ texID = TEX_FTE;           redrawTestTube(); });
    keys.onPress(GLFW_KEY_8, "... by the solar wind's speed",            [this]{ texID = TEX_SWSPEED;       redrawTestTube(); });
    keys.onPress(GLFW_KEY_7, "... by the field's strength",              [this]{ texID = TEX_FIELDSTRENGTH; redrawTestTube(); });
    keys.onPress(GLFW_KEY_1, "the debugged tube as a wire",               [this]{ primitiveID = PRIM_WIRE;   redrawTestTube(); });
    keys.onPress(GLFW_KEY_2, "... as a surface",                         [this]{ primitiveID = PRIM_SURF;   redrawTestTube(); });
    keys.onPress(GLFW_KEY_3, "... as both",                              [this]{ primitiveID = PRIM_BOTH;   redrawTestTube(); });
    keys.onPress(GLFW_KEY_4, "the debugged tube's lines drawn",           [this]{ maglineID = MAGLINE_DRAW;   redrawTestTube(); });
    keys.onPress(GLFW_KEY_5, "... not drawn",                            [this]{ maglineID = MAGLINE_NODRAW; redrawTestTube(); });

    // parked (refactored at the gate): U the grid's radial or spherical slice; J the surface shape shown; N, M the grid
    // with an ellipsoidal or a spherical surface shape; Page Up its geometric factor raised by 0.01; keypad + and -
    // the debugged tube; Home and End its shells shown one by one - against the grid and solver of their day
    //keys.onPress(GLFW_KEY_KP_ADD,      "the next tube debugged",     [this]{ if(idConsideredFluxtube < numFluxtubes-1) ++idConsideredFluxtube; fluxtubeActual = false; });
    //keys.onPress(GLFW_KEY_KP_SUBTRACT, "the previous tube debugged", [this]{ if(idConsideredFluxtube > 1) --idConsideredFluxtube; fluxtubeActual = false; });
    //keys.onPress(GLFW_KEY_HOME, "the debugged tube's next shell alone", [this]
    //{
    //    if(fluxtubeVisbilePointer != static_cast<int>(testTube->numHeightLevels)-1) ++fluxtubeVisbilePointer;
    //    for(uint i=0;i<testTube->numHeightLevels;++i)
    //        testTube->triangulationsVisible[i] = static_cast<int>(i) == fluxtubeVisbilePointer;
    //    redrawTestTube();
    //});
    //keys.onPress(GLFW_KEY_END, "the debugged tube's previous shell alone, then all", [this]
    //{
    //    if(fluxtubeVisbilePointer != -1) --fluxtubeVisbilePointer;
    //    for(uint i=0;i<testTube->numHeightLevels;++i)
    //        testTube->triangulationsVisible[i] = fluxtubeVisbilePointer == -1 || static_cast<int>(i) == fluxtubeVisbilePointer;
    //    redrawTestTube();
    //});
}
