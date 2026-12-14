#include "pch.hpp"
#include "resources.hpp"
#include "renderer.hpp"
#include "core.hpp"
#include "tkit/container/hive.hpp"
#include "tkit/container/stack_array.hpp"
#include "tkit/container/dynamic_array.hpp"
#include "tkit/profiling/clock.hpp"

namespace Onyx
{
#define CHECK_POOL_HANDLE(pool, rtype)                                                                                 \
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);                                                                        \
    ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(pool, rtype);                                                             \
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, rtype)

#define CHECK_POOL_HANDLE_WITH_DIM(pool, rtype, dim)                                                                   \
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);                                                                        \
    ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(pool, rtype);                                                             \
    ONYX_CHECK_RESOURCE_POOL_IS_VALID_WITH_DIM(pool, rtype, dim)

#define CHECK_RESOURCE_HANDLE_WITH_DIM(handle, rtype, dim)                                                             \
    ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);                                                                           \
    ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(handle, rtype);                                                                \
    ONYX_CHECK_RESOURCE_IS_VALID_WITH_DIM(handle, rtype, dim);

#define CHECK_RESOURCE_AND_POOL_HANDLES(handle, rtype)                                                                 \
    ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);                                                                           \
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(handle);                                                                      \
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, rtype);                                                                  \
    ONYX_CHECK_RESOURCE_IS_VALID(handle, rtype);

#define CHECK_RESOURCE_AND_POOL_HANDLES_WITH_DIM(handle, rtype, dim)                                                   \
    ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);                                                                           \
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(handle);                                                                      \
    ONYX_CHECK_RESOURCE_POOL_IS_VALID_WITH_DIM(handle, rtype, dim);                                                    \
    ONYX_CHECK_RESOURCE_IS_VALID_WITH_DIM(handle, rtype, dim);

using StatusFlags = u8;
enum StatusFlagBit : StatusFlags
{
    StatusFlag_NeedsSync = 1U << 0,
};

// TODO(Isma): The naming is completely all over the place. refactor this, asap!!
// NOTE(Isma): Messy. too many specializations
template <typename Vertex> struct MeshRecord
{
    MeshRange Range;
    Bounds Bounds;
};

template <Dimension D> struct MeshRecord<ParametricVertex<D>>
{
    MeshRange Range;
    Bounds Bounds;
    ParametricShape Shape;
};

template <> struct MeshRecord<GlyphVertex>
{
    MeshRange Range;
    FontInfo Info{};
    Image AtlasImage = NullHandle;
    Texture AtlasTexture = NullHandle;
};

template <typename Vertex> struct MeshPoolRecord
{
    Graph::Buffer VertexBuffer = Graph::NullHandle;
    Graph::Buffer IndexBuffer = Graph::NullHandle;
    TKit::DynamicArray<Vertex> Vertices{};
    TKit::DynamicArray<Index> Indices{};
    TKit::StaticArray<MeshRecord<Vertex>, ONYX_MAX_MESH_IDS_PER_POOL> Meshes{};
    u32 MaxVertices = 0;
    u32 MaxIndices = 0;
    StatusFlags Flags = 0;
};

template <typename Vertex> struct MeshResourceData
{
    TKit::StaticHive<MeshPoolRecord<Vertex>, ONYX_POSSIBLE_RESOURCE_POOLS, ResourcePoolId> Pools{};
    TKit::StaticArray<ResourcePool, ONYX_POSSIBLE_RESOURCE_POOLS> ToDestroy{};
};

template <> struct MeshPoolRecord<GlyphVertex>
{
    Graph::Buffer VertexBuffer = Graph::NullHandle;
    Graph::Buffer IndexBuffer = Graph::NullHandle;
    TKit::StaticArray<GlyphVertex, ONYX_POSSIBLE_FONT_POOL_VERTICES> Vertices{};
    TKit::StaticArray<Index, ONYX_POSSIBLE_FONT_POOL_INDICES> Indices{};
    TKit::StaticArray<MeshRecord<GlyphVertex>, ONYX_MAX_MESH_IDS_PER_POOL> Meshes{};
    TKit::TierArray<u32> GlyphIdToFontId{};
    u32 MaxVertices = 0;
    u32 MaxIndices = 0;
    StatusFlags Flags = 0;
};

template <Dimension D> using StaticMeshResourceData = MeshResourceData<StaticVertex<D>>;
template <Dimension D> using StaticMeshPoolRecord = MeshPoolRecord<StaticVertex<D>>;
template <Dimension D> using StaticMeshRecord = MeshRecord<StaticVertex<D>>;

template <Dimension D> using ParametricMeshResourceData = MeshResourceData<ParametricVertex<D>>;
template <Dimension D> using ParametricMeshPoolRecord = MeshPoolRecord<ParametricVertex<D>>;
template <Dimension D> using ParametricMeshRecord = MeshRecord<ParametricVertex<D>>;

using FontResourceData = MeshResourceData<GlyphVertex>;
using FontPoolRecord = MeshPoolRecord<GlyphVertex>;
using FontMeshRecord = MeshRecord<GlyphVertex>;

template <typename T> struct DeviceHive
{
    Graph::Buffer Buffer = Graph::NullHandle;
    TKit::ArenaHive<T, ResourceId> Elements{};
    StatusFlags Flags = 0;
};

template <Dimension D> using MaterialResourceData = DeviceHive<MaterialData<D>>;
template <Dimension D> using BoundsResourceData = DeviceHive<BoundsData<D>>;

struct ImageRecord
{
    Graph::Image Image = Graph::NullHandle;
    TKit::TierArray<Texture> Textures{};
};

template <typename T, typename H> struct ArenaResourceData
{
    TKit::ArenaHive<T, ResourceId> Resources{};
    TKit::ArenaArray<H> ToDestroy{};
};

using ImageResourceData = ArenaResourceData<ImageRecord, Image>;

// render textures offset their texture id through these, which live in their own hive
using TextureOffsetId = TypedHandle<struct TextureOffsetIdTag>;

struct TextureRecord
{
    // Image may be null!! in case of render textures, whose backed image itself is handled by the render texture
    Image Image;
    Graph::ImageView View;
    TextureOffsetId OffsetId;
};

struct SamplerResourceData
{
    TKit::StaticHive<Graph::Sampler, ONYX_MAX_SAMPLERS, ResourceId> Resources{};
    TKit::StaticArray<Sampler, ONYX_MAX_SAMPLERS> ToDestroy{};
};

struct TextureResourceData
{
    TKit::StaticHive<TextureRecord, ONYX_MAX_TEXTURES, ResourceId> Resources{};
    TKit::StaticHive<i32, ONYX_POSSIBLE_TEXTURE_OFFSET_IDS, TextureOffsetId> Offsets{};
    TKit::StaticArray<Texture, ONYX_MAX_TEXTURES> ToDestroy{};
    Graph::Buffer OffsetBuffer = Graph::NullHandle;
    TextureOffsetId DefaultOffsetId;
};

template <Dimension D> struct ResourceData
{
    StaticMeshResourceData<D> StaticMeshes{};
    TKit::StaticHive<DynamicMeshData<D>, ONYX_MAX_MESH_IDS_PER_POOL, ResourceId> DynamicMeshes{};
    ParametricMeshResourceData<D> ParametricMeshes{};
    MaterialResourceData<D> Materials{};
    BoundsResourceData<D> BoundingBoxes{};
};

static TKit::Storage<ResourceData<D2>> s_ResourceData2{};
static TKit::Storage<ResourceData<D3>> s_ResourceData3{};
static TKit::Storage<SamplerResourceData> s_Samplers{};
static TKit::Storage<ImageResourceData> s_Images{};
static TKit::Storage<TextureResourceData> s_Textures{};
static TKit::Storage<FontResourceData> s_FontData{};
static DefaultResources s_DefaultResources{};

template <Dimension D> static ResourceData<D> &getData()
{
    if constexpr (D == D2)
        return *s_ResourceData2;
    else
        return *s_ResourceData3;
}

template <Dimension D> static void materials_WriteDescriptors()
{
    MaterialResourceData<D> &materials = getData<D>().Materials;

    const Graph::DescriptorBufferInfo info = Graph::DescriptorBufferInfo::Create(materials.Buffer);
    Renderer_WriteBufferDescriptor<D>(ONYX_GEOMETRY_PASS_MATERIALS_BINDING_POINT, info, RenderPass_Shaded);
    if constexpr (D == D2)
        Renderer_WriteBufferDescriptor<D>(ONYX_GEOMETRY_PASS_MATERIALS_BINDING_POINT, info, RenderPass_Shadow);
}

template <Dimension D> static void bounds_WriteDescriptors()
{
    BoundsResourceData<D> &bounds = getData<D>().BoundingBoxes;

    const Graph::DescriptorBufferInfo info = Graph::DescriptorBufferInfo::Create(bounds.Buffer);
    Renderer_WriteBufferDescriptor<D>(ONYX_GEOMETRY_PASS_BOUNDS_BINDING_POINT, info, RenderPass_Shaded);
    Renderer_WriteBufferDescriptor<D>(ONYX_GEOMETRY_PASS_BOUNDS_BINDING_POINT, info, RenderPass_Flat);
    Renderer_WriteBufferDescriptor<D>(ONYX_GEOMETRY_PASS_BOUNDS_BINDING_POINT, info, RenderPass_Shadow);
}

// NOTE(Isma): Because we create the underlying buffer to the capacity, in theory no resizes will be triggered for both
// materials and bounds. however, when adding a new resource, the check is done still because the codepath is the same
template <typename T> static bool resource_InitializeWithHive(const u32 capacity, DeviceHive<T> &hive)
{
    if (capacity != 0)
    {
        hive.Elements.Reserve(capacity);
        hive.Buffer =
            Graph::Buffer_Create(capacity * sizeof(T), Graph::BufferFlag_DeviceLocal | Graph::BufferFlag_Storage);
        return true;
    }
    return false;
}

template <Dimension D> static void materials_Initialize()
{
    if (resource_InitializeWithHive(GetSpecs().GetSpecific<D>().MaxMaterials, getData<D>().Materials))
        materials_WriteDescriptors<D>();
}

template <Dimension D> static void bounds_Initialize()
{
    if (resource_InitializeWithHive(GetSpecs().GetSpecific<D>().MaxBounds, getData<D>().BoundingBoxes))
        bounds_WriteDescriptors<D>();
}

static void texture_WriteOffsetDescriptors()
{
    const Graph::DescriptorBufferInfo info = Graph::DescriptorBufferInfo::Create(s_Textures->OffsetBuffer);
    Renderer_WriteBufferDescriptor<D2>(ONYX_GEOMETRY_PASS_TEXTURE_OFFSETS_BINDING_POINT, info, RenderPass_Shaded);
    Renderer_WriteBufferDescriptor<D2>(ONYX_GEOMETRY_PASS_TEXTURE_OFFSETS_BINDING_POINT, info, RenderPass_Flat);
    Renderer_WriteBufferDescriptor<D3>(ONYX_GEOMETRY_PASS_TEXTURE_OFFSETS_BINDING_POINT, info, RenderPass_Shaded);
    Renderer_WriteBufferDescriptor<D3>(ONYX_GEOMETRY_PASS_TEXTURE_OFFSETS_BINDING_POINT, info, RenderPass_Flat);
}

// lets write this magically into existence
#ifdef ONYX_ENABLE_AUDIO
ONYX_NO_DISCARD Result<> audio_Initialize();
void audio_Terminate();
#endif

#ifdef ONYX_ENABLE_HOOKS
void Hook_Initialize();
void Hook_Terminate();
#endif

// TODO(Isma): If there is a max bounds and material... why allow resizes on its buffer. Remove the resize path,
// allocate enough memory from the beginning. Remove the flags from the descriptor, the update after bind thing. Update
// only ONCE the descriptors here, in initialize
// TODO(Isma): Update descriptors for texture id offset buffer
void Resources_Initialize()
{
    TKIT_LOG_INFO("[ONYX][RESOURCES] Initializing");
    s_ResourceData2.Construct();
    s_ResourceData3.Construct();
    s_Samplers.Construct();
    s_Images.Construct();
    s_Textures.Construct();
    s_FontData.Construct();

    s_DefaultResources = {};
    s_Images->Resources.Reserve(Graph::GetSpecs().MaxImages);
    s_Images->ToDestroy.Reserve(Graph::GetSpecs().MaxImages);

    // the amount of offsets is capped by ONYX_POSSIBLE_TEXTURE_OFFSET_IDS and is only relevant for render textures.
    // only one of these ids is used for regular textures, meaning there can only be ONYX_POSSIBLE_TEXTURE_OFFSET_IDS -
    // 1 render textures at a time
    s_Textures->OffsetBuffer = Graph::Buffer_Create(ONYX_POSSIBLE_TEXTURE_OFFSET_IDS * sizeof(u32),
                                                    Graph::BufferFlag_DeviceLocal | Graph::BufferFlag_Storage);
    texture_WriteOffsetDescriptors();

    s_Textures->DefaultOffsetId = s_Textures->Offsets.Insert(0);

    materials_Initialize<D2>();
    materials_Initialize<D3>();
    bounds_Initialize<D2>();
    bounds_Initialize<D3>();
#ifdef ONYX_ENABLE_HOOKS
    Hook_Initialize();
#endif
#ifdef ONYX_ENABLE_AUDIO
    ONYX_LOG_EXPRESSION_ERROR(audio_Initialize());
#endif
}

template <typename Vertex> static void meshes_Terminate(MeshResourceData<Vertex> &meshData)
{
    for (MeshPoolRecord<Vertex> &pool : meshData.Pools)
    {
        Graph::Buffer_Destroy(pool.VertexBuffer);
        Graph::Buffer_Destroy(pool.IndexBuffer);
    }
}
template <Dimension D> static void materials_Terminate()
{
    MaterialResourceData<D> &materials = getData<D>().Materials;
    if (materials.Buffer != Graph::NullHandle)
        Graph::Buffer_Destroy(materials.Buffer);
}

template <Dimension D> static void bounds_Terminate()
{
    BoundsResourceData<D> &bounds = getData<D>().BoundingBoxes;
    if (bounds.Buffer != Graph::NullHandle)
        Graph::Buffer_Destroy(bounds.Buffer);
}

template <Dimension D> static void terminate()
{
    materials_Terminate<D>();
    ResourceData<D> &data = getData<D>();
    meshes_Terminate(data.ParametricMeshes);
    meshes_Terminate(data.StaticMeshes);
    bounds_Terminate<D>();
}

void Resources_Terminate()
{
#ifdef ONYX_ENABLE_AUDIO
    audio_Terminate();
#endif
#ifdef ONYX_ENABLE_HOOKS
    Hook_Terminate();
#endif
    terminate<D2>();
    terminate<D3>();
    meshes_Terminate(*s_FontData);

    for (const Graph::Sampler sampler : s_Samplers->Resources)
        Graph::Sampler_Destroy(sampler);
    for (const ImageRecord &img : s_Images->Resources)
        Graph::Image_Destroy(img.Image);

    Graph::Buffer_Destroy(s_Textures->OffsetBuffer);

    s_Samplers.Destruct();
    s_Images.Destruct();
    s_FontData.Destruct();
    s_ResourceData2.Destruct();
    s_ResourceData3.Destruct();
}

static Graph::Sampler sampler_Create(const SamplerData &data)
{
    Graph::SamplerSpecs specs{};
    specs.Mode = data.Mode;
    specs.Filters = {data.MagFilter, data.MinFilter};
    specs.Wraps = {data.WrapU, data.WrapV, data.WrapW};
    return Graph::Sampler_Create(specs);
}

static Graph::Sampler sampler_Get(const Sampler handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Sampler);

    const ResourceId sid = Handle_GetResourceId(handle);
    return s_Samplers->Resources[sid];
}

static void sampler_WriteDescriptors(const Sampler handle)
{
    const Graph::Sampler sampler = sampler_Get(handle);
    if (Graph::IsValidationEnabled())
        Graph::Sampler_SetName(sampler, TKit::StackString::Format("onyx-resources-sampler-{:#010x}-id-{}", handle,
                                                                  Handle_GetResourceId(handle))
                                            .CString());

    const ResourceId sid = Handle_GetResourceId(handle);
    Renderer_WriteSamplerDescriptor<D2>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Shaded,
                                        sid.Value);
    Renderer_WriteSamplerDescriptor<D2>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Flat, sid.Value);
    Renderer_WriteSamplerDescriptor<D2>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Shadow,
                                        sid.Value);
    Renderer_WriteSamplerDescriptor<D3>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Shaded,
                                        sid.Value);
    Renderer_WriteSamplerDescriptor<D3>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Flat, sid.Value);
    Renderer_WriteSamplerDescriptor<D3>(ONYX_GEOMETRY_PASS_SAMPLERS_BINDING_POINT, sampler, RenderPass_Shadow,
                                        sid.Value);
}

template <Dimension D> static void sampler_RemoveReferences(const Sampler handle)
{
    const auto updateRef = [handle](Sampler &toUpdate) -> StatusFlags {
        if (toUpdate == handle)
        {
            toUpdate = NullHandle;
            return StatusFlag_NeedsSync;
        }
        return 0;
    };

    MaterialResourceData<D> &materials = getData<D>().Materials;
    for (MaterialData<D> &mat : materials.Elements)
        if constexpr (D == D2)
            materials.Flags |= updateRef(mat.Sampler);
        else
            for (Sampler &h : mat.Samplers)
                materials.Flags |= updateRef(h);
}

Sampler Sampler_Create(const SamplerData &data)
{
    const ResourceId sid = s_Samplers->Resources.Insert(sampler_Create(data));
    const Sampler handle = Handle_CreateForResource(Resource_Sampler, sid);
    sampler_WriteDescriptors(handle);
    return handle;
}

void Sampler_Update(const Sampler handle, const SamplerData &data)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Sampler);

    const ResourceId sid = Handle_GetResourceId(handle);
    Graph::Sampler_Destroy(s_Samplers->Resources[sid]);
    s_Samplers->Resources[sid] = sampler_Create(data);
    sampler_WriteDescriptors(handle);
}

void Sampler_Destroy(const Sampler handle)
{
    TKIT_LOG_DEBUG("[ONYX][RESOURCES]    Destroying sampler with handle {:#010x} an id {}", handle,
                   Handle_GetResourceId(handle));
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Sampler);

    sampler_RemoveReferences<D2>(handle);
    sampler_RemoveReferences<D3>(handle);

    const ResourceId sid = Handle_GetResourceId(handle);
    Graph::Sampler_Destroy(s_Samplers->Resources[sid]);
    s_Samplers->Resources.Remove(sid);
}

void Sampler_Release(const Sampler handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Sampler);
    s_Samplers->ToDestroy.Append(handle);
}

static ImageRecord &image_Get(const Image handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Image);

    const ResourceId iid = Handle_GetResourceId(handle);
    return s_Images->Resources[iid];
}

static Graph::Image image_Create(const ImageData &data)
{
    Graph::ImageSpecs specs{};
    specs.Formats = data.Format;
    const Graph::Image img =
        Graph::Image_Create(u32v2{data.Width, data.Height}, specs,
                            Graph::ImageFlag_Color | Graph::ImageFlag_Sampled | Graph::ImageFlag_Destination);

    const usz size = Graph::Image_GetBytes(img);
    TKIT_ASSERT(
        size == data.ComputeSize(),
        "[ONYX][RESOURCES] Size mismatch. Device image reports {:L} bytes while texture data reports {:L} bytes", size,
        data.ComputeSize());

    const Graph::Buffer uploadBuffer =
        Graph::Buffer_Create(size, Graph::BufferFlag_Staging | Graph::BufferFlag_HostMapped);

    if (Graph::IsValidationEnabled())
        Graph::Buffer_SetName(uploadBuffer, "onyx-resources-texture-upload-buffer");

    Graph::Buffer_Write(uploadBuffer, data.Data, size);
    Graph::Buffer_Flush(uploadBuffer);

    Graph::ImageMemoryBarrierInfo toDst{};
    toDst.Image = img;
    toDst.NewLayout = Graph::ImageLayout_TransferDst;
    toDst.DstStages = Graph::PipelineStageFlag_Transfer;
    toDst.DstAccess = Graph::AccessFlag_TransferWrite;

    Graph::ImageMemoryBarrierInfo toRead{};
    toRead.Image = img;
    toRead.NewLayout = Graph::ImageLayout_ShaderReadOnly;
    toRead.SrcStages = Graph::PipelineStageFlag_Transfer;
    toRead.SrcAccess = Graph::AccessFlag_TransferWrite;

    const Graph::BufferImageCopy copy{};
    Graph::CommandPool_ImmediateSubmission(GetTransientGraphicsCommandPool(), [&](const Graph::CommandBuffer cmd) {
        Graph::Command_ImageBarrier(cmd, toDst);
        Graph::Command_CopyBufferToImage(cmd, uploadBuffer, img, copy);
        Graph::Command_ImageBarrier(cmd, toRead);
    });

    Graph::Buffer_Destroy(uploadBuffer);
    return img;
}

Image Image_Create(const ImageData &data)
{
    const ResourceId iid = s_Images->Resources.Insert();
    ImageRecord &img = s_Images->Resources[iid];
    const Image handle = Handle_CreateForResource(Resource_Image, iid);

    img.Image = image_Create(data);

    if (Graph::IsValidationEnabled())
    {
        const TKit::StackString name =
            TKit::StackString::Format("onyx-resources-image-{:#010x}-id-{}", handle, Handle_GetResourceId(handle));
        Graph::Image_SetName(img.Image, name.CString());
    }
    return handle;
}

static void texture_Destroy(const Texture handle);
void Image_Destroy(const Image handle)
{
    TKIT_LOG_DEBUG("[ONYX][RESOURCES]    Destroying image with handle {:#010x} and id {}", handle,
                   Handle_GetResourceId(handle));
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Image);

    ImageRecord &img = image_Get(handle);
    const TKit::StackArray<Texture> texs = img.Textures;
    for (const Texture tex : texs)
        texture_Destroy(tex);
    img.Textures.Clear();

    Graph::Image_Destroy(img.Image);
    const ResourceId iid = Handle_GetResourceId(handle);
    s_Images->Resources.Remove(iid);
}

void Image_Release(const Image handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Image);
    s_Images->ToDestroy.Append(handle);
}

void Image_Update(const Image handle, const ImageData &data)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Image);

    ImageRecord &img = image_Get(handle);
    const TKit::StackArray<Texture> texs = img.Textures;
    for (const Texture tex : texs)
        Texture_Destroy(tex);
    img.Textures.Clear();

    Graph::Image_Destroy(img.Image);
    img.Image = image_Create(data);
}

static void texture_WriteDescriptors(const Graph::ImageView view, const ResourceId tid)
{
    const Graph::DescriptorImageInfo info = Graph::DescriptorImageInfo::Create(view, Graph::ImageLayout_ShaderReadOnly);
    Renderer_WriteImageDescriptor<D2>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Shaded, tid.Value);
    Renderer_WriteImageDescriptor<D2>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Flat, tid.Value);
    Renderer_WriteImageDescriptor<D2>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Shadow, tid.Value);
    Renderer_WriteImageDescriptor<D3>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Shaded, tid.Value);
    Renderer_WriteImageDescriptor<D3>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Flat, tid.Value);
    Renderer_WriteImageDescriptor<D3>(ONYX_GEOMETRY_PASS_TEXTURES_BINDING_POINT, info, RenderPass_Shadow, tid.Value);
}

static Texture texture_Create(const Graph::ImageView imageView, const TextureOffsetId offsetId,
                              const Image image = NullHandle)
{
    const ResourceId tid = s_Textures->Resources.Insert();
    TextureRecord &tex = s_Textures->Resources[tid];
    tex.Image = image;
    tex.View = imageView;
    tex.OffsetId = offsetId;

    texture_WriteDescriptors(imageView, tid);

    const Texture handle = Handle_CreateForResource(Resource_Texture, tid);
    if (image != NullHandle)
    {
        ImageRecord &img = image_Get(image);
        img.Textures.Append(handle);
    }
    return handle;
}

Texture Texture_Create(const Image handle, const u32 viewIndex)
{
    const Graph::Image img = image_Get(handle).Image;
    const Graph::ImageView view =
        viewIndex == TKIT_U32_MAX ? Graph::Image_AddView(img) : Graph::Image_GetView(img, viewIndex);
    return texture_Create(view, s_Textures->DefaultOffsetId, handle);
}

template <Dimension D> static void texture_RemoveReferences(const Texture handle)
{
    const auto updateRef = [handle](Texture &toUpdate) -> StatusFlags {
        if (toUpdate == handle)
        {
            toUpdate = NullHandle;
            return StatusFlag_NeedsSync;
        }
        return 0;
    };

    MaterialResourceData<D> &materials = getData<D>().Materials;
    for (MaterialData<D> &mat : materials.Elements)
        if constexpr (D == D2)
            materials.Flags |= updateRef(mat.Texture);
        else
            for (Texture &h : mat.Textures)
                materials.Flags |= updateRef(h);
}

static void texture_UnlinkImage(const Texture handle)
{
    const ResourceId tid = Handle_GetResourceId(handle);
    TextureRecord &tex = s_Textures->Resources[tid];
    if (tex.Image != NullHandle)
    {
        auto &texs = image_Get(tex.Image).Textures;
        for (u32 i = 0; i < texs.GetSize(); ++i)
            if (texs[i] == handle)
            {
                texs.RemoveUnordered(texs.begin() + i);
                break;
            }
    }
}

static void texture_Destroy(const Texture handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Texture);

    texture_UnlinkImage(handle);

    texture_RemoveReferences<D2>(handle);
    texture_RemoveReferences<D3>(handle);

    const ResourceId tid = Handle_GetResourceId(handle);
    const TextureRecord &tex = s_Textures->Resources[tid];
    if (tex.OffsetId != s_Textures->DefaultOffsetId)
        s_Textures->Offsets.Remove(tex.OffsetId);

    s_Textures->Resources.Remove(tid);
}

#ifdef TKIT_ENABLE_ENSURE
void texture_CheckNotAtlas(const Texture handle)
{
    for (const FontPoolRecord &fpool : s_FontData->Pools)
        for (const FontMeshRecord &finfo : fpool.Meshes)
        {
            TKIT_ENSURE(
                finfo.AtlasTexture != handle,
                "[ONYX][RESOURCES] Attempting to destroy texture with handle {:#010x} and id {}, which is a font atlas "
                "managed by an active font! It is not possible to directly destroy or manage font atlases "
                "through the texture API",
                handle, Handle_GetResourceId(handle));
        }
}
#endif

void Texture_Destroy(const Texture handle)
{
#ifdef TKIT_ENABLE_ENSURE
    texture_CheckNotAtlas(handle);
#endif
    texture_Destroy(handle);
}
void Texture_Release(const Texture handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Texture);
    s_Textures->ToDestroy.Append(handle);
}

static void texture_Update(const Texture handle, const Graph::ImageView view, const Image image = NullHandle)
{
    texture_UnlinkImage(handle);
    const ResourceId tid = Handle_GetResourceId(handle);
    TextureRecord &tex = s_Textures->Resources[tid];

    tex.Image = image;
    tex.View = view;

    texture_WriteDescriptors(view, tid);

    if (image != NullHandle)
    {
        ImageRecord &img = image_Get(image);
        img.Textures.Append(handle);
    }
}

void Texture_Update(const Texture handle, const Image image, const u32 viewIndex)
{
#ifdef TKIT_ENABLE_ENSURE
    texture_CheckNotAtlas(handle);
#endif
    const Graph::Image img = image_Get(image).Image;
    const Graph::ImageView view =
        viewIndex == TKIT_U32_MAX ? Graph::Image_AddView(img) : Graph::Image_GetView(img, viewIndex);
    texture_Update(handle, view, image);
}

Texture Texture_CreateMainRenderTexture(const Graph::ImageView view)
{
    const TextureOffsetId ofid = s_Textures->Offsets.Insert(0);
    return texture_Create(view, ofid);
}
Texture Texture_CreateSecondaryRenderTexture(const Graph::ImageView view)
{
    return texture_Create(view, s_Textures->DefaultOffsetId);
}
void Texture_UpdateHandleOffset(const Texture handle, const Texture target)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Texture);
    ONYX_CHECK_RESOURCE_HANDLE(target, Resource_Texture);

    const ResourceId tid = Handle_GetResourceId(handle);
    const ResourceId targid = Handle_GetResourceId(target);

    const TextureRecord &tex = s_Textures->Resources[tid];
    TKIT_ASSERT(
        tex.OffsetId != s_Textures->DefaultOffsetId,
        "[ONYX][RESOURCES] Cannot modify the offset that belongs to the default offset id. It must remain at 0");

    s_Textures->Offsets[tex.OffsetId] = i32(targid.Value) - i32(tid.Value);
}

void Texture_UpdateRenderTexture(const Texture handle, const Graph::ImageView view)
{
    texture_Update(handle, view);
}

template <Dimension D> static Bounds bounds_Create(const BoundsData<D> &data)
{
    TKIT_ASSERT(getData<D>().BoundingBoxes.Elements.GetSize() < GetSpecs().GetSpecific<D>().MaxBounds,
                "[ONYX][RESOURCES] Every {}D static and parametric mesh registers its bounds, and there are already "
                ".Specs{}.MaxBounds = {} of them (Resources_CreateDefault registers 4 meshes in 2D and 10 in 3D). "
                "Raise it in the specs given to Onyx::Initialize",
                u8(D), u8(D), GetSpecs().GetSpecific<D>().MaxBounds);
    return resource_CreateWithHive(Resource_Bounds, data, getData<D>().BoundingBoxes);
}

template <Dimension D> static void bounds_Update(const Bounds handle, const BoundsData<D> &data)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_Bounds, D);
    resource_UpdateWithHive(handle, data, getData<D>().BoundingBoxes);
}

template <Dimension D> static void bounds_Destroy(const Bounds handle)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_Bounds, D);
    resource_DestroyWithHive(handle, getData<D>().BoundingBoxes);
}

template <Dimension D> const BoundsData<D> &Bounds_GetData(const Bounds handle)
{
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_Bounds);

    const ResourceId bid = Handle_GetResourceId(handle);
    return getData<D>().BoundingBoxes.Elements[bid];
}

template <typename Vertex>
static ResourcePool resourcePool_CreateForMeshes(const ResourceType rtype, MeshResourceData<Vertex> &data,
                                                 const u32 maxVertices, const u32 maxIndices)
{
    TKIT_ASSERT(maxVertices != 0 && maxIndices != 0,
                "[ONYX][RESOURCES] Cannot create a {}D '{}' pool: .Specs{}.MaxVerticesPerResourcePool ({}) and "
                ".MaxIndicesPerResourcePool ({}) must not be 0",
                u8(Vertex::Dim), ToString(rtype), u8(Vertex::Dim), maxVertices, maxIndices);
    const Graph::Buffer vbuffer =
        Graph::Buffer_Create(maxVertices * sizeof(Vertex), Graph::BufferFlag_DeviceLocal | Graph::BufferFlag_Vertex);
    const Graph::Buffer ibuffer =
        Graph::Buffer_Create(maxIndices * sizeof(Index), Graph::BufferFlag_DeviceLocal | Graph::BufferFlag_Index);

    const ResourcePoolId pid = data.Pools.Insert();
    MeshPoolRecord<Vertex> &mpool = data.Pools[pid];
    mpool.VertexBuffer = vbuffer;
    mpool.IndexBuffer = ibuffer;
    mpool.MaxVertices = maxVertices;
    mpool.MaxIndices = maxIndices;

    const ResourcePool pool = Handle_CreateForResourcePool(rtype, pid);
    if (Graph::IsValidationEnabled())
    {
        const TKit::StackString vb = TKit::StackString::Format("onyx-resources-vertex-buffer-{:#010x}-id{}", pool,
                                                               Handle_GetResourcePoolId(pool));
        const TKit::StackString ib = TKit::StackString::Format("onyx-resources-index-buffer-{:#010x}-id{}", pool,
                                                               Handle_GetResourcePoolId(pool));

        Graph::Buffer_SetName(vbuffer, vb.CString());
        Graph::Buffer_SetName(ibuffer, ib.CString());
    }

    return pool;
}

template <typename Vertex>
static void resourcePool_DestroyForMeshes(const ResourcePool pool, MeshResourceData<Vertex> &meshes)
{
    TKIT_LOG_DEBUG("[ONYX][RESOURCES]    Destroying mesh pool with handle {:#010x}", pool);
    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    MeshPoolRecord<Vertex> &mpool = meshes.Pools[pid];
    if constexpr (!std::is_same_v<Vertex, GlyphVertex>)
        for (const MeshRecord<Vertex> &minfo : mpool.Meshes)
            bounds_Destroy<Vertex::Dim>(minfo.Bounds);
    Graph::Buffer_Destroy(mpool.VertexBuffer);
    Graph::Buffer_Destroy(mpool.IndexBuffer);

    meshes.Pools.Remove(pid);
}

template <typename Vertex>
static Resource resourcePool_RegisterMesh(const ResourcePool pool, MeshResourceData<Vertex> &meshes,
                                          const MeshData<Vertex> &data)
{
    constexpr ResourceType rtype = Vertex::Resource;
    CHECK_POOL_HANDLE_WITH_DIM(pool, rtype, Vertex::Dim);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);

    MeshPoolRecord<Vertex> &mpool = meshes.Pools[pid];
    mpool.Flags = StatusFlag_NeedsSync;

    const ResourceId mid{mpool.Meshes.GetSize()};
    const u32 vcount = mpool.Vertices.GetSize();
    const u32 icount = mpool.Indices.GetSize();

    TKIT_ASSERT(mpool.Meshes.GetSize() < ONYX_MAX_MESH_IDS_PER_POOL,
                "[ONYX][RESOURCES] Trying to register more meshes than the maximum allowed of {}",
                ONYX_MAX_MESH_IDS_PER_POOL);
    MeshRecord<Vertex> &minfo = mpool.Meshes.Append();
    minfo.Range.VertexOffset = vcount;
    minfo.Range.VertexCount = data.Vertices.GetSize();
    minfo.Range.IndexOffset = icount;
    minfo.Range.IndexCount = data.Indices.GetSize();
    minfo.Bounds = bounds_Create(Bounds_CreateData(data));

    if constexpr (Vertex::Geo == Geometry_Parametric)
        minfo.Shape = data.Shape;

    auto &vertices = mpool.Vertices;
    auto &indices = mpool.Indices;

    TKIT_ASSERT(vertices.GetSize() + data.Vertices.GetSize() <= mpool.MaxVertices &&
                    indices.GetSize() + data.Indices.GetSize() <= mpool.MaxIndices,
                "[ONYX][RESOURCES] The {}D '{}' pool associated with this mesh registration would hold {} vertices and "
                "{} indices after registering such mesh, but "
                "its MaxVertices is {} and MaxIndices is {}. Raise them when creating the pool, or split the meshes "
                "across more pools",
                u8(Vertex::Dim), ToString(Vertex::Resource), vertices.GetSize() + data.Vertices.GetSize(),
                indices.GetSize() + data.Indices.GetSize(), mpool.MaxVertices, mpool.MaxIndices);

    vertices.Insert(vertices.end(), data.Vertices.begin(), data.Vertices.end());
    indices.Insert(indices.end(), data.Indices.begin(), data.Indices.end());

    return Handle_CreateForResource(rtype, mid, pid);
}

template <Dimension D>
ResourcePool ResourcePool_Create(const ResourceType rtype, const u32 maxVertices, const u32 maxIndices)
{
    switch (rtype)
    {
    case Resource_StaticMesh:
        return resourcePool_CreateForMeshes(Resource_StaticMesh, getData<D>().StaticMeshes, maxVertices, maxIndices);
    case Resource_ParametricMesh:
        return resourcePool_CreateForMeshes(Resource_ParametricMesh, getData<D>().ParametricMeshes, maxVertices,
                                            maxIndices);
    case Resource_Font:
    case Resource_GlyphMesh:
        return FontPool_Create(maxVertices, maxIndices);
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource pool cannot be created for resources of type '{}'", ToString(rtype));
        return NullHandle;
    }
}

template <Dimension D> void ResourcePool_Destroy(const ResourcePool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);
    const ResourceType rtype = Handle_GetResourceType(pool);
    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_StaticMesh);
        resourcePool_DestroyForMeshes(pool, getData<D>().StaticMeshes);
        return;
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_ParametricMesh);
        resourcePool_DestroyForMeshes(pool, getData<D>().ParametricMeshes);
        return;
    case Resource_Font:
    case Resource_GlyphMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);
        FontPool_Destroy(pool);
        return;
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource pool of type '{}' cannot exist", ToString(rtype));
    }
}

template <Dimension D> StaticMesh ResourcePool_RegisterMesh(const StaticMeshPool pool, const StaticMeshData<D> &data)
{
    return resourcePool_RegisterMesh(pool, getData<D>().StaticMeshes, data);
}
template <Dimension D>
ParametricMesh ResourcePool_RegisterMesh(const ParametricMeshPool pool, const ParametricMeshData<D> &data)
{
    return resourcePool_RegisterMesh(pool, getData<D>().ParametricMeshes, data);
}

template <Dimension D> TKit::Span<const ResourcePoolId> ResourcePool_GetIds(const ResourceType rtype)
{
    switch (rtype)
    {
    case Resource_StaticMesh:
        return getData<D>().StaticMeshes.Pools.GetValidIds();
    case Resource_ParametricMesh:
        return getData<D>().ParametricMeshes.Pools.GetValidIds();
    case Resource_Font:
    case Resource_GlyphMesh:
        return FontPool_GetIds();
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource of type '{}' cannot have a resource pool", ToString(rtype));
        return TKit::Span<const ResourcePoolId>{};
    }
}

template <Dimension D> void ResourcePool_Release(const ResourcePool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);

    const ResourceType rtype = Handle_GetResourceType(pool);
    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_StaticMesh);
        getData<D>().StaticMeshes.ToDestroy.Append(pool);
        return;
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_ParametricMesh);
        getData<D>().ParametricMeshes.ToDestroy.Append(pool);
        return;
    case Resource_Font:
    case Resource_GlyphMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);
        FontPool_Release(pool);
        return;
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource pool of type '{}' cannot exist", ToString(rtype));
    }
}

template <Dimension D> u32 ResourcePool_GetResourceCount(const ResourcePool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);

    const ResourceType rtype = Handle_GetResourceType(pool);
    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);

    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_StaticMesh);
        return getData<D>().StaticMeshes.Pools[pid].Meshes.GetSize();
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_ParametricMesh);
        return getData<D>().ParametricMeshes.Pools[pid].Meshes.GetSize();
    case Resource_Font:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);
        return FontPool_GetFontCount(pool);
    case Resource_GlyphMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_GlyphMesh);
        return s_FontData->Pools[pid].GlyphIdToFontId.GetSize();
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource of type '{}' cannot have a resource pool", ToString(rtype));
        return 0;
    }
}

template <Dimension D> MeshBuffers ResourcePool_GetMeshBuffers(const ResourcePool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);

    const ResourceType rtype = Handle_GetResourceType(pool);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_StaticMesh);
        return {getData<D>().StaticMeshes.Pools[pid].VertexBuffer, getData<D>().StaticMeshes.Pools[pid].IndexBuffer};
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_ParametricMesh);
        return {getData<D>().ParametricMeshes.Pools[pid].VertexBuffer,
                getData<D>().ParametricMeshes.Pools[pid].IndexBuffer};
    case Resource_Font:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);
        return {s_FontData->Pools[pid].VertexBuffer, s_FontData->Pools[pid].IndexBuffer};
    case Resource_GlyphMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_GlyphMesh);
        return {s_FontData->Pools[pid].VertexBuffer, s_FontData->Pools[pid].IndexBuffer};
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource of type '{}' does not have a vertex buffer", ToString(rtype));
        return {};
    }
}

FontPool FontPool_Create(const u32 maxVertices, const u32 maxIndices)
{
    TKIT_ASSERT(
        maxVertices <= ONYX_POSSIBLE_FONT_POOL_VERTICES && maxIndices <= ONYX_POSSIBLE_FONT_POOL_INDICES,
        "[ONYX][RESOURCES] The requested font pool to be created would hold {} vertices and {} indices, but "
        "the maximum possible font pool vertices is ONYX_POSSIBLE_FONT_POOL_VERTICES = 4 * ONYX_MAX_MESH_IDS_PER_POOL "
        "= {} and indices is ONYX_POSSIBLE_FONT_POOL_INDICES = 6 * ONYX_MAX_MESH_IDS_PER_POOL = {}",
        maxVertices, maxIndices, ONYX_POSSIBLE_FONT_POOL_VERTICES, ONYX_POSSIBLE_FONT_POOL_INDICES);
    return resourcePool_CreateForMeshes(Resource_Font, *s_FontData, maxVertices, maxIndices);
}
void FontPool_Destroy(const FontPool pool)
{
    CHECK_POOL_HANDLE(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    for (const FontMeshRecord &finfo : s_FontData->Pools[pid].Meshes)
        Image_Destroy(finfo.AtlasImage);
    resourcePool_DestroyForMeshes(pool, *s_FontData);
}
void FontPool_Release(const FontPool pool)
{
    CHECK_POOL_HANDLE(pool, Resource_Font);

    s_FontData->ToDestroy.Append(pool);
}
Font FontPool_RegisterFont(const FontPool pool, const FontData &data)
{
    CHECK_POOL_HANDLE(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    FontPoolRecord &fpool = s_FontData->Pools[pid];
    TKIT_ASSERT(fpool.Meshes.GetSize() < ONYX_MAX_MESH_IDS_PER_POOL,
                "[ONYX][RESOURCES] Trying to register more glyph meshes than the maximum allowed of {}",
                ONYX_MAX_MESH_IDS_PER_POOL);

    const ResourceId fid{fpool.Meshes.GetSize()};
    FontMeshRecord &finfo = fpool.Meshes.Append();
    finfo.Info = data.Info;

    const ImageData &adata = data.AtlasData;
    TKIT_LOG_WARNING_IF(
        adata.Width != adata.Height,
        "[ONYX][RESOURCES] Atlas dimensions are not uniform (w = {} != {} = h). May cause a slight decrease in "
        "quality, as the unit range factor is computed taking only one dimension into account",
        adata.Width, adata.Height);

    finfo.AtlasImage = Image_Create(adata);
    finfo.AtlasTexture = Texture_Create(finfo.AtlasImage);

    auto &vertices = fpool.Vertices;
    auto &indices = fpool.Indices;

    const u32 gsize = data.Info.Glyphs.GetSize();
    const u32 vcount = gsize * 4;
    const u32 icount = gsize * 6;

    finfo.Range.VertexOffset = vertices.GetSize();
    finfo.Range.VertexCount = vcount;
    finfo.Range.IndexOffset = indices.GetSize();
    finfo.Range.IndexCount = icount;
    fpool.Flags = StatusFlag_NeedsSync;

    TKIT_ASSERT(vertices.GetSize() + vcount <= fpool.MaxVertices && indices.GetSize() + icount <= fpool.MaxIndices,
                "[ONYX][RESOURCES] The font pool associated with this font registration would hold {} vertices and "
                "{} indices after registering such font, but "
                "its MaxVertices is {} and MaxIndices is {}. Raise them when creating the pool, or split the fonts "
                "across more pools",
                vertices.GetSize() + vcount, indices.GetSize() + icount, fpool.MaxVertices, fpool.MaxIndices);

    const auto addVertex = [&](const f32 x, const f32 y, const f32 au, const f32 av, const f32 tu, const f32 tv) {
        vertices.Append(GlyphVertex{f32v2{x, y}, f32v2{au, av}, f32v2{tu, tv}});
    };
    const auto addIndex = [&](const u32 idx) { indices.Append(Index(idx + finfo.Range.VertexOffset)); };

    for (u32 i = 0; i < data.Info.Glyphs.GetSize(); ++i)
    {
        const GlyphData &glyph = data.Info.Glyphs[i];
        const f32v2 &min = glyph.Min;
        const f32v2 &max = glyph.Max;

        const f32v2 &mnuv = glyph.MinTexCoord;
        const f32v2 &mxuv = glyph.MaxTexCoord;

        fpool.GlyphIdToFontId.Append(fid.Value);
        addVertex(min[0], min[1], mnuv[0], mnuv[1], 0.f, 1.f);
        addVertex(max[0], min[1], mxuv[0], mnuv[1], 1.f, 1.f);
        addVertex(min[0], max[1], mnuv[0], mxuv[1], 0.f, 0.f);
        addVertex(max[0], max[1], mxuv[0], mxuv[1], 1.f, 0.f);

        const u32 base = i * 4;
        addIndex(base);
        addIndex(base + 1);
        addIndex(base + 2);
        addIndex(base + 1);
        addIndex(base + 3);
        addIndex(base + 2);
    }

    return Handle_CreateForResource(Resource_Font, fid, pid);
}
TKit::Span<const ResourcePoolId> FontPool_GetIds()
{
    return s_FontData->Pools.GetValidIds();
}
u32 FontPool_GetFontCount(const FontPool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    return s_FontData->Pools[pid].Meshes.GetSize();
}
u32 FontPool_GetGlyphCount(const FontPool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);
    return s_FontData->Pools[pid].GlyphIdToFontId.GetSize();
}

MeshBuffers FontPool_GetFontBuffers(const FontPool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);

    return {s_FontData->Pools[pid].VertexBuffer, s_FontData->Pools[pid].IndexBuffer};
}

MeshBuffers FontPool_GetGlyphBuffers(const FontPool pool)
{
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(pool);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(pool);
    ONYX_CHECK_RESOURCE_POOL_IS_VALID(pool, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(pool);

    return {s_FontData->Pools[pid].VertexBuffer, s_FontData->Pools[pid].IndexBuffer};
}

template <Dimension D, typename H>
static void resourcePool_CreateDefault(H &pool, const H fallback, const ResourceType rtype, const u32 maxVertices,
                                       const u32 maxIndices)
{
    if (fallback == NullHandle)
        pool = ResourcePool_Create<D>(rtype, maxVertices, maxIndices);
    else
        pool = fallback;
}

template <typename Vertex>
static void mesh_Update(const Resource handle, MeshResourceData<Vertex> &meshes, const MeshData<Vertex> &data)
{
    CHECK_RESOURCE_AND_POOL_HANDLES_WITH_DIM(handle, Vertex::Resource, Vertex::Dim);

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId mid = Handle_GetResourceId(handle);

    MeshPoolRecord<Vertex> &mpool = meshes.Pools[pid];
    mpool.Flags = StatusFlag_NeedsSync;

    MeshRecord<Vertex> &minfo = mpool.Meshes[mid.Value];
    const MeshRange &layout = minfo.Range;
    TKIT_ASSERT(data.Vertices.GetSize() == layout.VertexCount && data.Indices.GetSize() == layout.IndexCount,
                "[ONYX][RESOURCES] When updating a mesh, the vertex and index count of the previous and updated mesh "
                "must be the "
                "same. If they are not, you must create a new mesh");

    bounds_Update(minfo.Bounds, Bounds_CreateData(data));

    TKit::ForwardCopy(mpool.Vertices.begin() + layout.VertexOffset, data.Vertices.begin(), data.Vertices.end());
    TKit::ForwardCopy(mpool.Indices.begin() + layout.IndexOffset, data.Indices.begin(), data.Indices.end());

    if constexpr (Vertex::Geo == Geometry_Parametric)
        minfo.Shape = data.Shape;
}

template <Dimension D> void Mesh_Update(const StaticMesh handle, const StaticMeshData<D> &data)
{
    return mesh_Update(handle, getData<D>().StaticMeshes, data);
}
template <Dimension D> void Mesh_Update(const ParametricMesh handle, const ParametricMeshData<D> &data)
{
    return mesh_Update(handle, getData<D>().ParametricMeshes, data);
}

template <typename Vertex> static MeshRange mesh_GetRange(const Resource handle, MeshResourceData<Vertex> &meshes)
{
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId mid = Handle_GetResourceId(handle);

    return meshes.Pools[pid].Meshes[mid.Value].Range;
}

template <Dimension D> MeshRange Mesh_GetRange(const Resource handle)
{
    ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(handle);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(handle);

    const ResourceType rtype = Handle_GetResourceType(handle);

    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_StaticMesh);
        return mesh_GetRange(handle, getData<D>().StaticMeshes);
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_ParametricMesh);
        return mesh_GetRange(handle, getData<D>().ParametricMeshes);
    case Resource_Font:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_Font);
        return Font_GetRange(handle);
    case Resource_GlyphMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_GlyphMesh);
        return Glyph_GetRange(handle);
    default:
        TKIT_FATAL("[ONYX][RESOURCES] A resource of type '{}' does not have a mesh layout", ToString(rtype));
        return MeshRange{};
    }
}

template <typename Vertex> static Bounds mesh_GetBounds(const Resource handle, MeshResourceData<Vertex> &meshes)
{
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId mid = Handle_GetResourceId(handle);

    return meshes.Pools[pid].Meshes[mid.Value].Bounds;
}

template <Dimension D> Bounds Mesh_GetBounds(const Resource handle)
{
    ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);
    ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(handle);
    ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(handle);

    const ResourceType rtype = Handle_GetResourceType(handle);
    switch (rtype)
    {
    case Resource_StaticMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_StaticMesh);
        return mesh_GetBounds(handle, getData<D>().StaticMeshes);
    case Resource_ParametricMesh:
        ONYX_CHECK_RESOURCE_POOL_IS_VALID(handle, Resource_ParametricMesh);
        return mesh_GetBounds(handle, getData<D>().ParametricMeshes);
    default:
        TKIT_FATAL(
            "[ONYX][RESOURCES] A resource of type '{}' does not have well defined bounds. To access glyph bounds, "
            "use Bounds_GetData<D2>() with the appropiate bounds handle",
            ToString(rtype));
        return NullHandle;
    }
}

template <Dimension D> StaticMeshData<D> Mesh_GetDataStatic(const StaticMesh handle)
{
    return mesh_GetData(handle, getData<D>().StaticMeshes);
}
template <Dimension D> ParametricMeshData<D> Mesh_GetDataParametric(const ParametricMesh handle)
{
    return mesh_GetData(handle, getData<D>().ParametricMeshes);
}
template <Dimension D> ParametricShape Mesh_GetParametricShape(const ParametricMesh handle)
{
    CHECK_RESOURCE_AND_POOL_HANDLES_WITH_DIM(handle, Resource_ParametricMesh, D);

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId mid = Handle_GetResourceId(handle);

    ParametricMeshPoolRecord<D> &mpool = getData<D>().ParametricMeshes.Pools[pid];
    return mpool.Meshes[mid.Value].Shape;
}

template <Dimension D> DynamicMesh DynamicMesh_Register()
{
    TKit::StaticHive<DynamicMeshData<D>, ONYX_MAX_MESH_IDS_PER_POOL, ResourceId> &meshes = getData<D>().DynamicMeshes;
    TKIT_ASSERT(meshes.GetSize() < ONYX_MAX_MESH_IDS_PER_POOL,
                "[ONYX][RESOURCES] There are already ONYX_MAX_MESH_IDS_PER_POOL = {} {}D dynamic meshes (every gui "
                "registers 96 2D ones). Raise it at compile time by defining ONYX_MAX_MESH_IDS_PER_POOL yourself",
                ONYX_MAX_MESH_IDS_PER_POOL, u8(D));
    const ResourceId mid = meshes.Insert();

    return Handle_CreateForResource(Resource_DynamicMesh, mid);
}

template <Dimension D> DynamicMeshData<D> &DynamicMesh_GetData(const DynamicMesh handle)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_DynamicMesh, D);
    const ResourceId mid = Handle_GetResourceId(handle);
    return getData<D>().DynamicMeshes[mid];
}

template <Dimension D> void DynamicMesh_Destroy(const DynamicMesh handle)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_DynamicMesh, D);
    const ResourceId mid = Handle_GetResourceId(handle);
    getData<D>().DynamicMeshes.Remove(mid);
}

template <Dimension D> u32 DynamicMesh_GetCount()
{
    return getData<D>().DynamicMeshes.GetSize();
}

template <typename Vertex> static MeshData<Vertex> mesh_GetData(const Resource handle, MeshResourceData<Vertex> &meshes)
{
    CHECK_RESOURCE_AND_POOL_HANDLES_WITH_DIM(handle, Vertex::Resource, Vertex::Dim);

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId mid = Handle_GetResourceId(handle);

    MeshPoolRecord<Vertex> &mpool = meshes.Pools[pid];

    MeshData<Vertex> data{};
    const MeshRecord<Vertex> &minfo = mpool.Meshes[mid.Value];

    const u32 vstart = minfo.Range.VertexOffset;
    const u32 vend = vstart + minfo.Range.VertexCount;

    const u32 istart = minfo.Range.IndexOffset;
    const u32 iend = istart + minfo.Range.IndexCount;

    data.Vertices.Insert(data.Vertices.end(), mpool.Vertices.begin() + vstart, mpool.Vertices.begin() + vend);
    data.Indices.Insert(data.Indices.end(), mpool.Indices.begin() + istart, mpool.Indices.begin() + iend);
    if constexpr (Vertex::Geo == Geometry_Parametric)
        data.Shape = minfo.Shape;

    return data;
}

template <typename T>
static Resource resource_CreateWithHive(const ResourceType rtype, const T &data, DeviceHive<T> &hive)
{
    hive.Flags = StatusFlag_NeedsSync;
    return Handle_CreateForResource(rtype, hive.Elements.Insert(data));
}

template <typename T> static void resource_UpdateWithHive(const Resource handle, const T &data, DeviceHive<T> &hive)
{
    const ResourceId rid = Handle_GetResourceId(handle);
    hive.Elements[rid] = data;
    hive.Flags = StatusFlag_NeedsSync;
}

template <typename T> static void resource_DestroyWithHive(const Resource handle, DeviceHive<T> &hive)
{
    const ResourceId rid = Handle_GetResourceId(handle);
    hive.Elements.Remove(rid);
}

template <Dimension D> Material Material_Register(const MaterialData<D> &data)
{
    TKIT_ASSERT(getData<D>().Materials.Elements.GetSize() < GetSpecs().GetSpecific<D>().MaxMaterials,
                "[ONYX][RESOURCES] There are already .Specs{}.MaxMaterials = {} {}D materials. Raise it in the specs "
                "given to Onyx::Initialize",
                u8(D), GetSpecs().GetSpecific<D>().MaxMaterials, u8(D));
    return resource_CreateWithHive(Resource_Material, data, getData<D>().Materials);
}

template <Dimension D> void Material_Update(const Material handle, const MaterialData<D> &data)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_Material, D);
    resource_UpdateWithHive(handle, data, getData<D>().Materials);
}

template <Dimension D> void Material_Destroy(const Material handle)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_Material, D);
    resource_DestroyWithHive(handle, getData<D>().Materials);
}

template <Dimension D> const MaterialData<D> &Material_GetData(const Material handle)
{
    CHECK_RESOURCE_HANDLE_WITH_DIM(handle, Resource_Material, D);
    const ResourceId mid = Handle_GetResourceId(handle);
    return getData<D>().Materials.Elements[mid];
}

template <Dimension D> GltfHandles Gltf_Register(const StaticMeshPool meshPool, GltfData<D> &data)
{
    GltfHandles handles;
    handles.StaticMeshes.Reserve(data.StaticMeshes.GetSize());
    handles.Materials.Reserve(data.Materials.GetSize());
    handles.Samplers.Reserve(data.Samplers.GetSize());
    handles.Textures.Reserve(data.Images.GetSize());

    for (const StaticMeshData<D> &smesh : data.StaticMeshes)
        handles.StaticMeshes.Append(ResourcePool_RegisterMesh(meshPool, smesh));

    for (const SamplerData &sdata : data.Samplers)
        handles.Samplers.Append(Sampler_Create(sdata));

    for (const ImageData &idata : data.Images)
    {
        const Image img = Image_Create(idata);
        handles.Textures.Append(Texture_Create(img));
    }

    for (MaterialData<D> &mdata : data.Materials)
    {
        if constexpr (D == D2)
        {
            if (mdata.Sampler != NullHandle)
                mdata.Sampler = handles.Samplers[mdata.Sampler.Value];
            if (mdata.Texture != NullHandle)
                mdata.Texture = handles.Textures[mdata.Texture.Value];
        }
        else
        {
            for (Sampler &sampler : mdata.Samplers)
                if (sampler != NullHandle)
                    sampler = handles.Samplers[sampler.Value];
            for (Texture &texture : mdata.Textures)
                if (texture != NullHandle)
                    texture = handles.Textures[texture.Value];
        }
        handles.Materials.Append(Material_Register(mdata));
    }

    return handles;
}

const FontInfo &Font_GetInfo(const Font handle)
{
    CHECK_RESOURCE_AND_POOL_HANDLES(handle, Resource_Font);
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId fid = Handle_GetResourceId(handle);

    return s_FontData->Pools[pid].Meshes[fid.Value].Info;
}
Texture Font_GetAtlas(const Font handle)
{
    CHECK_RESOURCE_AND_POOL_HANDLES(handle, Resource_Font);
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId fid = Handle_GetResourceId(handle);

    return s_FontData->Pools[pid].Meshes[fid.Value].AtlasTexture;
}
MeshRange Font_GetRange(const Font handle)
{
    return mesh_GetRange(handle, *s_FontData);
}

GlyphMesh Font_GetGlyph(const Font handle, const CodePoint codePoint)
{
    CHECK_RESOURCE_AND_POOL_HANDLES(handle, Resource_Font);

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId fid = Handle_GetResourceId(handle);

    const FontPoolRecord &fpool = s_FontData->Pools[pid];
    const FontMeshRecord &finfo = fpool.Meshes[fid.Value];
    const u32 gstart = finfo.Range.VertexOffset / 4;

    const auto it = finfo.Info.GlyphMap.Find(codePoint);
    if (it == finfo.Info.GlyphMap.end())
        return NullHandle;

    return Handle_CreateForResource(Resource_GlyphMesh, ResourceId{gstart + it->Value}, pid);
}

Font Glyph_GetFont(const GlyphMesh handle)
{
    CHECK_RESOURCE_AND_POOL_HANDLES(handle, Resource_GlyphMesh);
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId gid = Handle_GetResourceId(handle);

    const FontPoolRecord &fpool = s_FontData->Pools[pid];
    const ResourceId fid{fpool.GlyphIdToFontId[gid.Value]};
    return Handle_CreateForResource(Resource_Font, fid, pid);
}

const GlyphData &Glyph_GetData(const GlyphMesh handle)
{
    CHECK_RESOURCE_AND_POOL_HANDLES(handle, Resource_GlyphMesh);

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    const ResourceId gid = Handle_GetResourceId(handle);

    const FontPoolRecord &fpool = s_FontData->Pools[pid];
    const FontMeshRecord &finfo = fpool.Meshes[fpool.GlyphIdToFontId[gid.Value]];
    const u32 gstart = finfo.Range.VertexOffset / 4;
    return finfo.Info.Glyphs[gid.Value - gstart];
}

MeshRange Glyph_GetRange(const GlyphMesh handle)
{
    const ResourceId gid = Handle_GetResourceId(handle);
    return MeshRange{.VertexOffset = 4 * gid.Value, .VertexCount = 4, .IndexOffset = 0, .IndexCount = 6};
}

static void resources_CreateDefault(DefaultResources &def, const DefaultResourcesOptions &opts)
{
    if (opts.FontPool == NullHandle)
        def.FontPool = FontPool_Create(opts.MaxVerticesFontPool, opts.MaxIndicesFontPool);
    else
        def.FontPool = opts.FontPool;

    def.Font = opts.DefaultFont;
#ifdef ONYX_INCLUDE_DEFAULT_FONT
    if (def.Font == NullHandle)
    {
        const auto fres = Font_LoadDefaultData(opts.FontOpts);
        ONYX_LOG_RESULT_ERROR(fres);
        if (fres)
        {
            def.Font = FontPool_RegisterFont(def.FontPool, *fres);
            Font_UnloadData(*fres);
        }
    }
#endif
    def.Sampler = Sampler_Create(opts.SamplerData);
}
template <Dimension D>
static void resources_CreateDefault(SpecificDefaultResources<D> &def, const SpecificDefaultResourcesOptions<D> &opts)
{
    resourcePool_CreateDefault<D>(def.StaticPool, opts.StaticPool, Resource_StaticMesh, opts.MaxVerticesStaticPool,
                                  opts.MaxIndicesStaticPool);
    resourcePool_CreateDefault<D>(def.ParametricPool, opts.ParametricPool, Resource_ParametricMesh,
                                  opts.MaxVerticesParametricPool, opts.MaxIndicesParametricPool);

    def.Triangle = ResourcePool_RegisterMesh(def.StaticPool, opts.TriangleData);
    def.Quad = ResourcePool_RegisterMesh(def.StaticPool, opts.QuadData);
    def.Stadium = ResourcePool_RegisterMesh(def.ParametricPool, opts.StadiumData);
    def.RoundedRect = ResourcePool_RegisterMesh(def.ParametricPool, opts.RoundedRectData);

    if constexpr (D == D3)
    {
        def.Box = ResourcePool_RegisterMesh(def.StaticPool, opts.BoxData);
        def.Sphere = ResourcePool_RegisterMesh(def.StaticPool, opts.SphereData);
        def.Cylinder = ResourcePool_RegisterMesh(def.StaticPool, opts.CylinderData);
        def.Capsule = ResourcePool_RegisterMesh(def.ParametricPool, opts.CapsuleData);
        def.RoundedBox = ResourcePool_RegisterMesh(def.ParametricPool, opts.RoundedBoxData);
        def.Torus = ResourcePool_RegisterMesh(def.ParametricPool, opts.TorusData);
    }
}

template <Dimension D> const DefaultResources &Resources_CreateDefault(const DefaultResourcesOptions &opts)
{
    DefaultResources &def = s_DefaultResources;

    // the font and sampler are shared by both dimensions: calling this once per dimension creates them once. we use the
    // sampler handle as a sentry here, but we might as well use the font pool, doesnt matter
    if (def.Sampler == NullHandle)
        resources_CreateDefault(def, opts);
    resources_CreateDefault<D>(def.GetResources<D>(), opts.GetOptions<D>());
    SyncFlags flags = SyncFlag_StaticMeshes | SyncFlag_ParametricMeshes;
#ifdef ONYX_INCLUDE_DEFAULT_FONT
    flags |= SyncFlag_Fonts;
#endif

    Resources_Sync(flags);
    return def;
}

const DefaultResources &Resources_CreateDefault(const DefaultResourcesOptions &opts)
{
    DefaultResources &def = s_DefaultResources;
    resources_CreateDefault(def, opts);
    resources_CreateDefault<D2>(def.Resources2, opts.Options2);
    resources_CreateDefault<D3>(def.Resources3, opts.Options3);

    SyncFlags flags = SyncFlag_StaticMeshes | SyncFlag_ParametricMeshes;
#ifdef ONYX_INCLUDE_DEFAULT_FONT
    flags |= SyncFlag_Fonts;
#endif

    Resources_Sync(flags);
    return def;
}
const DefaultResources &Resources_GetDefault()
{
    return s_DefaultResources;
}

template <typename Vertex> static u32 mesh_GetBatchCount(const MeshResourceData<Vertex> &meshes)
{
    u32 count = 0;
    for (const MeshPoolRecord<Vertex> &mpool : meshes.Pools)
        count += mpool.Meshes.GetSize();
    return count;
}

static u32 glyph_GetBatchCount()
{
    u32 count = 0;
    for (const FontPoolRecord &fpool : s_FontData->Pools)
        count += fpool.GlyphIdToFontId.GetSize();

    return count;
}

template <Dimension D> u32 Resources_GetDistinctBatchDrawCount()
{
    u32 count = 1; // circles
    count += mesh_GetBatchCount(getData<D>().StaticMeshes);
    count += mesh_GetBatchCount(getData<D>().ParametricMeshes);
    count += glyph_GetBatchCount();
    return count;
}

u32 Resources_CombineSamplerTexIntoId(const Sampler shandle, const Texture thandle)
{
    const ResourceId sid = Handle_GetResourceId(shandle);
    const ResourceId tid = Handle_GetResourceId(thandle);

    // nulls without the _ID are unshifted masks. we leave out oid, which is just zero
    if (sid.Value == NullResource.Value || tid.Value == NullResource.Value)
        return ONYX_NULL_SAMPLER | ONYX_NULL_TEXTURE;

    const TextureRecord &tex = s_Textures->Resources[tid];
    const TextureOffsetId ofid = tex.OffsetId;

    return (sid.Value << ONYX_SAMPLER_ID_SHIFT) | (ofid.Value << ONYX_TEXTURE_OFFSET_ID_SHIFT) | tid.Value;
}

// NOTE(Isma): This shouldnt quite be here. Command buffer recording is a different concern
void Resources_UpdateTextureIdOffsetBuffer(const Graph::CommandBuffer cmd)
{
    const TKit::StaticHive<i32, ONYX_POSSIBLE_TEXTURE_OFFSET_IDS, TextureOffsetId> &offsets = s_Textures->Offsets;
    TKit::StackArray<u32> sparse{};
    sparse.Resize(offsets.GetIds().GetSize());

    for (const TextureOffsetId id : offsets.GetValidIds())
        sparse[id.Value] = offsets[id];
    Graph::BufferMemoryBarrierInfo barrier{};
    barrier.Buffer = s_Textures->OffsetBuffer;
    barrier.Size = sparse.GetBytes();

    barrier.SrcStages = Graph::PipelineStageFlag_FragmentShader | Graph::PipelineStageFlag_Transfer;
    barrier.SrcAccess = Graph::AccessFlag_ShaderRead | Graph::AccessFlag_TransferWrite;
    barrier.DstStages = Graph::PipelineStageFlag_Transfer;
    barrier.DstAccess = Graph::AccessFlag_TransferWrite;

    Graph::Command_BufferBarrier(cmd, barrier);

    Graph::Command_UpdateBuffer(cmd, s_Textures->OffsetBuffer, sparse.GetData(), sparse.GetBytes());

    barrier.SrcStages = Graph::PipelineStageFlag_Transfer;
    barrier.SrcAccess = Graph::AccessFlag_TransferWrite;
    barrier.DstStages = Graph::PipelineStageFlag_FragmentShader | Graph::PipelineStageFlag_Transfer;
    barrier.DstAccess = Graph::AccessFlag_ShaderRead | Graph::AccessFlag_TransferWrite;

    Graph::Command_BufferBarrier(cmd, barrier);
}

#ifdef ONYX_ENABLE_AUDIO
bool audio_IsResourceIdValid(ResourceId id);
#endif

#ifdef ONYX_ENABLE_HOOKS
template <Dimension D> bool vertexHook_IsResourceValid(ResourceId id);
template <Dimension D> bool fragmentHook_IsResourceValid(ResourceId id);
#endif

template <Dimension D> bool IsResourceValid(const Resource handle, const ResourceType rtype)
{
    const u32 itype = Handle_GetResourceTypeAsInteger(handle);
    if (itype >= Resource_Count || (itype != rtype && rtype != Resource_None))
        return false;

    const ResourceId rid = Handle_GetResourceId(handle);
    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    switch (itype)
    {
    case Resource_StaticMesh:
        return IsResourcePoolValid<D>(handle, Resource_StaticMesh) &&
               rid.Value < getData<D>().StaticMeshes.Pools[pid].Meshes.GetSize();
    case Resource_ParametricMesh:
        return IsResourcePoolValid<D>(handle, Resource_ParametricMesh) &&
               rid.Value < getData<D>().ParametricMeshes.Pools[pid].Meshes.GetSize();
    case Resource_DynamicMesh:
        return Handle_IsResourcePoolNull(handle) && getData<D>().DynamicMeshes.Contains(rid);
    case Resource_Material:
        return Handle_IsResourcePoolNull(handle) && getData<D>().Materials.Elements.Contains(rid);
    case Resource_Font:
        return IsResourcePoolValid<D>(handle, Resource_Font) && rid.Value < s_FontData->Pools[pid].Meshes.GetSize();
    case Resource_GlyphMesh:
        return IsResourcePoolValid<D>(handle, Resource_GlyphMesh) &&
               rid.Value < s_FontData->Pools[pid].Vertices.GetSize() / 4 &&
               rid.Value < s_FontData->Pools[pid].Indices.GetSize() / 6;
    case Resource_Sampler:
        return Handle_IsResourcePoolNull(handle) && s_Samplers->Resources.Contains(rid);
    case Resource_Texture:
        return Handle_IsResourcePoolNull(handle) && s_Textures->Resources.Contains(rid);
    case Resource_Bounds:
        return Handle_IsResourcePoolNull(handle) && getData<D>().BoundingBoxes.Elements.Contains(rid);
    case Resource_Image:
        return Handle_IsResourcePoolNull(handle) && s_Images->Resources.Contains(rid);
#ifdef ONYX_ENABLE_AUDIO
    case Resource_Audio:
        return audio_IsResourceIdValid(Handle_GetResourceId(handle));
#endif
#ifdef ONYX_ENABLE_HOOKS
    case Resource_VertexHook:
        return vertexHook_IsResourceValid<D>(Handle_GetResourceId(handle));
    case Resource_FragmentHook:
        return fragmentHook_IsResourceValid<D>(Handle_GetResourceId(handle));
#endif
    default:
        return false;
    }
}
template <Dimension D> bool IsResourcePoolValid(const Handle handle, const ResourceType rtype)
{
    const u32 itype = Handle_GetResourceTypeAsInteger(handle);
    if (!Resource_HasPool(ResourceType(itype)) || (itype != rtype && rtype != Resource_None))
        return false;

    const ResourcePoolId pid = Handle_GetResourcePoolId(handle);
    switch (itype)
    {
    case Resource_StaticMesh:
        return getData<D>().StaticMeshes.Pools.Contains(pid);
    case Resource_ParametricMesh:
        return getData<D>().ParametricMeshes.Pools.Contains(pid);
    case Resource_Font:
    case Resource_GlyphMesh:
        return s_FontData->Pools.Contains(pid);
    default:
        return false;
    }
}

bool IsResourceValid(const Resource handle, const ResourceType rtype)
{
    return IsResourceValid<D2>(handle, rtype) || IsResourceValid<D3>(handle, rtype);
}
bool IsResourcePoolValid(const Handle handle, const ResourceType rtype)
{
    return IsResourcePoolValid<D2>(handle, rtype) || IsResourcePoolValid<D3>(handle, rtype);
}

template <typename T> static void uploadFromHost(Graph::Buffer &buffer, const TKit::Span<const T> data)
{
    TKIT_LOG_DEBUG("[ONYX][RESOURCES]    Uploading buffer of {:L} bytes to device", data.GetBytes());

    const usz size = data.GetBytes();
    const Graph::Buffer staging = Graph::Buffer_Create(size, Graph::BufferFlag_Staging | Graph::BufferFlag_HostMapped);
    Graph::Buffer_Write(staging, data.GetData(), size);

    Graph::CommandPool_ImmediateSubmission(GetTransientGraphicsCommandPool(), [&](const Graph::CommandBuffer cmd) {
        Graph::Command_CopyBuffer(cmd, staging, buffer);
    });

    Graph::Buffer_Destroy(staging);
}

template <typename Vertex> static void uploadMeshPool(MeshPoolRecord<Vertex> &mpool)
{
    [[maybe_unused]] const SpecificSpecs<Vertex::Dim> &specs = GetSpecs().GetSpecific<Vertex::Dim>();
    const auto &vertices = mpool.Vertices;
    const auto &indices = mpool.Indices;

    // this is kind of a double check. it is a bit redundant
    TKIT_ASSERT(vertices.GetSize() <= mpool.MaxVertices && indices.GetSize() <= mpool.MaxIndices,
                "[ONYX][RESOURCES] A {}D '{}' pool holds {} vertices and {} indices, but "
                "its MaxVertices is {} and MaxIndices is {}. Raise them when creating the pool, or split the meshes "
                "across more pools",
                u8(Vertex::Dim), ToString(Vertex::Resource), vertices.GetSize(), indices.GetSize(), mpool.MaxVertices,
                mpool.MaxIndices);

    uploadFromHost<Vertex>(mpool.VertexBuffer, vertices);
    uploadFromHost<Index>(mpool.IndexBuffer, indices);

    mpool.Flags = 0;
}

template <typename Vertex> static void uploadMeshes(MeshResourceData<Vertex> &meshes)
{
    for (const ResourcePool pool : meshes.ToDestroy)
        if constexpr (std::is_same_v<Vertex, GlyphVertex>)
            FontPool_Destroy(pool);
        else
            resourcePool_DestroyForMeshes(pool, meshes);

    meshes.ToDestroy.Clear();

    for (MeshPoolRecord<Vertex> &mpool : meshes.Pools)
        if (mpool.Flags & StatusFlag_NeedsSync)
            uploadMeshPool(mpool);
}

template <typename T> static bool uploadHiveResources(DeviceHive<T> &hive, const TKit::ArenaHive<T> &elements)
{
    if (!(hive.Flags & StatusFlag_NeedsSync))
        return false;

    TKit::StackArray<T> sparse{};
    sparse.Resize(elements.GetIds().GetSize());

    for (const ResourceId id : elements.GetValidIds())
        sparse[id.Value] = elements[id];

    hive.Flags = 0;
    return uploadFromHost<T>(hive.Buffer, sparse);
}
template <typename T> static bool uploadHiveResources(DeviceHive<T> &hive)
{
    return uploadHiveResources(hive, hive.Elements);
}

template <Dimension D> struct MaterialPackedData;
template <> struct MaterialPackedData<D2>
{
    u32 ColorFactor;
    u32 Occluder;
    f32v2 TexOffset;
    f32v2 TexScale;
    u32 SamplerTex;
};

template <> struct MaterialPackedData<D3>
{
    f32v3 EmissiveFactor;
    f32v2 TexOffset;
    f32v2 TexScale;
    u32 AlbedoFactor;
    f32 MetallicFactor;
    f32 RoughnessFactor;
    f32 OcclusionStrength;
    f32 NormalScale;
    TKit::FixedArray<u32, TextureSlot_Count> SamplerTexs;
};

template <Dimension D> static void uploadMaterials()
{
    TKIT_LOG_DEBUG_IF(getData<D>().Materials.Flags & StatusFlag_NeedsSync, "[ONYX][RESOURCES] Uploading {}D materials",
                      u8(D));

    MaterialResourceData<D> &materials = getData<D>().Materials;
    if (!(materials.Flags & StatusFlag_NeedsSync))
        return;

    TKit::StackArray<MaterialPackedData<D>> sparse{};
    sparse.Resize(materials.Elements.GetIds().GetSize());

    for (const ResourceId id : materials.Elements.GetValidIds())
    {
        const MaterialData<D> &data = materials.Elements[id];
        MaterialPackedData<D> pdata;
        if constexpr (D == D2)
        {
            pdata.ColorFactor = data.ColorFactor.ToLinear().Pack();
            pdata.Occluder = u32(data.Occluder);
            pdata.TexOffset = data.TexOffset;
            pdata.TexScale = data.TexScale;
            pdata.SamplerTex = Resources_CombineSamplerTexIntoId(data.Sampler, data.Texture);
        }
        else
        {
            pdata.EmissiveFactor = data.EmissiveFactor.ToLinear().rgb;
            pdata.TexOffset = data.TexOffset;
            pdata.TexScale = data.TexScale;
            pdata.AlbedoFactor = data.AlbedoFactor.Pack();
            pdata.MetallicFactor = data.MetallicFactor;
            pdata.RoughnessFactor = data.RoughnessFactor;
            pdata.OcclusionStrength = data.OcclusionStrength;
            pdata.NormalScale = data.NormalScale;
            for (u32 i = 0; i < TextureSlot_Count; ++i)
                pdata.SamplerTexs[i] = Resources_CombineSamplerTexIntoId(data.Samplers[i], data.Textures[i]);
        }

        sparse[id.Value] = pdata;
    }

    materials.Flags = 0;
    // NOTE(Isma): A resize here should not trigger
    uploadFromHost<MaterialPackedData<D>>(materials.Buffer, sparse);
}

template <Dimension D> static void uploadBounds()
{
    TKIT_LOG_DEBUG_IF(getData<D>().BoundingBoxes.Flags & StatusFlag_NeedsSync, "[ONYX][RESOURCES] Uploading {}D bounds",
                      u8(D));

    BoundsResourceData<D> &bounds = getData<D>().BoundingBoxes;
    if (!(bounds.Flags & StatusFlag_NeedsSync))
        return;

    TKit::StackArray<BoundsData<D>> sparse{};
    sparse.Resize(bounds.Elements.GetIds().GetSize());

    for (const ResourceId id : bounds.Elements.GetValidIds())
        sparse[id.Value] = bounds.Elements[id];

    bounds.Flags = 0;
    uploadFromHost<BoundsData<D>>(bounds.Buffer, sparse);
}

#ifdef TKIT_ENABLE_DEBUG_LOGS
template <typename Vertex> static bool anyMeshUploads(const MeshResourceData<Vertex> &data)
{
    for (const MeshPoolRecord<Vertex> &mpool : data.Pools)
        if (mpool.Flags & StatusFlag_NeedsSync)
            return true;
    return false;
}
#endif

template <Dimension D> static void upload(const SyncFlags flags)
{
    if (flags & SyncFlag_StaticMeshes)
    {
        TKIT_LOG_DEBUG_IF(anyMeshUploads(getData<D>().StaticMeshes), "[ONYX][RESOURCES] Uploading {}D static meshes",
                          u8(D));
        uploadMeshes(getData<D>().StaticMeshes);
    }

    if (flags & SyncFlag_ParametricMeshes)
    {
        TKIT_LOG_DEBUG_IF(anyMeshUploads(getData<D>().ParametricMeshes),
                          "[ONYX][RESOURCES] Uploading {}D parametric meshes", u8(D));
        uploadMeshes(getData<D>().ParametricMeshes);
    }

    if (flags & SyncFlag_Materials)
        uploadMaterials<D>();
}

void Resources_Sync(const SyncFlags flags)
{
    TKIT_BEGIN_INFO_CLOCK();
    TKIT_ASSERT(flags, "[ONYX][RESOURCES] Sync flags must not be zero");
    Graph::DeviceWaitIdle();
    if (flags & SyncFlag_Fonts)
    {
        TKIT_LOG_DEBUG_IF(anyMeshUploads(*s_FontData), "[ONYX][RESOURCES] Uploading fonts");
        uploadMeshes(*s_FontData);
    }

    if (flags & SyncFlag_Textures)
    {
        TKIT_LOG_DEBUG_IF(!s_Textures->ToDestroy.IsEmpty(), "[ONYX][RESOURCES] Destroying textures");
        for (const Texture handle : s_Textures->ToDestroy)
            Texture_Destroy(handle);
        s_Textures->ToDestroy.Clear();
    }
    if (flags & SyncFlag_Images)
    {
        TKIT_LOG_DEBUG_IF(!s_Images->ToDestroy.IsEmpty(), "[ONYX][RESOURCES] Destroying images");
        for (const Image handle : s_Images->ToDestroy)
            Image_Destroy(handle);
        s_Images->ToDestroy.Clear();
    }
    if (flags & SyncFlag_Samplers)
    {
        TKIT_LOG_DEBUG_IF(!s_Samplers->ToDestroy.IsEmpty(), "[ONYX][RESOURCES] Destroying samplers");
        for (const Sampler handle : s_Samplers->ToDestroy)
            Sampler_Destroy(handle);
        s_Samplers->ToDestroy.Clear();
    }

    upload<D2>(flags);
    upload<D3>(flags);

    // these here bc D3 may also request D2 bounds to be removed
    if (flags & (SyncFlag_StaticMeshes | SyncFlag_ParametricMeshes))
    {
        uploadBounds<D2>();
        uploadBounds<D3>();
    }

    Renderer_FlushAllContexts();
    TKIT_END_INFO_CLOCK(Milliseconds, "[ONYX][RESOURCES] Uploaded resources in {:.2f} milliseconds");
}

template Material Material_Register(const MaterialData<D2> &data);
template Material Material_Register(const MaterialData<D3> &data);

template void Material_Destroy<D2>(Material handle);
template void Material_Destroy<D3>(Material handle);

template void Material_Update(Material mesh, const MaterialData<D2> &data);
template void Material_Update(Material mesh, const MaterialData<D3> &data);

template DynamicMesh DynamicMesh_Register<D2>();
template DynamicMesh DynamicMesh_Register<D3>();

template DynamicMeshData<D2> &DynamicMesh_GetData(DynamicMesh mesh);
template DynamicMeshData<D3> &DynamicMesh_GetData(DynamicMesh mesh);

template u32 DynamicMesh_GetCount<D2>();
template u32 DynamicMesh_GetCount<D3>();

template void DynamicMesh_Destroy<D2>(DynamicMesh mesh);
template void DynamicMesh_Destroy<D3>(DynamicMesh mesh);

template StaticMesh ResourcePool_RegisterMesh(StaticMeshPool pool, const StaticMeshData<D2> &data);
template StaticMesh ResourcePool_RegisterMesh(StaticMeshPool pool, const StaticMeshData<D3> &data);

template void Mesh_Update(StaticMesh handle, const StaticMeshData<D2> &data);
template void Mesh_Update(StaticMesh handle, const StaticMeshData<D3> &data);

template ParametricMesh ResourcePool_RegisterMesh(ParametricMeshPool pool, const ParametricMeshData<D2> &data);
template ParametricMesh ResourcePool_RegisterMesh(ParametricMeshPool pool, const ParametricMeshData<D3> &data);

template void Mesh_Update(ParametricMesh handle, const ParametricMeshData<D2> &data);
template void Mesh_Update(ParametricMesh handle, const ParametricMeshData<D3> &data);

template ResourcePool ResourcePool_Create<D2>(ResourceType rtype, u32 maxVertices, u32 maxIndices);
template ResourcePool ResourcePool_Create<D3>(ResourceType rtype, u32 maxVertices, u32 maxIndices);

template void ResourcePool_Destroy<D2>(ResourcePool pool);
template void ResourcePool_Destroy<D3>(ResourcePool pool);

template void ResourcePool_Release<D2>(ResourcePool pool);
template void ResourcePool_Release<D3>(ResourcePool pool);

template StaticMeshData<D2> Mesh_GetDataStatic(StaticMesh handle);
template StaticMeshData<D3> Mesh_GetDataStatic(StaticMesh handle);

template ParametricMeshData<D2> Mesh_GetDataParametric(ParametricMesh handle);
template ParametricMeshData<D3> Mesh_GetDataParametric(ParametricMesh handle);

template ParametricShape Mesh_GetParametricShape<D2>(ParametricMesh handle);
template ParametricShape Mesh_GetParametricShape<D3>(ParametricMesh handle);

template const MaterialData<D2> &Material_GetData(Material handle);
template const MaterialData<D3> &Material_GetData(Material handle);

template GltfHandles Gltf_Register(StaticMeshPool meshPool, GltfData<D2> &resources);
template GltfHandles Gltf_Register(StaticMeshPool meshPool, GltfData<D3> &resources);

template TKit::Span<const ResourcePoolId> ResourcePool_GetIds<D2>(ResourceType rtype);
template TKit::Span<const ResourcePoolId> ResourcePool_GetIds<D3>(ResourceType rtype);

template u32 ResourcePool_GetResourceCount<D2>(ResourcePool pool);
template u32 ResourcePool_GetResourceCount<D3>(ResourcePool pool);

template MeshBuffers ResourcePool_GetMeshBuffers<D2>(ResourcePool pool);
template MeshBuffers ResourcePool_GetMeshBuffers<D3>(ResourcePool pool);

template bool IsResourceValid<D2>(Resource handle, ResourceType rtype);
template bool IsResourceValid<D3>(Resource handle, ResourceType rtype);

template bool IsResourcePoolValid<D2>(Handle handle, ResourceType rtype);
template bool IsResourcePoolValid<D3>(Handle handle, ResourceType rtype);

template u32 Resources_GetDistinctBatchDrawCount<D2>();
template u32 Resources_GetDistinctBatchDrawCount<D3>();

template MeshRange Mesh_GetRange<D2>(Resource handle);
template MeshRange Mesh_GetRange<D3>(Resource handle);

template Bounds Mesh_GetBounds<D2>(Resource mesh);
template Bounds Mesh_GetBounds<D3>(Resource mesh);

template const DefaultResources &Resources_CreateDefault<D2>(const DefaultResourcesOptions &opts);
template const DefaultResources &Resources_CreateDefault<D3>(const DefaultResourcesOptions &opts);

template const BoundsData<D2> &Bounds_GetData(Bounds bounds);
template const BoundsData<D3> &Bounds_GetData(Bounds bounds);

} // namespace Onyx
