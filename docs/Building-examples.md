# Running the scene examples

Use CMake 3.20+, C11 and C++17 compilers, SDL3 development files, Vulkan
headers defining VK_API_VERSION_1_4, the Vulkan loader and glslc. CMake
fetches VulkanMemoryAllocator v3.5.0. The runtime needs a Vulkan 1.3 device
with dynamic rendering, synchronization2 and presentation support.

From a recursive checkout, run the following commands in a desktop session
(single-configuration generator).

```sh
git submodule update --init --recursive
cmake -S . -B build -DSURV_BUILD_EXAMPLES=ON -DTRIANGLETEST_EXAMPLE=ON -DECSUSAGE_EXAMPLE=ON
cmake --build build
./build/examples/emptywin/emptywin
./build/examples/triangletest/triangletest
./build/examples/ecsusage/ecsusage
```

Close each window before starting the next example. Expect a black window
with input logging, a rotating textured triangle, then sixteen red squares.
The ECS system builds a static vertex batch once. The current public draw
call presents one image, so the grid uses one draw per frame.

The examples need SURV_ENGINE_FRAMEWORK=ON (default). Applications with
their own main can still build the library with both SURV_ENGINE_FRAMEWORK
and SURV_BUILD_EXAMPLES disabled.

## Reusing a mapped buffer

Include surv/render/window.h. Call
`int survRWindowWaitForDraws(Window* window)` before writing to a single
mapped buffer shared by previous draws on that window, as in triangletest.
It blocks until the window's submitted drawing work finishes and returns
OK, or FAIL if the window is missing or the wait fails. Use a live window,
on the rendering thread, and stop on a draw or wait failure. This does not
synchronize other windows. Immutable vertex data needs no per-frame wait.
