#include "engine/spice.h"
#include "engine/hcTime.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"

#include <cstdio>
#include <iostream>
#include <string>

using namespace std;

namespace {

constexpr int WORD_SIZE	= 48;		// the buffers for a time or a body's name (SP1: a longer name is cut)
constexpr int MAXPTS	= 10;		// testfunc()'s samples

}	// namespace

bool Spicer::checkError()
{
	if(failed_c())
	{
		SpiceChar msg[1841];
		getmsg_c ("long", 1841, msg);
		PRINTERR(string("SPICE: ") + msg);
		reset_c();
		return true;
	}

	return false;
}

void Spicer::initialize()
{
	SpiceChar action[10];
	snprintf(action, 7, "%s", "RETURN");
	erract_c ("SET", 7, action);
	loadKernel("../data/kernels/latest_leapseconds.tls");	// well.... leapseconds
	loadKernel("../data/kernels/de430.bsp");				// orbital data for solar system bodies
	loadKernel("../data/kernels/pck00010.tpc");				// orientation and shapes of solar system bodies
	loadKernel("../data/kernels/heliospheric.tf");			// Heliospheric Coordinate Frames
}

bool Spicer::loadKernel(const string &filename)
{
	furnsh_c(filename.data());
	return !checkError();
}

Vec3D Spicer::getPosHAE_J2000(const hcDate &date, const string &name)
{
	return getPos(date, "SUN", name, "ECLIPJ2000");
}

Vec3D Spicer::getPosHAE_ofDate(const hcDate &date, const string &name)
{
	return getPos(date, "SUN", name, "ECLIPDATE");
}

Vec3D Spicer::getPos(const hcDate &date, const string &observer, const string &target, const string &frame)
{
	SpiceChar ref[15];
	SpiceChar corr[15];
	snprintf(ref,  15, "%s", frame.data());
	snprintf(corr, 15, "%s", "NONE");
	SpiceDouble et, lt;
	SpiceChar utc[WORD_SIZE];
	SpiceChar targ[WORD_SIZE];
	SpiceChar obs[WORD_SIZE];
	SpiceDouble pos[3];

	snprintf(utc, 	WORD_SIZE, "%s", date.toSpiceString().data());
	snprintf(targ, 	WORD_SIZE, "%s", target.data());
	snprintf(obs, 	WORD_SIZE, "%s", observer.data());
	str2et_c(utc, &et);

	spkpos_c(targ, et, ref, corr, obs, pos, &lt);

	Vec3D retval	= Vec3D(0.0, 0.0, 0.0);
	if(checkError())
	{
		PRINTERR("SPICE could not acquire the position of " + target + " with respect to " + observer + " in frame "
				 + frame);
		return retval;
	}

	retval(0)	= pos[0] * 1000;
	retval(1)	= pos[1] * 1000;
	retval(2)	= pos[2] * 1000;

	return retval;
}

Vec3D Spicer::getHGCpos(const hcDate &date, const string &name)
{
	SpiceChar ref[15];
	SpiceChar corr[15];
	snprintf(ref,  15, "%s", "IAU_SUN");	// specifies the heliographic reference frame
	snprintf(corr, 15, "%s", "NONE");
	SpiceDouble et, lt;
	SpiceChar utc[WORD_SIZE];
	SpiceChar target[WORD_SIZE];
	SpiceDouble pos[3];
	Vec3D retval = Vec3D(0.0f, 0.0f, 0.0f);

	snprintf(utc, WORD_SIZE, "%s", date.toSpiceString().data());
	snprintf(target, WORD_SIZE, "%s", name.data());
	str2et_c(utc, &et);

	spkpos_c(target, et, ref, corr, "SUN", pos, &lt);

	if(checkError())
		return retval;

	retval(0)	= pos[0] * 1000;
	retval(1)	= pos[1] * 1000;
	retval(2)	= pos[2] * 1000;

	return retval;
}

Vec3D Spicer::HAE2HGC(const hcDate &date, const Vec3D &posHAE)
{
	SpiceDouble instate[6], outstate[6];
	SpiceDouble xform[6][6];
	SpiceChar utc[WORD_SIZE];
	SpiceDouble et;

	instate[0] = posHAE[0];
	instate[1] = posHAE[1];
	instate[2] = posHAE[2];
	instate[3] = 0.0;
	instate[4] = 0.0;
	instate[5] = 0.0;

	outstate[0] = 0.0;
	outstate[1] = 0.0;
	outstate[2] = 0.0;
	outstate[3] = 0.0;
	outstate[4] = 0.0;
	outstate[5] = 0.0;

	snprintf(utc, WORD_SIZE, "%s", date.toSpiceString().data());
	str2et_c(utc, &et);

	sxform_c("ECLIPJ2000", "IAU_SUN", et, xform);

	if(checkError())
	{
		Vec3D retval = Vec3D(0.0f, 0.0f, 0.0f);
		return retval;
	}

	for(uint i=0; i<6; ++i)
		for(uint j=0; j<6; ++j)
			outstate[i] += xform[i][j] * instate[j];

	Vec3D retval	= Vec3D(outstate[0], outstate[1], outstate[2]);
	return retval;
}

Vec3D Spicer::transformFrame(const Vec3D &posIn, const hcDate &date, const std::string &from, const std::string &to)
{
	Vec<6, hcFloat> instate, outstate;
	instate(0)	= posIn[0];
	instate(1)	= posIn[1];
	instate(2)	= posIn[2];
	instate(3)	= 0.0;
	instate(4)	= 0.0;
	instate(5)	= 0.0;
	outstate	= transformFrame(instate, date, from, to);
	return Vec3D(outstate[0], outstate[1], outstate[2]);
}

Vec<6, hcFloat> Spicer::transformFrame(const Vec<6, hcFloat> &state, const hcDate &date, const std::string &from,
										const std::string &to)
{
	SpiceDouble instate[6], outstate[6];
	SpiceDouble xform[6][6];
	SpiceChar utc[WORD_SIZE];
	SpiceDouble et;

	instate[0] 	= state[0];
	instate[1] 	= state[1];
	instate[2] 	= state[2];
	instate[3] 	= state[3];
	instate[4] 	= state[4];
	instate[5] 	= state[5];

	outstate[0] = 0.0;
	outstate[1] = 0.0;
	outstate[2] = 0.0;
	outstate[3] = 0.0;
	outstate[4] = 0.0;
	outstate[5] = 0.0;

	snprintf(utc, WORD_SIZE, "%s", date.toSpiceString().data());
	str2et_c(utc, &et);

	sxform_c(from.data(), to.data(), et, xform);

	Vec<6, hcFloat> retval = Vec<6, hcFloat>();
	if(checkError())
	{
		PRINTERR("SPICE could not transform from frame " + from + " to " + to);
		return retval;
	}

	for(uint i=0; i<6; ++i)
		for(uint j=0; j<6; ++j)
			outstate[i] += xform[i][j] * instate[j];

	retval(0)	= outstate[0];
	retval(1)	= outstate[1];
	retval(2)	= outstate[2];
	retval(3)	= outstate[3];
	retval(4)	= outstate[4];
	retval(5)	= outstate[5];

	return retval;
}

bool Spicer::testfunc()
{
	SpiceDouble             et;
	SpiceDouble             etbeg;
	SpiceDouble             etend;
	SpiceDouble             delta;
	SpiceDouble             lt1;
	SpiceDouble             lt2;
	SpiceDouble             state1 [6];
	SpiceDouble             state2 [6];
	SpiceDouble             x[MAXPTS];
	SpiceDouble             y[MAXPTS];

	SpiceChar               obs   [WORD_SIZE];
	SpiceChar               targ1 [WORD_SIZE];
	SpiceChar               targ2 [WORD_SIZE];
	SpiceChar               utctim[WORD_SIZE];
	SpiceChar               utcbeg[WORD_SIZE];
	SpiceChar               utcend[WORD_SIZE];
	SpiceChar               answer[WORD_SIZE];
	const SpiceChar        	*corr;
	const SpiceChar       	*ref;

	SpiceBoolean            cont;

	SpiceInt                i;

	/*
	Set the time output format, the precision of that output
	and the reference frame.  Note:  The angular separation has the
	same value in all reference frames.  Let's use our favorite, J2000.
	We need an aberration correction.  "LT+S", light time plus stellar
	aberration, satisfies the requirements for this program.
	*/
	ref    	= "J2000";
	corr   	= "NONE";
	cont 	= SPICETRUE;

	/* Loop till the user quits. */
	do
	{
		hcDate dateBeg, dateEnd;
		dateBeg.setFromSystemTime();
		dateEnd	= dateBeg + hcDate::facSec * 1000;

		snprintf(utcbeg, WORD_SIZE, "%s", dateBeg.toSpiceString().c_str());
		snprintf(utcend, WORD_SIZE, "%s", dateEnd.toSpiceString().c_str());

		snprintf(obs,	WORD_SIZE, "%s", "VENUS");
		snprintf(targ1,	WORD_SIZE, "%s", "EARTH");
		snprintf(targ2,	WORD_SIZE, "%s", "MOON");

		/*
		Convert the UTC times to ephemeris seconds past J2000 (ET),
		since that is what the SPICELIB readers are expecting.
		*/
		str2et_c ( utcbeg, &etbeg );
		str2et_c ( utcend, &etend );
		et2utc_c ( etbeg, "C", 0, WORD_SIZE, utcbeg );
		et2utc_c ( etend, "C", 0, WORD_SIZE, utcend );

		/*
		Calculate the difference between evaluation times.
		*/
		delta  = ( etend - etbeg ) / ( static_cast<SpiceDouble>(MAXPTS) - 1.);

		/*
		For each time, get the apparent states of the two target
		bodies as seen from the observer.
		*/
		et = etbeg;

		cout << "Computation loop\n";
		fflush(stdout);

		for ( i=0; i < MAXPTS; ++i )
		{
			/*
			Compute the state of targ1 and targ2 from obs at et then
			calculate the angular separation between targ1 and targ2
			as seen from obs. Convert that angular value from radians
			to degrees.
			*/
			spkezr_c (  targ1, et, ref, corr, obs, state1, &lt1 );
			spkezr_c (  targ2, et, ref, corr, obs, state2, &lt2 );

			/*
			Save the time and the separation between the target bodies
			(in degrees), as seen from the observer, for output to the
			screen.
			*/
			x[i] = et;
			y[i] = vsep_c ( state1, state2) * dpr_c();
			et   = et + delta;
		}

		/*
		Display the time and angular separation of the desired
		target bodies for the requested observer for each of the
		equally spaced evaluation times in the given time interval.

		If you have a graphics package, you may wish to write the
		time and angular separation data to a file, and then plot
		them for added effect.
		*/
		puts( " ");
		printf( "The angular separation between bodies %s and %s,\n",
											targ1, targ2 );
		printf( "as seen from body %s.\n", obs );

		puts( " ");
		printf( "From: %s\n", utcbeg );
		printf( "To  : %s\n", utcend );

		puts (" ");
		puts ("       UTC Time                 Separation" );
		puts ("----------------------------------------------");

		for ( i = 0; i < MAXPTS; ++i )
		{
		et2utc_c ( x[i], "C", 0, WORD_SIZE, utctim );
		printf ( "  %.20s     %15.8f deg\n", utctim, y[i] );
		}

		puts( " " );
		prompt_c ( "Continue? (Enter Y or N): ", WORD_SIZE, answer );
		puts( " " );
		puts( " " );

		/*
		Perform a logical test to see if the user wants to
		continue.
		*/
		if ( eqstr_c( "N", answer) )
		{
			cont = SPICEFALSE;
		}

	}
	while ( cont == SPICETRUE );

	return true;
}
