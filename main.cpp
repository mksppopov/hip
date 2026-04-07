import opengl;

#include "hip_interop.hpp"
#include "particle.hpp"

int main()
{
    constexpr int particle_count = 65536;

    opengl::Renderer renderer(
        1000,
        800,
        "HIP GPU buffer visualization",
        particle_count,
        sizeof(Particle),
        __builtin_offsetof(Particle, x),
        __builtin_offsetof(Particle, r));

    hip_interop::select_opengl_device();
    void* hip_vbo = hip_interop::register_gl_buffer(renderer.vertex_buffer());

    while (!renderer.should_close()) {
        renderer.poll_events();

        hip_interop::run_frame(hip_vbo, particle_count, renderer.time());
        renderer.draw();
    }

    hip_interop::unregister_resource(hip_vbo);
    return 0;
}
