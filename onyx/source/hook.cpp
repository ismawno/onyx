#include "pch.hpp"
#include "onyx/hook.hpp"
#include "resources.hpp"
#include "renderer.hpp"
#include "graph/shader.hpp"
#include "tkit/container/hive.hpp"
#include "tkit/filesystem/file.hpp"
#include "tkit/serialization/yaml/container.hpp"

#define ONYX_MAX_HOOKS (ONYX_MAX_VERTEX_HOOKS + ONYX_MAX_FRAGMENT_HOOKS)

namespace Onyx
{
static void destroyHookShader(HookShader &sh)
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
static void destroyShaders(HookShaderCombination &comb)
{
    for (HookShader &sh : comb)
        destroyHookShader(sh);
}
template <Dimension D> static void destroyShaders(HookShaderCombination &comb, const ShaderCompileOptions &opts)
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

    HookShaderCombination VertexOrOpaque{};
    HookShaderCombination Transparent{};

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

template <Dimension D> static void writeCache(const HookRecord &hook, const ShaderCompileInfo &info)
{
    if (hook.CacheDirectory.IsEmpty())
        return;

    const HookCompileInfo *hinfo = info.HookInfo;
    TKIT_ASSERT(hinfo, "[ONYX][HOOK] HookInfo cannot be null!");

    const usz key = Renderer_CreateCompilationKey<D>(*hinfo);
    const TKit::TierPath keyDir = hook.CacheDirectory / std::to_string(key);

    const auto cres = TKit::CreateDirectories(keyDir);
    LOG_AND_RETURN_IF(!cres, "[ONYX][HOOK] Failed to create cache key directory at {} with error: {}", keyDir,
                      TKit::ToString(cres.GetError()));

    TKit::YamlTree tree{};
    const TKit::TierPath manifest = keyDir / "manifest.yaml";
    if (TKit::PathExists(manifest))
    {
        const auto treeRes = TKit::YamlTree::FromFile(manifest);
        LOG_AND_RETURN_IF(!treeRes, "[ONYX][HOOK] Failed to load existing manifest file at {} with error: {}", manifest,
                          treeRes.GetError());
        tree = *treeRes;
    }

    TKit::YamlNode root = tree.GetRoot();
    TKit::YamlNode yamlDeps = root["Dependencies"];

    TKIT_ASSERT(hinfo->Dependencies, "[ONYX][HOOK] Dependencies cannot be null!");
    for (const HookDependency &dep : *hinfo->Dependencies)
        yamlDeps[dep.Path.GetString()] << dep.Hash;

    const auto wmRes = tree.ToFile(manifest);
    TKIT_LOG_ERROR_IF(!wmRes, "[ONYX][HOOK] Failed to write updated manifest at {} with error: {}", manifest,
                      TKit::ToString(wmRes.GetError()));

    const TKit::TierString dimName = D == D2 ? "2D" : "3D";
    const TKit::FixedArray<TKit::TierString, Geometry_Count> geoNames = {"circle", "static", "parametric", "dynamic",
                                                                         "glyph"};
    const TKit::FixedArray<TKit::TierString, RenderPass_Count> passNames = {"flat", "shaded", "shadow"};
    for (u32 rpass = 0; rpass < RenderPass_Count; ++rpass)
        for (u32 geo = 0; geo < Geometry_Count; ++geo)
            if (hook.HasShader(rpass, geo) && info.Options.Variants[D - 2][rpass][geo])
            {
                const HookShader &sh = hook.VertexOrOpaque[rpass][geo];
                const bool isFrag = hook.Stage == HookStage_Fragment;

                const TKit::TierString name = geoNames[geo] + "-" + passNames[rpass] + "-" + dimName;
                const char *suffix = isFrag ? "-opaque" : "";

                TKit::TierPath filePath = keyDir / (name + suffix);
                auto wfRes = TKit::WriteFile(filePath, sh.Spirv.Code, sh.Spirv.Size);
                LOG_AND_RETURN_IF(!wfRes, "[ONYX][HOOK] Failed to write Spirv code at {} with error: {}", filePath,
                                  TKit::ToString(wfRes.GetError()));

                if (isFrag)
                {
                    const HookShader &tsh = hook.Transparent[rpass][geo];
                    filePath = keyDir / (name + "-transparent");
                    wfRes = TKit::WriteFile(filePath, tsh.Spirv.Code, tsh.Spirv.Size);
                    LOG_AND_RETURN_IF(!wfRes, "[ONYX][HOOK] Failed to write Spirv code at {} with error: {}", filePath,
                                      TKit::ToString(wfRes.GetError()));
                }
            }
}

template <Dimension D> static void readCache(HookRecord &hook, ShaderCompileInfo &info)
{
    if (!TKit::PathExists(hook.CacheDirectory))
        return;

    TKIT_ASSERT(info.HookInfo, "[ONYX][HOOK] HookInfo cannot be null!");
    const usz key = Renderer_CreateCompilationKey<D>(*info.HookInfo);
    const TKit::TierPath keyDir = hook.CacheDirectory / std::to_string(key);
    const TKit::TierPath manifest = keyDir / "manifest.yaml";

    if (!TKit::PathExists(manifest))
        return;

    const auto treeRes = TKit::YamlTree::FromFile(manifest);
    LOG_AND_RETURN_IF(!treeRes, "[ONYX][HOOK] Failed to load existing manifest file at {} with error: {}", manifest,
                      treeRes.GetError());

    const TKit::YamlTree &tree = *treeRes;
    const TKit::ConstYamlNode root = tree.GetRoot();
    LOG_AND_RETURN_IF(
        !root.HasChild("Dependencies"),
        "[ONYX][HOOK] Failed to load dependencies from manifest: the key 'Dependencies' is missing: root - {}",
        TKit::YamlDescribeNode(root));

    const TKit::ConstYamlNode yamlDeps = root["Dependencies"];

    const auto removeKeyDir = [&] {
        [[maybe_unused]] const auto remRes = TKit::RemoveAll(keyDir);
        TKIT_LOG_ERROR_IF(!remRes, "[ONYX][HOOK] Failed to remove stale cache at {} with error: {}", keyDir,
                          TKit::ToString(remRes.GetError()));
    };
    for (const TKit::ConstYamlNode entry : yamlDeps)
    {
        const TKit::StackArray path = entry.GetKey();
        usz hash;
        LOG_AND_RETURN_IF(!entry.TryRead(hash), "[ONYX][HOOK] Failed to read hash - {} - {}",
                          TKit::YamlGeneratePath(entry), TKit::YamlDescribeNode(entry));

        const auto res = TKit::ReadFile(path);
        if (!res)
        {
            removeKeyDir();
            return;
        }

        const usz actualHash = TKit::Hash(*res);
        if (hash != actualHash)
        {
            removeKeyDir();
            return;
        }
    }

    const TKit::TierString dimName = D == D2 ? "2D" : "3D";
    const TKit::FixedArray<TKit::TierString, Geometry_Count> geoNames = {"circle", "static", "parametric", "dynamic",
                                                                         "glyph"};
    const TKit::FixedArray<TKit::TierString, RenderPass_Count> passNames = {"flat", "shaded", "shadow"};
    ShaderCompileOptions &opts = info.Options;

    TKit::TierAllocator *tier = TKit::GetTier();
    for (u32 rpass = 0; rpass < RenderPass_Count; ++rpass)
        for (u32 geo = 0; geo < Geometry_Count; ++geo)
        {
            const bool hasShader = hook.HasShader(rpass, geo);
            if (hasShader)
                opts.Variants[D - 2][rpass][geo] = false;
            else if (opts.Variants[D - 2][rpass][geo])
            {
                HookShader &sh = hook.VertexOrOpaque[rpass][geo];
                const bool isFrag = hook.Stage == HookStage_Fragment;

                const TKit::TierString name = geoNames[geo] + "-" + passNames[rpass] + "-" + dimName;
                const char *suffix = isFrag ? "-opaque" : "";

                TKit::TierPath filePath = keyDir / (name + suffix);
                const auto rfRes = TKit::ReadFile(filePath);
                if (!rfRes)
                    continue;

                const auto isSpirv = [&](const TKit::TierString &contents) {
                    constexpr u32 SpirvMagic = 0x07230203;
                    const void *data = contents.GetData();
                    const u32 size = u32(contents.GetBytes());
                    if (size < 5 * sizeof(u32) || size % sizeof(u32) != 0)
                    {
                        TKIT_LOG_ERROR("[ONYX][HOOK] Failed to load cached shader: File at {} is not spirv", filePath);
                        return false;
                    }
                    u32 magic;
                    std::memcpy(&magic, data,
                                sizeof(u32)); // memcpy: the file buffer has no alignment guarantee for a u32 read
                    return magic == SpirvMagic;
                };

                const auto copySpirv = [&](HookShader &shader, const TKit::TierString &contents) {
                    void *mem = tier->Allocate(contents.GetBytes());
                    TKit::ForwardCopy(mem, contents.GetData(), contents.GetBytes());
                    shader.Spirv = {scast<const u32 *>(mem), contents.GetBytes()};
                    shader.Shader = Graph::Shader_Create(shader.Spirv);
                    return true;
                };

                if (isFrag)
                {
                    HookShader &tsh = hook.Transparent[rpass][geo];
                    filePath = keyDir / (name + "-transparent");
                    const auto trRes = TKit::ReadFile(filePath);
                    if (!trRes)
                        continue;

                    if (isSpirv(*rfRes) && isSpirv(*trRes))
                    {
                        copySpirv(sh, *rfRes);
                        copySpirv(tsh, *trRes);
                    }
                    else
                        continue;
                }
                else if (isSpirv(*rfRes))
                    copySpirv(sh, *rfRes);
                else
                    continue;

                opts.Variants[D - 2][rpass][geo] = false;
            }
        }
}

template <Dimension D>
static Result<> hook_Precompile(HookRecord &hook, const u32 field, const HookPrecompileOptions &opts,
                                const bool removeStalePipelines = true)
{
    ShaderCompileInfo info{};
    ShaderCompileOptions &copts = info.Options;
    copts.Variants[D - 2] = opts;

    if (hook.Stage == HookStage_Fragment)
        for (bool &b : copts.Variants[D - 2][RenderPass_Shadow])
            b = false;

    HookCompileInfo hinfo{};
    const RenderState offset = hook.Stage == HookStage_Vertex ? VertexHook_Offset : FragmentHook_Offset;
    hinfo.HookBitField = field << offset;
    hinfo.Stage = hook.Stage;
    hinfo.Varyings = hook.Varyings;
    hinfo.SearchPath = hook.SearchPath;
    hinfo.Source = hook.Source;
    hinfo.VertexOrOpaque = &hook.VertexOrOpaque;
    TKit::TierArray<HookDependency> deps{};
    hinfo.Dependencies = &deps;

    if (hook.Stage == HookStage_Fragment)
        hinfo.Transparent = &hook.Transparent;

    info.HookInfo = &hinfo;
    info.RemoveStalePipelines = removeStalePipelines;

    readCache<D>(hook, info);
    const auto res = Renderer_CompileShaders(info);
    TKIT_RETURN_ON_ERROR(res);

    if (*res)
        writeCache<D>(hook, info);
    return Result<>::Ok();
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
