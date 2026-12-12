#include "src/cuda_interface.h"

#include <cuda.h>
#include <cuda_runtime.h>

#include <stdexcept>
#include <string>

using namespace std;

void checkCUDAerror(const char *msg)
{
    cudaError_t err = cudaGetLastError();       // and clears it
    if(cudaSuccess != err)
        throw std::runtime_error(string("CUDA error: ") + msg + ": " + cudaGetErrorString(err));
}

void checkCUDAerror(const string &file, int line)
{
    cudaError_t err = cudaGetLastError();
    if(cudaSuccess != err)
        throw std::runtime_error(file + ":" + to_string(line) + ": CUDA error: " + cudaGetErrorString(err));
}

bool isInside_elliptic(uint index, double a2, double b2, double c2, const double * /*d_r*/,
                        const double * /*d_theta*/, const double * /*d_phi*/, const double *d_x, const double *d_y,
                        const double *d_z){

    return d_x[index] * d_x[index] / a2 + d_y[index] * d_y[index] / b2 + d_z[index] * d_z[index] / c2 <= 1.0;
}


