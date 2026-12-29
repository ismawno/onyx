#include "pch.hpp"
#include "onyx/onyx.hpp"
#include "onyx/gui.hpp"
#include "renderer.hpp"
#include "resources.hpp"
#include "core.hpp"
#ifdef ONYX_ENABLE_IMGUI
#    include "imgui_backend.hpp"
#    include <imgui.h>
#    ifdef ONYX_ENABLE_IMPLOT
#        include <implot.h>
#    endif
#endif
#include "tkit/profiling/macros.hpp"
#include "tkit/container/stack_array.hpp"

namespace Onyx
{
struct WindowData
{
    Window *Window = nullptr;
    TKit::Clock Clock{};
    TKit::Timespan DeltaTarget{};
    TKit::Timespan DeltaTime{};
    TKit::Timespan DeltaError{};

#ifdef ONYX_ENABLE_IMGUI
    ImGuiContext *ImContext = nullptr;
#    ifdef ONYX_ENABLE_IMPLOT
    ImPlotContext *ImpContext = nullptr;
#    endif
    bool ImGuiRendered = false;
#endif

    OpenWindowFlags Flags = 0;

    bool IsDue() const
    {
        return Clock.GetElapsed() >= DeltaTarget - DeltaError;
    }
    void MarkTick()
    {
        DeltaTime = Clock.Restart();
        const f32 smoothness = 0.5f;
        const TKit::Timespan error = DeltaTime - DeltaTarget;
        DeltaError = smoothness * DeltaError + (1.f - smoothness) * error;
    }
};

struct FrontendData
{
    TKit::StaticArray<WindowData, ONYX_MAX_VIEWS> Windows{};
    TKit::StaticArray<RenderTexture *, ONYX_MAX_VIEWS> RenderTextures{};

    TKit::StaticArray<Gui *, ONYX_MAX_VIEWS> Guis{};

    TransferInfo TransferInfo{};

    TKit::Clock FrameClock{};
    TKit::Clock TimeClock{};
    TKit::Timespan DeltaTime{};
    QuitFlags Quit = 0;
};

static TKit::Storage<FrontendData> s_Data{};

#ifdef ONYX_ENABLE_IMGUI
static void initializeImGui(WindowData &wdata, const ImGuiConfigFlags flags)
{
    TKIT_ASSERT(!wdata.ImContext,
                "[ONYX][APPLICATION] Trying to initialize ImGui for window '{}' when it is already enabled",
                wdata.Window->GetTitle());
#    ifdef ONYX_ENABLE_IMPLOT
    TKIT_ASSERT(!wdata.ImpContext,
                "[ONYX][APPLICATION] Trying to initialize ImPlot for window '{}' when it is already enabled",
                wdata.Window->GetTitle());
#    endif

    IMGUI_CHECKVERSION();

    wdata.ImContext = ImGui::CreateContext();
    ImGui::SetCurrentContext(wdata.ImContext);
#    ifdef ONYX_ENABLE_IMPLOT
    wdata.ImpContext = ImPlot::CreateContext();
    ImPlot::SetCurrentContext(wdata.ImpContext);
#    endif

    ImGuiBackend_Create(wdata.Window);
    ImGui::GetIO().ConfigFlags = flags;
}
static void shutdownImGui(WindowData &wdata)
{
    TKIT_ASSERT(
        wdata.ImContext,
        "[ONYX][APPLICATION] Trying to shut down ImGui for window '{}' when it is not initialized to begin with",
        wdata.Window->GetTitle());

    ImGui::SetCurrentContext(wdata.ImContext);
#    ifdef ONYX_ENABLE_IMPLOT
    ImPlot::SetCurrentContext(wdata.ImpContext);
#    endif

    ImGuiBackend_DestroyCurrent();

    ImGui::DestroyContext(wdata.ImContext);
    wdata.ImContext = nullptr;
#    ifdef ONYX_ENABLE_IMPLOT
    ImPlot::DestroyContext(wdata.ImpContext);
    wdata.ImpContext = nullptr;
#    endif
}
#endif

static u32 getWindowIndex(const Window *window)
{
    for (u32 i = 0; i < s_Data->Windows.GetSize(); ++i)
        if (s_Data->Windows[i].Window == window)
            return i;

    TKIT_FATAL("[ONYX] Failed to find window '{}'. Ensure any window you attempt to close was opened with the "
               "OpenWindow() function, not the Platform::CreateWindow() one",
               window->GetTitle());
    return TKIT_U32_MAX;
}

TKit::Timespan GetTime()
{
    return s_Data->TimeClock.GetElapsed();
}
TKit::Timespan GetDeltaTime()
{
    return s_Data->DeltaTime;
}
TKit::Timespan GetDeltaTime(const Window *win)
{
    return s_Data->Windows[getWindowIndex(win)].DeltaTime;
}
TKit::Timespan GetTargetDeltaTime(const Window *win)
{
    return s_Data->Windows[getWindowIndex(win)].DeltaTarget;
}
void SetTargetDeltaTime(Window *win, const TKit::Timespan target)
{
    s_Data->Windows[getWindowIndex(win)].DeltaTarget = target;
}

static void cleanupWindowData(WindowData &wdata)
{
#ifdef ONYX_ENABLE_IMGUI
    if (wdata.ImContext)
        shutdownImGui(wdata);
#endif
    DestroyWindow(wdata.Window);
}

static void closeWindow(const u32 idx)
{
    cleanupWindowData(s_Data->Windows[idx]);
    s_Data->Windows.RemoveOrdered(s_Data->Windows.begin() + idx);
}

Window *OpenWindow(const OpenWindowSpecs &specs)
{
    WindowData &wdata = s_Data->Windows.Append();
    wdata.Window = CreateWindow(specs.Window);
#ifdef ONYX_ENABLE_IMGUI
    if (specs.Flags & OpenWindowFlag_EnableImGui)
        initializeImGui(wdata, specs.ImGuiConfigFlags);
#endif

    wdata.Flags = specs.Flags;
    if (specs.Window.PresentMode == Graph::PresentMode_Immediate && !(specs.Flags & OpenWindowFlag_NoDefaultDeltaTime))
        wdata.DeltaTarget = wdata.Window->GetMonitorDeltaTime();
    else
        wdata.DeltaTarget = specs.TargetDeltaTime;

    return wdata.Window;
}
void CloseWindow(Window *window)
{
    const u32 idx = getWindowIndex(window);
    closeWindow(idx);
}

#ifdef ONYX_ENABLE_IMGUI
bool CanRenderImGui(Window *window)
{
    WindowData &wdata = s_Data->Windows[getWindowIndex(window)];
    TKIT_ASSERT(
        wdata.ImContext,
        "[ONYX] ImGui is not enabled for window '{}'. Make sure to set the appropiate flags when opening a window",
        wdata.Window->GetTitle());

    if (wdata.ImGuiRendered)
        return false;

    ImGui::SetCurrentContext(wdata.ImContext);
#    ifdef ONYX_ENABLE_IMPLOT
    ImPlot::SetCurrentContext(wdata.ImpContext);
#    endif

    ImGuiBackend_NewFrame();
    wdata.ImGuiRendered = true;
    return true;
}
#endif

Gui *CreateFloatingGui(const GuiSpecs &specs)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    Gui *gui = tier->Create<Gui>(nullptr, specs);
    return s_Data->Guis.Append(gui);
}
Gui *CreateFloatingGui()
{
    return CreateFloatingGui({});
}

static void destroyGui(const Gui *gui)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(gui);
}
static void destroyGui(const u32 idx)
{
    Gui *gui = s_Data->Guis[idx];
    destroyGui(gui);
    s_Data->Guis.RemoveUnordered(s_Data->Guis.begin() + idx);
}

static u32 getGuiIndex(const Gui *gui)
{
    for (u32 i = 0; i < s_Data->Guis.GetSize(); ++i)
        if (s_Data->Guis[i] == gui)
            return i;

    TKIT_FATAL("[ONYX] Failed to find gui. Ensure the gui you are trying to destroy was created using the "
               "'CreateFloatingGui()' function");
    return TKIT_U32_MAX;
}

void DestroyFloatingGui(const Gui *gui)
{
    const u32 idx = getGuiIndex(gui);
    destroyGui(idx);
}

template <Dimension D> RenderContext<D> *CreateRenderContext(const RenderContextSpecs &specs)
{
    return Renderer_CreateContext<D>(specs);
}
template <Dimension D> void DestroyRenderContext(const RenderContext<D> *ctx)
{
    Renderer_DestroyContext<D>(ctx);
}

RenderTexture *CreateRenderTexture(const u32v2 &dimensions, const RenderTextureSpecs &specs)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    RenderTexture *rtex = tier->Create<RenderTexture>(dimensions, specs);
    return s_Data->RenderTextures.Append(rtex);
}

void DestroyRenderTexture(const RenderTexture *rtex)
{
    for (u32 i = 0; i < s_Data->RenderTextures.GetSize(); ++i)
    {
        const RenderTexture *r = s_Data->RenderTextures[i];
        if (r == rtex)
        {
            TKit::TierAllocator *tier = TKit::GetTier();
            tier->Destroy(r);
            s_Data->RenderTextures.RemoveUnordered(s_Data->RenderTextures.begin() + i);
            return;
        }
    }
    TKIT_FATAL("[ONYX] Failed to find render texture to destroy. Ensure the render texture was created with the "
               "CreateRenderTexture() function");
}

#ifdef ONYX_ENABLE_HOOKS
template <Dimension D> void SetHookGlobalData(const void *data, const u32 size)
{
    TKIT_ASSERT(size <= GetSpecs().GetSpecific<D>().HookGlobalsSize,
                "[ONYX] Hook instance data has a size of {} but the maximum amount of per-instance hook "
                "data .Specs{}.HookGlobalsSize is {}. Raise it in the specs given to Onyx::Initialize",
                size, u8(D), GetSpecs().GetSpecific<D>().HookGlobalsSize);

    if constexpr (D == D2)
        s_Data->TransferInfo.HookGlobalData2 = {data, size};
    else
        s_Data->TransferInfo.HookGlobalData3 = {data, size};
}
#endif

#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
ONYX_NO_DISCARD Result<> ReloadShaders(const ShaderCompileOptions &opts)
{
    ONYX_RETURN_ERROR_IF(
        !CanCompileNativeShaders(), Error_CompilationFailed,
        "[ONYX] Cannot reload shaders as the native shader path could not be resolved (did not exist). Check "
        "initialization logs for an error. The app developer should expose (and likely set) this path at "
        "onyx's initialization for runtime native shader compilation to be possible");

    const auto result = Renderer_CompileShaders({.Options = opts});
    if (result)
    {
#    ifdef ONYX_ENABLE_HOOKS
        Hook_ResetAll(opts);
#    endif
        return Result<>::Ok();
    }
    return result;
}
#endif

#ifdef ONYX_ENABLE_AUDIO
void audio_Update();
#endif

bool Running()
{
    // a bit weird to have it here, but it works
    Graph::PollEvents();
#ifdef ONYX_ENABLE_AUDIO
    audio_Update();
#endif
    //
    if (s_Data->Quit & QuitFlag_Quit)
    {
        if (s_Data->Quit & QuitFlag_DestroyWindows)
            for (u32 i = s_Data->Windows.GetSize() - 1; i < s_Data->Windows.GetSize(); --i)
                if (!(s_Data->Windows[i].Flags & OpenWindowFlag_DoNotDestroyOnQuit))
                    closeWindow(i);
        if (s_Data->Quit & QuitFlag_DestroyFloatingGuis)
        {
            for (Gui *gui : s_Data->Guis)
                destroyGui(gui);
            s_Data->Guis.Clear();
        }

        s_Data->Quit = 0;
        return false;
    }
    return !s_Data->Windows.IsEmpty() || !s_Data->Guis.IsEmpty();
}
void Quit(const QuitFlags flags)
{
    s_Data->Quit = flags | QuitFlag_Quit;
}

void Transfer()
{
    TKIT_PROFILE_NSCOPE("Onyx::Transfer");
    Graph::UpdateCompletedTimelineValuesForAllQueues();
    Renderer_Transfer(s_Data->TransferInfo);
}
void Render(const RenderInfo &info)
{
    TKIT_PROFILE_NSCOPE("Onyx::Render");
    // this will bee needed when render flags has more than the imgui flag
    // #ifdef ONYX_ENABLE_IMGUI
    //     TKIT_ASSERT(!(info.Flags & RenderFlag_ImGui),
    //                 "[ONYX] Cannot specify imgui in render flags. That specific flag will be handled internally");
    // #endif

    Graph::UpdateCompletedTimelineValuesForAllQueues();

    struct AcquiredWindow
    {
        WindowData *Window;
#ifdef ONYX_ENABLE_IMGUI
        u32 PlatformWindowStart = 0;
        u32 PlatformWindowEnd = 0;
#endif
    };
    const u32 winCount = s_Data->Windows.GetSize();
    TKit::StackArray<AcquiredWindow> acqWindows{};
    acqWindows.Reserve(winCount);

    for (WindowData &wdata : s_Data->Windows)
    {
        Window *win = wdata.Window;
        for (const Event &event : win->GetNewEvents())
            if (win->GetPresentMode() == Graph::PresentMode_VSync &&
                (event.Type == Event_SwapchainRecreated || event.Type == Event_WindowMoved))
                wdata.DeltaTarget = win->GetMonitorDeltaTime();

        win->FlushEvents();
        if (wdata.IsDue() && win->AcquireNextImage(info.AcquireImageTimeout))
        {
            wdata.MarkTick();
            AcquiredWindow &acwin = acqWindows.Append();
            acwin.Window = &wdata;
        }
    }

    // cant do it in the same loop because the texture handle offset buffer must be fully updated

    if (!acqWindows.IsEmpty() || !s_Data->RenderTextures.IsEmpty())
    {
        for (RenderTexture *rtex : s_Data->RenderTextures)
            rtex->FindAvailableImages();

        const Graph::CommandPool gpool = FindAvailableCommandPool();

        TKit::StaticArray<RenderSubmitInfo, ONYX_MAX_VIEWS> rinfos{};

        bool once = true;
        for (RenderTexture *rtex : s_Data->RenderTextures)
        {
            const Graph::CommandBuffer cmd = Graph::CommandPool_NextCommandBuffer(gpool);
            Graph::CommandBuffer_Begin(cmd);
            if (once)
            {
                Resources_UpdateTextureIdOffsetBuffer(cmd);
                for (RenderTexture *other : s_Data->RenderTextures)
                    other->PrepareReadableImage(cmd);
                once = false;
            }
            const RenderSubmitInfo rinfo = Renderer_Render(cmd, rtex);
            Graph::CommandBuffer_End(cmd);
            rinfos.Append(rinfo);
        }

#ifdef ONYX_ENABLE_IMGUI
        TKit::StaticArray<u32, ONYX_MAX_VIEWS> platformWindowIndices{};
        u32 platformWindowStart = 0;
        const auto multiViewports = [] { return ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable; };
#endif

        u64 maxFlight = 0;
        for (AcquiredWindow &acwin : acqWindows)
        {
            WindowData *wdata = acwin.Window;
            const Graph::CommandBuffer cmd = Graph::CommandPool_NextCommandBuffer(gpool);

            Graph::CommandBuffer_Begin(cmd);
            if (once)
            {
                Resources_UpdateTextureIdOffsetBuffer(cmd);
                once = false;
            }

            RenderFlags flags = 0;
#ifdef ONYX_ENABLE_IMGUI
            if (wdata->ImContext)
            {
                ImGui::SetCurrentContext(wdata->ImContext);
#    ifdef ONYX_ENABLE_IMPLOT
                ImPlot::SetCurrentContext(wdata->ImpContext);
#    endif
                if (wdata->ImGuiRendered)
                {
                    flags |= RenderFlag_ImGui;
                    wdata->ImGuiRendered = false;
                }
            }
#endif
            const RenderSubmitInfo rinfo = Renderer_Render(cmd, wdata->Window, flags);
            if (rinfo.InFlightValue > maxFlight)
                maxFlight = rinfo.InFlightValue;
            Graph::CommandBuffer_End(cmd);
            rinfos.Append(rinfo);

#ifdef ONYX_ENABLE_IMGUI
            if (wdata->ImContext && multiViewports())
            {
                acwin.PlatformWindowStart = platformWindowStart;
                for (u32 i = 0; i < ImGuiBackend_GetPlatformWindowCount(); ++i)
                    if (ImGuiBackend_AcquirePlatformWindowImage(i, info.AcquireImageTimeout))
                    {
                        platformWindowIndices.Append(i);
                        ++platformWindowStart;
                    }

                acwin.PlatformWindowEnd = platformWindowStart;
                for (u32 i = acwin.PlatformWindowStart; i < acwin.PlatformWindowEnd; ++i)
                {
                    const u32 windowIndex = platformWindowIndices[i];
                    const Graph::CommandBuffer plcmd = Graph::CommandPool_NextCommandBuffer(gpool);

                    Graph::CommandBuffer_Begin(plcmd);
                    rinfos.Append(ImGuiBackend_RenderPlatformWindow(windowIndex, plcmd));
                    Graph::CommandBuffer_End(plcmd);
                }
            }
#endif
        }
        if (maxFlight != 0)
            for (RenderTexture *rtex : s_Data->RenderTextures)
                rtex->MarkReadImageInUse({.InFlightValue = maxFlight, .Queue = Graph::Queue_Graphics});

        Renderer_SubmitRender(gpool, rinfos);

        for (const AcquiredWindow &acwin : acqWindows)
        {
            WindowData *wdata = acwin.Window;
            wdata->Window->Present();
#ifdef ONYX_ENABLE_IMGUI
            if (wdata->ImContext)
            {
                ImGui::SetCurrentContext(wdata->ImContext);
#    ifdef ONYX_ENABLE_IMPLOT
                ImPlot::SetCurrentContext(wdata->ImpContext);
#    endif
                if (multiViewports())
                    for (u32 i = acwin.PlatformWindowStart; i < acwin.PlatformWindowEnd; ++i)
                    {
                        const u32 windowIndex = platformWindowIndices[i];
                        ImGuiBackend_PresentPlatformWindow(windowIndex);
                    }
            }
#endif
        }
    }

    const u32 wsize = s_Data->Windows.GetSize();
    for (u32 i = wsize - 1; i < wsize; --i)
    {
        const WindowData &wdata = s_Data->Windows[i];
        if (!(wdata.Flags & OpenWindowFlag_DoNotDestroyOnShouldClose) && wdata.Window->ShouldClose())
            closeWindow(i);
    }

    if (!s_Data->Windows.IsEmpty())
    {
        const auto computeSleep = [](WindowData &wdata) {
            return wdata.DeltaTarget - wdata.Clock.GetElapsed() - wdata.DeltaError;
        };
        TKit::Timespan sleep = computeSleep(s_Data->Windows[0]);
        for (u32 i = 1; i < s_Data->Windows.GetSize(); ++i)
        {
            const TKit::Timespan s = computeSleep(s_Data->Windows[i]);
            if (s < sleep)
                sleep = s;
        }
        if (sleep > TKit::Timespan{})
        {
            TKIT_PROFILE_NSCOPE("Onyx::Application::Sleep");
            TKit::Timespan::Sleep(sleep);
        }
    }
    s_Data->DeltaTime = s_Data->FrameClock.Restart();
    TKIT_PROFILE_MARK_FRAME();
}

void Frontend_Initialize()
{
    s_Data.Construct();
}
void Frontend_Terminate()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    for (Gui *gui : s_Data->Guis)
        destroyGui(gui);
    for (WindowData &wdata : s_Data->Windows)
        cleanupWindowData(wdata);

    for (RenderTexture *rtex : s_Data->RenderTextures)
        tier->Destroy(rtex);
    s_Data.Destruct();
}

#ifdef ONYX_ENABLE_HOOKS
template void SetHookGlobalData<D2>(const void *data, const u32 size);
template void SetHookGlobalData<D3>(const void *data, const u32 size);
#endif

template RenderContext<D2> *CreateRenderContext(const RenderContextSpecs &specs);
template RenderContext<D3> *CreateRenderContext(const RenderContextSpecs &specs);

template void DestroyRenderContext(const RenderContext<D2> *ctx);
template void DestroyRenderContext(const RenderContext<D3> *ctx);

} // namespace Onyx
