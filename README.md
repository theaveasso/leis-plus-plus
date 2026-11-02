# LEIS++

*Last Engine I Swear.* A small rendering layer in C++20 on Vulkan 1.4 that uses as little of the graphics API as it can.

![A glTF PBR test scene in the model viewer example](docs/images/model_viewer.png)

*The `model_viewer` example. Model credit is under [Credits](#credits).*

LEIS++ is an early personal project, so the API still changes. It runs on Windows only.

## The idea

Modern Vulkan lets you skip most of the objects that older tutorials are built around, so LEIS++ leaves them out.

| Usually | Here |
|---|---|
| Vertex buffers and input layouts | Shaders read vertices through GPU pointers |
| Descriptor sets and layouts | One texture heap and one sampler heap, indexed from shaders (`VK_EXT_descriptor_heap`) |
| `VkPipeline` objects | Shader objects, with state set at bind time (`VK_EXT_shader_object`) |
| Render passes | Dynamic rendering |
| Many buffers and allocations | `CreateGpuHeap`, then bump allocation with `Allocate<T>` |
| Per-resource barriers | `Barrier()`, one global memory barrier |

The public API is a single header, [`leis/include/leis/leis.h`](leis/include/leis/leis.h), and the Vulkan side is one file of about 1,800 lines.

Data reaches a shader through a small root struct, up to 128 bytes, pushed with each draw. The struct lives in a header that both C++ and Slang compile:

```cpp
// cube_shared.h
struct cube_root {
    float4x4 MVP;
    vertex* VerticesPtr;
    u32* IndicesPtr;
    u32 TextureIndex;
    u32 SamplerIndex;
};
```

C++ allocates from the heap and passes the GPU addresses along:

```cpp
leis::gpu_heap Heap = leis::CreateGpuHeap(Device, 64 * 1024 * 1024);
u64 Offset = 0;
leis::gpu_cpu_range<vertex> Vertices = leis::Allocate<vertex>(&Heap, &Offset, std::size(CUBE_VERTICES));
memcpy(Vertices.Cpu, CUBE_VERTICES, sizeof(CUBE_VERTICES));

cube_root Root = {.VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};
leis::Draw(Cmd, Root, std::size(CUBE_INDICES));
```

The shader follows those pointers:

```slang
u32 Index = Root.IndicesPtr[VertexId];
vertex Vertex = Root.VerticesPtr[Index];
```

## Examples

| Example | What it shows |
|---|---|
| `triangle` | The smallest program: positions and colours hard-coded in the shader |
| `cube` | Vertex pulling through GPU pointers, a bindless texture, a depth buffer |
| `compute` | GPU particles: spawn, alive-list compaction, and update passes, with indirect dispatch and indirect draw |
| `deferred` | A G-buffer pass (albedo, normals, depth), then a fullscreen lighting pass |
| `model_viewer` | glTF loading, generated mipmaps, and direct metallic-roughness lighting with GGX and one directional light |

<p>
  <img src="docs/images/compute.png" alt="The compute example: thousands of GPU particles spreading from the centre" width="49%">
  <img src="docs/images/deferred.png" alt="The deferred example: two lit, textured cubes" width="49%">
</p>

In `model_viewer`, drag with the left mouse button to orbit, drag with the middle button to pan, and scroll to zoom.

## Build

You need:

- Windows, x64
- Visual Studio with the C++ desktop tools
- CMake 3.28 or newer, and Ninja
- The [Vulkan SDK](https://vulkan.lunarg.com/), with `slangc` and `spirv-val` on your `PATH`
- A GPU and driver with Vulkan 1.4 and these extensions: `VK_EXT_descriptor_heap`, `VK_EXT_shader_object`, `VK_EXT_extended_dynamic_state3`, `VK_EXT_vertex_input_dynamic_state`, `VK_KHR_swapchain_maintenance1`

`VK_EXT_descriptor_heap` is a recent extension, so update your driver first if device creation fails. LEIS++ has only been tested on an NVIDIA GeForce RTX 4070 SUPER with Vulkan SDK 1.4.357.0.

```powershell
git clone --recursive https://github.com/theaveasso/leis-plus-plus.git
cd leis-plus-plus
.\build.ps1
```

The first build takes a while, because vcpkg, included as a submodule, builds the dependencies. For an optimised build, run `.\build.ps1 release`.

Run an example from its output folder, because shaders load from the working directory:

```powershell
cd build\debug\bin
.\compute.exe

cd ..\model_viewer
.\model_viewer.exe
```

The other examples are also in `build\debug\bin`. Debug builds turn on the Vulkan validation layers and print any messages to the console.

## Layout

| Path | Contents |
|---|---|
| `leis/` | The Vulkan layer |
| `platform/` | Window, input and file loading, using GLFW |
| `base/` | Shared types |
| `examples/` | The programs above |
| `cmake/` | Compiler options, dependencies, and Slang-to-SPIR-V shader compilation |

## Credits

- **Test model:** [Gltf Test PBR Material](https://sketchfab.com/3d-models/gltf-test-pbr-material-2fe88c82edf24a9f8b608c11a0eb6920) by [hibi0422](https://sketchfab.com/hibi0422), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Libraries:** [vk-bootstrap](https://github.com/charles-lunarg/vk-bootstrap), [GLFW](https://www.glfw.org/), [glm](https://github.com/g-truc/glm), [cgltf](https://github.com/jkuhlmann/cgltf), [stb](https://github.com/nothings/stb).
- **Shaders:** [Slang](https://shader-slang.org/).
