#ifndef CUDA_INTERFACE_H
#define CUDA_INTERFACE_H

/*!	\file
 * 	\brief what the CUDA code shares: the launch sizes, the check for a CUDA error, and a host/device ellipsoid test
 *
 * 	cuda_grids.cu and cuda_laplaceSolver.cu (the grids and the Laplace solver on the device) check every CUDA call
 * 	through checkCUDAerror(); cuda_laplaceSolver.cu launches with maxThreadsPerBlock and maxBlocks. The unit's plan
 * 	and report are under refactor/units/src/cuda_interface/.
 */

#include "engine/hcHostDevice.h"

#include <cuda.h>
#include <cuda_runtime.h>
#include <string>

/*	The launch sizes, by compute capability: CUDACC, 20/21 or 30/35, picks a branch, and nothing defines it (the
 *	Makefile's lines are commented out), so the last branch applies. Written for capability 1.2 and later. */
#ifdef CUDACC
	#if CUDACC==35 || CUDACC==30
		inline constexpr unsigned maxThreadsPerBlock	= 1024;
		inline constexpr unsigned maxBlocksPerSM		= 16;
		inline constexpr unsigned blocksWithMaxThreads	= 2;
	#elif CUDACC==21 || CUDACC==20
		inline constexpr unsigned maxThreadsPerBlock	= 1024;
		inline constexpr unsigned maxBlocksPerSM		= 8;
		inline constexpr unsigned blocksWithMaxThreads	= 1;
	#else
		inline constexpr unsigned maxThreadsPerBlock	= 512;
		inline constexpr unsigned maxBlocksPerSM		= 8;
		inline constexpr unsigned blocksWithMaxThreads	= 2;
	#endif
#else
	inline constexpr unsigned maxThreadsPerBlock		= 256;	/*!< \brief threads in a block, at most			*/
	inline constexpr unsigned maxBlocksPerSM			= 1;	/*!< \brief blocks on a multiprocessor: unused		*/
	inline constexpr unsigned blocksWithMaxThreads		= 1;	/*!< \brief blocks of the most threads: unused		*/
#endif

inline constexpr unsigned maxBlocks = 10000;					/*!< \brief blocks in one launch, at most			*/

/*!	\brief takes CUDA's last error, if there is one, and throws it
 * 	\param	msg	where: the throw's message names it
 *
 * 	\throws	std::runtime_error "CUDA error: <msg>: <CUDA's text>"; the error is cleared, as cudaGetLastError() does
 */
void checkCUDAerror(const char *msg);

/*!	\brief takes CUDA's last error, if there is one, and throws it
 * 	\param	file	the source file: \c __FILE__
 * 	\param	line	the line: \c __LINE__
 *
 * 	\throws	std::runtime_error "<file>:<line>: CUDA error: <CUDA's text>"; the error is cleared
 */
void checkCUDAerror(const std::string &file, int line);

/*!	\brief whether a point is inside the ellipsoid of semi-axes a, b, c about the origin, or on it; host and device.
 * 		   Used by nothing
 * 	\param	index	the point, in the arrays
 * 	\param	a2		a squared
 * 	\param	b2		b squared
 * 	\param	c2		c squared
 * 	\param	d_r		unused
 * 	\param	d_theta	unused
 * 	\param	d_phi	unused
 * 	\param	d_x		the points' x
 * 	\param	d_y		the points' y
 * 	\param	d_z		the points' z
 * 	\return	whether x²/a² + y²/b² + z²/c² is at most 1
 */
HC_HOST_DEVICE bool isInside_elliptic(uint index, double a2, double b2, double c2, const double *d_r,
                                      const double *d_theta, const double *d_phi, const double *d_x,
                                      const double *d_y, const double *d_z);

#endif // CUDA_INTERFACE_H
