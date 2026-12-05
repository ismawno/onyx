#pragma once

#ifndef ONYX_ENABLE_HOOKS
#    error "[ONYX] To include this file, the corresponding feature must be enabled in CMake with ONYX_ENABLE_HOOKS"
#endif

#include "onyx/core.hpp"
#include "onyx/handle.hpp"
#include "graph/shader.hpp"

namespace Onyx
{
enum HookStage : u8
{
    HookStage_Vertex,
    HookStage_Fragment,
    HookStage_Count,
};

enum HookInterp : u8
{
    HookInterp_Smooth,
    HookInterp_Flat,
    HookInterp_NoPerspective,
};

enum HookType : u8
{
    HookType_F32,
    HookType_F32V1 = HookType_F32,
    HookType_F32V2,
    HookType_F32V3,
    HookType_F32V4,

    HookType_I32,
    HookType_I32V1 = HookType_I32,
    HookType_I32V2,
    HookType_I32V3,
    HookType_I32V4,

    HookType_U32,
    HookType_U32V1 = HookType_U32,
    HookType_U32V2,
    HookType_U32V3,
    HookType_U32V4,
};

struct HookVarying
{
    TKit::TierString Name;
    HookType Type;
    HookInterp Interpolation;
};

struct HookSpecs
{
    TKit::Span<const HookVarying> Varyings{};
    TKit::StringView SearchPath{};
    TKit::TierPath CacheDirectory{};
};

struct HookShader
{
    Graph::Shader Shader = Graph::NullHandle;
    Graph::SpirvData Spirv{};
};

using HookShaderCombination = ten<HookShader, RenderPass_Count, Geometry_Count>;

template <Dimension D> Resource Hook_FromSource(HookStage stage, TKit::StringView source, const HookSpecs &specs = {});
template <Dimension D>
ONYX_NO_DISCARD Result<Resource> Hook_FromFile(HookStage stage, const TKit::TierPath &filepath,
                                               const HookSpecs &specs = {});

template <Dimension D> void Hook_UpdateFromSource(Resource hook, TKit::StringView source, const HookSpecs &specs = {});
template <Dimension D>
ONYX_NO_DISCARD Result<> Hook_UpdateFromFile(Resource hook, const TKit::TierPath &filepath,
                                             const HookSpecs &specs = {});

template <Dimension D> void Hook_Destroy(Resource hook);
template <Dimension D> HookStage Hook_GetStage(Resource hook);

using HookPrecompileOptions = ten<bool, RenderPass_Count, Geometry_Count>;

template <Dimension D> ONYX_NO_DISCARD Result<> Hook_Precompile(Resource hook, const HookPrecompileOptions &opts);
template <Dimension D> ONYX_NO_DISCARD Result<> Hook_Precompile(const Resource hook)
{
    HookPrecompileOptions opts;
    for (bool &b : opts)
        b = true;
    return Hook_Precompile<D>(hook, opts);
}
template <Dimension D>
ONYX_NO_DISCARD Result<> Hook_Precompile(const Resource hook, const RenderPass rpass, const Geometry geo)
{
    HookPrecompileOptions opts{};
    opts[rpass][geo] = true;
    return Hook_Precompile<D>(hook, opts);
}

const char *ToString(HookStage stage);
} // namespace Onyx
