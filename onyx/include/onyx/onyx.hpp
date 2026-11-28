#pragma once

#include "onyx/window.hpp"
#include "onyx/render_texture.hpp"
#include "onyx/context.hpp"

namespace Onyx
{
using OpenWindowFlags = u8;
enum OpenWindowFlagBit : OpenWindowFlags
{
#ifdef ONYX_ENABLE_IMGUI
    OpenWindowFlag_EnableImGui = 1U << 0,
#endif
    OpenWindowFlag_DoNotDestroyOnQuit = 1U << 1,
    OpenWindowFlag_DoNotDestroyOnShouldClose = 1U << 2,
    OpenWindowFlag_NoDefaultDeltaTime = 1U << 3,
};

using QuitFlags = u8;
enum QuitFlagBit : QuitFlags
{
    QuitFlag_Quit = 1U << 0,
    QuitFlag_DestroyWindows = 1U << 1,
    QuitFlag_DestroyFloatingOverlays = 1U << 2,
};

struct OpenWindowSpecs
{
    WindowSpecs Window = {};
    TKit::Timespan TargetDeltaTime{};
    OpenWindowFlags Flags = 0;
#ifdef ONYX_ENABLE_IMGUI
    i32 ImGuiConfigFlags = 0;
#endif
};

Window *OpenWindow(const OpenWindowSpecs &specs = {});
void CloseWindow(Window *window);

TKit::Timespan GetTime();
TKit::Timespan GetDeltaTime();
TKit::Timespan GetDeltaTime(const Window *win);
TKit::Timespan GetTargetDeltaTime(const Window *win);

void SetTargetDeltaTime(Window *win, TKit::Timespan target);

#ifdef ONYX_ENABLE_IMGUI
bool CanRenderImGui(Window *window);
#endif

Overlay *CreateFloatingOverlay(const OverlaySpecs &specs);
Overlay *CreateFloatingOverlay();
void DestroyFloatingOverlay(const Overlay *ov);

template <Dimension D> RenderContext<D> *CreateRenderContext(const RenderContextSpecs &specs = {});
template <Dimension D> void DestroyRenderContext(const RenderContext<D> *ctx);

RenderTexture *CreateRenderTexture(const u32v2 &dimensions, const RenderTextureSpecs &specs = {});
void DestroyRenderTexture(const RenderTexture *rtex);

#ifdef ONYX_ENABLE_HOOKS
template <Dimension D> void SetHookGlobalData(const void *data, u32 size);
template <Dimension D, typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, void>)
void SetHookGlobalData(const T *data)
{
    SetHookGlobalData<D>(data, sizeof(T));
}
#endif

bool Running();
void Quit(QuitFlags flags = 0);

#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
struct ShaderCompileOptions
{
    ten<bool, D_Count, RenderPass_Count, Geometry_Count> Variants{};
    ten<bool, StandalonePass_Count> Standalone{};

    static constexpr void Full(const TKit::Span<bool> arr)
    {
        for (bool &b : arr)
            b = true;
    }

    static constexpr ShaderCompileOptions FullVariants()
    {
        ShaderCompileOptions opts{};
        Full(opts.Variants);
        return opts;
    }

    static constexpr ShaderCompileOptions Full()
    {
        ShaderCompileOptions opts = FullVariants();
        Full(opts.Standalone);
        return opts;
    }

    template <Dimension D> static constexpr ShaderCompileOptions FullVariants()
    {
        ShaderCompileOptions opts{};
        Full(opts.Variants[D - 2]);
        return opts;
    }

    template <Dimension D> static constexpr ShaderCompileOptions Full()
    {
        ShaderCompileOptions opts = FullVariants<D>();
        Full(opts.Standalone);
        return opts;
    }

    template <Dimension D> static constexpr ShaderCompileOptions Single(const RenderPass rpass, const Geometry geo)
    {
        ShaderCompileOptions opts{};
        opts.Variants[D - 2][rpass][geo] = true;
        return opts;
    }
};
ONYX_NO_DISCARD Result<> ReloadShaders(const ShaderCompileOptions &opts);
#endif

struct RenderInfo
{
    u64 AcquireImageTimeout = Block;
};

void Transfer();
void Render(const RenderInfo &info = {});
} // namespace Onyx
