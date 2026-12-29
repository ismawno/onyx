#pragma once

#include "onyx/alias.hpp"
#include "onyx/dimension.hpp"
#include "onyx/instance.hpp"
#include "graph/execution.hpp"
#include "graph/input.hpp"
#include "tkit/multiprocessing/task_manager.hpp"
#include "tkit/utils/limits.hpp"
#include "tkit/container/fixed_array.hpp"
#include "tkit/container/tier_array.hpp"
#include "tkit/utils/result.hpp"

#define ONYX_NO_DISCARD TKIT_NO_DISCARD

#define ONYX_LOG_RESULT(fun, result) fun(!result, "{}", result.GetError().ToString())
#define ONYX_LOG_EXPRESSION(fun, expression)                                                                           \
    if (const auto __onyx_result = (expression); !__onyx_result)                                                       \
    fun("{}", __onyx_result.GetError().ToString())

#ifdef TKIT_ENABLE_DEBUG_LOGS
#    define ONYX_LOG_RESULT_DEBUG(result) ONYX_LOG_RESULT(TKIT_LOG_DEBUG_IF, (result))
#    define ONYX_LOG_EXPRESSION_DEBUG(expression) ONYX_LOG_EXPRESSION(TKIT_LOG_DEBUG, (expression))
#else
#    define ONYX_LOG_RESULT_DEBUG(result) TKIT_UNUSED(result)
#    define ONYX_LOG_EXPRESSION_DEBUG(expression) expression
#endif

#ifdef TKIT_ENABLE_INFO_LOGS
#    define ONYX_LOG_RESULT_INFO(result) ONYX_LOG_RESULT(TKIT_LOG_INFO_IF, (result))
#    define ONYX_LOG_EXPRESSION_INFO(expression) ONYX_LOG_EXPRESSION(TKIT_LOG_INFO, (expression))
#else
#    define ONYX_LOG_RESULT_INFO(result) TKIT_UNUSED(result)
#    define ONYX_LOG_EXPRESSION_INFO(expression) expression
#endif

#ifdef TKIT_ENABLE_WARNING_LOGS
#    define ONYX_LOG_RESULT_WARNING(result) ONYX_LOG_RESULT(TKIT_LOG_WARNING_IF, (result))
#    define ONYX_LOG_EXPRESSION_WARNING(expression) ONYX_LOG_EXPRESSION(TKIT_LOG_WARNING, (expression))
#else
#    define ONYX_LOG_RESULT_WARNING(result) TKIT_UNUSED(result)
#    define ONYX_LOG_EXPRESSION_WARNING(expression) expression
#endif

#ifdef TKIT_ENABLE_ERROR_LOGS
#    define ONYX_LOG_RESULT_ERROR(result) ONYX_LOG_RESULT(TKIT_LOG_ERROR_IF, (result))
#    define ONYX_LOG_EXPRESSION_ERROR(expression) ONYX_LOG_EXPRESSION(TKIT_LOG_ERROR, (expression))
#else
#    define ONYX_LOG_RESULT_ERROR(result) TKIT_UNUSED(result)
#    define ONYX_LOG_EXPRESSION_ERROR(expression) expression
#endif

#define ONYX_CHECK_RESULT(expression) Onyx::CheckResult(expression)

#ifndef ONYX_MAX_HOOK_OUTPUTS
#    define ONYX_MAX_HOOK_OUTPUTS 5
#endif

// This file handles the lifetime of global data the Onyx library needs, such as the Vulkan instance and device. To
// properly cleanup resources, ensure the Terminate function is called at the end of your program, and that no ONYX
// objects are alive at that point.

namespace Onyx
{
using Graph::Key;
using Graph::Mouse;
using Graph::MouseCursor;
using Graph::PresentMode;

using enum Graph::Key;
using enum Graph::Mouse;
using enum Graph::PresentMode;
using enum Graph::MouseCursor;

enum ErrorCode : u8
{
    Error_LoadFailed,
    Error_FileNotFound,
    Error_DirectoryNotFound,
    Error_IsNotFile,
    Error_IsNotDirectory,
    Error_FontPackFailed,
    Error_CompilationFailed,
    Error_WriteFailed,
    Error_ReadbackLimitReached,
    Error_AudioInitFailed,
    Error_AudioPlayFailed,
    Error_AudioAttachFailed,
    Error_AudioNodeInitFailed,
    Error_AudioBufferInitFailed,
    Error_AudioSoundInitFailed,
    Error_AudioDecodeFailed,
    Error_AudioFail,
    Error_SerializationFailed,
    Error_DeserializationFailed,
    Error_Unknown,
    Error_Count
};

class Error
{
  public:
    Error() = default;
    Error(const ErrorCode code, const TKit::TierString &message) : m_FormattedMessage(message), m_ErrorCode(code)
    {
    }
    Error(const ErrorCode code, const char *message) : m_CheapMessage(message), m_ErrorCode(code)
    {
    }
    Error(const ErrorCode code) : m_ErrorCode(code)
    {
    }

    TKit::TierString ToString() const;
    TKit::TierString GetMessage() const
    {
        return m_CheapMessage ? m_CheapMessage : m_FormattedMessage;
    }

    ErrorCode GetCode() const
    {
        return m_ErrorCode;
    }

    const char *m_CheapMessage = nullptr;
    TKit::TierString m_FormattedMessage{};
    ErrorCode m_ErrorCode = Error_Unknown;
};

template <typename T = void> using Result = TKit::Result<T, Error>;
using Task = TKit::Task<void>;

#define __ONYX_ERROR_FMT_ARGS(msg, ...) __VA_OPT__(TKit::TierString::Format)(msg __VA_OPT__(, ) __VA_ARGS__)

#define ONYX_EMIT_ERROR(err, ...)                                                                                      \
    Onyx::Result<>::Error(err __VA_OPT__(, ) __VA_OPT__(__ONYX_ERROR_FMT_ARGS(__VA_ARGS__)))

#define ONYX_RETURN_ERROR_IF(cnd, err, ...)                                                                            \
    if (cnd)                                                                                                           \
    return ONYX_EMIT_ERROR(err __VA_OPT__(, ) __VA_ARGS__)

#define ONYX_GENERATE_ERROR_FILE_NOT_FOUND(path, msgNotFound, msgNotFile)                                              \
    ONYX_RETURN_ERROR_IF(!TKit::PathExists(path), Onyx::Error_FileNotFound, msgNotFound, path);                        \
    ONYX_RETURN_ERROR_IF(TKit::IsDirectory(path), Onyx::Error_IsNotFile, msgNotFile, path)

#define ONYX_GENERATE_ERROR_DIRECTORY_NOT_FOUND(path, msgNotFound, msgNotFile)                                         \
    ONYX_RETURN_ERROR_IF(!TKit::PathExists(path), Onyx::Error_DirectoryNotFound, msgNotFound, path);                   \
    ONYX_RETURN_ERROR_IF(!TKit::IsDirectory(path), Onyx::Error_IsNotDirectory, msgNotFile, path)

#define ONYX_CHECK_FILESYSTEM_ERROR(expr, msg, ...)                                                                    \
    if (const auto res = (expr); !res)                                                                                 \
    return ONYX_EMIT_ERROR(Onyx::Error_SerializationFailed, msg __VA_OPT__(, ) __VA_ARGS__)

template <typename T> T CheckResult(const Result<T> &result)
{
    TKIT_ASSERT(result, "{}", result.GetError().ToString());
    if constexpr (!std::same_as<T, void>)
        return *result;
}

using InitializationFlags = u16;
enum InitializationFlagBit : InitializationFlags
{
    InitializationFlag_DefaultTaskManagerSingleThread = 1U << 0,
    InitializationFlag_EnableDebugUtils = 1U << 1,
    InitializationFlag_EnablePrintfDebugFeature = 1U << 2,
    InitializationFlag_EnableDeviceFaultExtension = 1U << 3,
};

struct Allocation
{
    TKit::ArenaAllocator *Arena = nullptr;
    TKit::StackAllocator *Stack = nullptr;
    TKit::TierAllocator *Tier = nullptr;
};

#ifdef ONYX_ENABLE_HOOKS
struct HookOutput
{
    const char *Name;
    Graph::Format Format;
    Graph::ClearColor ClearValue;
};
#endif

template <Dimension D> struct SpecificSpecs;

template <> struct SpecificSpecs<D2>
{
    u32 ResourceGroupCount = 3;
    u32 MaxInstances = 10000;
    u32 MaxLightInstances = 32;
    u32 MaxDrawCommands = 2048;

    u32 MaxDynamicVertices = 8192;
    u32 MaxDynamicIndices = 32768;

    u32 MaxShadowMaps = 2;
    u32 MaxOcclusionMaps = 2;
    u32 ShadowResolution = 1024;
    u32 OcclusionResolution = 1024;

    u32 MaxMaterials = 64;
    u32 MaxBounds = 256;

#ifdef ONYX_ENABLE_HOOKS
    u32 HookGlobalsSize = 0;
    u32 HookInstanceSize = 0;
    TKit::StaticArray<HookOutput, ONYX_MAX_HOOK_OUTPUTS> HookOutputs{};
#endif
};
template <> struct SpecificSpecs<D3>
{
    u32 ResourceGroupCount = 3;
    u32 MaxInstances = 4096;
    u32 MaxLightInstances = 32;
    u32 MaxDrawCommands = 2048;

    u32 MaxDynamicVertices = 4096;
    u32 MaxDynamicIndices = 8192;

    u32 MaxMaterials = 64;
    u32 MaxBounds = 256;

#ifdef ONYX_ENABLE_HOOKS
    u32 HookGlobalsSize = 0;
    u32 HookInstanceSize = 0;
    TKit::StaticArray<HookOutput, ONYX_MAX_HOOK_OUTPUTS> HookOutputs{};
#endif

    TKit::FixedArray<u32, LightTypeCount<D3>> MaxShadowMaps{1, 1, 1};
    TKit::FixedArray<u32, LightTypeCount<D3>> ShadowResolutions{512, 2048, 1024};
};

template <Dimension D> constexpr SpecificSpecs<D> CreateEmptySpecs()
{
    SpecificSpecs<D> specs{};
    specs.MaxInstances = 0;
    specs.MaxLightInstances = 0;
    specs.MaxDrawCommands = 0;
    specs.MaxDynamicVertices = 0;
    specs.MaxDynamicIndices = 0;
    specs.MaxMaterials = 0;
    specs.MaxBounds = 0;
    if constexpr (D == D2)
    {
        specs.MaxShadowMaps = 0;
        specs.MaxOcclusionMaps = 0;
    }
    else
        specs.MaxShadowMaps = {0, 0, 0};
    return specs;
}

struct Specs
{
    const char *LoaderPath = nullptr;
    const char *Locale = "en_US.UTF-8";
    // null uses tmp dir. only relevant when device fault extension is enabled
    const char *DeviceFaultCrashDump = nullptr;
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
    // if null, will use the default one, which is only valid for the machine that built onyx. clients should consider
    // exposing this option in case they want to expose onyx native shader compilation capabilities (through hooks, for
    // example)
    const char *NativeShadersPath = nullptr;
    //
#endif
    TKit::ITaskManager *TaskManager = nullptr;

    Graph::Platform Platform = Graph::Platform_Auto;
    Graph::SampleCount SampleCount = Graph::SampleCount_1;

    // execution
    u32 MaxCommandPools = 8;
    u32 MaxCommandBuffers = 32;
    u32 MaxDescriptorSets = 512;

    // resources
    u32 MaxBuffers = 256;
    u32 MaxImages = 256;
    u32 MaxSamplers = 16;
    u32 MaxImageViews = 1024;
    u32 MaxImGuiVertices = 8000;
    u32 MaxImGuiIndices = 12000;

    // pipeline
    u32 MaxShaders = 128;
    u32 MaxCompilations = 4;
    u32 MaxReflections = 4;
    u32 MaxPipelineLayouts = 32;
    u32 MaxPipelines = 256;

    // audio
    u32 ListenerCount = 2;

    SpecificSpecs<D2> Specs2{};
    SpecificSpecs<D3> Specs3{};

    TKit::FixedArray<Allocation, TKit::MaxThreads> Allocators{};
#ifdef TKIT_ENABLE_ENSURE
#    ifdef TKIT_OS_APPLE
    InitializationFlags Flags = InitializationFlag_EnableDebugUtils | InitializationFlag_EnableDeviceFaultExtension;
#    else
    InitializationFlags Flags = InitializationFlag_EnableDebugUtils | InitializationFlag_EnablePrintfDebugFeature |
                                InitializationFlag_EnableDeviceFaultExtension;
#    endif
#else
    InitializationFlags Flags = 0;
#endif
    template <Dimension D> const SpecificSpecs<D> &GetSpecific() const
    {
        if constexpr (D == D2)
            return Specs2;
        else
            return Specs3;
    }
    template <Dimension D> SpecificSpecs<D> &GetSpecific()
    {
        if constexpr (D == D2)
            return Specs2;
        else
            return Specs3;
    }
};

void Initialize(const Specs &specs = {});
void Terminate();

const char *ToString(ErrorCode code);

TKit::ArenaAllocator *GetArena(u32 threadIndex);
TKit::StackAllocator *GetStack(u32 threadIndex);
TKit::TierAllocator *GetTier(u32 threadIndex);

void PushArena(u32 threadIndex);
void PushStack(u32 threadIndex);
void PushTier(u32 threadIndex);

const Specs &GetSpecs();

// for Pop, you use TKit::Pop.
// NOTE(Isma): Should implement Pop for consistency

#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
const char *GetNativeShadersPath();
inline bool CanCompileNativeShaders()
{
    return GetNativeShadersPath();
}
#endif

TKit::ITaskManager *GetTaskManager();
}; // namespace Onyx
