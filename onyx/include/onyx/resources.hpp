#pragma once

#include "onyx/handle.hpp"
#include "onyx/image.hpp"
#include "onyx/mesh.hpp"
#include "onyx/gltf.hpp"
#include "onyx/font.hpp"
#include "onyx/material.hpp"
#ifdef ONYX_ENABLE_AUDIO
#    include "onyx/audio.hpp"
#endif

namespace Onyx
{
using SyncFlags = u8;
enum SyncFlagBit : SyncFlags
{
    SyncFlag_StaticMeshes = 1U << 0,
    SyncFlag_ParametricMeshes = 1U << 1,
    // doesnt actually upload anything to the gpu, but it is needed so that sync triggers a reflush of all contexts and
    // instance data arrays have enough space to index into the new dynamic mesh slot
    SyncFlag_DynamicMeshes = 1U << 2,
    //
    SyncFlag_Materials = 1U << 3,
    SyncFlag_Fonts = 1U << 4,
    SyncFlag_Samplers = 1U << 5,
    SyncFlag_Images = 1U << 6,
    SyncFlag_Textures = 1U << 7,
    SyncFlag_All = TKIT_U8_MAX,
};

template <Dimension D> struct SpecificDefaultResources;

template <> struct SpecificDefaultResources<D2>
{
    StaticMeshPool StaticPool = NullHandle;
    ParametricMeshPool ParametricPool = NullHandle;

    StaticMesh Triangle = NullHandle;
    StaticMesh Quad = NullHandle;

    ParametricMesh Stadium = NullHandle;
    ParametricMesh RoundedRect = NullHandle;
};

template <> struct SpecificDefaultResources<D3>
{
    StaticMeshPool StaticPool = NullHandle;
    ParametricMeshPool ParametricPool = NullHandle;

    StaticMesh Triangle = NullHandle;
    StaticMesh Quad = NullHandle;
    StaticMesh Box = NullHandle;
    StaticMesh Sphere = NullHandle;
    StaticMesh Cylinder = NullHandle;

    ParametricMesh Stadium = NullHandle;
    ParametricMesh RoundedRect = NullHandle;
    ParametricMesh Capsule = NullHandle;
    ParametricMesh RoundedBox = NullHandle;
    ParametricMesh Torus = NullHandle;
};

struct DefaultResources
{
    FontPool FontPool = NullHandle;

    Font Font = NullHandle;
    Sampler Sampler = NullHandle;

    SpecificDefaultResources<D2> Resources2;
    SpecificDefaultResources<D3> Resources3;

    template <Dimension D> constexpr const SpecificDefaultResources<D> &GetResources() const
    {
        if constexpr (D == D2)
            return Resources2;
        else
            return Resources3;
    }
    template <Dimension D> constexpr SpecificDefaultResources<D> &GetResources()
    {
        if constexpr (D == D2)
            return Resources2;
        else
            return Resources3;
    }
};

template <Dimension D> struct SpecificDefaultResourcesOptions;

template <> struct SpecificDefaultResourcesOptions<D2>
{
    StaticMeshPool StaticPool = NullHandle;
    ParametricMeshPool ParametricPool = NullHandle;

    StaticMeshData<D2> TriangleData = Mesh_CreateTriangleData<D2>();
    StaticMeshData<D2> QuadData = Mesh_CreateQuadData<D2>();

    ParametricMeshData<D2> StadiumData = Mesh_CreateStadiumData<D2>();
    ParametricMeshData<D2> RoundedRectData = Mesh_CreateRoundedRectData<D2>();

    u32 MaxVerticesStaticPool = 6000;
    u32 MaxIndicesStaticPool = 10000;

    u32 MaxVerticesParametricPool = 6000;
    u32 MaxIndicesParametricPool = 10000;
};
template <> struct SpecificDefaultResourcesOptions<D3>
{
    StaticMeshPool StaticPool = NullHandle;
    ParametricMeshPool ParametricPool = NullHandle;

    StaticMeshData<D3> TriangleData = Mesh_CreateTriangleData<D3>();
    StaticMeshData<D3> QuadData = Mesh_CreateQuadData<D3>();
    StaticMeshData<D3> BoxData = Mesh_CreateBoxData();
    StaticMeshData<D3> SphereData = Mesh_CreateSphereData();
    StaticMeshData<D3> CylinderData = Mesh_CreateCylinderData();

    ParametricMeshData<D3> StadiumData = Mesh_CreateStadiumData<D3>();
    ParametricMeshData<D3> RoundedRectData = Mesh_CreateRoundedRectData<D3>();
    ParametricMeshData<D3> CapsuleData = Mesh_CreateCapsuleData();
    ParametricMeshData<D3> RoundedBoxData = Mesh_CreateRoundedBoxData();
    ParametricMeshData<D3> TorusData = Mesh_CreateTorusData();

    u32 MaxVerticesStaticPool = 12000;
    u32 MaxIndicesStaticPool = 30000;

    u32 MaxVerticesParametricPool = 12000;
    u32 MaxIndicesParametricPool = 30000;
};

constexpr CodePoint CodePoint_ArrowDown = 0x25BC;
constexpr CodePoint CodePoint_ArrowRight = 0x25B6;
constexpr CodePoint CodePoint_Bullet = 0x2022;
constexpr CodePoint CodePoint_Cross = 0x2715;

struct DefaultResourcesOptions
{
#ifdef ONYX_INCLUDE_DEFAULT_FONT
    DefaultResourcesOptions() : FontOpts{}
    {
        FontOpts.CharSet.LoadBlock(UnicodeBlocks.ASCII);
        FontOpts.CharSet.Load(CodePoint_ArrowDown);
        FontOpts.CharSet.Load(CodePoint_ArrowRight);
        FontOpts.CharSet.Load(CodePoint_Bullet);
        FontOpts.CharSet.Load(CodePoint_Cross);
    }
#endif
    FontPool FontPool = NullHandle;
    Font DefaultFont = NullHandle; // If null, will load default font if enabled

    u32 MaxVerticesFontPool = ONYX_POSSIBLE_FONT_POOL_VERTICES;
    u32 MaxIndicesFontPool = ONYX_POSSIBLE_FONT_POOL_INDICES;

    SamplerData SamplerData{};
#ifdef ONYX_INCLUDE_DEFAULT_FONT
    FontLoadOptions FontOpts;
#endif

    SpecificDefaultResourcesOptions<D2> Options2;
    SpecificDefaultResourcesOptions<D3> Options3;

    template <Dimension D> constexpr const SpecificDefaultResourcesOptions<D> &GetOptions() const
    {
        if constexpr (D == D2)
            return Options2;
        else
            return Options3;
    }
};
} // namespace Onyx

namespace Onyx
{
// function naming conventions here change a bit to always be preceded by the resource they are affecting. this is done
// locally here (and in other resource-related headers) because i find it easier in these specific instances to find and
// organize the functions named this way NOTE(Isma): No way to create/use buffers in onyx yet through this api

// the main difference from onyx and graph handles is that graph handles are just loose resources not bound to anything
// upon creation. onyx resource handles however are already bound and ready to use directly, by attaching the
// texture/sampler handle to a material or a context directly

Sampler Sampler_Create(const SamplerData &data = {});
// requires a call to Sync() for materials in case any of them referenced the sampler
void Sampler_Destroy(Sampler sampler);
//
void Sampler_Update(Sampler sampler, const SamplerData &data);
void Sampler_Release(Sampler sampler);

Image Image_Create(const ImageData &data);
void Image_Destroy(Image image);
void Image_Release(Image image);
void Image_Update(Image image, const ImageData &data);

// TODO(Isma): Add options for the texture: mips, array layers, etc
// if view is u32 max, a new view is created from the image
Texture Texture_Create(Image image, u32 viewIndex = TKIT_U32_MAX);

// requires a call to Sync() for materials in case any of them referenced the texture
void Texture_Destroy(Texture texture);
void Texture_Update(Texture texture, Image image, u32 viewIndex = TKIT_U32_MAX);
void Texture_Release(Texture texture);

template <Dimension D> const BoundsData<D> &Bounds_GetData(Bounds bounds);

template <Dimension D> ResourcePool ResourcePool_Create(ResourceType rtype, u32 maxVertices, u32 maxIndices);
template <Dimension D> void ResourcePool_Destroy(ResourcePool pool);
template <Dimension D> void ResourcePool_Release(ResourcePool pool);
template <Dimension D> StaticMesh ResourcePool_RegisterMesh(StaticMeshPool pool, const StaticMeshData<D> &data);
template <Dimension D>
ParametricMesh ResourcePool_RegisterMesh(ParametricMeshPool pool, const ParametricMeshData<D> &data);
template <Dimension D> u32 ResourcePool_GetResourceCount(ResourcePool pool);

FontPool FontPool_Create(u32 maxVertices, u32 maxIndices);
void FontPool_Destroy(FontPool pool);
void FontPool_Release(FontPool pool);
Font FontPool_RegisterFont(FontPool pool, const FontData &data);
u32 FontPool_GetFontCount(FontPool pool);
u32 FontPool_GetGlyphCount(FontPool pool);
// no way to update fonts bc they are amalgamated withing their pool. would require the new font to be the exact same
// size as the old one, which is not pragmatic at all

template <Dimension D> void Mesh_Update(StaticMesh mesh, const StaticMeshData<D> &data);
template <Dimension D> void Mesh_Update(ParametricMesh mesh, const ParametricMeshData<D> &data);
template <Dimension D> MeshRange Mesh_GetRange(Resource mesh);
template <Dimension D> Bounds Mesh_GetBounds(Resource mesh);

template <Dimension D> StaticMeshData<D> Mesh_GetDataStatic(StaticMesh statMesh);
template <Dimension D> ParametricMeshData<D> Mesh_GetDataParametric(ParametricMesh paramMesh);
template <Dimension D> ParametricShape Mesh_GetParametricShape(ParametricMesh paramMesh);

template <Dimension D> DynamicMesh DynamicMesh_Register();
template <Dimension D> void DynamicMesh_Destroy(DynamicMesh mesh);
template <Dimension D> DynamicMeshData<D> &DynamicMesh_GetData(DynamicMesh mesh);
template <Dimension D> u32 DynamicMesh_GetCount();

template <Dimension D> Material Material_Register(const MaterialData<D> &data = {});
template <Dimension D> void Material_Update(Material material, const MaterialData<D> &data);
template <Dimension D> void Material_Destroy(Material material);
template <Dimension D> const MaterialData<D> &Material_GetData(Material material);

template <Dimension D> GltfHandles Gltf_Register(StaticMeshPool meshPool, GltfData<D> &data);

const FontInfo &Font_GetInfo(Font font);
Texture Font_GetAtlas(Font font);
GlyphMesh Font_GetGlyph(Font font, CodePoint codePoint);
inline bool Font_HasGlyph(const Font font, const CodePoint codePoint)
{
    return Font_GetGlyph(font, codePoint) != NullHandle;
}
MeshRange Font_GetRange(Font font);

Font Glyph_GetFont(GlyphMesh glyph);
const GlyphData &Glyph_GetData(GlyphMesh glyph);
MeshRange Glyph_GetRange(GlyphMesh glyph);

template <Dimension D> const DefaultResources &Resources_CreateDefault(const DefaultResourcesOptions &opts = {});
const DefaultResources &Resources_CreateDefault(const DefaultResourcesOptions &opts = {});
const DefaultResources &Resources_GetDefault();

template <Dimension D> bool IsResourceValid(Resource handle, ResourceType rtype = Resource_None);
template <Dimension D> bool IsResourcePoolValid(Handle handle, ResourceType rtype = Resource_None);

bool IsResourceValid(Resource handle, ResourceType rtype = Resource_None);
bool IsResourcePoolValid(Handle handle, ResourceType rtype = Resource_None);

void Resources_Sync(SyncFlags flags);

} // namespace Onyx
