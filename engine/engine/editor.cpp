#include "components.hpp"
#include "editor_project.hpp"
#include "editor_undo_redo.hpp"
#include "editor_console.hpp"
#include "onyx/resources.hpp"
#include "onyx/gui.hpp"
#include "onyx/onyx.hpp"
#include "onyx/dialog.hpp"

#define EDITOR_NAME_BUF_SIZE 64
#define EDITOR_NAME_BY_DIM(dim, name) (scene.HasBothDimensions() ? (dim " " name) : (name))

namespace Engine
{
using OptYamlTree = TKit::Optional<YamlTree>;
struct Labels
{
    Onyx::LayoutId MainDockSpace = "__onyx_editor_Main_dockspace";
    Onyx::LayoutId EditorDockSpace = "__onyx_editor_Dockspace";
    Onyx::LayoutId EditorWindow = "__onyx_editor_Window";

    Onyx::GuiLabel Hierarchy = "Hierarchy";
    Onyx::GuiLabel Entity = "Entity";
    Onyx::GuiLabel Console = "Console";
    Onyx::GuiLabel AssetBrowser = "Asset browser";
    Onyx::GuiLabel Scene = "Scene";
};

struct Editor
{
    Onyx::Window *Window = nullptr;
    Onyx::Gui *Gui = nullptr;

    Console Console{};
    UndoRedo UndoRedo{};

    EditorProject Project{};
};

static TKit::Storage<Labels> s_Labels{};
static TKit::Storage<Editor> s_Editor{};

static Onyx::Window *createMainWindow()
{
#ifdef TKIT_ENABLE_ENSURE
    const char *title = "Onyx editor - " ONYX_VERSION " - [DEBUG]";
#else
    const char *title = "Onyx editor - " ONYX_VERSION;
#endif
    return Onyx::OpenWindow({.Window = {.Title = title}});
}

static Onyx::Gui *createMainGui(Onyx::Window *win, const TKit::TierPath &deserializePath)
{
    Onyx::Gui *gui = win->CreateGui({.Flags = Onyx::GuiFlag_Docking});
    const auto desRes = gui->Deserialize(deserializePath);

    ONYX_LOG_RESULT_WARNING(desRes);
    if (!desRes)
    {
        const Onyx::LayoutId mainViewportId = 0u;
        const Labels &ids = *s_Labels;

        gui->DeclareWindow(ids.EditorWindow);
        gui->DeclareDockSpace(ids.EditorDockSpace.Id, ids.EditorWindow);

        const Onyx::GuiDockNode *mainTree = Onyx::DockTabBar(ids.EditorWindow);
        const Onyx::LayoutId bottomTabs[] = {ids.Console.Id, ids.AssetBrowser.Id};
        const Onyx::GuiDockNode *editorTree = Onyx::DockSplit(
            Onyx::LayoutAxis_Vertical, 0.15f,
            Onyx::DockSplit(Onyx::LayoutAxis_Horizontal, 0.65f, Onyx::DockTabBar(ids.Hierarchy.Id),
                            Onyx::DockTabBar(ids.Entity.Id)),
            Onyx::DockSplit(Onyx::LayoutAxis_Horizontal, 0.65f,
                            Onyx::DockSplit(Onyx::LayoutAxis_Vertical, 0.65f, Onyx::DockTabBar(mainViewportId),
                                            Onyx::DockTabBar(ids.Scene.Id)),
                            Onyx::DockTabBar(TKit::Span<const Onyx::LayoutId>(bottomTabs))));

        gui->ApplyDockTree(ids.MainDockSpace, mainTree);
        gui->ApplyDockTree(ids.EditorDockSpace, editorTree);
    }

    return gui;
}

struct ProjectLauncherResult
{
    EditorProject Project{};
    bool Canceled = true;
};

struct ProjectLauncherDrawInfo
{
    ProjectLauncherDrawInfo()
    {
        const auto res = LoadRecentProjects();
        TKIT_LOG_ERROR_IF(!res, "[ONYX][EDITOR] Failed to load recent projects: {}", res.GetError().ToString());
        if (res)
            RecentProjects = *res;
    }
    TKit::TierString LastError{};
    TKit::TierPath NewProjectDir = GetHomePath();
    TKit::TierPath ConfigPath = GetConfigPath() / "config.yaml";
    TKit::TierArray<TKit::TierPath> RecentProjects;

    TKit::TierPath ProjectToRemove{};
    u32 RecentIndex = TKIT_U32_MAX;
    u32 StartDimension = D2;
    char NewProjectName[64] = "onyx-project";
    bool RequestOpenRecent = false;
    bool Creating = false;
    bool DefaultScene = true;
};

static bool drawProjectLauncher(Onyx::Gui *gui, ProjectLauncherDrawInfo &info, ProjectLauncherResult &res)
{
#define CHECK_FILESYSTEM_RESULT(expr, msg, ...)                                                                        \
    [&] {                                                                                                              \
        if (const auto result = (expr); !result)                                                                       \
        {                                                                                                              \
            info.LastError = TKit::TierString::Format(msg, __VA_ARGS__);                                               \
            return false;                                                                                              \
        }                                                                                                              \
        return true;                                                                                                   \
    }()

    bool goOn = true;
    const auto openDialog = [&](TKit::TierPath &dir) {
        Onyx::ClearDialogError();

        const auto res = Onyx::OpenFolderDialog();
        if (res)
        {
            dir = *res;
            return true;
        }

        const Onyx::DialogStatus status = res.GetError();
        TKIT_ASSERT(status != Onyx::Dialog_Success, "[ONYX][EDITOR] Cannot have a success status on an error path");
        info.LastError = status == Onyx::Dialog_Cancel ? "Operation canceled" : Onyx::GetDialogError();
        return false;
    };
    const auto displayLastError = [&] {
        if (!info.LastError.IsEmpty())
        {
            gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Salmon);
            gui->TextRaw(info.LastError);
            gui->PopStyleColor();
        }
    };
    const auto checkResult = [&](auto &&result) {
        if (result)
            return true;
        info.LastError = result.GetError().ToString();
        return false;
    };

#ifdef TKIT_ENABLE_ENSURE
    gui->PushPanel(Onyx::Alignment_Center, Onyx::LayoutSizing::Fit());
    gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
    gui->TextRaw("Warning - Running on a debug build. Expect reduced performance");
    gui->PopStyleColor();
    gui->PopPanel();
#endif

    displayLastError();
    if (info.Creating)
    {
        gui->InputText("Project name", info.NewProjectName, 64);
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight, Onyx::Alignment_Center, Onyx::LayoutSizing::Fit());
        if (gui->Button("Browse"))
            openDialog(info.NewProjectDir);

        const TKit::TierPath ppath = info.NewProjectDir / info.NewProjectName;
        gui->Text("Project path: {}", ppath);
        gui->PopPanel();

        gui->PushPanel(Onyx::LayoutDirection_LeftToRight, Onyx::LayoutSizing::Fit());
        gui->CheckBox("Default scene", &info.DefaultScene);
        gui->PopPanel();
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight, Onyx::LayoutSizing::Fit());
        gui->RadioButton("2D", &info.StartDimension, D2);
        gui->RadioButton("3D", &info.StartDimension, D3);
        gui->RadioButton("Both", &info.StartDimension, 0);
        gui->PopPanel();

        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        info.Creating = !gui->Button("Go back", Onyx::GuiButtonFlag_SpanFullWidth);

        const bool exists = TKit::PathExists(ppath);
        const auto create = [&] {
            res.Project.Name = info.NewProjectName;
            res.Project.Path = ppath;
            if (info.DefaultScene)
            {
                if (info.StartDimension == D2)
                    res.Project.ActiveScene = res.Project.CreateDefaultScene<D2>();
                else
                    res.Project.ActiveScene = res.Project.CreateDefaultScene<D3>();
            }

            const auto destroyProject = [&](const auto result) {
                res.Project.Destroy();
                res.Project = {};
                info.LastError = result.GetError().ToString();
            };

            const auto serRes = res.Project.Serialize(ppath);
            if (!serRes)
            {
                destroyProject(serRes);
                return;
            }

            // Maybe we should not be so strict and let this fail
            const auto updateRes = UpdateRecentProjects(ppath);
            if (!updateRes)
            {
                destroyProject(updateRes);
                return;
            }

            res.Canceled = false;
            goOn = false;
        };

        if (gui->BeginPopup("Warning", Onyx::GuiWindowFlag_AutoResize | Onyx::GuiWindowFlag_PopupModal |
                                           Onyx::GuiWindowFlag_PopupDoNotPlaceAtMouse |
                                           Onyx::GuiWindowFlag_NoHeaderBar))
        {
            gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
            gui->TextRaw("Warning - The specified path already exists");
            gui->PopStyleColor();
            gui->Text("Target: {}", ppath);

            gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
            if (gui->Button("Cancel", Onyx::GuiButtonFlag_SpanFullWidth))
                gui->CloseCurrentPopup();

            gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Salmon);

            if (gui->Button("Overwrite", Onyx::GuiButtonFlag_SpanFullWidth) &&
                CHECK_FILESYSTEM_RESULT(TKit::RemoveAll(ppath),
                                        "[ONYX][EDITOR] Failed to create project: Could not overwrite existing project "
                                        "directory at '{}' with error: {}",
                                        ppath, TKit::ToString(result.GetError())))
                create();

            gui->PopStyleColor();
            gui->PopPanel();
            gui->EndPopup();
        }

        if (gui->Button("Create", Onyx::GuiButtonFlag_SpanFullWidth))
        {
            if (exists)
                gui->OpenPopup("Warning");
            else
                create();
        }

        gui->PopPanel();
    }
    else
    {
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        info.Creating = gui->Button("Create project", Onyx::GuiButtonFlag_SpanFullWidth);

        const bool recentSelected =
            info.RecentIndex != TKIT_U32_MAX && TKit::PathExists(info.RecentProjects[info.RecentIndex]);
        if (gui->Button({gui, recentSelected ? "Open project" : "Browse projects"},
                        Onyx::GuiButtonFlag_SpanFullWidth) ||
            info.RequestOpenRecent)
        {
            TKit::TierPath ppath;
            bool success = true;
            if (recentSelected)
                ppath = info.RecentProjects[info.RecentIndex];
            else
            {
                success = openDialog(ppath);
                TKIT_ASSERT(!info.RequestOpenRecent,
                            "[ONYX][EDITOR] Can only request open a recent project if a recent project is selected");
            }

            info.RequestOpenRecent = false;

            if (success)
            {
                const auto desRes = EditorProject::Deserialize(ppath);
                if (checkResult(desRes) && checkResult(UpdateRecentProjects(ppath)))
                {
                    res.Project = *desRes;
                    res.Canceled = false;
                    goOn = false;
                }
            }
        }
        gui->PopPanel();

        if (!info.RecentProjects.IsEmpty())
        {
            if (gui->BeginPopup("Erase project", Onyx::GuiWindowFlag_AutoResize | Onyx::GuiWindowFlag_PopupModal |
                                                     Onyx::GuiWindowFlag_PopupDoNotPlaceAtMouse |
                                                     Onyx::GuiWindowFlag_NoHeaderBar))
            {
                gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
                gui->TextRaw("Warning - The project folder and all underlying content will be removed. This action is "
                             "irreversible");
                gui->PopStyleColor();
                gui->Text("Target: {}", info.ProjectToRemove);

                gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
                if (gui->Button("Cancel", Onyx::GuiButtonFlag_SpanFullWidth))
                    gui->CloseCurrentPopup();

                gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Salmon);
                if (gui->Button("Proceed", Onyx::GuiButtonFlag_SpanFullWidth))
                {
                    CHECK_FILESYSTEM_RESULT(TKit::RemoveAll(info.ProjectToRemove),
                                            "[ONYX][EDITOR] Failed to remove project at '{}' with error: {}",
                                            info.ProjectToRemove, TKit::ToString(result.GetError()));
                    gui->CloseCurrentPopup();
                }
                gui->PopStyleColor();
                gui->PopPanel();

                gui->EndPopup();
            }
            gui->BeginScroll("Recent projects", gui->GetStyle(Onyx::GuiStyle_ListBoxMaxHeight),
                             Onyx::GuiScrollFlag_Tight | Onyx::GuiScrollFlag_Borders | Onyx::GuiScrollFlag_Title |
                                 Onyx::GuiScrollFlag_FlexWidth);

            for (u32 i = 0; i < info.RecentProjects.GetSize(); ++i)
            {
                const bool selected = i == info.RecentIndex;
                const TKit::TierPath &p = info.RecentProjects[i];
                gui->PushId(&p);

                const bool missing = !TKit::PathExists(p);

                gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
                gui->BeginDisabled(missing);
                if (gui->Button(Onyx::CodePoint_Cross))
                {
                    info.ProjectToRemove = p;
                    gui->OpenPopup("Erase project");
                }
                gui->EndDisabled();

                const bool clicked = gui->BeginSelectable("Project", selected);
                const bool dclicked = gui->IsItemDoubleClicked();
                if (dclicked)
                {
                    info.RecentIndex = i;
                    info.RequestOpenRecent = true;
                }
                else if (clicked)
                    info.RecentIndex = selected ? TKIT_U32_MAX : i;

                gui->PushPanel(Onyx::LayoutDirection_LeftToRight);

                if (missing)
                    gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Salmon);

                gui->TextRaw(p.GetFilename());
                if (missing)
                {
                    gui->SetItemTooltipRaw("This project has been deleted!", Onyx::GuiFocusFlag_NormalDelay);
                    gui->PopStyleColor();
                }

                gui->BeginDisabled();
                gui->TextRaw(p);
                gui->EndDisabled();

                gui->PopPanel();

                gui->EndSelectable();
                gui->PopPanel();

                gui->PopId();
            }
            gui->EndScroll();
        }
    }

    return goOn;
#undef CHECK_FILESYSTEM_RESULT
}

static ProjectLauncherResult runProjectLauncher()
{
    Onyx::Gui *gui = Onyx::CreateFloatingGui();
    bool running = true;

    ProjectLauncherResult res;
    ProjectLauncherDrawInfo info{};
    while (Onyx::Running())
    {
#ifdef TKIT_ENABLE_ENSURE
        const char *title = "Onyx launcher - " ONYX_VERSION " - [DEBUG]";
#else
        const char *title = "Onyx launcher - " ONYX_VERSION;
#endif
        if (gui->BeginWindow(title, &running, Onyx::GuiWindowFlag_AutoResize))
        {
            if (!drawProjectLauncher(gui, info, res))
                Onyx::Quit(Onyx::QuitFlag_DestroyFloatingGuis);

            gui->EndWindow();
        }
        if (!running)
            Onyx::Quit(Onyx::QuitFlag_DestroyFloatingGuis);

        gui->Draw();

        Onyx::Transfer();
        Onyx::Render();
    }

    return res;
}

// TODO(Isma): Steps that need doing:
// 0.3: finish undo/redo. implement it along the way
// 0.4: project settings?
// 1: light entities/shadows etc
// 2: asset browser: scenes
// 3: asset browser: images/textures
// 4: shader hooks/hot reload
// TODO(Isma): igual no usar onyx device/graph device como una env var?? exponerlo como param
// TODO(Isma): wireframe
// TODO(Isma): MSAA we should support editing this at runtime
// TODO(Isma): Automate component display with reflection?
// TODO(Isma): To make outlines dont draw on top of an already outlined object, tweak the stencil values
// TODO(Isma): Implement forward rendering+
// TODO(Isma): Ability to destroy hooks
// TODO(Isma): onyx must be able to look up where shader path is, to compile all variants
// TODO(Isma): The editor can have a scene that is the control center
// TODO(Isma): Add shader hooks to editor and allow reloading default shaders
// TODO(Isma): Implement my own argparse. Use it in tests
// TODO(Isma): Rename gui to ui?
// TODO(Isma): Resolution change does nothing
// TODO(Isma): Add a way to edit project settings (window promotions for instance)
// TODO(Isma): Disable promotion when parent window is fullscreen, in general (gui)
// TODO(Isma): Console is extremely bugged?
// TODO(Isma): Log the project save action into the console
// TODO(Isma): Implement undo/redo on all editables
// TODO(Isma): Implement a way of selecting entities from the viewport
// TODO(Isma): Implement guizmos

static void setProject(const EditorProject &p)
{
    s_Editor->Project.Destroy();
    s_Editor->UndoRedo.Clear();
    s_Editor->Console.Clear();
    s_Editor->Project = p;
}

bool Initialize()
{
    Onyx::Initialize();
    Onyx::Resources_CreateDefault();

    s_Labels.Construct();
    s_Editor.Construct();

    const ProjectLauncherResult res = runProjectLauncher();
    if (res.Canceled)
    {
        Terminate();
        return false;
    }
    setProject(res.Project);
    s_Editor->Window = createMainWindow();
    s_Editor->Gui = createMainGui(s_Editor->Window, s_Editor->Project.GetGuiLayoutPath());

    SetConsoleLogCallback(s_Editor->Console);
    return true;
}

template <typename F1, typename F2> static void undoRedo_Lambda(F1 &&undo, F2 &&redo)
{
    s_Editor->UndoRedo.Do(LambdaCommand{std::forward<F1>(undo), std::forward<F2>(redo)});
}

template <typename F> static void undoRedo_LambdaContinuousWidget(F undoRedo)
{
    Onyx::Gui *gui = s_Editor->Gui;
    static LambdaCommand cmd{};
    if (gui->IsItemActivated())
        cmd.UndoFn = undoRedo;
    if (gui->IsItemDeactivated())
    {
        cmd.RedoFn = undoRedo;
        s_Editor->UndoRedo.Do(std::move(cmd));
    }
}

template <typename T, typename U, typename F> static void undoRedo_LambdaValue(T &&prev, U &&curr, F &&undoRedo)
{
    if constexpr (std::equality_comparable<T>)
    {
        if (curr != prev)
            s_Editor->UndoRedo.Do(LambdaValueCommand{std::forward<F>(undoRedo), prev, curr});
    }
    else
        s_Editor->UndoRedo.Do(LambdaValueCommand{std::forward<F>(undoRedo), prev, curr});
}

static EditorScene *undoRedo_GetScene(const Scene sc)
{
    if (!s_Editor->Project.Scenes.Contains(sc))
        return nullptr;
    return &s_Editor->Project.Scenes[sc];
}
static EditorViewport *undoRedo_GetViewport(const Scene sc, const Viewport vp)
{
    EditorScene *scene = undoRedo_GetScene(sc);
    if (!scene || !scene->Viewports.Contains(vp))
        return nullptr;
    return &scene->Viewports[vp];
}
template <Dimension D> static EditorView<D> *undoRedo_GetView(const Scene sc, const Viewport vp, const RenderView rv)
{
    EditorViewport *viewport = undoRedo_GetViewport(sc, vp);
    if (!viewport || !viewport->GetViews<D>().Contains(rv))
        return nullptr;
    return &viewport->GetViews<D>()[rv];
}
template <Dimension D> static EditorCamera<D> *undoRedo_GetCamera(const Scene sc, const Camera cam)
{
    EditorScene *scene = undoRedo_GetScene(sc);
    if (!scene || !scene->GetCameras<D>().Contains(cam))
        return nullptr;
    return &scene->GetCameras<D>()[cam];
}

static void drawEditorWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    static ProjectLauncherDrawInfo launcherInfo{};

    gui->PushStyleVar(Onyx::GuiStyle_ContentAreaPadding, 0.f);
    const bool opened = gui->BeginWindow({ids.EditorWindow, s_Editor->Project.Name}, Onyx::GuiWindowFlag_MenuBar);
    gui->PopStyleVar();
    if (opened)
    {
        gui->SetNextWindowPosition(gui->GetActiveNativeWindow()->GetLocalScreenCenter(), Onyx::GuiCondition_Appearing,
                                   -0.5f);
        if (gui->BeginPopup("Launcher", Onyx::GuiWindowFlag_AutoResize | Onyx::GuiWindowFlag_PopupModal |
                                            Onyx::GuiWindowFlag_PopupDoNotPlaceAtMouse))
        {
            ProjectLauncherResult res;
            if (!drawProjectLauncher(gui, launcherInfo, res))
            {
                if (!res.Canceled)
                    setProject(res.Project);
                gui->CloseCurrentPopup();
            }

            gui->EndPopup();
        }
        gui->DockSpace(ids.EditorDockSpace, Onyx::GuiDockNodeFlag_CanBeEmpty, Onyx::GuiWindowFlag_ChildGrow);
        if (gui->BeginMenuBar())
        {
            if (gui->BeginMenu("File"))
            {
                if (gui->MenuItem("Open launcher"))
                {
                    gui->OpenPopup("Launcher");
                    launcherInfo = {};
                }

                if (gui->MenuItem("Save project"))
                {
                    ONYX_LOG_EXPRESSION_ERROR(s_Editor->Project.Serialize());
                    ONYX_LOG_EXPRESSION_ERROR(s_Editor->Gui->Serialize());
                }

                if (gui->MenuItem("Save as..."))
                {
                    const auto res = Onyx::OpenFolderDialog();
                    if (res)
                    {
                        const TKit::TierPath &ppath = *res;
                        ONYX_LOG_EXPRESSION_ERROR(s_Editor->Project.Serialize(ppath));
                        ONYX_LOG_EXPRESSION_ERROR(s_Editor->Gui->Serialize());
                    }
                }
                gui->EndMenu();
            }
            gui->EndMenuBar();
        }
        gui->EndWindow();
    }
}
static void drawViewportWindow()
{
    TKit::TierHive<EditorViewport> &vps = s_Editor->Project.GetActiveScene().Viewports;
    if (vps.IsEmpty())
        return;

    Onyx::Gui *gui = s_Editor->Gui;
    const EditorScene &scene = s_Editor->Project.GetActiveScene();
    const auto drawViewportWindow = [&](const Viewport vp) {
        EditorViewport &viewport = vps[vp];
        if (gui->BeginWindow({vp, viewport.Name}, &viewport.Visible, Onyx::GuiWindowFlag_MenuBar))
        {
            const char *warning = nullptr;
            const bool e2 = viewport.GetViews<D2>().IsEmpty();
            const bool e3 = viewport.GetViews<D3>().IsEmpty();
            if (scene.HasBothDimensions() && e2 && e3)
                warning = "This viewport has no views and will not display contents until one is created from the "
                          "'Scene' tab";
            else if (scene.IsDimension<D2>() && e2)
                warning = "This viewport has no 2D views and will not display contents until one is created from the "
                          "'Scene' tab";
            else if (scene.IsDimension<D3>() && e3)
                warning = "This viewport has no 3D views and will not display contents until one is created from the "
                          "'Scene' tab";

            if (warning)
            {
                gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
                gui->TextRaw(Onyx::TextMode_Wrapped, warning);
                gui->PopStyleColor();
            }

            viewport.Window = gui->GetActiveWindow();

            const Onyx::LayoutId panelId = &viewport;
            const Onyx::LayoutId imgId = &viewport.Resolution;
            const Onyx::LayoutElementQueryInfo *vpParentElm = gui->QueryElement(panelId);
            const Onyx::LayoutElementQueryInfo *vpElm = gui->QueryElement(imgId);

            gui->BeginPanel(panelId, Onyx::LayoutPanelParameters{.Alignment = Onyx::Alignment_Center,
                                                                 .Sizing = Onyx::LayoutSizing::Grow()});
            if (vpElm)
                viewport.Position = vpElm->Position;

            if (vpParentElm)
            {
                const f32v2 &size = vpParentElm->Size;
                const f32 aspect = size[0] / size[1];

                f32 w;
                f32 h;
                if (aspect < viewport.Aspect)
                {
                    w = vpParentElm->Size[0];
                    h = w / viewport.Aspect;
                }
                else
                {
                    h = vpParentElm->Size[1];
                    w = h * viewport.Aspect;
                }

                viewport.Size = f32v2{w, h};
                gui->Image(imgId, *viewport.Target, viewport.Size);
            }
            else
                gui->Image(imgId, *viewport.Target, Onyx::LayoutSizing::Grow());
            gui->EndPanel();

            if (gui->BeginMenuBar())
            {
                if (gui->BeginMenu("Resolution"))
                {
                    gui->BeginScroll("Scroll", 200.f, Onyx::GuiScrollFlag_NoBackground | Onyx::GuiScrollFlag_FlexWidth);
                    const auto addResolution = [&](const char *name, const u32 w, const u32 h) {
                        const u32v2 r = u32v2{w, h};
                        if (gui->MenuItem(name, viewport.Resolution == r))
                        {
                            viewport.Target->Resize(r);
                            viewport.Resolution = r;
                            viewport.Aspect = f32(w) / f32(h);
                        }
                    };

                    addResolution("640x480 (4:3)", 640, 480);
                    addResolution("800x600 (4:3)", 800, 600);
                    addResolution("1024x768 (4:3)", 1024, 768);
                    addResolution("1280x720 (16:9)", 1280, 720);
                    addResolution("1280x800 (16:10)", 1280, 800);
                    addResolution("1366x768 (~16:9)", 1366, 768);
                    addResolution("1440x900 (16:10)", 1440, 900);
                    addResolution("1600x900 (16:9)", 1600, 900);
                    addResolution("1680x1050 (16:10)", 1680, 1050);
                    addResolution("1920x1080 (16:9)", 1920, 1080);
                    addResolution("1920x1200 (16:10)", 1920, 1200);
                    addResolution("2560x1080 (21:9)", 2560, 1080);
                    addResolution("2560x1440 (16:9)", 2560, 1440);
                    addResolution("2560x1600 (16:10)", 2560, 1600);
                    addResolution("3440x1440 (21:9)", 3440, 1440);
                    addResolution("3840x1600 (21:9)", 3840, 1600);
                    addResolution("3840x2160 (16:9)", 3840, 2160);
                    addResolution("5120x1440 (32:9)", 5120, 1440);
                    addResolution("5120x2160 (21:9)", 5120, 2160);
                    addResolution("5120x2880 (16:9)", 5120, 2880);
                    addResolution("7680x4320 (16:9)", 7680, 4320);
                    gui->EndScroll();
                    gui->EndMenu();
                }
                gui->EndMenuBar();
            }

            gui->EndWindow();
        }
    };
    gui->PushStyleVar(Onyx::GuiStyle_ContentAreaPadding, 0.f);
    for (const Viewport vp : vps.GetValidIds())
        drawViewportWindow(vp);
    gui->PopStyleVar();
}
static void drawHierarchyWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    if (gui->BeginWindow(ids.Hierarchy))
    {
        EditorScene &scene = s_Editor->Project.GetActiveScene();
        const Scene sc = s_Editor->Project.ActiveScene;
        TKit::Registry &r = scene.Registry;

        const auto createEntity = [=](const OptYamlTree &tree = OptYamlTree::None()) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (!scene)
                return;
            if (tree)
            {
                ONYX_CHECK_RESULT(scene->DeserializeEntity(*tree));
            }
            else
                scene->CreateEntity();
        };
        const auto destroyEntity = [=](const Entity e) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (scene && scene->Registry.HasEntity(e))
            {
                scene->DestroyEntity(e);
                if (e == scene->SelectedEntity)
                    scene->SelectedEntity = NullEntity;
            }
        };
        if (gui->Button("Add entity", Onyx::GuiButtonFlag_SpanFullWidth))
        {
            const Entity e = r.CreateEntity();
            r.AddComponent<NameComponent>(e, EDITOR_DEFAULT_NAME("Entity", e));
            const auto undo = std::bind_front(destroyEntity, e);
            const auto redo = createEntity;
            undoRedo_Lambda(undo, redo);
        }

        r.IterateEntitiesByInsertionOrder([&](const Entity e) {
            const NameComponent *nc = scene.Registry.GetComponent<NameComponent>(e);
            TKIT_ASSERT(nc, "[ONYX][EDITOR] All editor entities must have a name, but entity {} does not", e);
            gui->PushPanel(Onyx::LayoutDirection_LeftToRight);

            gui->PushId(e);
            const bool selected = e == scene.SelectedEntity;
            if (gui->Button(Onyx::CodePoint_Cross))
            {
                const YamlTree enttTree = scene.SerializeEntity(e);
                scene.Registry.DestroyEntity(e);
                if (selected)
                    scene.SelectedEntity = NullEntity;

                const auto undo = std::bind_front(createEntity, enttTree);
                const auto redo = std::bind_front(destroyEntity, e);
                undoRedo_Lambda(undo, redo);
            }
            if (gui->Selectable(nc->Name, selected))
                scene.SelectedEntity = e;
            gui->PopId();

            gui->PopPanel();
        });

        gui->EndWindow();
    }
}
template <typename C, typename... Args>
static void chooseComponent(const Entity e, const char *name, TKit::Registry &registry, Args &&...args)
{
    if (registry.HasComponent<C>(e))
        return;

    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->Button(name, Onyx::GuiButtonFlag_SpanFullWidth))
        registry.AddComponent<C>(e, std::forward<Args>(args)...);
}
template <template <Dimension> typename C>
static void chooseComponent(const Entity e, const char *name, TKit::Registry &registry, const C<D2> &c2 = {},
                            const C<D3> &c3 = {})
{
    const bool has2 = registry.HasComponent<C<D2>>(e);
    const bool has3 = registry.HasComponent<C<D3>>(e);
    if (has2 && has3)
        return;

    Onyx::Gui *gui = s_Editor->Gui;
    gui->BeginPanel(Onyx::LayoutPanelParameters{.Direction = Onyx::LayoutDirection_LeftToRight,
                                                .Alignment = gui->TopLeft,
                                                .Sizing = {Onyx::LayoutSizing::Grow(), Onyx::LayoutSizing::Fit()},
                                                .ChildGap = gui->GetStyle()[Onyx::GuiStyle_ChildGap]});

    gui->TextRaw(name);

    gui->Panel(Onyx::LayoutPanelParameters{.Sizing = {Onyx::LayoutSizing::Grow(), Onyx::LayoutSizing::Grow()}});

    gui->PushId(name);

    gui->BeginDisabled(has2);
    if (gui->Button("2D"))
        registry.AddComponent<C<D2>>(e, c2);
    gui->EndDisabled();
    if (has2)
        gui->SetItemTooltipRaw("This entity already has this component", Onyx::GuiFocusFlag_NormalDelay);

    gui->BeginDisabled(has3);
    if (gui->Button("3D"))
        registry.AddComponent<C<D3>>(e, c3);
    gui->EndDisabled();
    if (has3)
        gui->SetItemTooltipRaw("This entity already has this component", Onyx::GuiFocusFlag_NormalDelay);

    gui->PopId();

    gui->EndPanel();
}
static void displayComponents(const Entity e, const TKit::Registry &registry)
{
    Onyx::Gui *gui = s_Editor->Gui;
    NameComponent *name = registry.GetComponent<NameComponent>(e);
    if (name)
        gui->InputText("Name", &name->Name, EDITOR_NAME_BUF_SIZE);
}
template <Dimension D> static void displayComponents(const Entity e, const TKit::Registry &registry)
{
    Onyx::Gui *gui = s_Editor->Gui;
    TransformComponent<D> *transform = registry.GetComponent<TransformComponent<D>>(e);
    gui->PushId(u32(D));
    if (transform)
    {
        Onyx::Transform<D> &t = transform->Transform;
        const auto resetPopup = [&](const char *title, auto &field, auto &&value) {
            if (gui->BeginPopupContextItem(title, Onyx::GuiWindowFlag_NoHeaderBar | Onyx::GuiWindowFlag_AutoResize))
            {
                if (gui->Button("Reset"))
                {
                    field = value;
                    gui->CloseCurrentPopup();
                }
                gui->EndPopup();
            }
        };

        if constexpr (D == D2)
            gui->HorizontalSeparator("Transform 2D");
        else
            gui->HorizontalSeparator("Transform 3D");

        constexpr f32 speed = 0.03f;
        gui->HorizontalDrag("Translation", &t.Translation, speed);
        resetPopup("Reset##Translation", t.Translation, f32v<D>{0.f});

        gui->HorizontalDrag("Scale", &t.Scale, speed);
        resetPopup("Reset##Scale", t.Scale, f32v<D>{1.f});

        if constexpr (D == D2)
        {
            f32 degs = Math::Degrees(t.Rotation);
            if (gui->HorizontalDrag("Rotation", &degs, speed))
                t.Rotation = Math::Radians(degs);
        }
        else
        {
            f32q &q = t.Rotation;
            f32v3 euler = Math::Degrees(Math::ToEulerAngles(q));
            if (gui->HorizontalDrag("Rotation", &euler, speed))
                q = f32q::FromEulerAngles(Math::Radians(euler));
        }
        resetPopup("Reset##Rotation", t.Rotation, Onyx::RotType<D>::Identity);
    }

    StaticMeshComponent<D> *statMesh = registry.GetComponent<StaticMeshComponent<D>>(e);
    if (statMesh)
    {
        if constexpr (D == D2)
            gui->HorizontalSeparator("Static mesh 2D");
        else
            gui->HorizontalSeparator("Static mesh 3D");

        const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();
        TKit::StackArray<Onyx::Resource> defShapes{};

        defShapes.Reserve(5);
        defShapes.Append(defRes.GetResources<D>().Triangle);
        defShapes.Append(defRes.GetResources<D>().Quad);
        if constexpr (D == D2)
            gui->DropDown("Shape", &statMesh->Type, "Triangle#Quad");
        else
        {
            defShapes.Append(defRes.Resources3.Box);
            defShapes.Append(defRes.Resources3.Sphere);
            defShapes.Append(defRes.Resources3.Cylinder);
            gui->DropDown("Shape", &statMesh->Type, "Triangle#Quad#Box#Sphere#Cylinder");
        }
        statMesh->Mesh = defShapes[statMesh->Type];
        gui->ColorEditor("Base color", &statMesh->Color);
    }

    RenderContextComponent<D> *rc = registry.GetComponent<RenderContextComponent<D>>(e);
    if (rc)
    {
        if constexpr (D == D2)
            gui->HorizontalSeparator("Render context 2D");
        else
            gui->HorizontalSeparator("Render context 3D");

        const EditorScene &scene = s_Editor->Project.GetActiveScene();
        const TKit::TierHive<EditorContext<D>> &ctxs = scene.GetContexts<D>();

        if (!ctxs.IsEmpty())
        {
            const NameArray labels = CreateNameArray(ctxs);
            u32 selected = scene.FindContextInsertionIndex(rc->Context);
            gui->DropDown<TKit::StackString>("Context", &selected, labels.Names);

            const RenderContext handle = labels.GetId(selected);
            if (handle != NullHandle)
                rc->Context = ctxs[handle].Handle;
        }
        else
        {
            gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
            gui->TextRaw("No context has been added. Add one from the 'Scene' tab");
            gui->PopStyleColor();
        }
    }
    gui->PopId();
}

static void drawEntityWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    EditorScene &scene = s_Editor->Project.GetActiveScene();

    const Entity e = scene.SelectedEntity;
    if (e != NullEntity && gui->BeginWindow(ids.Entity))
    {
        TKit::Registry &r = scene.Registry;

        const auto hasAllComponents = [&] {
            if (scene.HasBothDimensions())
                return r.HasAllComponents(AllComponents{}, e);
            else if (scene.HasDimension<D2>())
                return r.HasAllComponents(AllComponentsWithDimension<D2>{}, e);
            return r.HasAllComponents(AllComponentsWithDimension<D3>{}, e);
        };

        if (gui->BeginPopup("Components"))
        {
            const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();

            const StaticMeshComponent<D2> defSt2 = {defRes.Resources2.Quad, Onyx::Color_White, StaticMesh_Quad};
            const StaticMeshComponent<D3> defSt3 = {defRes.Resources3.Quad, Onyx::Color_White, StaticMesh_Quad};

            RenderContextComponent<D2> defCtx2 = {scene.Contexts2.IsEmpty() ? nullptr
                                                                            : scene.Contexts2.AtByIndex(0).Handle};
            RenderContextComponent<D3> defCtx3 = {scene.Contexts3.IsEmpty() ? nullptr
                                                                            : scene.Contexts3.AtByIndex(0).Handle};
            if (scene.HasBothDimensions())
            {
                chooseComponent<TransformComponent>(e, "Transform", r);
                chooseComponent<StaticMeshComponent>(e, "Static mesh", r, defSt2, defSt3);
                chooseComponent<RenderContextComponent>(e, "Render context", r, defCtx2, defCtx3);
            }
            else if (scene.HasDimension<D2>())
            {
                chooseComponent<TransformComponent<D2>>(e, "Transform", r);
                chooseComponent<StaticMeshComponent<D2>>(e, "Static mesh", r, defSt2);
                chooseComponent<RenderContextComponent<D2>>(e, "Render context", r, defCtx2);
            }
            else
            {
                chooseComponent<TransformComponent<D3>>(e, "Transform", r);
                chooseComponent<StaticMeshComponent<D3>>(e, "Static mesh", r, defSt3);
                chooseComponent<RenderContextComponent<D3>>(e, "Render context", r, defCtx3);
            }

            if (hasAllComponents())
                gui->CloseCurrentPopup();
            gui->EndPopup();
        }

        const bool hasAll = hasAllComponents();
        gui->BeginDisabled(hasAll);
        if (gui->Button("Add component", Onyx::GuiButtonFlag_SpanFullWidth))
            gui->OpenPopup("Components");
        gui->EndDisabled();
        if (hasAll)
            gui->SetItemTooltipRaw("All possible components have already been added to this entity",
                                   Onyx::GuiFocusFlag_NormalDelay);

        displayComponents(e, r);
        displayComponents<D2>(e, r);
        displayComponents<D3>(e, r);

        gui->EndWindow();
    }
}
static void drawAssetBrowserWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    if (gui->BeginWindow(ids.AssetBrowser))
    {
        gui->EndWindow();
    }
}
static void drawConsoleWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    if (gui->BeginWindow(ids.Console))
    {
        if (gui->Button("Clear"))
            s_Editor->Console.Clear();

        gui->HorizontalLine();
        s_Editor->Console.Each([&](const LogEntry &entry) {
            gui->PushStyleVar(Onyx::GuiStyle_ChildGap, 0.f);
            gui->PushPanel(Onyx::LayoutDirection_LeftToRight);

            gui->TextRaw("[");
            gui->PushStyleColor(Onyx::GuiColor_Text, entry.Color);
            gui->TextRaw(entry.Level);
            gui->PopStyleColor();
            gui->Text("] {}", entry.Message);

            gui->PopPanel();
            gui->PopStyleVar();
            gui->HorizontalLine();
        });
        gui->EndWindow();
    }
}

struct ListBox
{
    TKit::StringView Title;
    u32 *Selected;
    const TKit::StackArray<TKit::StackString> *Labels;

    TKit::TierFunction<void()> OnAdd = nullptr;
    TKit::TierFunction<void()> OnRemove = nullptr;

    TKit::StringView CannotAddTooltip{};
    TKit::StringView CannotRemoveTooltip{};
    bool CanAdd = true;
    bool CanRemove = true;
};

static bool drawListBox(ListBox &params)
{
    Onyx::Gui *gui = s_Editor->Gui;
    gui->PushPanel(Onyx::LayoutDirection_LeftToRight);

    u32 *selected = params.Selected;
    const TKit::StackArray<TKit::StackString> &labels = *params.Labels;

    gui->PushPanel(Onyx::LayoutDirection_TopToBottom, Onyx::LayoutSizing::Fit());
    if (params.OnAdd)
    {
        const bool canAdd = params.CanAdd;
        gui->BeginDisabled(!canAdd);
        if (gui->Button("+"))
            params.OnAdd();
        gui->EndDisabled();

        if (!canAdd && !params.CannotAddTooltip.IsEmpty())
            gui->SetItemTooltipRaw(params.CannotAddTooltip, Onyx::GuiFocusFlag_NormalDelay);
    }

    if (params.OnRemove)
    {
        const bool exceeds = *selected >= labels.GetSize();
        gui->BeginDisabled(!params.CanRemove || exceeds);
        if (gui->Button("-", Onyx::GuiButtonFlag_SpanFullWidth))
            params.OnRemove();
        gui->EndDisabled();

        if (exceeds)
            gui->SetItemTooltipRaw("Select an item to remove", Onyx::GuiFocusFlag_NormalDelay);
        else if (!params.CanRemove && !params.CannotRemoveTooltip.IsEmpty())
            gui->SetItemTooltipRaw(params.CannotRemoveTooltip, Onyx::GuiFocusFlag_NormalDelay);
    }

    gui->PopPanel();

    const bool result =
        gui->ListBox<TKit::StackString>(params.Title, selected, labels, Onyx::GuiSelectableFlag_ListBoxUnselect);
    gui->PopPanel();
    return result;
}

template <Dimension D> static void displayView(EditorView<D> &view)
{
    Onyx::Gui *gui = s_Editor->Gui;

    gui->HorizontalSeparator(view.Name);
    gui->InputText("Name", &view.Name, EDITOR_NAME_BUF_SIZE);

    // Note(Isma): this is weak bc of id recycling. consider implementing a generation for ids. this only prevents
    // crashing/ub
    const Scene sc = s_Editor->Project.ActiveScene;
    const Viewport vp = view.Viewport;
    const RenderView rvId = view.Id;

    Onyx::RenderView<D> *rv = view.Handle;
    EditorScene &scene = s_Editor->Project.GetActiveScene();

    TKit::TierHive<EditorCamera<D>> &cams = scene.GetCameras<D>();
    const NameArray labels = CreateNameArray(cams);

    u32 selected = TKIT_U32_MAX;
    for (u32 i = 0; i < labels.Ids.GetSize(); ++i)
        if (labels.Ids[i] == view.EditorCamera)
        {
            selected = i;
            break;
        }
    TKIT_ASSERT(selected != TKIT_U32_MAX,
                "[ONYX][EDITOR] Could not find the camera the render view {} is associated with", view.Name);

    const u32 prev = selected;
    if (gui->DropDown<TKit::StackString>("Camera", &selected, labels.Names) && selected != prev)
    {
        --cams[prev].RefCount;
        ++cams[selected].RefCount;
        rv->SetCamera(cams[selected].Handle);

        const auto undoRedo = [=](const u32 toSet) {
            const u32 toRemove = prev == toSet ? selected : prev;
            EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
            EditorCamera<D> *ccam = undoRedo_GetCamera<D>(sc, toSet);
            EditorCamera<D> *pcam = undoRedo_GetCamera<D>(sc, toRemove);
            if (rView && ccam && pcam)
            {
                ++ccam->RefCount;
                --pcam->RefCount;
                rView->Handle->SetCamera(ccam->Handle);
            }
        };
        s_Editor->UndoRedo.Do(LambdaValueCommand{undoRedo, prev, selected});
    }

    gui->ColorEditor("Background color", &rv->ClearColor);
    undoRedo_LambdaContinuousWidget([=, col = rv->ClearColor] {
        EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
        if (rView)
            rView->Handle->ClearColor = col;
    });

    Onyx::RenderViewFlags flags = rv->GetFlags();
    gui->HorizontalSeparator("Viewport");

    const f32 speed = 1.f;

    Onyx::Viewport viewport = rv->GetViewport();
    Onyx::Scissor scissor = rv->GetScissor();

    const auto undoRedo_Viewport = [=] {
        undoRedo_LambdaContinuousWidget([=] {
            EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
            if (rView)
                rView->Handle->SetViewport(viewport, Onyx::SizingPolicy_Fixed);
        });
    };
    const auto undoRedo_Scissor = [=] {
        undoRedo_LambdaContinuousWidget([=] {
            EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
            if (rView)
                rView->Handle->SetScissor(scissor, Onyx::SizingPolicy_Fixed);
        });
    };

    Onyx::SizingPolicy policy = rv->GetViewportSizing();
    const auto undoRedo_PolicyDropDown = [&](const char *name, const auto setSizing) {
        if (gui->DropDown(name, &policy, "Proportional#Fixed"))
        {
            setSizing(rv, policy);
            const auto undoRedo = [=](const Onyx::SizingPolicy policy) {
                EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
                if (rView)
                    setSizing(rView->Handle, policy);
            };
            s_Editor->UndoRedo.Do(LambdaValueCommand{
                undoRedo,
                policy == Onyx::SizingPolicy_Fixed ? Onyx::SizingPolicy_Proportional : Onyx::SizingPolicy_Fixed,
                policy});
        }
    };

    undoRedo_PolicyDropDown("Sizing policy##Viewport", [](Onyx::RenderView<D> *rv, const Onyx::SizingPolicy policy) {
        rv->SetViewportSizing(policy);
    });

    if (policy == Onyx::SizingPolicy_Fixed)
    {
        bool changed = gui->HorizontalDrag("Position##Viewport", &viewport.Position, speed);
        undoRedo_Viewport();

        changed |= gui->HorizontalDrag("Size##Viewport", &viewport.Size, speed, 0.f, TKIT_F32_MAX);
        undoRedo_Viewport();

        const f32v2 res = scene.Viewports[vp].Resolution;
        if ((viewport.Position != f32v2{0.f} || viewport.Size != res) && gui->Button("Fill to parent"))
        {
            const auto undoRedo = [=](const Onyx::Viewport &viewport) {
                EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
                if (rView)
                    rView->Handle->SetViewport(viewport);
            };
            const Onyx::Viewport current = {0.f, res, viewport.Depth};
            s_Editor->UndoRedo.Do(LambdaValueCommand{undoRedo, viewport, current});

            viewport = current;
            changed = true;
        }

        if (changed)
            rv->SetViewport(viewport, Onyx::SizingPolicy_Fixed);
    }

    gui->HorizontalSeparator("Scissor");

    policy = rv->GetScissorSizing();

    undoRedo_PolicyDropDown("Sizing policy##Scissor", [](Onyx::RenderView<D> *rv, const Onyx::SizingPolicy policy) {
        rv->SetScissorSizing(policy);
    });

    if (policy == Onyx::SizingPolicy_Fixed)
    {
        bool changed = gui->HorizontalDrag("Position##Scissor", &scissor.Position, speed, 0.f, TKIT_F32_MAX);
        undoRedo_Scissor();

        changed |= gui->HorizontalDrag("Size##Scissor", &scissor.Size, speed, 0.f, TKIT_F32_MAX);
        undoRedo_Scissor();

        if (changed)
            rv->SetScissor(scissor, Onyx::SizingPolicy_Fixed);
    }

    const auto undoRedo_CheckBoxFlags = [&](const char *name, const Onyx::RenderViewFlags bits) {
        if (gui->CheckBoxFlags(name, &flags, bits))
        {
            const auto undoRedo = [=](const RenderView flags) {
                EditorView<D> *rView = undoRedo_GetView<D>(sc, vp, rvId);
                if (rView)
                    rView->Handle->SetFlags(flags);
            };
            s_Editor->UndoRedo.Do(LambdaValueCommand{undoRedo, flags & ~bits, flags | bits});
            return true;
        }
        return false;
    };

    bool changed = undoRedo_CheckBoxFlags("Shadows", Onyx::RenderViewFlag_Shadows);
    changed |= undoRedo_CheckBoxFlags("Outlines", Onyx::RenderViewFlag_Outlines);

    changed |= undoRedo_CheckBoxFlags("Hidden", Onyx::RenderViewFlag_Hidden);

    if (changed)
        rv->SetFlags(flags);
}
template <Dimension D> static void displayViews(const char *name, EditorViewport &viewport)
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Scene sc = s_Editor->Project.ActiveScene;
    const Viewport vp = viewport.Id;
    const auto createView = [=](const Camera cam, const OptYamlTree &tree = OptYamlTree::None()) {
        EditorScene *scene = undoRedo_GetScene(sc);
        if (!scene || !scene->Viewports.Contains(vp))
            return;
        if (tree)
        {
            ONYX_CHECK_RESULT(scene->DeserializeRenderView<D>(*tree));
        }
        else if (scene->GetCameras<D>().Contains(cam))
            scene->CreateRenderView<D>(scene->Viewports[vp], cam);
    };
    const auto destroyView = [=](const RenderView rv) {
        EditorScene *scene = undoRedo_GetScene(sc);
        EditorViewport *viewport = undoRedo_GetViewport(sc, vp);
        if (viewport && viewport->GetViews<D>().Contains(rv))
            scene->DestroyRenderView(viewport->GetViews<D>()[rv]);
    };

    EditorScene &scene = s_Editor->Project.GetActiveScene();
    const auto createViewWithCamera = [&](const Camera cam) {
        const RenderView rv = scene.CreateRenderView<D>(viewport, cam);
        const auto undo = std::bind_front(destroyView, rv);
        const auto redo = std::bind_front(createView, cam);
        undoRedo_Lambda(undo, redo);
    };
    if (gui->PushTree(name, Onyx::GuiTreeFlag_DrawLines))
    {
        TKit::TierHive<EditorView<D>> &views = viewport.GetViews<D>();
        const NameArray labels = CreateNameArray(views);

        TKit::TierHive<EditorCamera<D>> &cams = scene.GetCameras<D>();
        if (gui->BeginPopup("Choose camera"))
        {
            Camera camera = TKIT_U32_MAX;
            cams.IterateByInsertionOrder([&](const EditorCamera<D> &cam) {
                if (gui->Button({cam.Id, cam.Name}, Onyx::GuiButtonFlag_SpanFullWidth))
                    camera = cam.Id;
            });
            TKIT_ASSERT(camera != TKIT_U32_MAX);

            if (cams.Contains(camera))
            {
                createViewWithCamera(camera);
                gui->CloseCurrentPopup();
            }
            gui->EndPopup();
        }

        static u32 selected = TKIT_U32_MAX;
        ListBox lb{"Views", &selected, &labels.Names};
        lb.OnAdd = [&] {
            if (cams.GetSize() == 1)
                createViewWithCamera(cams.GetValidIds()[0]);
            else
                gui->OpenPopup("Choose camera");
        };
        lb.OnRemove = [&] {
            const RenderView rv = labels.Ids[selected];
            EditorView<D> &rview = views[rv];

            const YamlTree rvTree = scene.SerializeRenderView(rview);
            scene.DestroyRenderView<D>(views[rv]);
            const auto undo = std::bind_front(createView, TKIT_U32_MAX, rvTree);
            const auto redo = std::bind_front(destroyView, rv);
            undoRedo_Lambda(undo, redo);
        };

        lb.CanAdd = !cams.IsEmpty();
        lb.CannotAddTooltip =
            D == D2 ? "Add a 2D camera to be able to add a view" : "Add a 3D camera to be able to add a view";

        drawListBox(lb);

        const RenderView selectedRv = labels.GetId(selected);
        if (views.Contains(selectedRv))
            displayView(views[selectedRv]);
        gui->PopTree();
    }
}

template <Dimension D> static void displayCamera(EditorCamera<D> &camera)
{
    Onyx::Gui *gui = s_Editor->Gui;
    const char *elements = D == D2 ? "Orthographic#Viewport" : "Orthographic#Viewport#Perspective";

    gui->HorizontalSeparator(camera.Name);
    gui->InputText("Name", &camera.Name, EDITOR_NAME_BUF_SIZE);

    Onyx::Camera<D> *cam = camera.Handle;
    gui->DropDown("Mode", &cam->Mode, elements);
    if (cam->Mode == Onyx::CameraMode_Orthographic)
    {
        Onyx::OrthographicParameters<D> &params = cam->OrthoParameters;
        gui->HorizontalDrag("Size", &params.Size, 0.05f, 0.f, TKIT_F32_MAX);
        if constexpr (D == D3)
        {
            gui->HorizontalDrag("Near", &params.Near, 0.01f, 0.f, TKIT_F32_MAX);
            gui->HorizontalDrag("Far", &params.Far, 0.1f, 0.f, TKIT_F32_MAX);
        }
    }
    if constexpr (D == D3)
        if (cam->Mode == Onyx::CameraMode_Perspective)
        {
            Onyx::PerspectiveParameters &params = cam->PerspParameters;
            f32 fov = Math::Degrees(params.FieldOfView);
            if (gui->HorizontalDrag("Field of view", &fov, 0.1f, 0.f, TKIT_F32_MAX))
                params.FieldOfView = Math::Radians(fov);

            gui->HorizontalDrag("Near", &params.Near, 0.1f, 0.001f, params.Far);
            gui->HorizontalDrag("Far", &params.Far, 0.1f, params.Near, TKIT_F32_MAX);
        }
}
template <Dimension D> static void displayCameras(const char *name)
{
    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->PushTree(name, Onyx::GuiTreeFlag_DrawLines))
    {
        EditorScene &scene = s_Editor->Project.GetActiveScene();

        TKit::TierHive<EditorCamera<D>> &cams = scene.GetCameras<D>();
        const NameArray labels = CreateNameArray(cams);

        static u32 selected = TKIT_U32_MAX;
        ListBox lb{"Cameras", &selected, &labels.Names};

        const Scene sc = s_Editor->Project.ActiveScene;
        const auto createCamera = [=](const OptYamlTree &tree = OptYamlTree::None()) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (!scene)
                return;
            if (tree)
            {
                ONYX_CHECK_RESULT(scene->DeserializeCamera<D>(*tree));
            }
            else
                scene->CreateCamera<D>();
        };
        const auto destroyCamera = [=](const Camera cam) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (scene && scene->GetCameras<D>().Contains(cam))
                scene->DestroyCamera(scene->GetCameras<D>()[cam]);
        };

        lb.OnAdd = [&] {
            const Camera cam = scene.CreateCamera<D>();
            const auto undo = std::bind_front(destroyCamera, cam);
            const auto redo = createCamera;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const Camera cam = labels.Ids[selected];
            EditorCamera<D> &camera = cams[cam];
            const YamlTree camTree = scene.SerializeCamera(camera);
            scene.DestroyCamera<D>(camera);

            const auto undo = std::bind_front(createCamera, camTree);
            const auto redo = std::bind_front(destroyCamera, cam);
            undoRedo_Lambda(undo, redo);
        };
        const Camera cam = labels.GetId(selected);
        lb.CanRemove = cams.Contains(cam) && cams[cam].RefCount == 0;
        lb.CannotRemoveTooltip =
            "A view is currently using this camera. Remove the view or change its camera to delete it";
        drawListBox(lb);

        if (selected < cams.GetSize())
            displayCamera(cams[selected]);
        gui->PopTree();
    }
}

template <Dimension D> static void displayContext(EditorContext<D> &rctx)
{
    Onyx::Gui *gui = s_Editor->Gui;

    gui->HorizontalSeparator(rctx.Name);
    gui->InputText("Name", &rctx.Name, EDITOR_NAME_BUF_SIZE);

    gui->CheckBox("Axes", &rctx.DrawAxes);
    if (gui->PushTree("Targets"))
    {
        Onyx::RenderContext<D> *context = rctx.Handle;
        const EditorScene &scene = s_Editor->Project.GetActiveScene();
        for (const EditorViewport &vp : scene.Viewports)
        {
            gui->HorizontalSeparator(vp.Name);
            const TKit::TierHive<EditorView<D>> &views = vp.GetViews<D>();
            const TKit::StackArray<RenderView> ids = CreateIdArray(views);
            for (const RenderView rv : ids)
            {
                const EditorView<D> &rview = views[rv];
                gui->PushId(&rview);
                gui->CheckBoxFlags(rview.Name, &context->ViewMask, rview.Handle->GetViewBit());
                gui->PopId();
            }
        }
        gui->PopTree();
    }
}

template <Dimension D> static void displayContexts(const char *name)
{
    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->PushTree(name, Onyx::GuiTreeFlag_DrawLines))
    {
        EditorScene &scene = s_Editor->Project.GetActiveScene();

        TKit::TierHive<EditorContext<D>> &ctxs = scene.GetContexts<D>();
        const NameArray labels = CreateNameArray(ctxs);

        static u32 selected = TKIT_U32_MAX;
        ListBox lb{"Contexts", &selected, &labels.Names};

        const Scene sc = s_Editor->Project.ActiveScene;
        const auto createCtx = [=](const OptYamlTree &tree = OptYamlTree::None()) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (!scene)
                return;
            if (tree)
            {
                ONYX_CHECK_RESULT(scene->DeserializeRenderContext<D>(*tree));
            }
            else
                scene->CreateRenderContext<D>();
        };
        const auto destroyCtx = [=](const RenderContext rc) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (scene && scene->GetContexts<D>().Contains(rc))
                scene->DestroyRenderContext(scene->GetContexts<D>()[rc]);
        };

        lb.OnAdd = [&] {
            const RenderContext rc = scene.CreateRenderContext<D>();
            const auto undo = std::bind_front(destroyCtx, rc);
            const auto redo = createCtx;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const RenderContext rc = labels.Ids[selected];
            EditorContext<D> &ctx = ctxs[rc];
            const YamlTree ctxTree = scene.SerializeRenderContext(ctx);
            scene.DestroyRenderContext(ctx);

            const auto undo = std::bind_front(createCtx, ctxTree);
            const auto redo = std::bind_front(destroyCtx, rc);
            undoRedo_Lambda(undo, redo);
        };

        drawListBox(lb);

        const RenderContext selectedRc = labels.GetId(selected);
        if (ctxs.Contains(selectedRc))
            displayContext(ctxs[selectedRc]);

        gui->PopTree();
    }
}

static void displayViewport(EditorViewport &viewport)
{
    Onyx::Gui *gui = s_Editor->Gui;
    gui->HorizontalSeparator(viewport.Name);
    gui->InputText("Name", &viewport.Name, EDITOR_NAME_BUF_SIZE);
    gui->Text("Resolution: {}x{}", viewport.Resolution[0], viewport.Resolution[1]);
    gui->CheckBox("Visible", &viewport.Visible);

    const EditorScene &scene = s_Editor->Project.GetActiveScene();
    if (scene.HasDimension<D2>())
        displayViews<D2>(EDITOR_NAME_BY_DIM("2D", "Views"), viewport);
    if (scene.HasDimension<D3>())
        displayViews<D3>(EDITOR_NAME_BY_DIM("3D", "Views"), viewport);
}

static void displayViewports()
{
    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->PushTree("Viewports", Onyx::GuiTreeFlag_DrawLines))
    {
        EditorScene &scene = s_Editor->Project.GetActiveScene();

        const NameArray labels = CreateNameArray(scene.Viewports);
        static u32 selected = TKIT_U32_MAX;

        ListBox lb{"Viewports", &selected, &labels.Names};

        const Scene sc = s_Editor->Project.ActiveScene;
        const auto createViewport = [=](const OptYamlTree &tree = OptYamlTree::None()) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (!scene)
                return;
            if (tree)
            {
                ONYX_CHECK_RESULT(scene->DeserializeViewport(*tree));
            }
            else
                scene->CreateViewport(EDITOR_DEFAULT_RESOLUTION);
        };
        const auto destroyViewport = [=](const Viewport vp) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (scene && scene->Viewports.Contains(vp))
                scene->DestroyViewport(scene->Viewports[vp]);
        };

        lb.OnAdd = [&] {
            const Viewport vp = scene.CreateViewport(EDITOR_DEFAULT_RESOLUTION);

            const auto undo = std::bind_front(destroyViewport, vp);
            const auto redo = createViewport;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const Viewport vp = labels.Ids[selected];

            EditorViewport &viewport = scene.Viewports[vp];
            const YamlTree serViewp = scene.SerializeViewport(viewport);
            scene.DestroyViewport(viewport);

            const auto undo = std::bind_front(createViewport, serViewp);
            const auto redo = std::bind_front(destroyViewport, vp);
            undoRedo_Lambda(undo, redo);
        };
        drawListBox(lb);

        const Viewport selectedVp = labels.GetId(selected);
        if (scene.Viewports.Contains(selectedVp))
            displayViewport(scene.Viewports[selectedVp]);
        gui->PopTree();
    }
}

static void drawSceneWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    if (gui->BeginWindow(ids.Scene))
    {
        EditorScene &scene = s_Editor->Project.GetActiveScene();
        const Scene sc = scene.Id;

        if (scene.Viewports.IsEmpty())
        {
            gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
            gui->TextRaw("The current scene has no viewports. Create one below to draw something");
            gui->PopStyleColor();
        }

        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        const u32 prevDim = scene.Dim;
        gui->RadioButton("2D", &scene.Dim, D2);
        gui->RadioButton("3D", &scene.Dim, D3);
        gui->RadioButton("Both", &scene.Dim, 0);
        undoRedo_LambdaValue(prevDim, scene.Dim, [=](const u32 dim) {
            EditorScene *scene = undoRedo_GetScene(sc);
            if (scene)
                scene->Dim = dim;
        });
        gui->PopPanel();

        displayViewports();

        if (scene.HasDimension<D2>())
            displayCameras<D2>(EDITOR_NAME_BY_DIM("2D", "Editor cameras"));
        if (scene.HasDimension<D3>())
            displayCameras<D3>(EDITOR_NAME_BY_DIM("3D", "Editor cameras"));

        if (scene.HasDimension<D2>())
            displayContexts<D2>(EDITOR_NAME_BY_DIM("2D", "Render contexts"));
        if (scene.HasDimension<D3>())
            displayContexts<D3>(EDITOR_NAME_BY_DIM("3D", "Render contexts"));

        gui->EndWindow();
    }
}

template <Dimension D>
static Onyx::RenderView<D> *getHoveredView(const EditorViewport &viewport, f32v2 *outMpos = nullptr)
{
    Onyx::Window *win = s_Editor->Window;
    const Onyx::RenderTexture *rt = viewport.Target;

    const auto views = rt->GetSortedViews<D>();
    // ToLocalScreen leaves size scales invariant
    const f32v2 vpScreenPos =
        viewport.Window->GetNative()->ToLocalScreen(viewport.Position + f32v2{0.f, viewport.Size[1]});

    // and so we can divide here by viewport.Size, giving us the normalized mouse position wrt the viewport image
    // which we convert to absolute here
    const f32v2 mpos = (win->GetMousePosition() - vpScreenPos) * f32v2{viewport.Resolution} / viewport.Size;
    for (Onyx::RenderView<D> *rv : views)
        if (rv->IsWithinViewport(mpos))
        {
            if (outMpos)
                *outMpos = mpos;
            return rv;
        }
    return nullptr;
}

template <Dimension D> static void applyCameraMovement()
{
    EditorScene &scene = s_Editor->Project.GetActiveScene();
    for (const EditorViewport &viewport : scene.Viewports)
        if (viewport.Window && viewport.Window->IsHovered())
        {
            Onyx::RenderView<D> *rv = getHoveredView<D>(viewport);
            if (rv)
            {
                Onyx::Window *win = s_Editor->Window;
                const TKit::Timespan dt = Onyx::GetDeltaTime(win);
                win->ControlCamera(dt, rv->GetCamera());
                return;
            }
        }
}

template <Dimension D> static void applyZoom(const f32 scroll)
{
    EditorScene &scene = s_Editor->Project.GetActiveScene();
    for (const EditorViewport &viewport : scene.Viewports)
        if (viewport.Window && viewport.Window->IsHovered())
        {
            f32v2 mpos;
            Onyx::RenderView<D> *rv = getHoveredView<D>(viewport, &mpos);
            if (rv)
            {
                Onyx::Window *win = s_Editor->Window;
                const f32 factor = win->IsKeyPressed(Onyx::Key_LeftShift) ? 0.05f : 0.005f;
                if constexpr (D == D2)
                    rv->ZoomScroll(mpos, factor * scroll);
                else
                    rv->ZoomScroll(f32v3{mpos, 0.5f}, factor * scroll);
                return;
            }
        }
}

static void handleEvents()
{
    Onyx::Gui *gui = s_Editor->Gui;
    Onyx::Window *win = s_Editor->Window;
    const bool wantKb = gui->WantCaptureKeyboard();
    // const bool wantMouse = gui->WantCaptureMouse();
    const bool wantScroll = gui->WantCaptureScroll();
    if (!wantKb)
    {
        applyCameraMovement<D2>();
        applyCameraMovement<D3>();
    }

    const bool ctrl = win->IsKeyPressed(Onyx::Key_LeftControl);
    for (const Onyx::Event &ev : win->GetNewEvents())
        if (!wantKb && ctrl && ev.Type == Onyx::Event_KeyReleased)
        {
            if (ev.Key == Onyx::Key_Z)
                s_Editor->UndoRedo.Undo();
            else if (ev.Key == Onyx::Key_Y)
                s_Editor->UndoRedo.Redo();
        }
        else if (!wantScroll && ev.Type == Onyx::Event_Scrolled)
        {
            const f32 scroll = ev.ScrollOffset[1];
            applyZoom<D2>(scroll);
            applyZoom<D3>(scroll);
            break;
        }
}

template <Dimension D> static void drawAxes()
{
    EditorScene &scene = s_Editor->Project.GetActiveScene();
    for (const EditorContext<D> &rc : scene.GetContexts<D>())
        if (rc.DrawAxes)
            rc.Handle->Axes();
}

void Run()
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Labels &ids = *s_Labels;
    while (Onyx::Running())
    {
        handleEvents();
        gui->FullScreenDockSpace(ids.MainDockSpace,
                                 Onyx::GuiDockNodeFlag_CanBeEmpty | Onyx::GuiDockNodeFlag_StartWithTabBarHidden,
                                 Onyx::GuiWindowFlag_NoBackground | Onyx::GuiWindowFlag_MousePassThrough |
                                     Onyx::GuiWindowFlag_DockSpaceUndockWhenNotSubmitted);

        drawEditorWindow();
        drawHierarchyWindow();
        drawEntityWindow();
        drawAssetBrowserWindow();
        drawConsoleWindow();
        drawSceneWindow();
        drawViewportWindow();

        const Scene active = s_Editor->Project.ActiveScene;
        Scene_FlushContexts(active);
        drawAxes<D2>();
        drawAxes<D3>();
        Scene_Render(active);

        gui->Draw();

        Onyx::Transfer();
        Onyx::Render();
    }
}

void Terminate()
{
    // window and gui are destroyed automatically
    s_Editor.Destruct();
    s_Labels.Destruct();
    Onyx::Terminate();
}

Scene Scene_Create()
{
    return s_Editor->Project.CreateScene();
}
void Scene_Destroy(const Scene sc)
{
    s_Editor->Project.DestroyScene(sc);
}

Viewport Scene_CreateViewport(const Scene sc, const u32v2 &resolution)
{
    return s_Editor->Project.Scenes[sc].CreateViewport(resolution);
}
void Scene_DestroyViewport(const Scene sc, const Viewport vp)
{
    EditorScene &scene = s_Editor->Project.Scenes[sc];
    scene.DestroyViewport(scene.Viewports[vp]);
}
template <Dimension D> RenderContext Scene_CreateRenderContext(const Scene sc)
{
    return s_Editor->Project.Scenes[sc].CreateRenderContext<D>();
}
template <Dimension D> void Scene_DestroyRenderContext(const Scene sc, const RenderContext ctx)
{
    EditorScene &scene = s_Editor->Project.Scenes[sc];
    scene.DestroyRenderContext(scene.GetContexts<D>()[ctx]);
}
void Scene_FlushContexts(const Scene sc)
{
    s_Editor->Project.Scenes[sc].FlushContexts();
}
Result<> Scene_Serialize(const Scene sc, const TKit::TierPath &path)
{
    return s_Editor->Project.Scenes[sc].Serialize(path);
}

TKit::Registry &Scene_GetRegistry(const Scene sc)
{
    return s_Editor->Project.Scenes[sc].Registry;
}
} // namespace Engine
