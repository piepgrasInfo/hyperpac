/*!	\file
 * 	\brief the grids on the device: SphericalGrid's device copy - push, pull, free - and an unused kernel
 *
 * 	Declared in src/grids.h. The copy is the grid's object, its views bound to the device's blocks, then the three
 * 	blocks in the host's layout; an EllipticalGrid's is its spherical part, all the kernels of
 * 	src/cuda_laplaceSolver.cu read.
 */

#include "src/grids.h"
#include "src/cuda_interface.h"
#include "engine/hcTools.h"

#include <cuda.h>
#include <cuda_runtime.h>

#include <string>


/*!	\brief prints a device copy's lowerR; launched by nothing, kept as decided
 * 	\param	d_grid	the device copy
 */
__global__ void
__launch_bounds__(512, 1)
kernel_print(SphericalGrid *d_grid)
{
	printf("lowerR: %E\n", d_grid->lowerR);
}

namespace {

/*!	\brief where a device copy's three blocks are: after the grid's object, as the kernels see it, laid out as the
 * 		   host's storage. Addresses on the device, owned by the grid's copy; tested in test_grids'
 * 		   TheDeviceCopyIsTheObjectThenItsBlocks
 */
struct DeviceBlocks
{
	Vec3D *vectors;			/*!< \brief pos, then B											*/
	hcFloat *scalars;		/*!< \brief psi, relError, temp, then the stencil					*/
	Matrix3x3 *matrices;	/*!< \brief g, h, p, p_r, p_t, p_p									*/
};

DeviceBlocks deviceBlocks(SphericalGrid *d_grid, size_t numVectors, size_t numScalars)
{
	auto *vectors	= reinterpret_cast<Vec3D *>(reinterpret_cast<char *>(d_grid) + sizeof(SphericalGrid));
	auto *scalars	= reinterpret_cast<hcFloat *>(vectors + numVectors);
	auto *matrices	= reinterpret_cast<Matrix3x3 *>(scalars + numScalars);
	return {vectors, scalars, matrices};
}

}	// namespace

void SphericalGrid::clear_GPU()
{
    if(d_memStruct != nullptr)
    {
    	const cudaError_t err = cudaFree(d_memStruct);			// its own status: a pending error is not the grid's
    	if(err != cudaSuccess)
    		PRINTERR(std::string("the grid's device copy was not freed: ") + cudaGetErrorString(err));
    }

    d_memStruct	= nullptr;
    onDevice	= false;
}

/*! the device copy of an elliptical grid is its spherical part, all a kernel reads
 */
bool SphericalGrid::pushToGPU()
{
	if(numGridPoints == 0)
	{
		PRINTERR("an empty grid is not pushed");
		return false;
	}

	clear_GPU();

	const size_t vectorBytes	= vectorStorage.size() * sizeof(Vec3D);
	const size_t scalarBytes	= scalarStorage.size() * sizeof(hcFloat);
	const size_t matrixBytes	= matrixStorage.size() * sizeof(Matrix3x3);

	void *d_alloc = nullptr;
	if(cudaMalloc(&d_alloc, sizeof(SphericalGrid) + vectorBytes + scalarBytes + matrixBytes) != cudaSuccess)
		checkCUDAerror("SphericalGrid::pushToGPU");
	d_memStruct = static_cast<SphericalGrid *>(d_alloc);

	const DeviceBlocks d_blocks = deviceBlocks(d_memStruct, vectorStorage.size(), scalarStorage.size());
	bindViews(d_blocks.vectors, d_blocks.scalars, d_blocks.matrices);			// the object as the kernels see it
	cudaMemcpy(d_memStruct, this, sizeof(SphericalGrid), cudaMemcpyHostToDevice);
	bindViews(vectorStorage.data(), scalarStorage.data(), matrixStorage.data());

	cudaMemcpy(d_blocks.vectors,	vectorStorage.data(),	vectorBytes, cudaMemcpyHostToDevice);
	cudaMemcpy(d_blocks.scalars,	scalarStorage.data(),	scalarBytes, cudaMemcpyHostToDevice);
	cudaMemcpy(d_blocks.matrices,	matrixStorage.data(),	matrixBytes, cudaMemcpyHostToDevice);

	onDevice = true;
	checkCUDAerror("SphericalGrid::pushToGPU");

	return true;
}

/*! the host grid stays as it is - its dimensions, its metric, an elliptical grid's parameter and orientation -
 *  and takes back what a kernel changes: pos and B, psi, relError and temp
 */
bool SphericalGrid::pullFromGPU()
{
	if(!onDevice)
		return false;

	const DeviceBlocks d_blocks = deviceBlocks(d_memStruct, vectorStorage.size(), scalarStorage.size());
	cudaMemcpy(vectorStorage.data(), d_blocks.vectors, vectorStorage.size() * sizeof(Vec3D), cudaMemcpyDeviceToHost);
	cudaMemcpy(scalarStorage.data(), d_blocks.scalars, 3 * numGridPoints * sizeof(hcFloat), cudaMemcpyDeviceToHost);
	checkCUDAerror("SphericalGrid::pullFromGPU");

	return true;
}

void SphericalGrid::extract_relError()
{
	if(!onDevice)
	{
		PRINTERR("the grid is not on the device");
		return;
	}

	const DeviceBlocks d_blocks = deviceBlocks(d_memStruct, vectorStorage.size(), scalarStorage.size());
	cudaMemcpy(relError, d_blocks.scalars + numGridPoints, numGridPoints * sizeof(hcFloat), cudaMemcpyDeviceToHost);
	checkCUDAerror("SphericalGrid::extract_relError");
}
