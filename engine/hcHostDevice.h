#ifndef HCHOSTDEVICE_H
#define HCHOSTDEVICE_H

/*!	\file
 * 	\brief the CUDA execution-space annotations, spelled once
 *
 * 	The math types and the grids are compiled by nvcc as well as by the host compiler: nvcc builds
 * 	the \c .cu files and, with \c -x \c cu \c -rdc=true, some of the \c .cpp files, so that kernels
 * 	can call their members. A declaration that must be callable from device code is marked
 * 	\c __host__ \c __device__ — keywords the host compiler does not know. These macros carry them
 * 	under nvcc and vanish otherwise:
 *
 * 	\code
 * 	HC_HOST_DEVICE T length() const;
 * 	[[nodiscard]] HC_HOST_DEVICE HC_FORCEINLINE float getStepSize() const;
 * 	\endcode
 *
 * 	They replace a three-line \c \#ifdef \c __NVCC__ block that preceded 253 declarations in nine
 * 	headers. The test is \c __NVCC__, as it was in every one of those blocks.
 */

#ifdef __NVCC__
#define HC_HOST_DEVICE	__host__ __device__	/*!< \brief callable from host and device code under nvcc; nothing otherwise	*/
#define HC_FORCEINLINE	__forceinline__		/*!< \brief nvcc's forced inlining; nothing for the host compiler				*/
#else
#define HC_HOST_DEVICE
#define HC_FORCEINLINE
#endif

#endif
