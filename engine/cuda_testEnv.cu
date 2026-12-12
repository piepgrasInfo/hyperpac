#include "engine/testEnv.h"
#include "src/cuda_interface.h"
#include "engine/math/hcVec.h"

#include "engine/hcTools.h"

#include <cstdio>
#include <string>

namespace {

// the example kernel: the first thread fills the view's arrays and says so
__global__ void
__launch_bounds__(1024, 1)
fillKernel(ComplexCudaView *view, uint numElements){

	const uint idx = blockIdx.x * blockDim.x + threadIdx.x;

	if(idx == 0)
	{
		view->numElements = numElements;
		for(uint i=0; i<numElements; ++i)
		{
			view->array[i] 	= Vec3D(2.0 * static_cast<hcFloat>(i), 0.0, 0.0);
			view->fArray[i]	= 2.3f * static_cast<float>(i);
		}

		printf("From inside kernel 1:------------------------\nnumElements: %u, array[2]: %E\n\n", view->numElements,
			   numElements > 2 ? view->array[2][0] : 0.0);
	}
}

// the size of an object's device allocation: the view, then the room for its arrays
constexpr size_t deviceBytes = sizeof(ComplexCudaView)
							   + ComplexCudaClass::numMaxElements * (sizeof(Vec3D) + sizeof(float));

// whether CUDA has failed since the last call, reported
bool cudaFailed(const char *where){

	const cudaError_t error = cudaGetLastError();
	if(error == cudaSuccess)
		return false;
	PRINTERR(std::string(where) + ": " + cudaGetErrorString(error));
	return true;
}

}	// namespace

void ComplexCudaClass::clear_GPU(){

	if(d_memStruct != nullptr)
		cudaFree(d_memStruct);
	d_memStruct	= nullptr;
	onDevice	= false;
}

bool ComplexCudaClass::allocateGPUmem(){

	clear_GPU();

	void *memory = nullptr;
	if(cudaMalloc(&memory, deviceBytes) != cudaSuccess)
		return !cudaFailed("ComplexCudaClass::allocateGPUmem");
	d_memStruct = static_cast<ComplexCudaView *>(memory);

	// the view points into the allocation, behind itself
	char *const bytes 	= static_cast<char *>(memory);
	ComplexCudaView view;
	view.array			= reinterpret_cast<Vec3D *>(bytes + sizeof(ComplexCudaView));
	view.fArray			= reinterpret_cast<float *>(bytes + sizeof(ComplexCudaView) + numMaxElements * sizeof(Vec3D));
	cudaMemcpy(d_memStruct, &view, sizeof(ComplexCudaView), cudaMemcpyHostToDevice);

	return !cudaFailed("ComplexCudaClass::allocateGPUmem");
}

bool ComplexCudaClass::pushToGPU(){

	if(numElements() > numMaxElements)
	{
		PRINTERR(std::to_string(numElements()) + " elements, room for " + std::to_string(numMaxElements));
		return false;
	}
	if(!allocateGPUmem())
		return false;

	ComplexCudaView view;
	cudaMemcpy(&view, d_memStruct, sizeof(ComplexCudaView), cudaMemcpyDeviceToHost);
	view.numElements = numElements();
	cudaMemcpy(d_memStruct, &view, sizeof(ComplexCudaView), cudaMemcpyHostToDevice);
	cudaMemcpy(view.array, array.data(), numElements() * sizeof(Vec3D), cudaMemcpyHostToDevice);
	cudaMemcpy(view.fArray, fArray.data(), numElements() * sizeof(float), cudaMemcpyHostToDevice);

	onDevice = true;
	return !cudaFailed("ComplexCudaClass::pushToGPU");
}

bool ComplexCudaClass::pullFromGPU(){

	if(!onDevice)
		return false;

	ComplexCudaView view;
	cudaMemcpy(&view, d_memStruct, sizeof(ComplexCudaView), cudaMemcpyDeviceToHost);
	if(cudaFailed("ComplexCudaClass::pullFromGPU") || view.numElements > numMaxElements)
		return false;

	array.resize(view.numElements);
	fArray.resize(view.numElements);
	cudaMemcpy(array.data(), view.array, view.numElements * sizeof(Vec3D), cudaMemcpyDeviceToHost);
	cudaMemcpy(fArray.data(), view.fArray, view.numElements * sizeof(float), cudaMemcpyDeviceToHost);

	return !cudaFailed("ComplexCudaClass::pullFromGPU");
}

bool ComplexCudaClass::fillArray_GPU(uint count){

	if(count > numMaxElements)
	{
		PRINTERR(std::to_string(count) + " elements, room for " + std::to_string(numMaxElements));
		return false;
	}
	if(!allocateGPUmem())
		return false;
	onDevice = true;

	fillKernel<<<1, 1024, 0>>>(d_memStruct, count);
	cudaDeviceSynchronize();
	if(cudaFailed("ComplexCudaClass::fillArray_GPU"))
		return false;
	PRINTMSG(2, "the fill kernel concluded");

	return pullFromGPU();
}
