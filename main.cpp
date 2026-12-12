/*!	\file
 * 	\brief the program: the engine started, the applications' main loop run
 *
 * 	**The command line** (engine/commandLine.h): \c --scene \c N shows another scene first, \c --compute computes
 * 	the PFSS solutions of the magnetograms in ../data/PFSS/input/ without a window - the progress on the terminal,
 * 	Ctrl+C stops it where it can leave off - and ends, \c --help prints the usage. The program says at its start
 * 	whether it was built with CUDA, that is whether it solves on the GPU or the CPU.
 *
 * 	**main()** makes the engine first: its constructor opens the 1024 x 1024 window, makes its GL context current and
 * 	its window state the current one (windowState()), the data path "../" - the program runs from bin/. It checks that
 * 	the engine started, sets up the classes' static tables - the
 * 	Carrington rotations, the field lines' colours, SPICE -, the CUDA device (with CUDA), the menus' checkbox images
 * 	and font and the overlays' shader, and runs the main loop, drawFunc() (engine/drawfunc.h), until Escape or the
 * 	window's close. Its exit status is 1 when the engine did not start or the loop stopped on an exception (a GL
 * 	error), 0 otherwise; 2 for a command line it does not understand; with \c --compute 0 when the computation ran to
 * 	its end, 1 when it was stopped or had nothing to compute.
 *
 * 	**Parked** (kept commented at the gate, 2026-10-12): the author's other programs, run in place of the main loop
 * 	by uncommenting one - the ACE instruments, a check of Ulysses' trajectory against SPICE's frames (with
 * 	UlyssesTrajEl) and the test calls of engine/testEnv.h. The unit's plan and report are under
 * 	refactor/units/main/.
 */

#include "engine/hcEngine.h"
#include "engine/commandLine.h"
#include "engine/drawfunc.h"
#include "engine/hcMenu.h"
#include "engine/hcProgress.h"
#include "engine/hcTools.h"
#include "engine/overlay.h"
#include "engine/shaders.h"
#include "engine/spice.h"
#include "src/carRotInfo.h"
#include "src/DMagline.h"
#include "src/filenames.h"
#include "src/helioMagfield.h"
#include "src/magline.h"

#ifdef CUDA
	#include "src/cuda_interface.h"
#endif

#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

using namespace std;


/*!	\brief a row of Ulysses' daily trajectory file (traj_data_ulysses_pool.dat), as the parked Ulysses check in main()
 * 	reads it - parked: nothing compiled makes one
 *
 * 	A plain value type: the file's columns, the distance times 1000, the day of the year and the month from 0.
 */
class UlyssesTrajEl{
public:

	uint year	= 0;			/*!< \brief the year							*/
	uint doy	= 0;			/*!< \brief the day of the year, from 0			*/
	uint month	= 0;			/*!< \brief the month, from 0					*/
	uint day	= 0;			/*!< \brief the day of the month				*/

	hcFloat ESP	= 0.0;			/*!< \brief the angle Earth-Sun-probe, deg		*/
	hcFloat SPE	= 0.0;			/*!< \brief the angle Sun-probe-Earth, deg		*/
	hcFloat SEP	= 0.0;			/*!< \brief the angle Sun-Earth-probe, deg		*/

	hcFloat r		= 0.0;		/*!< \brief the distance from the Sun: the file's times 1000	*/
	hcFloat hclat	= 0.0;		/*!< \brief the heliocentric latitude, deg		*/
	hcFloat hcLong	= 0.0;		/*!< \brief the heliocentric longitude, deg		*/
	hcFloat hgLat	= 0.0;		/*!< \brief the heliographic latitude, deg		*/
	hcFloat hgLong	= 0.0;		/*!< \brief the heliographic longitude, deg		*/

	hcFloat hgLong_werte = 0.0;	/*!< \brief the file's column after it ("Werte": values), unexplained	*/

	hcFloat v	= 0.0;			/*!< \brief the probe's speed					*/
	hcFloat vr	= 0.0;			/*!< \brief its radial component				*/
	hcFloat vt	= 0.0;			/*!< \brief its tangential component			*/
	hcFloat vn	= 0.0;			/*!< \brief its normal component				*/

	/*!	\brief prints the row's values to stdout, separated by blanks	*/
	void dump() const
	{
		cout << year << " " << doy << " " << month << " " <<  day << " " << ESP << " " << SPE << " " << SEP << " " << r << " " << hclat << " " << hcLong << " " << hgLat << " "  << hgLong << " " << hgLong_werte << " " << v << " " << vr << " " << vt << " " << vn << "\n";
	}
};

namespace {

// the classes' static tables: the Carrington rotations (a missing list is reported by its loader), the field lines'
// colours, SPICE's kernels
void initStatics()
{
    (void)crInfoList::initStaticMembers();
    Magline::initStaticMembers();
    Magline3D::initStaticMembers();
    Spicer::initialize();
}

void clearStatics()
{
    crInfoList::clearStaticMembers();
    PRINTMSG(1, "static tables cleared");
}

#ifdef CUDA
// the first CUDA device, reported and reset
void startCuda()
{
    int numDev = 0;
    cudaGetDeviceCount(&numDev);
    const int dev = 0;
    cudaDeviceProp props;
    cudaGetDeviceProperties(&props, dev);
    PRINTMSG(1, "CUDA: " + to_string(numDev) + " device(s), using device " + to_string(dev) + ", " + props.name);
    cudaSetDevice(dev);
    cudaDeviceReset();
}
#endif

// what the build is: the version, and where the PFSS solver runs - on the GPU in a build with CUDA
string buildLine()
{
	const string version = "hyperpac " + to_string(VERSION_MAJOR) + "." + to_string(VERSION_MINOR);
#ifdef CUDA
	return version + ", built with CUDA: PFSS solutions are computed on the GPU";
#else
	return version + ", built without CUDA: PFSS solutions are computed on the CPU, on " + to_string(NUMTHREADS)
		   + " threads (make CUDA=1 builds the GPU solver)";
#endif
}

// --compute's progress as a line: a bar, the step, its share and times, what it does
string progressLine(const hcProgress::Snapshot &progress)
{
	constexpr int width = 24;
	const int filled	= static_cast<int>(std::lround(progress.fraction * width));
	const auto clock	= [](double seconds)
	{
		const auto whole = static_cast<unsigned long>(seconds < 0.0 ? 0.0 : seconds);
		return to_string(whole / 60) + (whole % 60 < 10 ? ":0" : ":") + to_string(whole % 60);
	};
	const double left	= progress.secondsLeftInStep();
	return "  [" + string(static_cast<size_t>(filled), '#') + string(static_cast<size_t>(width - filled), '.') + "] step "
		   + to_string(progress.step) + " of " + to_string(progress.steps) + ", "
		   + to_string(std::lround(progress.fraction * 100)) + " %, " + clock(progress.secondsInStep)
		   + (left < 0.0 ? "" : ", about " + clock(left) + " left") + " - " + progress.label
		   + (progress.detail.empty() ? "" : " (" + progress.detail + ")");
}

std::atomic<hcProgress *> stopOnInterrupt{nullptr};	// whom Ctrl+C asks to stop, while --compute runs

extern "C" void onInterrupt(int /*signal*/)
{
	if(hcProgress *progress = stopOnInterrupt.load())
		progress->requestStop();						// an atomic flag: safe in a signal handler
}

// --compute: the PFSS solutions of the magnetograms computed without a window, a progress line every ten seconds and
// at every new step; Ctrl+C stops the computation where it can leave off. 0 when it ran to its end.
int computeWithoutWindow()
{
	const string inDir = dirData + "PFSS/input/";
	if(HelioMagfield::numMagnetograms(inDir) == 0)
	{
		PRINTERR("no magnetogram in '" + inDir + "': tools/fetch_external.sh demo downloads one");
		return 1;
	}
	(void)crInfoList::initStaticMembers();				// the statics the computation reads; nothing here draws
	Magline::initStaticMembers();
#ifdef CUDA
	startCuda();
#endif

	hcProgress progress;
	stopOnInterrupt.store(&progress);
	std::signal(SIGINT, onInterrupt);

	std::atomic<bool> ended{false};
	bool done = false;
	std::thread worker([&]
	{
		try
		{
			done = HelioMagfield::batchRotationComputing(inDir, &progress);
		}
		catch(const std::exception &e)					// a CUDA error is thrown (cuda_interface)
		{
			PRINTERR(string("the computation stopped on an error: ") + e.what());
		}
		ended.store(true);
	});

	constexpr int ticksBetweenLines = 50;				// of 200 ms
	unsigned shownStep	= 0;
	int ticks			= 0;
	while(!ended.load())
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
		const hcProgress::Snapshot now = progress.snapshot();
		if(now.running && now.step > 0 && (now.step != shownStep || ++ticks >= ticksBetweenLines))
		{
			cout << progressLine(now) << "\n" << std::flush;
			shownStep	= now.step;
			ticks		= 0;
		}
	}
	worker.join();
	std::signal(SIGINT, SIG_DFL);
	stopOnInterrupt.store(nullptr);

	crInfoList::clearStaticMembers();
	PRINTMSG(1, done	? "main: the PFSS solutions are computed: start the program without --compute to see them"
						: "main: the computation did not run to its end");
	return done ? 0 : 1;
}

}	// namespace

/*!	\brief the program, as the file describes
 * 	\param	argc	the number of arguments
 * 	\param	argv	the arguments (engine/commandLine.h)
 * 	\return	as the file describes
 */
int main(int argc, char **argv)
{
	const CommandLine commandLine = parseCommandLine(argc, argv);
	if(!commandLine.error.empty())
	{
		cerr << commandLine.error << "\n" << usage(argv[0]);
		return 2;
	}
	if(commandLine.help)
	{
		cout << usage(argv[0]);
		return 0;
	}

	PRINTMSG(1, "main: started");
	PRINTMSG(1, buildLine());
#ifndef CUDA
	PRINTMSG(1, "warning: without CUDA, computing a PFSS solution on the CPU takes a very long time - possibly several "
				"hours a map");
#endif
	if(commandLine.compute)
		return computeWithoutWindow();

	hcEngine engine{1024, 1024, "../"};
	if(!engine.ignited())				// no window to draw into: the engine said why
	{
		PRINTERR("the engine did not start");
		return 1;
	}

    engine.dump();
    initStatics();
    PRINTMSG(1, "main: globals and static tables set up");

    // parked (kept at the gate): the ACE spacecraft and its instruments
    /*
    string fnACE 	= "../data/trajectories/ace.uk";
    hcDSpacecraft *ace				= new hcDSpacecraft(fnACE.data(), 		TRAJ_UK,	1,   2, SC_ACE);

    #include "engine/hcSpacecraft.h"
	#include "src/instrumentsACE.h"

    InstACE_SWESWI *ins = new InstACE_SWESWI("../data/instruments/ace/sweswi", ace);
    if(ace		!= NULL)
	{
    	cout << "Create ACE instruments\n";fflush(stdout);
    	ace->addInstrument(*(new InstACE_SWESWI("../data/instruments/ace/sweswi", ace)));			// SWESWI
    	ace->addInstrument(*(new InstACE_MAG_4min(  "../data/instruments/ace/mag_4min"	, ace)));		// MAG 4minute
    	//appendObject(*ace);
	}

    exit(1);//*/

    // parked (kept at the gate): Ulysses' trajectory file against SPICE's frames and the trajectory's own positions
    /*
    string fnUlysses 		= "../data/trajectories/ulysses.uk";
	hcTrajectory traj(fnUlysses, TRAJ_UK);


	hcSetStorage<UlyssesTrajEl> list;
	string filename = "../data/trajectories/traj_data_ulysses_pool.dat";
	string line;
	char *end;

	cout << "Open file " << filename << "\n";
	cout << "File exists: " << doesFileExist(filename.data()) << "\n";
	uint j=0;
	std::ifstream infile(filename);
	while(getline(infile, line)) ++j;
	infile.close();
	cout << "Number of liunes: " << j << "\n";


	infile.open(filename);
	getline(infile, line);
	getline(infile, line);
	getline(infile, line);
	getline(infile, line);
	while(getline(infile, line))
	{
		if(line.length() == 0)	continue;
		//cout << line << "TADAAA\n";
		UlyssesTrajEl *el = new UlyssesTrajEl();
		el->year	= strtol(strParser(line, string(" \t"),0).data(), &end, 10);
		el->doy		= strtol(strParser(line, string(" \t"),1).data(), &end, 10)-1;
		el->month	= strtol(strParser(line, string(" \t"),2).data(), &end, 10)-1;
		el->day		= strtol(strParser(line, string(" \t"),3).data(), &end, 10);
		el->ESP		= strtof(strParser(line, string(" \t"),4).data(), &end);
		el->SPE		= strtof(strParser(line, string(" \t"),5).data(), &end);
		el->SEP		= strtof(strParser(line, string(" \t"),6).data(), &end);
		el->r		= strtof(strParser(line, string(" \t"),8).data(), &end)*1000;
		el->hclat	= strtof(strParser(line, string(" \t"),9).data(), &end);
		el->hcLong	= strtof(strParser(line, string(" \t"),10).data(), &end);
		el->hgLat	= strtof(strParser(line, string(" \t"),11).data(), &end);
		el->hgLong	= strtof(strParser(line, string(" \t"),12).data(), &end);
		el->hgLong_werte	= strtof(strParser(line, string(" \t"),13).data(), &end);
		el->v		= strtof(strParser(line, string(" \t"),14).data(), &end);
		el->vr		= strtof(strParser(line, string(" \t"),15).data(), &end);
		el->vt		= strtof(strParser(line, string(" \t"),16).data(), &end);
		el->vn		= strtof(strParser(line, string(" \t"),17).data(), &end);
		list.appendElement(*el);
	}

	for(uint i=0; i<=list.numOccupiedSlots; ++i)
	{
		UlyssesTrajEl &el = *list.elements[i];
		el.dump();

		hcDate date = hcDate(el.year, el.doy, 0, 0, 0);
		date.dump();

		Vec3D pos_hc_s 		= Vec3D(el.r, (float)((PI/2.0-el.hclat*deg2rad)), (float)(el.hcLong*deg2rad));
		Vec3D pos_hg_s		= Vec3D(el.r, (float)((PI/2.0-el.hgLat*deg2rad)), (float)(el.hgLong*deg2rad));

		Vec3D pos_hc_c		= pos_hc_s.convCoordSpher2Cart();
		Vec3D pos_hg_c		= pos_hg_s.convCoordSpher2Cart();

		//Vec3D pos_hc_calc 	= HGC2HAE_c(pos_hg_c, date);
		Vec3D pos_hc_calc 	= Spicer::transformFrame(pos_hg_c, date, "HCI", "ECLIPJ2000");
		Vec3D pos_hc_calc_s	= pos_hc_calc.convCoordCart2Spher();

		//Vec3D pos_hg_calc 	= HAE2HGC_c(pos_hc_c, date);
		Vec3D pos_hg_calc 	= Spicer::transformFrame(pos_hc_c, date, "ECLIPJ2000", "HCI");
		Vec3D pos_hg_calc_s	= pos_hg_calc.convCoordCart2Spher();

		Vec3D posTraj_c		= traj.evaluateAt(date);
		Vec3D posTraj_s		= posTraj_c.convCoordCart2Spher();

		Vec3D posTraj_hg_c	= HAE2HGC_c(posTraj_c, date);
		Vec3D posTraj_hg_s	= posTraj_hg_c.convCoordCart2Spher();

		cout << pos_hc_s[0] 	<< " " << pos_hc_s[1] 		<< " " << pos_hc_s[2] 		<< "\n";
		cout << pos_hc_calc_s[0]<< " " << pos_hc_calc_s[1] 	<< " " << pos_hc_calc_s[2] 	<< "\n";
		cout << posTraj_s[0]	<< " " << posTraj_s[1]		<< " " << posTraj_s[2]		<< "\n\n";

		//cout << pos_hc_c[0] 	<< " " << pos_hc_c[1] 		<< " " << pos_hc_c[2] 		<< "\n";
		//cout << pos_hc_calc[0] 	<< " " << pos_hc_calc[1] 	<< " " << pos_hc_calc[2] 	<< "\n";
		//cout << posTraj_c[0] 	<< " " << posTraj_c[1] 		<< " " << posTraj_c[2] 		<< "\n\n";


		cout << pos_hg_s[0] 	<< " " << pos_hg_s[1] 		<< " " << pos_hg_s[2] 		<< "\n";
		cout << pos_hg_calc_s[0]<< " " << pos_hg_calc_s[1] 	<< " " << pos_hg_calc_s[2] 	<< "\n";
		cout << posTraj_hg_s[0]	<< " " << posTraj_hg_s[1]	<< " " << posTraj_hg_s[2]	<< "\n\n";

		exit(1);
	}

	exit(1);//*/

#ifdef CUDA
    startCuda();
#endif

    // parked (kept at the gate): test and conversion calls - engine/testEnv.h's; testMP, testChallenge01 and
    // testTemplate no longer exist. The duty roster solver and the loan schedule parked here once are repositories of
    // their own since 0.5: hcDienstplan and hcMortgage
    //hcTrajectory::convertUlysses("../data/trajectories/originalData/ulysses_daily_heliocentric_data_1990-2009.csv", "../data/trajectories/ulysses_new_HAED.uk", 0);
    //exit(1);

    //testAstar();
    //testCSP();
    //testTime();
    //testMP();
    //testStereoProj();
    //testSphereIntersection();
    //exit(1);
    //testSSObjects();
    //testChallenge01();
    //testTemplate();
    //testCudaAlloc();
    //testCurvature();

    initCheckboxImages();
    initLabelFont(engine.path + "data/Roboto-Regular.ttf", 14);
    Overlay::gl_programID = LoadShaders(engine.path + "engine/shaders/TextureShader.vs",
                                        engine.path + "engine/shaders/TextureShader.fs");
    PRINTMSG(1, "main: starting the main loop");
    PRINTMSG(1, "keys: F1 lists the scenes, Alt+digit shows one; Tab hands the camera to the mouse or frees it; W A S D, "
                "Space and Ctrl move; Home is a scene's start view; F2 shows or hides the overlay and the frame rate; "
                "H shows the welcome again; Esc ends");

    // checkOGLError() throws where it used to call exit(1): a GL error is reported here and
    // becomes a non-zero exit status, instead of ending the process from inside a helper
    int exitCode = 0;
    try
    {
        drawFunc(engine.window, commandLine.scene);
    }
    catch(const std::exception &e)
    {
        PRINTERR(string("the draw loop stopped: ") + e.what());
        exitCode = 1;
    }

    PRINTMSG(1, "main: the main loop ended");
    freeCheckboxImages();
    clearStatics();
    PRINTMSG(1, "main: ending");
    return exitCode;
}
