#pragma once

#ifndef ONYX_ENABLE_HOOKS
#    error "[ONYX] To include this file, the corresponding feature must be enabled in CMake with ONYX_ENABLE_HOOKS"
#endif

#include "onyx/core.hpp"
#include "onyx/handle.hpp"
#include "graph/shader.hpp"

namespace Onyx
{
TKIT_REFLECT_DECLARE_ENUM(HookStage)
TKIT_YAML_SERIALIZE_DECLARE_ENUM(HookStage)
enum HookStage : u8
{
    HookStage_Vertex,
    HookStage_Fragment,
    HookStage_Count,
};

TKIT_REFLECT_DECLARE_ENUM(HookInterp)
TKIT_YAML_SERIALIZE_DECLARE_ENUM(HookInterp)
enum HookInterp : u8
{
    HookInterp_Smooth,
    HookInterp_Flat,
    HookInterp_NoPerspective,
};

TKIT_REFLECT_DECLARE_ENUM(HookType)
TKIT_YAML_SERIALIZE_DECLARE_ENUM(HookType)
enum HookType : u8
{
    HookType_F32,
    HookType_F32V2,
    HookType_F32V3,
    HookType_F32V4,

    HookType_I32,
    HookType_I32V2,
    HookType_I32V3,
    HookType_I32V4,

    HookType_U32,
    HookType_U32V2,
    HookType_U32V3,
    HookType_U32V4,
};

struct HookVarying
{
    TKIT_REFLECT_DECLARE(HookVarying)
    TKIT_YAML_SERIALIZE_DECLARE(HookVarying)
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

template <Dimension D> Hook Hook_FromSource(HookStage stage, TKit::StringView source, const HookSpecs &specs = {});
template <Dimension D>
ONYX_NO_DISCARD Result<Hook> Hook_FromFile(HookStage stage, const TKit::TierPath &filepath,
                                           const HookSpecs &specs = {});

template <Dimension D> void Hook_UpdateFromSource(Hook hook, TKit::StringView source, const HookSpecs &specs = {});
template <Dimension D>
ONYX_NO_DISCARD Result<> Hook_UpdateFromFile(Hook hook, const TKit::TierPath &filepath, const HookSpecs &specs = {});

template <Dimension D> void Hook_Destroy(Hook hook);
template <Dimension D> HookStage Hook_GetStage(Hook hook);

using HookPrecompileOptions = ten<bool, RenderPass_Count, Geometry_Count>;

template <Dimension D> ONYX_NO_DISCARD Result<> Hook_Precompile(Hook hook, const HookPrecompileOptions &opts);
template <Dimension D> ONYX_NO_DISCARD Result<> Hook_Precompile(const Hook hook)
{
    HookPrecompileOptions opts;
    for (bool &b : opts)
        b = true;
    return Hook_Precompile<D>(hook, opts);
}
template <Dimension D>
ONYX_NO_DISCARD Result<> Hook_Precompile(const Hook hook, const RenderPass rpass, const Geometry geo)
{
    HookPrecompileOptions opts{};
    opts[rpass][geo] = true;
    return Hook_Precompile<D>(hook, opts);
}

const char *ToString(HookStage stage);
} // namespace Onyx
