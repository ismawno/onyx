#include "pch.hpp"
#include "onyx/hook.hpp"
#include "core.hpp"
#include "resources.hpp"
#include "renderer.hpp"
#include "graph/shader.hpp"
#include "tkit/container/hive.hpp"
#include "tkit/filesystem/file.hpp"
#include "tkit/serialization/yaml/container.hpp"

#define ONYX_MAX_HOOKS (ONYX_MAX_VERTEX_HOOKS + ONYX_MAX_FRAGMENT_HOOKS)

namespace Onyx
{
static void destroyHookShader(ShaderBlob &sh)
{
    if (sh.Shader != Graph::NullHandle)
    {
        Graph::Shader_Destroy(sh.Shader);
        sh.Shader = Graph::NullHandle;
        TKit::TierAllocator *tier = TKit::GetTier();
        tier->Deallocate(scast<const void *>(sh.Spirv.Code), sh.Spirv.Size);
        sh.Spirv = Graph::SpirvData{};
    }
}
static void destroyShaders(ShaderCombination &comb)
{
    for (ShaderBlob &sh : comb)
        destroyHookShader(sh);
}
template <Dimension D> static void destroyShaders(ShaderCombination &comb, const ShaderCompileOptions &opts)
{
    for (u32 rpass = 0; rpass < RenderPass_Count; ++rpass)
        for (u32 geo = 0; geo < Geometry_Count; ++geo)
            if (opts.Variants[D - 2][rpass][geo])
                destroyHookShader(comb[rpass][geo]);
}

struct HookRecord
{
    TKit::TierString Source;
    TKit::TierString SearchPath;
    TKit::TierArray<HookVarying> Varyings;
    TKit::TierPath CacheDirectory;
    HookStage Stage;

    ShaderCombination VertexOrOpaque{};
    ShaderCombination Transparent{};

    template <Dimension D> void Reset(const ResourceId id, const ShaderCompileOptions &opts)
    {
        destroyShaders<D>(VertexOrOpaque, opts);
        destroyShaders<D>(Transparent, opts);

        const RenderState offset = Stage == HookStage_Vertex ? VertexHook_Offset : FragmentHook_Offset;
        Renderer_RemoveStaleHookPipelines<D>(opts, (id.Value + 1) << offset, Stage);
    }

    template <Dimension D> void Reset(const ResourceId id, const TKit::StringView source, const HookSpecs &specs)
    {
        Source = source;
        SearchPath = specs.SearchPath;
        Varyings = specs.Varyings;
        destroyShaders(VertexOrOpaque);
        destroyShaders(Transparent);

        const ShaderCompileOptions opts = ShaderCompileOptions::FullVariants<D>();
        const RenderState offset = Stage == HookStage_Vertex ? VertexHook_Offset : FragmentHook_Offset;
        Renderer_RemoveStaleHookPipelines<D>(opts, (id.Value + 1) << offset, Stage);
    }

    bool HasShader(const u32 rpass, const u32 geo) const
    {
        if (Stage == HookStage_Vertex)
            return VertexOrOpaque[rpass][geo].Shader != Graph::NullHandle;

        return VertexOrOpaque[rpass][geo].Shader != Graph::NullHandle &&
               Transparent[rpass][geo].Shader != Graph::NullHandle;
    }
};

struct HookData
{
    TKit::FixedArray<TKit::StaticHive<HookRecord, ONYX_MAX_HOOKS, ResourceId>, HookStage_Count> Hooks{};
#ifdef TKIT_ENABLE_ENSURE
    TKit::FixedArray<u32, HookStage_Count> Counts{};
#endif
};

#ifdef TKIT_ENABLE_ENSURE
static constexpr TKit::FixedArray<u32, HookStage_Count> s_MaxHooks{ONYX_MAX_VERTEX_HOOKS, ONYX_MAX_FRAGMENT_HOOKS};
#endif

static TKit::Storage<TKit::FixedArray<HookData, Dimension_Count>> s_Data{};

void Hook_Initialize()
{
    s_Data.Construct();
}
void Hook_Terminate()
{
    const auto justDoIt = [](const u32 dim, const HookStage stage) {
        for (HookRecord &hook : s_Data->At(dim).Hooks[stage])
        {
            destroyShaders(hook.VertexOrOpaque);
            destroyShaders(hook.Transparent);
        }
    };
    justDoIt(0, HookStage_Vertex);
    justDoIt(0, HookStage_Fragment);
    justDoIt(1, HookStage_Vertex);
    justDoIt(1, HookStage_Fragment);
    s_Data.Destruct();
}

template <Dimension D>
Hook Hook_FromSource(const HookStage stage, const TKit::StringView source, const HookSpecs &specs)
{
    HookData &data = s_Data->At(D - 2);
    // in debug youll see counts be max + 1 if this trips, its fine
    TKIT_ENSURE(data.Counts[stage]++ < s_MaxHooks[stage],
                "[ONYX][HOOK] Cannot create {}D shader hook of stage {} as there are already the maximum amount "
                "for this stage ({})",
                u8(D), ToString(stage), s_MaxHooks[stage]);

    const ResourceType rtype = stage == HookStage_Vertex ? Resource_VertexHook : Resource_FragmentHook;
    return Handle_CreateForResource(
        rtype, data.Hooks[stage].Insert(source, specs.SearchPath, specs.Varyings, specs.CacheDirectory, stage));
}

template <Dimension D>
Result<Hook> Hook_FromFile(const HookStage stage, const TKit::TierPath &filepath, const HookSpecs &specs)
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(filepath, "[ONYX][HOOK] Shader file '{}' does not exist",
                                       "[ONYX][HOOK] Expected a shader file at '{}', but found a directory");

    const auto res = TKit::ReadFile<TKit::StackString>(filepath);
    ONYX_RETURN_ERROR_IF(!res, Error_LoadFailed, "[ONYX][HOOK] Failed to load shader at '{}' with error: {}", filepath,
                         TKit::ToString(res.GetError()));

    return Hook_FromSource<D>(stage, *res, specs);
}

template <Dimension D> static HookRecord &getHook(const Hook handle)
{
    const ResourceType rtype = Handle_GetResourceType(handle);
    if (rtype == Resource_VertexHook)
    {
        ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_VertexHook);
        return s_Data->At(D - 2).Hooks[HookStage_Vertex][Handle_GetResourceId(handle)];
    }
    ONYX_CHECK_RESOURCE_HANDLE(handle, Resource_FragmentHook);
    return s_Data->At(D - 2).Hooks[HookStage_Fragment][Handle_GetResourceId(handle)];
}

template <Dimension D>
void Hook_UpdateFromSource(const Hook handle, const TKit::StringView source, const HookSpecs &specs)
{
    HookRecord &hook = getHook<D>(handle);
    hook.Reset<D>(Handle_GetResourceId(handle), source, specs);
}
template <Dimension D>
ONYX_NO_DISCARD Result<> Hook_UpdateFromFile(const Hook handle, const TKit::TierPath &filepath, const HookSpecs &specs)
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(filepath, "[ONYX][HOOK] Shader file '{}' does not exist",
                                       "[ONYX][HOOK] Expected an audio file at '{}', but found a directory");

    const auto res = TKit::ReadFile<TKit::StackString>(filepath);
    ONYX_RETURN_ERROR_IF(!res, Error_LoadFailed, "[ONYX][HOOK] Failed to load shader at '{}' with error: {}", filepath,
                         TKit::ToString(res.GetError()));

    Hook_UpdateFromSource<D>(handle, *res, specs);
    return Result<>::Ok();
}

template <Dimension D> void Hook_Destroy(const Hook handle)
{
    HookRecord &hook = getHook<D>(handle);
    destroyShaders(hook.VertexOrOpaque);
    destroyShaders(hook.Transparent);

    const ResourceType rtype = Handle_GetResourceType(handle);
    if (rtype == Resource_VertexHook)
        s_Data->At(D - 2).Hooks[HookStage_Vertex].Remove(Handle_GetResourceId(handle));
    else
        s_Data->At(D - 2).Hooks[HookStage_Fragment].Remove(Handle_GetResourceId(handle));
}

template <Dimension D> HookStage Hook_GetStage(const Hook handle)
{
    return getHook<D>(handle).Stage;
}

#define LOG_AND_RETURN_IF(cnd, ...)                                                                                    \
    if (cnd)                                                                                                           \
    {                                                                                                                  \
        TKIT_LOG_ERROR(__VA_ARGS__);                                                                                   \
        return;                                                                                                        \
    }

#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
template <Dimension D> ONYX_NO_DISCARD static Result<> writeCache(const HookRecord &hook, ShaderCompileInfo info)
{
    if (hook.CacheDirectory.IsEmpty())
        return Result<>::Ok();

    const usz key = Renderer_CreateHookCompilationKey<D>(hook.Source, hook.Stage, hook.Varyings);
    const HookCompileInfo *hinfo = info.HookInfo;
    TKIT_ASSERT(hinfo, "[ONYX][HOOK] HookInfo cannot be null!");

    const TKit::TierPath keyDir = hook.CacheDirectory / std::to_string(key);

    TKIT_ASSERT(hinfo->Dependencies, "[ONYX][HOOK] Dependencies cannot be null!");
    TKIT_RETURN_IF_FAILED(Renderer_WriteShaderCacheManifest(keyDir, *hinfo->Dependencies));

    const TKit::TierString dimName = D == D2 ? "2D" : "3D";
    const TKit::FixedArray<TKit::TierString, Geometry_Count> geoNames = {"circle", "static", "parametric", "dynamic",
                                                                         "glyph"};
    const TKit::FixedArray<TKit::TierString, RenderPass_Count> passNames = {"flat", "shaded", "shadow"};
    const bool isFrag = hook.Stage == HookStage_Fragment;
    for (u32 rpass = 0; rpass < RenderPass_Count; ++rpass)
        for (u32 geo = 0; geo < Geometry_Count; ++geo)
            if (hook.HasShader(rpass, geo) && info.Options.Variants[D - 2][rpass][geo])
            {
                const auto write = [&](const ShaderCombination &shaders, const char *suffix) -> Result<> {
                    const ShaderBlob &sh = shaders[rpass][geo];
                    const TKit::TierString name = geoNames[geo] + "-" + passNames[rpass] + "-" + dimName;
                    const TKit::TierPath filePath = keyDir / (name + suffix);
                    const auto res = TKit::WriteFile(filePath, sh.Spirv.Code, sh.Spirv.Size);
                    ONYX_RETURN_ERROR_IF(!res, Error_WriteFailed,
                                         "[ONYX][HOOK] Failed to write Spirv code at {} with error: {}", filePath,
                                         TKit::ToString(res.GetError()));
                    return Result<>::Ok();
                };

                TKIT_RETURN_IF_FAILED(write(hook.VertexOrOpaque, isFrag ? "-opaque" : ""));
                if (isFrag)
                {
                    TKIT_RETURN_IF_FAILED(write(hook.Transparent, "-transparent"));
                }
            }
    return Result<>::Ok();
}
#endif

template <Dimension D> ONYX_NO_DISCARD static Result<> readCache(HookRecord &hook, ShaderCompileOptions &opts)
{
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
    const bool canCompile = CanCompileNativeShaders();
#else
    const bool canCompile = false;
#endif
    TKIT_LOG_WARNING_IF(!canCompile,
                        "[ONYX][HOOK] Cannot compile native shaders because the native shaders path does "
                        "not exist, so dependencies will be ignored when trying to read the cache, as they "
                        "most likely reference native shaders");

    ONYX_GENERATE_ERROR_DIRECTORY_NOT_FOUND(hook.CacheDirectory,
                                            "[ONYX][HOOK] The cache directory at '{}' does not exist",
                                            "[ONYX][HOOK] The cache path at '{}' is a file, but expected a directory");

    const usz key = Renderer_CreateHookCompilationKey<D>(hook.Source, hook.Stage, hook.Varyings);
    const TKit::TierPath keyDir = hook.CacheDirectory / std::to_string(key);

    if (canCompile)
    {
        TKIT_RETURN_IF_FAILED(Renderer_ReadShaderCacheManifest(keyDir));
    }

    const TKit::TierString dimName = D == D2 ? "2D" : "3D";
    const TKit::FixedArray<TKit::TierString, Geometry_Count> geoNames = {"circle", "static", "parametric", "dynamic",
                                                                         "glyph"};
    const TKit::FixedArray<TKit::TierString, RenderPass_Count> passNames = {"flat", "shaded", "shadow"};
    const bool isFrag = hook.Stage == HookStage_Fragment;
    for (u32 rpass = 0; rpass < RenderPass_Count; ++rpass)
        for (u32 geo = 0; geo < Geometry_Count; ++geo)
        {
            const bool hasShader = hook.HasShader(rpass, geo);
            if (hasShader)
                opts.Variants[D - 2][rpass][geo] = false;
            else if (opts.Variants[D - 2][rpass][geo])
            {
                const auto read = [&](ShaderCombination &shaders, const char *suffix) -> Result<bool> {
                    ShaderBlob &sh = shaders[rpass][geo];
                    const TKit::TierString name = geoNames[geo] + "-" + passNames[rpass] + "-" + dimName;
                    const TKit::TierPath filePath = keyDir / (name + suffix);
                    const auto res = Renderer_ReadShaderFromCache(filePath, sh);
                    if (!canCompile)
                    {
                        TKIT_RETURN_ON_ERROR(res);
                    }
                    return bool(res);
                };

                bool succeeded = true;
                const auto res0 = read(hook.VertexOrOpaque, isFrag ? "-opaque" : "");
                TKIT_RETURN_ON_ERROR(res0);
                succeeded &= *res0;

                if (isFrag)
                {
                    const auto res1 = read(hook.Transparent, "-transparent");
                    TKIT_RETURN_ON_ERROR(res1);
                    succeeded &= *res1;
                }
                if (succeeded)
                    opts.Variants[D - 2][rpass][geo] = false;
            }
        }

    return Result<>::Ok();
}

template <Dimension D>
static Result<> hook_Precompile(HookRecord &hook, const u32 field, const HookPrecompileOptions &opts,
                                [[maybe_unused]] const bool removeStalePipelines = true)
{
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
    HookCompileInfo hinfo{};
    const RenderState offset = hook.Stage == HookStage_Vertex ? VertexHook_Offset : FragmentHook_Offset;
    hinfo.HookBitField = field << offset;
    hinfo.Stage = hook.Stage;
    hinfo.Varyings = hook.Varyings;
    hinfo.SearchPath = hook.SearchPath;
    hinfo.Source = hook.Source;
    hinfo.VertexOrOpaque = &hook.VertexOrOpaque;

    TKit::TierArray<ShaderDependency> deps{};
    hinfo.Dependencies = &deps;
    if (hook.Stage == HookStage_Fragment)
        hinfo.Transparent = &hook.Transparent;

    ShaderCompileInfo info{};

    ShaderCompileOptions &copts = info.Options;
    info.HookInfo = &hinfo;
    info.RemoveStalePipelines = removeStalePipelines;
#else
    ShaderCompileOptions copts{};
#endif
    copts.Variants[D - 2] = opts;

    if (hook.Stage == HookStage_Fragment)
        for (bool &b : copts.Variants[D - 2][RenderPass_Shadow])
            b = false;

    const auto cacheRes = readCache<D>(hook, copts);
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
    if (CanCompileNativeShaders())
    {
        const auto res = Renderer_CompileShaders(info);
        TKIT_RETURN_ON_ERROR(res);

        if (*res)
        {
            ONYX_LOG_RESULT_ERROR(writeCache<D>(hook, info));
        }
        return Result<>::Ok();
    }
#endif

    return cacheRes;
}

template <Dimension D> Result<> Hook_Precompile(const Hook handle, const HookPrecompileOptions &opts)
{
    HookRecord &hook = getHook<D>(handle);
    return hook_Precompile<D>(hook, Handle_GetResourceId(handle).Value + 1, opts);
}

static bool sameVaryings(const TKit::TierArray<HookVarying> &a, const TKit::TierArray<HookVarying> &b)
{
    if (a.GetSize() != b.GetSize())
        return false;
    for (u32 i = 0; i < a.GetSize(); ++i)
        if (a[i].Name != b[i].Name || a[i].Type != b[i].Type || a[i].Interpolation != b[i].Interpolation)
            return false;
    return true;
}

template <Dimension D>
HookShaders Hook_GetFromRenderState(const RenderPass rpass, const Geometry geo, const RenderState state)
{
    HookShaders shaders{};
    const u32 vfield = (state & VertexHook_Mask) >> VertexHook_Offset;
    const u32 ffield = (state & FragmentHook_Mask) >> FragmentHook_Offset;

    const auto precompileIfNeeded = [&](const HookStage stage, const u32 field) -> const HookRecord * {
        const ResourceId id{field - 1};
        HookRecord &hook = s_Data->At(D - 2).Hooks[stage][id];
        if (!hook.HasShader(rpass, geo))
        {
            HookPrecompileOptions opts{};
            opts[rpass][geo] = true;
            const auto res = hook_Precompile<D>(hook, field, opts, false);
            ONYX_LOG_RESULT_ERROR(res);
            if (!res)
                return nullptr;
        }
        return &hook;
    };

    const HookRecord *vhook = nullptr;
    if (vfield != 0)
    {
        vhook = precompileIfNeeded(HookStage_Vertex, vfield);
        if (vhook)
            shaders.Vertex = vhook->VertexOrOpaque[rpass][geo].Shader;
    }
    if (ffield != 0)
    {
        const HookRecord *fhook = precompileIfNeeded(HookStage_Fragment, ffield);

        const bool varyingsMatch =
            fhook && (fhook->Varyings.IsEmpty() ||
                      (vhook && shaders.Vertex != Graph::NullHandle && sameVaryings(vhook->Varyings, fhook->Varyings)));
        TKIT_LOG_WARNING_IF(
            !varyingsMatch,
            "[ONYX][HOOK] {}D fragment hook {} reads varyings that no vertex hook writes for this draw: the "
            "vertex hook is missing, failed to compile, or declares different varyings. The default fragment "
            "shader is used instead",
            u8(D), ffield - 1);
        if (varyingsMatch)
        {
            shaders.Opaque = fhook->VertexOrOpaque[rpass][geo].Shader;
            shaders.Transparent = fhook->Transparent[rpass][geo].Shader;
        }
    }
    return shaders;
}

template <Dimension D> void hook_ResetAll(const ShaderCompileOptions &opts)
{
    for (auto &hooks : s_Data->At(D - 2).Hooks)
        for (const ResourceId id : hooks.GetValidIds())
            hooks[id].Reset<D>(id, opts);
}

void Hook_ResetAll(const ShaderCompileOptions &opts)
{
    hook_ResetAll<D2>(opts);
    hook_ResetAll<D3>(opts);
}

template <Dimension D> bool vertexHook_IsResourceValid(const ResourceId id)
{
    return s_Data->At(D - 2).Hooks[HookStage_Vertex].Contains(id);
}
template <Dimension D> bool fragmentHook_IsResourceValid(const ResourceId id)
{
    return s_Data->At(D - 2).Hooks[HookStage_Fragment].Contains(id);
}

const char *ToString(const HookStage stage)
{
    switch (stage)
    {
    case HookStage_Vertex:
        return "HookStage_Vertex";
    case HookStage_Fragment:
        return "HookStage_Fragment";
    default:
        TKIT_FATAL("[ONYX][HOOK] Unrecognized shader hook stage {}", u8(stage));
        return "Unknown";
    }
}
template Hook Hook_FromSource<D2>(HookStage stage, TKit::StringView source, const HookSpecs &specs);
template Hook Hook_FromSource<D3>(HookStage stage, TKit::StringView source, const HookSpecs &specs);

template Result<Hook> Hook_FromFile<D2>(HookStage stage, const TKit::TierPath &filepath, const HookSpecs &specs);
template Result<Hook> Hook_FromFile<D3>(HookStage stage, const TKit::TierPath &filepath, const HookSpecs &specs);

template void Hook_UpdateFromSource<D2>(Hook hook, TKit::StringView source, const HookSpecs &specs);
template void Hook_UpdateFromSource<D3>(Hook hook, TKit::StringView source, const HookSpecs &specs);

template Result<> Hook_UpdateFromFile<D2>(Hook hook, const TKit::TierPath &filepath, const HookSpecs &specs);
template Result<> Hook_UpdateFromFile<D3>(Hook hook, const TKit::TierPath &filepath, const HookSpecs &specs);

template Result<> Hook_Precompile<D2>(Hook handle, const HookPrecompileOptions &opts);
template Result<> Hook_Precompile<D3>(Hook handle, const HookPrecompileOptions &opts);

template void Hook_Destroy<D2>(Hook handle);
template void Hook_Destroy<D3>(Hook handle);

template bool vertexHook_IsResourceValid<D2>(ResourceId id);
template bool vertexHook_IsResourceValid<D3>(ResourceId id);

template bool fragmentHook_IsResourceValid<D2>(ResourceId id);
template bool fragmentHook_IsResourceValid<D3>(ResourceId id);

template HookShaders Hook_GetFromRenderState<D2>(RenderPass rpass, Geometry geo, RenderState state);
template HookShaders Hook_GetFromRenderState<D3>(RenderPass rpass, Geometry geo, RenderState state);

template HookStage Hook_GetStage<D2>(Hook handle);
template HookStage Hook_GetStage<D3>(Hook handle);
} // namespace Onyx
