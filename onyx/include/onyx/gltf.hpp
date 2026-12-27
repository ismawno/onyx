#pragma once

#include "onyx/mesh.hpp"
#include "onyx/material.hpp"
#include "onyx/image.hpp"
#include "tkit/container/tier_array.hpp"

namespace Onyx
{
struct SamplerData
{
    TKIT_REFLECT_DECLARE(SamplerData)
    TKIT_YAML_SERIALIZE_DECLARE(SamplerData)
    Graph::SamplerMode Mode = Graph::SamplerMode_Linear;

    Graph::Filter MagFilter = Graph::Filter_Linear;
    Graph::Filter MinFilter = Graph::Filter_Linear;

    Graph::Wrap WrapU = Graph::Wrap_Repeat;
    Graph::Wrap WrapV = Graph::Wrap_Repeat;
    Graph::Wrap WrapW = Graph::Wrap_Repeat;
};
struct GltfHandles
{
    TKit::TierArray<StaticMesh> StaticMeshes{};
    TKit::TierArray<Material> Materials{};
    TKit::TierArray<Sampler> Samplers{};
    TKit::TierArray<Texture> Textures{};
};

template <Dimension D> struct GltfData
{
    TKit::TierArray<StaticMeshData<D>> StaticMeshes{};

    // here texture handles inside materials refer to the Images attribute in GltfData, not to any real Resource
    // handle!! AddGltfResouces modifies this material data so that it actually points to real textures (thats why it is
    // taken as a non-const lvalue)
    TKit::TierArray<MaterialData<D>> Materials{};
    TKit::TierArray<SamplerData> Samplers{};
    TKit::TierArray<ImageData> Images{};
};

#ifdef ONYX_ENABLE_GLTF_LOAD
using LoadGltfDataFlags = u8;
enum LoadGltfDataFlagBit : LoadGltfDataFlags
{
    LoadGltfDataFlag_ForceRGBA = 1U << 0,
};
template <Dimension D>
ONYX_NO_DISCARD Result<GltfData<D>> Gltf_LoadDataFromFile(const TKit::TierPath &filepath, LoadGltfDataFlags flags = 0);
#endif

} // namespace Onyx
