#include "hip_interop.hpp"

#include <hip/hip_runtime.h>
#include <hip/hip_gl_interop.h>

#include <cstdio>
#include <cstdlib>

#include "kernels.hpp"
#include "particle.hpp"

namespace {

void check_hip(hipError_t status, const char* label)
{
    if (status != hipSuccess) {
        std::fprintf(stderr, "%s: %s\n", label, hipGetErrorString(status));
        std::exit(1);
    }
}

}

namespace hip_interop {

void select_opengl_device()
{
    unsigned int hip_gl_device_count = 0;
    int hip_gl_devices[8] = {};
    hipError_t hip_gl_status = hipGLGetDevices(
        &hip_gl_device_count,
        hip_gl_devices,
        8,
        hipGLDeviceListAll);
    if (hip_gl_status == hipSuccess && hip_gl_device_count > 0) {
        check_hip(hipSetDevice(hip_gl_devices[0]), "hipSetDevice for GL interop device failed");
        std::fprintf(stderr, "HIP/OpenGL interop device: %d\n", hip_gl_devices[0]);
    } else {
        std::fprintf(
            stderr,
            "hipGLGetDevices warning: %s; falling back to current HIP device\n",
            hipGetErrorString(hip_gl_status));
    }
}

void* register_gl_buffer(unsigned int buffer)
{
    hipGraphicsResource* resource = nullptr;
    check_hip(
        hipGraphicsGLRegisterBuffer(&resource, buffer, hipGraphicsRegisterFlagsWriteDiscard),
        "hipGraphicsGLRegisterBuffer failed");
    return resource;
}

void run_frame(void* resource, int particle_count, float time)
{
    auto* hip_resource = static_cast<hipGraphicsResource*>(resource);
    Particle* device_particles = nullptr;
    std::size_t mapped_bytes = 0;

    check_hip(hipGraphicsMapResources(1, &hip_resource, 0), "hipGraphicsMapResources failed");
    check_hip(
        hipGraphicsResourceGetMappedPointer(
            reinterpret_cast<void**>(&device_particles),
            &mapped_bytes,
            hip_resource),
        "hipGraphicsResourceGetMappedPointer failed");

    check_hip(
        launch_fill_particles(device_particles, particle_count, time),
        "fill_particles launch failed");
    check_hip(hipGraphicsUnmapResources(1, &hip_resource, 0), "hipGraphicsUnmapResources failed");
}

void unregister_resource(void* resource)
{
    auto* hip_resource = static_cast<hipGraphicsResource*>(resource);
    check_hip(hipGraphicsUnregisterResource(hip_resource), "hipGraphicsUnregisterResource failed");
}

}
