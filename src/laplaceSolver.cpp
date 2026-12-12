#include "src/laplaceSolver.h"
#include "src/ellipticalGrid.h"

#include "engine/hcImageFITS.h"
#include "engine/hcImage.h"
#include "engine/hcProgress.h"
#include "engine/hcTime.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <thread>
#include <utility>
#include <vector>


using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          LaplaceSolver
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// the grid and the device state taken over, the other left without them; the copies, which exited, are deleted (LS1)
LaplaceSolver::LaplaceSolver(LaplaceSolver &&other) noexcept :
	grid(std::exchange(other.grid, nullptr)),
	solutionComputed(std::exchange(other.solutionComputed, false))
#ifdef CUDA
	, d_solver(std::exchange(other.d_solver, nullptr)),
	d_grid(std::exchange(other.d_grid, nullptr)),
	d_image(std::exchange(other.d_image, nullptr)),
	d_surfaceShapeLookup(std::exchange(other.d_surfaceShapeLookup, nullptr)),
	onDevice(std::exchange(other.onDevice, false))
#endif
{}


LaplaceSolver::~LaplaceSolver()
{
	clear();
}

LaplaceSolver &LaplaceSolver::operator=(LaplaceSolver &&other) noexcept
{
    if(this == &other)
        return *this;

    clear();
    grid				= std::exchange(other.grid, nullptr);
    solutionComputed	= std::exchange(other.solutionComputed, false);
#ifdef CUDA
    d_solver				= std::exchange(other.d_solver, nullptr);
    d_grid					= std::exchange(other.d_grid, nullptr);
    d_image					= std::exchange(other.d_image, nullptr);
    d_surfaceShapeLookup	= std::exchange(other.d_surfaceShapeLookup, nullptr);
    onDevice				= std::exchange(other.onDevice, false);
#endif
    return *this;
}

void LaplaceSolver::clear()
{
#ifdef CUDA
    clear_GPU();
#endif
    clear_CPU();
}

void LaplaceSolver::clear_CPU()
{
	delete grid;
	grid				= nullptr;
    solutionComputed    = false;
}

bool LaplaceSolver::init(bool sinLatGrid, hcFloat maxSinLat, hcFloat r_ss, uint numR, hcFloat ell)
{
    clear_CPU();

    if(ell==0.0)
    {
    	PRINTERR("ellipticity 0.0 not allowed");
    	return false;
    }

    // owned raw: the kernels read it from the solver's byte copy on the device (LS2, deferred), freed by clear_CPU()
    grid = ell == 1.0 ? new SphericalGrid : new EllipticalGrid;
    return this->grid->init(sinLatGrid, maxSinLat, -maxSinLat, r_sol, r_ss, numR, ell);	// reports a refusal
}

bool SphericalGrid::iterateElliptic_gridPoint(uint i, uint j, uint k)
{
	SphericalGrid &gr 	= *this;
	const uint numT	   		= gr.numTheta;
	const uint numP   		= gr.numPhi;
	const uint ind 			= k * numR * numT + j * numR + i;
	const hcFloat *potential	= gr.getPsiArray();

	if(i==numR-1)
	{
		gr.setTemp(ind, 0.0);
		gr.setRelError(ind, 0.0);
	}
	else if(i > 0)
	{
		const uint km				= k==0		? numP-1: k-1;
		const uint kp				= k==numP-1	? 0		: k+1;

		const uint ind_imjk		= 				  	  gr.getIndex(i-1,	j,	 k );
		const uint ind_ipjk   	= 				  	  gr.getIndex(i+1,	j,	 k );

		const uint ind_ijmk		= j==0		? 0		: gr.getIndex(i,	j-1, k );
		const uint ind_ijpk		= j==numT-1	? 0		: gr.getIndex(i,	j+1, k );

		const uint ind_ijkm  		= 				  	  gr.getIndex(i,	j,	 km);
		const uint ind_ijkp  		= 				  	  gr.getIndex(i,	j,	 kp);

		const uint ind_imjmk		= j==0		? 0		: gr.getIndex(i-1,	j-1, k );
		const uint ind_imjpk		= j==numT-1	? 0		: gr.getIndex(i-1,	j+1, k );
		const uint ind_ipjmk		= j==0		? 0		: gr.getIndex(i+1,	j-1, k );
		const uint ind_ipjpk		= j==numT-1	? 0		: gr.getIndex(i+1,	j+1, k );

		const uint ind_imjkm		= 				  	  gr.getIndex(i-1,	j,	 km);
		const uint ind_imjkp		= 				  	  gr.getIndex(i-1,	j,	 kp);
		const uint ind_ipjkm		= 				  	  gr.getIndex(i+1,	j,	 km);
		const uint ind_ipjkp		= 				  	  gr.getIndex(i+1,	j,	 kp);

		const uint ind_ijmkm		= j==0		? 0		: gr.getIndex(i,	j-1, km);
		const uint ind_ijmkp		= j==0		? 0		: gr.getIndex(i,	j-1, kp);
		const uint ind_ijpkm		= j==numT-1	? 0		: gr.getIndex(i,	j+1, km);
		const uint ind_ijpkp		= j==numT-1	? 0		: gr.getIndex(i,	j+1, kp);

		const hcFloat psi_imjk	= potential[ind_imjk];
		const hcFloat psi_ipjk	= potential[ind_ipjk];

		hcFloat psi_pole	= 0.0;
		hcFloat psi_pole_m	= 0.0;
		hcFloat psi_pole_p	= 0.0;
		for(uint l=0; l<numP; ++l)
		{
			const uint ind_pole 	= l * numR * numT + j * numR + i;
			const uint ind_pole_m	= l * numR * numT + j * numR + i-1;
			const uint ind_pole_p	= l * numR * numT + j * numR + i+1;

			psi_pole 		+= potential[ind_pole];
			psi_pole_m 		+= potential[ind_pole_m];
			psi_pole_p 		+= potential[ind_pole_p];
		}
		psi_pole 			/= numP;
		psi_pole_m 			/= numP;
		psi_pole_p 			/= numP;

		const hcFloat psi_ijmk	= j==0			? psi_pole 		: potential[ind_ijmk];
		const hcFloat psi_ijpk	= j==numT-1 	? psi_pole 		: potential[ind_ijpk];

		const hcFloat psi_ijkm	= potential[ind_ijkm];
		const hcFloat psi_ijkp	= potential[ind_ijkp];

		const hcFloat psi_imjmk	= j==0			? psi_pole_m	: potential[ind_imjmk];
		const hcFloat psi_imjpk	= j==numT-1		? psi_pole_m	: potential[ind_imjpk];
		const hcFloat psi_ipjmk	= j==0			? psi_pole_p	: potential[ind_ipjmk];
		const hcFloat psi_ipjpk	= j==numT-1		? psi_pole_p	: potential[ind_ipjpk];

		const hcFloat psi_imjkm	= potential[ind_imjkm];
		const hcFloat psi_imjkp	= potential[ind_imjkp];
		const hcFloat psi_ipjkm	= potential[ind_ipjkm];
		const hcFloat psi_ipjkp	= potential[ind_ipjkp];

		const hcFloat psi_ijmkm	= j==0			? psi_pole		: potential[ind_ijmkm];
		const hcFloat psi_ijmkp	= j==0			? psi_pole		: potential[ind_ijmkp];
		const hcFloat psi_ijpkm	= j==numT-1		? psi_pole		: potential[ind_ijpkm];
		const hcFloat psi_ijpkp	= j==numT-1		? psi_pole		: potential[ind_ijpkp];

		// the stencil's weights at this point (the grid's s_ arrays)
		const hcFloat w_ijk		= gr.s_ijk[ind];
		const hcFloat w_imjk 		= gr.s_imjk[ind];
		const hcFloat w_ipjk 		= gr.s_ipjk[ind];

		const hcFloat w_ijmk 		= gr.s_ijmk[ind];
		const hcFloat w_ijpk 		= gr.s_ijpk[ind];

		const hcFloat w_ijkm 		= gr.s_ijkm[ind];
		const hcFloat w_ijkp 		= gr.s_ijkp[ind];

		const hcFloat w_imjmk 	= gr.s_imjmk[ind];
		const hcFloat w_imjpk 	= gr.s_imjpk[ind];
		const hcFloat w_ipjmk 	= gr.s_ipjmk[ind];
		const hcFloat w_ipjpk 	= gr.s_ipjpk[ind];

		const hcFloat w_imjkm 	= gr.s_imjkm[ind];
		const hcFloat w_imjkp 	= gr.s_imjkp[ind];
		const hcFloat w_ipjkm 	= gr.s_ipjkm[ind];
		const hcFloat w_ipjkp 	= gr.s_ipjkp[ind];

		const hcFloat w_ijmkm 	= gr.s_ijmkm[ind];
		const hcFloat w_ijmkp 	= gr.s_ijmkp[ind];
		const hcFloat w_ijpkm 	= gr.s_ijpkm[ind];
		const hcFloat w_ijpkp 	= gr.s_ijpkp[ind];

		const hcFloat rhs		= psi_imjmk * w_imjmk	+ psi_imjpk * w_imjpk
						+ psi_ipjmk * w_ipjmk	+ psi_ipjpk * w_ipjpk
						+ psi_imjkm * w_imjkm	+ psi_imjkp * w_imjkp
						+ psi_ipjkm * w_ipjkm	+ psi_ipjkp * w_ipjkp
						+ psi_ijmkm * w_ijmkm 	+ psi_ijmkp * w_ijmkp
						+ psi_ijpkm * w_ijpkm 	+ psi_ijpkp * w_ijpkp
						+ psi_imjk  * w_imjk 	+ psi_ipjk  * w_ipjk
						+ psi_ijmk  * w_ijmk	+ psi_ijpk  * w_ijpk
						+ psi_ijkm  * w_ijkm	+ psi_ijkp  * w_ijkp;

		const hcFloat retval	= -1/w_ijk * rhs;

		gr.setTemp(ind, retval);
		gr.setRelError(ind, fabsf(static_cast<float>((gr.getTemp(ind) - gr.getPsi(ind)) / gr.getTemp(ind))));	// in float, as the kernel

		if (std::isnan(gr.getTemp(ind)) || std::isinf(gr.getTemp(ind)))
			return false;							// the solve fails; it called exit(1)
	}
	return true;
}

// the sweep on NUMTHREADS threads, each over one contiguous range of grid points, joined before it returns. A
// sweep reads psi and writes temp, so the split cannot change a value. It replaces a pool that created a thread per
// 1000 grid points on every sweep and waited for them by polling counters read outside their mutex.
bool LaplaceSolver::iterateElliptic_MT()
{
	SphericalGrid &gr 		= *grid;
	const uint numR			= gr.numR;
	const uint numT			= gr.numTheta;
	const uint numPoints	= gr.numR * gr.numTheta * gr.numPhi;
	const uint numThreads	= std::max(1u, std::min<uint>(NUMTHREADS, numPoints));

	std::atomic<bool> finite{true};
	std::vector<std::thread> threads;
	threads.reserve(numThreads);
	for(uint t=0; t<numThreads; ++t)
		threads.emplace_back([&gr, &finite, numR, numT, begin = static_cast<uint>(uint64_t(numPoints) * t / numThreads),
							  end = static_cast<uint>(uint64_t(numPoints) * (t + 1) / numThreads)]
		{
			bool ok = true;
			for(uint idx=begin; idx<end; ++idx)
				ok &= gr.iterateElliptic_gridPoint(idx % numR, (idx / numR) % numT, idx / (numR * numT));
			if(!ok)
				finite = false;
		});
	for(std::thread &thread : threads)
		thread.join();
	return finite;
}

bool LaplaceSolver::iterateElliptic_ST()
{
	SphericalGrid &gr 	= *grid;
	const uint numR      		 = gr.numR;
	const uint numT	   		= gr.numTheta;
	const uint numP   		= gr.numPhi;

    bool finite = true;
    for(uint i=1; i<numR; ++i)
    	for(uint j=0; j<numT; ++j)
    		for(uint k=0; k<numP; ++k)
    			finite &= gr.iterateElliptic_gridPoint(i, j, k);
    return finite;
}

bool LaplaceSolver::iterateElliptic()
{
#if NUMTHREADS > 1
	if(!iterateElliptic_MT())
		return false;
#else
	if(!iterateElliptic_ST())
		return false;
#endif

	for(uint i=1; i<grid->numR-1; ++i)
		for(uint j=0; j<grid->numTheta; ++j)
			for(uint k=0; k<grid->numPhi; ++k)
			{
				const uint ind = grid->getIndex(i,j,k);
				grid->setPsi(ind, grid->getTemp(ind));
			}
	return true;
}

// parked (kept at the gate): the sweep in spherical unit vectors, compiled in with SPHERICUNITVEC (commented out in
// the Makefile). Unlike the kernel it does not scale by r_sol (RSCALE), and at the outer shell, where it has no
// neighbour above, it divides by zero
bool LaplaceSolver::iterateSpheric()
{
	const uint numR       = grid->numR;
	const uint numTheta   = grid->numTheta;
	const uint numPhi     = grid->numPhi;

	Vec3D  const*pos		= grid->getPosArray();
	hcFloat  const*psi	= grid->getPsiArray();

    for(uint i=1; i < numR; ++i)
        for(uint j=0; j < numTheta; ++j)
            for(uint k=0; k < numPhi; ++k)
            {
            	const uint ind 			= k * numR * numTheta + j * numR + i;

				const uint ind_r_m    	= (i==0			? k * numR * numTheta + j * numR + i 		: k * numR * numTheta + j * numR + i - 1);
				const uint ind_r_p    	= (i==numR-1	? k * numR * numTheta + j * numR + i 		: k * numR * numTheta + j * numR + i + 1);

				const uint ind_theta_m	= k * numR * numTheta + (j-1) * numR + i;
				const uint ind_theta_p	= k * numR * numTheta + (j+1) * numR + i;

				const uint ind_phi_m  	= (k==0		   		? (numPhi-1) * numR * numTheta + j * numR + i : (k-1) * numR * numTheta + j * numR + i);
				const uint ind_phi_p  	= (k==numPhi-1 		?                                j * numR + i : (k+1) * numR * numTheta + j * numR + i);


				const hcFloat dr_p    	= 					  pos[ind_r_p][0] - pos[ind][0];
				const hcFloat dr_m    	= 					  pos[ind][0]     - pos[ind_r_m][0];

				const hcFloat dt_p		= (j==numTheta-1	? PI - pos[ind][1] 		  	: pos[ind_theta_p][1]  - pos[ind][1]);
				const hcFloat dt_m		= (j==0				? pos[ind][1]			  	: pos[ind][1]          - pos[ind_theta_m][1]);

				const hcFloat dp_p		= (k==numPhi-1 		? pos[ind_phi_p][2]  + 2*PI - pos[ind][2] 		: pos[ind_phi_p][2]   - pos[ind][2]);
				const hcFloat dp_m		= (k==0				? 2*PI - pos[ind_phi_m][2]  + pos[ind][2] 		: pos[ind][2]         - pos[ind_phi_m][2]);

				const hcFloat r			= pos[ind][0];
				const hcFloat theta		= pos[ind][1];
				const hcFloat sin2		= sin(theta) * sin(theta);

				hcFloat psi_pole	= 0.0;

				for(uint l=0; l<numPhi; ++l)
				{
					const uint ind_pole 	= l * numR * numTheta + j 	  * numR + i;
					psi_pole 		+= psi[ind_pole];
				}
				psi_pole 			/= numPhi;

				const hcFloat psi_ipjk	= psi[ind_r_p];
				const hcFloat psi_imjk	= psi[ind_r_m];

				const hcFloat psi_ijpk	= ( j==numTheta-1 	? psi_pole 		: psi[ind_theta_p]);
				const hcFloat psi_ijmk	= ( j==0			? psi_pole 		: psi[ind_theta_m]);

				const hcFloat psi_ijkp	= psi[ind_phi_p];
				const hcFloat psi_ijkm	= psi[ind_phi_m];

				const hcFloat ar	= 1 / (dr_p*dr_m*dr_m + dr_p*dr_p*dr_m);
				const hcFloat at	= 1 / (dt_p*dt_m*dt_m + dt_p*dt_p*dt_m);

				const hcFloat br	= 2 / (dr_p*dr_p*dr_m + dr_p*dr_m*dr_m);
				const hcFloat bt	= 2 / (dt_p*dt_p*dt_m + dt_p*dt_m*dt_m);
				const hcFloat bp	= 2 / (dp_p*dp_p*dp_m + dp_p*dp_m*dp_m);

				const hcFloat fr	= 2 * ar * (dr_p*dr_p - dr_m*dr_m) / r - br * (dr_p + dr_m);
				const hcFloat ft	= cos(theta) * at * (dt_p*dt_p - dt_m*dt_m) / (sin(theta) * r*r) - bt * (dt_p + dt_m) / (r*r);
				const hcFloat fp	= -bp * (dp_p + dp_m) / (r*r*sin2);

				const hcFloat d	= -(fr + ft + fp);

				const hcFloat rhs	= psi_imjk * (-2 * ar * dr_p*dr_p / r + br * dr_p) 							+ psi_ipjk * (2 * ar * dr_p * dr_p / r + br * dr_m)
							+ psi_ijmk * (-cos(theta)*at*dt_p*dt_p / (sin(theta)*r*r) + bt*dt_p/(r*r))	+ psi_ijpk * (cos(theta)*at*dt_m*dt_m / (sin(theta)*r*r) + bt*dt_m/(r*r))
							+ psi_ijkm * (bp * dp_p / (r*r*sin2))										+ psi_ijkp * (bp * dp_m / (r*r*sin2));

				grid->setTemp(ind, rhs / d);
                grid->setRelError(ind, fabs((grid->getTemp(ind) - grid->getPsi(ind)) / grid->getTemp(ind)));
           }

    for(uint i=1; i<grid->numR-1; ++i)
        for(uint j=0; j<grid->numTheta; ++j)
            for(uint k=0; k<grid->numPhi; ++k)
            {
                const uint ind = grid->getIndex(i,j,k);
                grid->setPsi(ind, grid->getTemp(ind));
            }
    return true;			// parked: no check for NaN
}

bool LaplaceSolver::iterate_CPU()
{
#ifdef SPHERICUNITVEC
	if(!grid->isElliptical())
		return iterateSpheric();
#endif
	return iterateElliptic();
}

void LaplaceSolver::computeLowerBoundary_CPU(hcImageFITS &boundary)
{
	EllipticalGrid &gr	= *static_cast<EllipticalGrid *>(grid);	// LS3 (deferred, gpu-memory-and-downcast.pdf): a SphericalGrid too
	const uint numR			= gr.numR;
	const uint numT			= gr.numTheta;
	const uint numP			= gr.numPhi;

    for(uint j=0; j<numT; ++j)
        for(uint k=0; k<numP; ++k)
        {
            const uint ind    	= k * numR * numT + j * numR;

            const Vec3D pos		= gr.pos[ind];
			const Vec3D pos_p		= gr.pos[ind+1];
			const Vec3D pos_pp	= gr.pos[ind+2];
			const hcFloat psi_p	= gr.psi[ind+1];
			const hcFloat psi_pp	= gr.psi[ind+2];

			const hcFloat B_l     = boundary(k, numT-1-j);
			const hcFloat B_r     = B_l / sin(pos[1]); // radial approach

			hcFloat dp		= pos_p[0]  - pos[0];
			hcFloat dpp		= pos_pp[0] - pos[0];

	#ifdef RSCALE
			dp	/= r_sol;
			dpp	/= r_sol;
	#endif

			const hcFloat a		= 1 / (dpp*dpp - dp*dp);
			const hcFloat psi   	= a * (B_r * (dp*dpp*dpp - dpp*dp*dp) + psi_p*dpp*dpp - psi_pp*dp*dp);

			gr.setPsi(ind, psi);
        }
}

hcFloat LaplaceSolver::getMaxIncrement() const
{
	hcFloat maxIncrement = 0.0;
	for(uint i=1;i<grid->numR;++i)
		for(uint j=0;j<grid->numTheta;++j)
			for(uint k=0;k<grid->numPhi;++k)
			{
				const uint ind = grid->getIndex(i,j,k);
				if(grid->getRelError(ind) > maxIncrement)
					maxIncrement = grid->getRelError(ind);
			}
	return maxIncrement;
}

ConvergenceEstimate::ConvergenceEstimate(hcFloat convergedBelow) :
	logEnd(std::log10(static_cast<double>(convergedBelow)) + 0.4),	// 2.5 times the threshold (class documentation)
	logThreshold(std::log10(static_cast<double>(convergedBelow)))
{}

double ConvergenceEstimate::add(hcFloat change)
{
	if(!(std::isfinite(change) && change > 0.0))
		return 0.0;
	const double logChange = std::log10(static_cast<double>(change));
	if(logChange < logThreshold)
		return 1.0;												// the solve ends with this check

	logChanges.push_back(logChange);
	if(logChanges.size() > window)
		logChanges.erase(logChanges.begin());
	if(logChanges.size() < window)
		return 0.0;

	std::vector<double> sorted = logChanges;
	std::nth_element(sorted.begin(), sorted.begin() + window / 2, sorted.end());
	const double median = sorted[window / 2];
	if(!started)
	{
		logStart	= median;
		started		= true;
	}
	if(logStart <= logEnd)
		return 0.0;												// it began where it is expected to end: nothing to tell
	return std::clamp((logStart - median) / (logStart - logEnd), 0.0, 1.0);
}

void LaplaceSolver::reportConvergence(hcProgress *progress, ConvergenceEstimate &estimate, uint sweep, hcFloat change,
									  hcFloat threshold)
{
	if(progress == nullptr)
		return;
	progress->set(estimate.add(change),
				  "sweep " + to_string(sweep) + ": largest change " + toStr(change) + ", done below " + toStr(threshold));
}

int LaplaceSolver::computeSolution(hcImageFITS &photBoundary, hcProgress *progress)
{
	const uint numMaxIterations	= 1000000;
	const hcFloat threshold		= 1E-2;

	hcDate start, stop;
	start.setFromSystemTime();
#ifdef CUDA
    const int retval = computeSolution_GPU(numMaxIterations, static_cast<float>(threshold), photBoundary, false, progress);
#else
    const int retval = computeSolution_CPU(numMaxIterations, threshold, photBoundary, progress);
#endif
    stop.setFromSystemTime();
    const auto seconds 	= static_cast<uint>((stop-start)/hcDate::facSec);
    PRINTMSG(0, "Computation time: " + to_string(seconds) + " s, solution steps: " + to_string(retval));
    return retval;
}

int LaplaceSolver::computeSolution_CPU(uint maxNumIterations, hcFloat threshold, hcImageFITS &photBoundary,
									   hcProgress *progress)
{
#if NUMTHREADS > 1
	PRINTMSG(0, "CPU-version (NUMTHREADS=" + to_string(NUMTHREADS) + ") of PFSS solver started");
#else
	PRINTMSG(0, "CPU-version (single-trheaded) of PFSS solver started");
#endif

    grid->clearValues();

    // first, compute the lower boundary potential via B_r = - dPsi / dr -> Psi_0 = Phsi_1 + dr * B_r
    // => Psi_0(t=0) = dr * B_l * csc(theta)
    computeLowerBoundary_CPU(photBoundary);

    // now perform the main loop. Compute next value for Psi and abort
    // if the difference to the step before is below threshold
    hcFloat maxError		= threshold;
    ConvergenceEstimate estimate(threshold);	// for the progress
    uint counter            = 0;
    const uint threshCheckSteps   = 100;

    uint loopnum 			= 0;
    while(loopnum < maxNumIterations)
    {
        if(progress != nullptr && progress->stopRequested())
        {
        	PRINTMSG(0, "the solve was stopped after " + to_string(loopnum) + " sweeps: no solution");
        	return -1;
        }
        ++counter;
        if(!iterate_CPU())
        {
        	PRINTERR("a NaN or infinite potential in sweep " + to_string(loopnum) + ": the solve fails");
        	return -1;
        }
        computeLowerBoundary_CPU(photBoundary);

        if(counter == threshCheckSteps)
        {
            counter 	= 0;
            maxError 	= getMaxIncrement();
            reportConvergence(progress, estimate, loopnum + 1, maxError, threshold);
        }

#ifdef VERBOSE
			cout << "\r                                                                                                                           \r";
			cout << "\tstep " << loopnum << "/" << maxNumIterations << ", error/threshold: " << toStr(maxError) << "/" << toStr(threshold);fflush(stdout);
#endif

        if(maxError < threshold)
		{
#ifdef VERBOSE
        	cout << "\n";
#endif
			break;
		}
        ++loopnum;
    }

   	for(uint i=0;i<grid->numR;++i)
        for(uint j=0;j<grid->numTheta;++j)
            for(uint k=0;k<grid->numPhi;++k)
            {
            	const uint ind 		= grid->getIndex(i,j,k);
				grid->B[ind]	= grid->getBFromPsi(i,j,k);
            }

    solutionComputed = true;

    return static_cast<int>(loopnum);
}

void LaplaceSolver::dump() const{

    printf("Dumping LaplaceSolver:\n");
    printf("Solution computed: %u\n", solutionComputed);
    if(grid != nullptr)		// a default solver has none (LS6)
    	grid->dump();
    else
    	printf("no grid\n");
}
