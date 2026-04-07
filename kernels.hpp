#pragma once

#include <hip/hip_runtime.h>

#include "particle.hpp"

hipError_t launch_fill_particles(Particle* particles, int count, float t);
