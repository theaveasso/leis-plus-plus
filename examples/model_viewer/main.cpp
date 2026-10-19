#include <cgltf.h>
#include <cstdio>
#include <cstdlib>
#include <stb_image.h>

#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>
#include <vector>

#include "camera.h"
#include "input.h"
#include "model_viewer_shared.h"

constexpr u64 HEAP_SIZE = 64 << 20;
constexpr u32 FRAMES_IN_FLIGHT = 2;
constexpr u32 RESOURCE_HEAP_CAPACITY = 14;

struct app
{
    leis::window *Window = nullptr;
    leis::device *Device = nullptr;
    leis::gpu_heap Heap = {};
    leis::command_pool *Pools[FRAMES_IN_FLIGHT] = {};
    leis::timeline_point Completion = {};
    leis::pso *GraphicsPipeline = nullptr;
    leis::resource_descriptor_heap *ResourceHeap = nullptr;
    leis::texture *Depth = nullptr;
    leis::input Input = {};
    mouse_state MouseState = {};
};

struct app_desc
{
    leis::window_desc WindowDesc;
    leis::device_desc DeviceDesc;
};

struct submesh
{
    u32 FirstIndex;
    u32 IndexCount;
    u32 VertexOffset;
    u32 MaterialId;
    glm::mat4 World;
};

struct image
{
    u32 Width, Height;
    std::vector<u8> Pixels;
};

struct model
{
    std::vector<vertex> Vertices;
    std::vector<u32> Indices;
    std::vector<submesh> Submeshes;
    std::vector<image> Images;
    std::vector<material> Materials;
};

struct gpu_model
{
    vertex *Vertices;
    u32 *Indices;
    u32 *Materials;
    std::vector<leis::texture *> Textures;
};

static bool CreateApp(const app_desc *Desc, app *App);

static void DestroyApp(app *App);

static bool LoadModel(const char *Path, model *Model);
static bool UploadModel(app *App, const model &Model, gpu_model *GpuModel);
static void UnpackAttribute(const cgltf_accessor *Accessor, u32 Component, size_t FieldOffset, vertex *Out);
static void AppendPrimitive(model *Model, const cgltf_data *Data, const cgltf_primitive *Primitive, const float4x4 &World);
static void AppendNode(model *Model, const cgltf_data *Data, const cgltf_node *Node, const float4x4 &ParenWorld);
static void BuildModel(const cgltf_data *Data, model *Model);

int main()
{
    app App = {};
    app_desc AppDesc = {
        .WindowDesc = {.Width = 1280, .Height = 720, .Title = "Model View"},
        .DeviceDesc = {.ApplicationName = "Model View"},
    };
    if(const bool AppOk = CreateApp(&AppDesc, &App); !AppOk)
    {
        DestroyApp(&App);
        return EXIT_FAILURE;
    }

    model Model;
    gpu_model GpuModel;
    if(!LoadModel(ASSET_DIR "gltf_pbr_material.glb", &Model)) fprintf(stderr, "LoadModel failed: gltf_pbr_material.glb\n");
    // for(size_t I = 0; I < Model.Materials.size(); ++I)
    //     printf("mat %zu  tex %u  factor %.2f %.2f %.2f\n", I, Model.Materials[I].BaseColorTexture, Model.Materials[I].BaseColorFactor.r,
    //         Model.Materials[I].BaseColorFactor.g, Model.Materials[I].BaseColorFactor.b);

    u64 Offset = 0;
    leis::gpu_cpu_range<vertex> Vertices = leis::Allocate<vertex>(&App.Heap, &Offset, (u32)Model.Vertices.size());
    memcpy(Vertices.Cpu, Model.Vertices.data(), Model.Vertices.size() * sizeof(vertex));
    leis::gpu_cpu_range<u32> Indices = leis::Allocate<u32>(&App.Heap, &Offset, (u32)Model.Indices.size());
    memcpy(Indices.Cpu, Model.Indices.data(), Model.Indices.size() * sizeof(u32));
    leis::gpu_cpu_range<frame_data> FrameData = leis::Allocate<frame_data>(&App.Heap, &Offset, FRAMES_IN_FLIGHT);

    orbit_camera Camera = {};

    f32 LightAngle = 0.0f;
    int RTWidth = 0, RTHeight = 0;
    while(!leis::WindowShouldClose(App.Window))
    {
        leis::PumpEvents(App.Window, &App.Input);
        const u64 CompletionValue = App.Completion.Value;
        if(CompletionValue >= FRAMES_IN_FLIGHT) leis::WaitTimeline({.Semaphore = App.Completion.Semaphore, .Value = CompletionValue - FRAMES_IN_FLIGHT + 1});

        u32 Slot = CompletionValue % FRAMES_IN_FLIGHT;
        leis::command_pool *Pool = App.Pools[Slot];
        leis::ResetCommandPool(Pool);

        leis::command_buffer *Command = leis::BeginCommands(Pool);
        if(!leis::Acquire(Command)) continue;

        int Width = 0, Height = 0;
        leis::GetSwapchainExtent(App.Device, &Width, &Height);
        f32 Aspect = (f32)Width / (f32)Height;

        if(!App.Depth || RTWidth != Width || RTHeight != Height)
        {
            leis::WaitIdle(App.Device);
            leis::DestroyTexture(App.Depth);
            leis::texture_desc DepthDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_D32_FLOAT,
                .Usage = leis::texture_usage::TEXTURE_USAGE_DEPTH_TARGET,
            };
            App.Depth = leis::CreateTexture(Command, &DepthDesc);

            RTWidth = Width;
            RTHeight = Height;
        }
        leis::BindResourceDescriptorHeap(Command, App.ResourceHeap);

        f32 CX, CY;
        leis::PollCursorPosition(App.Window, &CX, &CY);
        const float2 MouseDelta = UpdateMouse(App.MouseState, float2(CX, CY));
        UpdateCamera(Camera, MouseDelta, App.Input);

        float4x4 View = GetOrbitCameraView(Camera);
        float4x4 Proj = glm::perspective(glm::radians(60.0f), Aspect, 0.1f, 100.0f);

        LightAngle += 0.01f;
        FrameData.Cpu[Slot].ViewProj = Proj * View;
        FrameData.Cpu[Slot].LightDir = float4(glm::normalize(float3(cosf(LightAngle), 0.75f, sinf(LightAngle))), 1.0f);

        leis::rendering_desc RenderingDesc = {.Colors = {{.Clear = {0.0f, 0.0f, 0.0f, 1.0f}}}, .Depth = {.Target = App.Depth}};
        leis::BeginRendering(Command, &RenderingDesc);
        leis::BindPSO(Command, App.GraphicsPipeline);
        for(const submesh &Sub : Model.Submeshes)
        {
            draw_args SubArgs = {
                .World = Sub.World,
                .Vertices = Vertices.Gpu + Sub.VertexOffset,
                .Indices = Indices.Gpu + Sub.FirstIndex,
                .FrameData = FrameData.Gpu,
            };
            leis::Draw(Command, SubArgs, Sub.IndexCount);
        }
        leis::EndRendering(Command);
        leis::EndCommands(Command);

        App.Completion.Value++;
        leis::submit_desc SubmitDesc = {.Commands = Command, .Completion = {.Semaphore = App.Completion.Semaphore, .Value = App.Completion.Value}};
        leis::SubmitAndPresent(&SubmitDesc);
    }

    DestroyApp(&App);
    return EXIT_SUCCESS;
}

static bool CreateApp(const app_desc *Desc, app *App)
{
    if(App->Window = leis::OpenWindow(&Desc->WindowDesc); !App->Window) return false;

    leis::device_desc DeviceDesc = Desc->DeviceDesc;
    DeviceDesc.Window = leis::GetNativeWindow(App->Window);
    if(App->Device = leis::InitDevice(&DeviceDesc); !App->Device) return false;

    if(App->Heap = leis::CreateGpuHeap(App->Device, HEAP_SIZE); !App->Heap.Owner) return false;

    for(u32 I = 0; I < FRAMES_IN_FLIGHT; ++I)
    {
        if(App->Pools[I] = leis::CreateCommandPool(App->Device); !App->Pools[I]) return false;
    }

    if(App->ResourceHeap = leis::CreateResourceDescriptorHeap(App->Device, RESOURCE_HEAP_CAPACITY); !App->ResourceHeap) return false;

    if(App->Completion.Semaphore = leis::CreateTimelineSemaphore(App->Device); !App->Completion.Semaphore) return false;

    leis::graphics_pso_desc GraphicsDesc = {
        .VertexSpv = leis::ReadSpv("viewer.vert.spv"),
        .FragmentSpv = leis::ReadSpv("viewer.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(App->Device)},
        .ColorCount = 1,
        .EnableDepthTest = true,
        .DepthFormat = leis::format::FORMAT_D32_FLOAT,
    };
    if(App->GraphicsPipeline = leis::CreateGraphicsPSO(App->Device, &GraphicsDesc); !App->GraphicsPipeline) return false;

    return true;
}

static void DestroyApp(app *App)
{
    if(!App) return;
    if(App->Device) leis::WaitIdle(App->Device);
    if(App->Depth) leis::DestroyTexture(App->Depth);
    if(App->GraphicsPipeline) leis::DestroyPSO(App->GraphicsPipeline);
    if(App->Completion.Semaphore) leis::DestroyTimelineSemaphore(App->Completion.Semaphore);
    if(App->ResourceHeap) leis::DestroyResourceDescriptorHeap(App->ResourceHeap);
    for(u32 I = 0; I < FRAMES_IN_FLIGHT; ++I)
    {
        if(App->Pools[I]) leis::DestroyCommandPool(App->Pools[I]);
    }
    if(App->Heap.Owner) leis::DestroyGpuHeap(&App->Heap);
    if(App->Device) leis::DestroyDevice(App->Device);
    if(App->Window) leis::CloseWindow(App->Window);
}

bool LoadModel(const char *Path, model *Model)
{
    cgltf_options Options = {};
    cgltf_data *Data = nullptr;
    cgltf_result Result;
    if(Result = cgltf_parse_file(&Options, Path, &Data); Result != cgltf_result_success) return false;
    if(Result = cgltf_load_buffers(&Options, Data, Path); Result != cgltf_result_success)
    {
        cgltf_free(Data);
        return false;
    }
    if(Result = cgltf_validate(Data); Result != cgltf_result_success)
    {
        cgltf_free(Data);
        return false;
    }

    for(size_t I = 0; I < Data->images_count; ++I)
    {
        cgltf_image Image = Data->images[I];
        cgltf_buffer_view *BV = Data->images[I].buffer_view;
        int Width = 0, Height = 0, Channels = 0;
        u8 *Pixels = stbi_load_from_memory(cgltf_buffer_view_data(BV), (int)Image.buffer_view->size, &Width, &Height, &Channels, 4);
        if(!Pixels)
        {
            fprintf(stderr, "LoadModel stbi_load_from_memory failed: %zu: %s\n", I, stbi_failure_reason());
            Model->Images.push_back({.Width = 1, .Height = 1, .Pixels = {255, 0, 255, 255}});
        }
        Model->Images.push_back({.Width = (u32)Width, .Height = (u32)Height, .Pixels = std::vector<u8>(Pixels, Pixels + (size_t)Width * Height * 4)});

        stbi_image_free(Pixels);
    }

    Model->Materials.push_back({.BaseColorFactor = float4(1.0f), .BaseColorTexture = 0});
    for(size_t I = 0; I < Data->materials_count; ++I)
    {
        const cgltf_pbr_metallic_roughness &Pbr = Data->materials[I].pbr_metallic_roughness;
        const f32 *Floats = Pbr.base_color_factor;
        material Mat = {.BaseColorFactor = float4(Floats[0], Floats[1], Floats[2], Floats[3]), .BaseColorTexture = 0};

        const cgltf_texture *Tex = Pbr.base_color_texture.texture;
        if(Tex && Tex->image) Mat.BaseColorTexture = 1 + (u32)cgltf_image_index(Data, Tex->image);
        Model->Materials.push_back(Mat);
    }
    BuildModel(Data, Model);

    cgltf_free(Data);
    return true;
}

static bool UploadModel(app *App, const model &Model, gpu_model *GpuModel)
{
    u64 AllocSize = 0;
    for(const image &Image : Model.Images) AllocSize += Image.Width * Image.Height * 4;
    leis::gpu_heap Staging = leis::CreateGpuHeap(App->Device, AllocSize);
    if(!Staging.Owner) return false;
    // memcpy(Staging.Range.Cpu, Mips.data(), Size);
    //
    // leis::ResetCommandPool(Renderer->UploadPool);
    // leis::command_buffer *Command = leis::BeginCommands(Renderer->UploadPool);
    // leis::texture_desc TextureDesc = {
    //     .Width = Width,
    //     .Height = Height,
    //     .Format = leis::format::FORMAT_RGBA8_UNORM,
    //     .Usage = leis::texture_usage::TEXTURE_USAGE_SAMPLED | leis::texture_usage::TEXTURE_USAGE_TRANSFER_DST,
    //     .MipLevels = MipLevels,
    // };
    // leis::texture *Texture = leis::CreateTexture(Command, &TextureDesc);
    // if(Texture)
    // {
    //     Offset = 0;
    //     for(u32 Level = 0; Level < MipLevels; ++Level)
    //     {
    //         leis::CopyMemoryToTexture(Command, &Staging, Staging.Range.Gpu + Offset, Texture, Level);
    //         Offset += GetMipByteCount(Width, Height, Level);
    //     }
    //     leis::Barrier(Command);
    // }
    // leis::EndCommands(Command);
    //
    // Renderer->UploadCompletion.Value++;
    // leis::submit_desc SubmitDesc = {.Commands = Command, .Completion = Renderer->UploadCompletion};
    // leis::Submit(&SubmitDesc);
    // leis::WaitTimeline(Renderer->UploadCompletion);
    // leis::DestroyGpuHeap(&Staging);
    //
    // if(!Texture) return {};
    // u32 Index = (u32)Renderer->Textures.size();
    // Renderer->Textures.push_back(Texture);
    // Renderer->TextureSizes.push_back(float2(Width, Height));
    // leis::WriteResourceDescriptor(Renderer->ResourceHeap, Index, Texture);
    return true;
}

static void UnpackAttribute(const cgltf_accessor *Accessor, u32 Components, size_t FieldOffset, vertex *Out)
{
    std::vector<f32> Floats(Accessor->count * Components);
    cgltf_accessor_unpack_floats(Accessor, Floats.data(), Floats.size());
    for(cgltf_size V = 0; V < Accessor->count; ++V) memcpy((u8 *)&Out[V] + FieldOffset, &Floats[V * Components], Components * sizeof(f32));
}

static void AppendPrimitive(model *Model, const cgltf_data *Data, const cgltf_primitive *Primitive, const float4x4 &World)
{
    const cgltf_accessor *PositionAccessor = cgltf_find_accessor(Primitive, cgltf_attribute_type_position, 0);
    if(!PositionAccessor) return;

    u32 VertexOffset = u32(Model->Vertices.size());
    Model->Vertices.resize(VertexOffset + PositionAccessor->count);
    vertex *Out = Model->Vertices.data() + VertexOffset;

    UnpackAttribute(PositionAccessor, 3, offsetof(vertex, Position), Out);
    if(const cgltf_accessor *A = cgltf_find_accessor(Primitive, cgltf_attribute_type_normal, 0)) UnpackAttribute(A, 3, offsetof(vertex, Normal), Out);
    if(const cgltf_accessor *A = cgltf_find_accessor(Primitive, cgltf_attribute_type_texcoord, 0)) UnpackAttribute(A, 2, offsetof(vertex, TexCoord), Out);

    u32 FirstIndex = u32(Model->Indices.size());
    if(Primitive->indices)
    {
        for(cgltf_size I = 0; I < Primitive->indices->count; ++I) Model->Indices.push_back(u32(cgltf_accessor_read_index(Primitive->indices, I)));
    }
    else
    {
        for(cgltf_size I = 0; I < PositionAccessor->count; ++I) Model->Indices.push_back((u32)I);
    }

    Model->Submeshes.push_back({
        .FirstIndex = FirstIndex,
        .IndexCount = u32(Model->Indices.size()) - FirstIndex,
        .VertexOffset = VertexOffset,
        .MaterialId = Primitive->material ? 1 + (u32)cgltf_material_index(Data, Primitive->material) : 0,
        .World = World,
    });
}

static void AppendNode(model *Model, const cgltf_data *Data, const cgltf_node *Node, const float4x4 &ParenWorld)
{
    float4x4 Local;
    cgltf_node_transform_local(Node, &Local[0][0]);
    float4x4 World = ParenWorld * Local;
    if(Node->mesh)
    {
        for(cgltf_size P = 0; P < Node->mesh->primitives_count; ++P)
        {
            AppendPrimitive(Model, Data, &Node->mesh->primitives[P], World);
        }
    }

    for(cgltf_size C = 0; C < Node->children_count; ++C)
    {
        AppendNode(Model, Data, Node->children[C], World);
    }
}

static void BuildModel(const cgltf_data *Data, model *Model)
{
    const cgltf_scene *Scene = Data->scene ? Data->scene : &Data->scenes[0];
    for(cgltf_size N = 0; N < Scene->nodes_count; ++N)
    {
        AppendNode(Model, Data, Scene->nodes[N], float4x4(1.0f));
    }
}
