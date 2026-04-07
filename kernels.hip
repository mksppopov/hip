#include "kernels.hpp"

#include <cmath>

__global__ void fill_particles(Particle* particles, int count, float t)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= count) {
        return;
    }

    float u = static_cast<float>(i) / static_cast<float>(count);
    float angle = u * 60.0f + t * (0.6f + 0.8f * u);
    float radius = 0.15f + 0.75f * u;

    particles[i].x = radius * cosf(angle);
    particles[i].y = radius * sinf(angle * 1.7f);
    particles[i].r = 0.2f + 0.8f * u;
    particles[i].g = 0.7f + 0.3f * sinf(t + u * 9.0f);
    particles[i].b = 1.0f - 0.7f * u;
    particles[i].a = 1.0f;
}

hipError_t launch_fill_particles(Particle* particles, int count, float t)
{
    int block_size = 256;
    int grid_size = (count + block_size - 1) / block_size;
    hipLaunchKernelGGL(
        fill_particles,
        dim3(grid_size),
        dim3(block_size),
        0,
        0,
        particles,
        count,
        t);
    return hipGetLastError();
}
