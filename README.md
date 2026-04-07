# HIP Runtime Visualization Without CPU Readback

Strictly using no CPU at all is not possible for a desktop visualization: the CPU still creates the window, submits draw calls, and runs the event loop.

What you can avoid is the expensive part: copying calculation results from GPU to CPU just to draw them. This example uses HIP/OpenGL interop:

1. OpenGL owns a vertex buffer object (VBO).
2. HIP registers that VBO as a graphics resource.
3. Every frame, HIP maps the VBO and writes particle positions/colors directly on the GPU.
4. OpenGL draws the same buffer.

No `hipMemcpy(..., hipMemcpyDeviceToHost)` is used in the frame loop.

## Build

You need ROCm/HIP plus OpenGL, GLFW, and GLEW development packages.

```bash
cd hip
cmake -G Ninja -B build -DCMAKE_HIP_COMPILER="$PWD/rocm-clang++.sh"
cmake --build build
./build/hip_runtime_viz
```

CMake uses `rocm-clang++.sh` as the HIP compiler wrapper so ROCm's `lld` can find the snap-provided `libxml2.so.2` during compiler detection and builds.

If CMake already finds ROCm correctly on your system and your ROCm linker does not need the snap-provided `libxml2.so.2`, this is enough:

```bash
cmake -G Ninja -B build
```

On Ubuntu-like systems the graphics dependencies are usually:

```bash
sudo apt install libglfw3-dev libglew-dev mesa-common-dev
```

If you want Vulkan instead of OpenGL, use the same architecture but replace the VBO registration with Vulkan external memory/semaphore interop. That is more boilerplate, but it is the cleaner long-term path for a serious renderer.
