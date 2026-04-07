#pragma once

namespace hip_interop {

void select_opengl_device();
void* register_gl_buffer(unsigned int buffer);
void run_frame(void* resource, int particle_count, float time);
void unregister_resource(void* resource);

}
