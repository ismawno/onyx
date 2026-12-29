#include "components.hpp"
#include "project.hpp"
#include "editor_undo_redo.hpp"
#include "editor_console.hpp"
#include "editor_theme.hpp"
#include "onyx/resources.hpp"
#include "onyx/gui.hpp"
#include "onyx/onyx.hpp"
#include "onyx/dialog.hpp"

#define EDITOR_NAME_BUF_SIZE 64
#define EDITOR_NAME_BY_DIM(dim, name) (scene.HasBothDimensions() ? (dim " " name) : (name))

namespace Engine
{
bool Initialize();
void Run();
void Terminate();

using OptYamlTree = TKit::Optional<YamlTree>;
enum Panel : u8
{
    Panel_Hierarchy,
    Panel_Entity,
    Panel_Console,
    Panel_AssetBrowser,
    Panel_Scene,
    Panel_ProjectSettings,
    Panel_Count
};

struct PanelInfo
{
    Onyx::GuiLabel Label;
    bool Enabled;
};

struct Editor
{
    Onyx::Window *Window = nullptr;
    Onyx::Gui *Gui = nullptr;

    Console Console{};
    UndoRedo UndoRedo{};

    Project Project{};

    TKit::FixedArray<PanelInfo, Panel_Count> Panels{};
    Onyx::LayoutId MainDockSpaceId = "__onyx_editor_Main_dockspace";
    Onyx::LayoutId EditorDockSpaceId = "__onyx_editor_Dockspace";
    Onyx::LayoutId EditorWindowId = "__onyx_editor_Window";
};

static TKit::Storage<Editor> s_Editor{};

SceneData &getScene()
{
    return s_Editor->Project.CurrentScene;
}
ViewportData &getViewport(const Viewport vp)
{
    return getScene().Viewports[vp];
}
TKit::Registry &getRegistry()
{
    return getScene().Registry;
}
template <Dimension D> EditorCamera<D> &getCamera(const Camera cam)
{
    return getScene().GetCameras<D>()[cam];
}
template <Dimension D> ViewData<D> &getView(const Viewport vp, const View rv)
{
    return getViewport(vp).GetViews<D>()[rv];
}
template <Dimension D> ContextData<D> &getContext(const Context ctx)
{
    return getScene().GetContexts<D>()[ctx];
}

static Onyx::Window *createMainWindow()
{
#ifdef TKIT_ENABLE_ENSURE
    const char *title = "Onyx editor - " ONYX_VERSION " - [DEBUG]";
#else
    const char *title = "Onyx editor - " ONYX_VERSION;
#endif
    return Onyx::OpenWindow({.Window = {.Title = title, .PresentMode = s_Editor->Project.Settings.PresentMode},
                             .TargetDeltaTime = s_Editor->Project.Settings.DeltaTarget});
}

static Onyx::Gui *createMainGui(Onyx::Window *win, const TKit::TierPath &deserializePath)
{
    Onyx::Gui *gui = win->CreateGui(CreateGuiSpecs(s_Editor->Project.Settings.GuiFlags));
    const auto desRes = gui->Deserialize(deserializePath);

    ONYX_LOG_RESULT_WARNING(desRes);
    if (!desRes)
    {
        const Onyx::LayoutId mainViewportId = 0u;

        const auto &panels = s_Editor->Panels;
        gui->DeclareWindow(s_Editor->EditorWindowId);
        gui->DeclareDockSpace(s_Editor->EditorDockSpaceId, s_Editor->EditorWindowId);

        const Onyx::GuiDockNode *mainTree = Onyx::DockTabBar(s_Editor->EditorWindowId);
        const Onyx::LayoutId bottomTabs[] = {panels[Panel_Console].Label.Id, panels[Panel_AssetBrowser].Label.Id};
        const Onyx::GuiDockNode *editorTree = Onyx::DockSplit(
            Onyx::LayoutAxis_Vertical, 0.15f,
            Onyx::DockSplit(Onyx::LayoutAxis_Horizontal, 0.65f, Onyx::DockTabBar(panels[Panel_Hierarchy].Label.Id),
                            Onyx::DockTabBar(panels[Panel_Entity].Label.Id)),
            Onyx::DockSplit(Onyx::LayoutAxis_Horizontal, 0.65f,
                            Onyx::DockSplit(Onyx::LayoutAxis_Vertical, 0.65f, Onyx::DockTabBar(mainViewportId),
                                            Onyx::DockTabBar(panels[Panel_Scene].Label.Id)),
                            Onyx::DockTabBar(TKit::Span<const Onyx::LayoutId>(bottomTabs))));

        gui->ApplyDockTree(s_Editor->MainDockSpaceId, mainTree);
        gui->ApplyDockTree(s_Editor->EditorDockSpaceId, editorTree);
    }

    return gui;
}

struct ProjectLauncherResult
{
    Project Project{};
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
            res.Project.Path = ppath;
            res.Project.Assets.Registry.RegisterBuiltins();
            res.Project.Assets.ChangeDir(res.Project.GetAssetsPath());
            if (info.DefaultScene)
            {
                if (info.StartDimension == D2)
                    res.Project.LoadDefaultScene<D2>("Scene");
                else
                    res.Project.LoadDefaultScene<D3>("Scene");
            }

            const auto destroyProject = [&](const auto result) {
                res.Project.Destroy();
                res.Project = {};
                info.LastError = result.GetError().ToString();
            };

            const auto serRes = res.Project.Serialize();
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
                const auto desRes = Project::Deserialize(ppath);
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
    Onyx::Gui *gui = Onyx::CreateFloatingGui(CreateGuiSpecs());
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

// TODO(Isma): We need to have TKit::Hash return the same hash everytime and be fast
// TODO(Isma): Expose circle parameters in layout.hpp, in the shapes, then ask for the transparent window bckg fix,
// regarding the borders and the rings
// TODO(Isma): We need selection boxes for the asset browser and entities :(
// TODO(Isma): Steps that need doing:
// - light entities/shadows etc
// - asset browser: filesystem
// - asset browser: create file/create dir/delete file/delete dir - icons to create/delete
// - asset browser: breadcrums/double click navigate to other folders
// - asset browser: scenes
// - asset browser: images
// - asset browser: materials
// - image slots
// - material slots
// - material editor
// - shader hooks/hot reload
// TODO(Isma): BUG: double click on a deleted project messes up
// TODO(Isma): igual no usar onyx device/graph device como una env var?? exponerlo como param
// TODO(Isma): wireframe
// TODO(Isma): MSAA we should support editing this at runtime, now that we are able to easily re-create pipelines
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

static void setProject(const Project &p)
{
    s_Editor->Project.Destroy();
    s_Editor->UndoRedo.Clear();
    s_Editor->Console.Clear();
    s_Editor->Project = p;
}

constexpr Onyx::CodePoint FolderIcon = 0x1F5C0;
constexpr Onyx::CodePoint FileIcon = 0x1F5CE;
constexpr Onyx::CodePoint PlusIcon = 0x1F7A3;
constexpr Onyx::CodePoint BinIcon = 0x1F5D1;

bool Initialize()
{
    Onyx::Initialize();
    Onyx::DefaultResourcesOptions opts{};
    opts.FontOpts.CharSet.Load(FolderIcon);
    opts.FontOpts.CharSet.Load(FileIcon);
    opts.FontOpts.CharSet.Load(PlusIcon);
    opts.FontOpts.CharSet.Load(BinIcon);
    Onyx::Resources_CreateDefault(opts);

    s_Editor.Construct();

    auto &panels = s_Editor->Panels;
    panels[Panel_Hierarchy] = {"Hierarchy", true};
    panels[Panel_Entity] = {"Entity", true};
    panels[Panel_Console] = {"Console", true};
    panels[Panel_AssetBrowser] = {"Asset browser", true};
    panels[Panel_Scene] = {"Scene", true};
    panels[Panel_ProjectSettings] = {"Project settings", false};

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

template <typename F1, typename F2> static void undoRedo_Lambda(F1 &&undo, F2 &&redo, const char *name = nullptr)
{
    s_Editor->UndoRedo.Do(LambdaCommand{std::forward<F1>(undo), std::forward<F2>(redo), name});
}

template <typename T, typename U, typename F>
static void undoRedo_LambdaValue(T &&prev, U &&curr, F &&undoRedo, const char *name = nullptr)
{
    if constexpr (std::equality_comparable<T>)
    {
        if (curr != prev)
            s_Editor->UndoRedo.Do(LambdaValueCommand{std::forward<F>(undoRedo), prev, curr, name});
    }
    else
        s_Editor->UndoRedo.Do(LambdaValueCommand{std::forward<F>(undoRedo), prev, curr, name});
}
template <typename F> static void undoRedo_ContinuousWidget(F undoRedo, const char *name = nullptr)
{
    Onyx::Gui *gui = s_Editor->Gui;
    static LambdaCommand cmd{};
    cmd.Name = name;
    if (gui->IsItemActivated())
        cmd.UndoFn = undoRedo;
    if (gui->IsItemDeactivatedAfterEdit())
    {
        cmd.RedoFn = undoRedo;
        s_Editor->UndoRedo.Do(std::move(cmd));
    }
}
template <typename F>
static bool undoRedo_CheckBox(const Onyx::GuiLabel label, bool *enable, F &&undoRedo, const char *name = nullptr)
{
    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->CheckBox(label, enable))
    {
        undoRedo_LambdaValue(!*enable, *enable, std::forward<F>(undoRedo), name);
        return true;
    }
    return false;
}
template <typename T, typename U, typename F>
static bool undoRedo_CheckBoxFlags(const Onyx::GuiLabel label, T *flags, const U flag, F &&undoRedo,
                                   const char *name = nullptr)
{
    Onyx::Gui *gui = s_Editor->Gui;
    const T pflags = *flags;
    if (gui->CheckBoxFlags(label, flags, flag))
    {
        undoRedo_LambdaValue(pflags, *flags, std::forward<F>(undoRedo), name);
        return true;
    }
    return false;
}

template <typename C>
static void undoRedo_Component(const Entity e, const C &prev, const C &curr, const char *name = nullptr)
{
    const auto undoRedo = [=](const C &comp) {
        C *actual = getRegistry().GetComponent<C>(e);
        if (actual)
            *actual = comp;
    };
    undoRedo_LambdaValue(prev, curr, undoRedo, name);
}
template <typename C>
static void undoRedo_ComponentContinuous(const Entity e, const C &prev, const char *name = nullptr)
{
    undoRedo_ContinuousWidget(
        [=] {
            C *comp = getRegistry().GetComponent<C>(e);
            if (comp)
                *comp = prev;
        },
        name);
}

static void drawEditorWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    static ProjectLauncherDrawInfo launcherInfo{};

    gui->PushStyleVar(Onyx::GuiStyle_ContentAreaPadding, 0.f);
    const bool opened =
        gui->BeginWindow({s_Editor->EditorWindowId, s_Editor->Project.GetName()}, Onyx::GuiWindowFlag_MenuBar);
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

        gui->DockSpace(s_Editor->EditorDockSpaceId, Onyx::GuiDockNodeFlag_CanBeEmpty, Onyx::GuiWindowFlag_ChildGrow);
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
                        s_Editor->Project.Path = ppath;
                        ONYX_LOG_EXPRESSION_ERROR(s_Editor->Project.Serialize());
                        ONYX_LOG_EXPRESSION_ERROR(s_Editor->Gui->Serialize());
                    }
                }
                gui->EndMenu();
            }
            if (gui->BeginMenu("Edit"))
            {
                gui->BeginDisabled(!s_Editor->UndoRedo.CanUndo());

                const char *uname = s_Editor->UndoRedo.NextUndoName();
                const TKit::StackString utitle = uname ? TKit::StackString::Format("Undo '{}'", uname) : "Undo";
                if (gui->MenuItemWithHint({"Undo", utitle}, "C-z"))
                    s_Editor->UndoRedo.Undo();

                gui->EndDisabled();

                gui->BeginDisabled(!s_Editor->UndoRedo.CanRedo());

                const char *rname = s_Editor->UndoRedo.NextRedoName();
                const TKit::StackString rtitle = rname ? TKit::StackString::Format("Redo '{}'", rname) : "Redo";
                if (gui->MenuItemWithHint({"Redo", rtitle}, "C-y"))
                    s_Editor->UndoRedo.Redo();

                gui->EndDisabled();

                gui->EndMenu();
            }
            if (gui->BeginMenu("Windows"))
            {
                for (PanelInfo &pinfo : s_Editor->Panels)
                    gui->MenuItem(pinfo.Label, &pinfo.Enabled);
                gui->EndMenu();
            }
            if (gui->BeginMenu("Tools"))
            {
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
                const bool canReload = Onyx::CanCompileNativeShaders();
#else
                const bool canReload = false;
#endif
                gui->BeginDisabled(!canReload);
                if (gui->MenuItem("Reload shaders"))
                {
                    ONYX_LOG_EXPRESSION_ERROR(Onyx::ReloadShaders(Onyx::ShaderCompileOptions::Full()));
                }
                gui->EndDisabled();
                gui->EndMenu();
            }
            gui->EndMenuBar();
        }
        gui->EndWindow();
    }
}
static void drawProjectSettingsWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    PanelInfo &pinfo = s_Editor->Panels[Panel_ProjectSettings];
    if (gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
    {
        ProjectSettings &settings = s_Editor->Project.Settings;
        if (gui->CheckBoxFlags("GUI Window promotions", &settings.GuiFlags, Onyx::GuiFlag_WindowPromotions))
            s_Editor->Gui->Flags = settings.GuiFlags;

        const bool changedPs = gui->DropDown("Present mode", &settings.PresentMode, "VSync#Immediate");
        if (changedPs)
            s_Editor->Window->SetPresentMode(settings.PresentMode);
        if (settings.PresentMode != Graph::PresentMode_VSync)
        {
            const bool changedFps = gui->CheckBox("Unlimited FPS", &settings.UnlimitedFps);
            if (!settings.UnlimitedFps)
            {
                u32 fps = u32(1.f / settings.DeltaTarget.AsSeconds());
                if (gui->HorizontalSlider("Target delta time (ms)", &fps, 30, 240) || changedFps || changedPs)
                {
                    settings.DeltaTarget = TKit::Timespan::FromSeconds(1.f / f32(fps));
                    Onyx::SetTargetDeltaTime(s_Editor->Window, settings.DeltaTarget);
                }
            }
            else if (changedFps || changedPs)
                Onyx::SetTargetDeltaTime(s_Editor->Window, TKit::Timespan::FromNanoseconds(0));
        }
        const TKit::Timespan dt = Onyx::GetDeltaTime(s_Editor->Window);
        const u32 actualFps = u32(1.f / dt.AsSeconds());
        gui->Text("Frame time: {:.2f} ms ({} fps)", dt.AsMilliseconds(), actualFps);
        gui->EndWindow();
    }
}
static void drawViewportWindow()
{
    SceneData &scene = getScene();
    TKit::TierHive<ViewportData, Viewport> &vps = scene.Viewports;
    if (vps.IsEmpty())
        return;

    Onyx::Gui *gui = s_Editor->Gui;
    const auto drawViewportWindow = [&](const Viewport vp) {
        ViewportData &viewport = vps[vp];
        if (gui->BeginWindow({vp.Value, viewport.Name}, &viewport.Visible, Onyx::GuiWindowFlag_MenuBar))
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
    PanelInfo &pinfo = s_Editor->Panels[Panel_Hierarchy];
    if (gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
    {
        SceneData &scene = getScene();
        TKit::Registry &r = getRegistry();
        const auto createEntity = [](const OptYamlTree &tree = OptYamlTree::None()) {
            if (tree)
                ONYX_CHECK_RESULT(getScene().DeserializeEntity(*tree));
            else
                getScene().CreateEntity();
        };
        const auto destroyEntity = [](const Entity e) {
            SceneData &sc = getScene();
            sc.DestroyEntity(e);
            if (e == sc.SelectedEntity)
                sc.SelectedEntity = NullEntity;
        };
        if (gui->Button("Add entity", Onyx::GuiButtonFlag_SpanFullWidth))
        {
            const Entity e = r.CreateEntity();
            r.AddComponent<NameComponent>(e, EDITOR_DEFAULT_NAME("Entity", e));
            const auto undo = std::bind_front(destroyEntity, e);
            const auto redo = createEntity;
            undoRedo_Lambda(undo, redo, "Add entity");
        }

        r.IterateEntitiesByInsertionOrder([&](const Entity e) {
            const NameComponent *nc = r.GetComponent<NameComponent>(e);
            TKIT_ASSERT(nc, "[ONYX][EDITOR] All editor entities must have a name, but entity {} does not", e);
            gui->PushPanel(Onyx::LayoutDirection_LeftToRight);

            gui->PushId(e.Value);
            const bool selected = e == scene.SelectedEntity;
            if (gui->Button(Onyx::CodePoint_Cross))
            {
                const YamlTree enttTree = scene.SerializeEntity(e);
                r.DestroyEntity(e);
                if (selected)
                    scene.SelectedEntity = NullEntity;

                const auto undo = std::bind_front(createEntity, enttTree);
                const auto redo = std::bind_front(destroyEntity, e);
                undoRedo_Lambda(undo, redo, "Remove entity");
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
template <Dimension D> static void displayComponents(const Entity e, TKit::Registry &registry)
{
    Onyx::Gui *gui = s_Editor->Gui;
    gui->PushId(u32(D));

    bool remove;
    bool open;
    const auto pushTree = [&](const char *name) {
        gui->PushId(name);
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        remove = gui->Button(Onyx::CodePoint_Cross);
        open = gui->PushTree(name, Onyx::GuiTreeFlag_NoIndent);
    };

    const auto popTree = [&] {
        if (open)
            gui->PopTree();
        gui->PopPanel();
        gui->PopId();
    };

    const auto editDegrees = [&]<typename T>(const char *name, T &rads, const f32 mn = 0.f, const f32 mx = 0.f) {
        T degs = Math::Degrees(rads);
        if (mn == 0.f && mx == 0.f)
        {
            if (gui->HorizontalDrag(name, &degs))
                rads = Math::Radians(degs);
        }
        else
        {
            if (gui->HorizontalSlider(name, &degs, mn, mx))
                rads = Math::Radians(degs);
        }
    };

    TransformComponent<D> *transform = registry.GetComponent<TransformComponent<D>>(e);
    constexpr f32 speed = 0.03f;
    if (transform)
    {
        if constexpr (D == D2)
            pushTree("Transform 2D");
        else
            pushTree("Transform 3D");

        if (open)
        {
            Onyx::Transform<D> &t = transform->Transform;
            const TransformComponent<D> prev = *transform;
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

            gui->HorizontalDrag("Translation", &t.Translation, speed);
            undoRedo_ComponentContinuous(e, prev, "Translation");
            resetPopup("Reset##Translation", t.Translation, f32v<D>{0.f});

            gui->HorizontalDrag("Scale", &t.Scale, speed);
            undoRedo_ComponentContinuous(e, prev, "Scale");
            resetPopup("Reset##Scale", t.Scale, f32v<D>{1.f});

            if constexpr (D == D2)
                editDegrees("Rotation", t.Rotation);
            else
            {
                f32q &q = t.Rotation;
                f32v3 euler = Math::Degrees(Math::ToEulerAngles(q));
                if (gui->HorizontalDrag("Rotation", &euler, speed))
                    q = f32q::FromEulerAngles(Math::Radians(euler));
            }
            undoRedo_ComponentContinuous(e, prev, "Rotation");
            resetPopup("Reset##Rotation", t.Rotation, Onyx::RotType<D>::Identity);
        }
        popTree();
        if (remove)
            registry.RemoveComponent<TransformComponent<D>>(e);
    }

    MeshComponent<D> *mc = registry.GetComponent<MeshComponent<D>>(e);
    if (mc)
    {
        if constexpr (D == D2)
            pushTree("Mesh 2D");
        else
            pushTree("Mesh 3D");

        if (open)
        {
            const MeshComponent<D> prev = *mc;
            if (gui->DropDown("Kind", &mc->Kind, "Static#Parametric"))
                undoRedo_Component(e, prev, *mc, "Kind");

            gui->ColorEditor("Base color", &mc->Color);
            undoRedo_ComponentContinuous(e, prev, "Base color");

            if (mc->Kind == MeshKind_Static)
            {
                u32 selected = TKIT_U32_MAX;
                const Uuid currentId = mc->StatMesh.Uuid;

                TKit::StackArray<TKit::TierString> names{};
                TKit::StackArray<Uuid> uuids{};

                AssetRegistry &assets = s_Editor->Project.Assets.Registry;
                names.Reserve(assets.Entries.GetSize());
                uuids.Reserve(assets.Entries.GetSize());

                const auto buildPossibleMeshes = [&] {
                    for (const auto &[id, entry] : assets.Entries)
                        if (entry.Type == AssetType_StaticMesh && entry.Dim == D)
                        {
                            if (currentId == id)
                                selected = names.GetSize();
                            names.Append(entry.Name);
                            uuids.Append(id);
                        }
                };
                buildPossibleMeshes();
                if (gui->DropDown<TKit::TierString>("Shape##Static", &selected, names))
                {
                    mc->StatMesh = assets.Load(uuids[selected]);
                    undoRedo_Component(e, prev, *mc, "Shape");
                }
            }
            else
            {
                const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();
                TKit::StaticArray<Onyx::ParametricMesh, 8> defShapes{};

                const char *candidates;
                defShapes.Append(defRes.GetResources<D>().Stadium);
                defShapes.Append(defRes.GetResources<D>().RoundedRect);
                if constexpr (D == D3)
                {
                    defShapes.Append(defRes.Resources3.Capsule);
                    defShapes.Append(defRes.Resources3.RoundedBox);
                    defShapes.Append(defRes.Resources3.Torus);
                    candidates = "Stadium#RoundedRect#Capsule#RoundedBox#Torus";
                }
                else
                    candidates = "Stadium#RoundedRect";

                if (gui->DropDown("Shape##Param", &mc->ParamType, candidates))
                {
                    mc->ParamMesh = defShapes[mc->ParamType];
                    undoRedo_Component(e, prev, *mc, "Shape");
                }

                const auto checkBoxFlags = [&](const char *name, const Onyx::ParametricFlagBit bit) {
                    if (gui->CheckBoxFlags(name, &mc->Parameters.Flags, bit))
                        undoRedo_Component(e, prev, *mc, name);
                };
                if (mc->ParamType == ParametricMesh_Stadium)
                {
                    checkBoxFlags("No top cap", Onyx::StadiumFlag_NoTopCap);
                    checkBoxFlags("No bottom cap", Onyx::StadiumFlag_NoBottomCap);
                }
                else if (mc->ParamType == ParametricMesh_RoundedRect)
                {
                    checkBoxFlags("No top left cap", Onyx::RoundedRectFlag_NoTopLeftCap);
                    checkBoxFlags("No top right cap", Onyx::RoundedRectFlag_NoTopRightCap);
                    checkBoxFlags("No bottom left cap", Onyx::RoundedRectFlag_NoBottomLeftCap);
                    checkBoxFlags("No bottom right cap", Onyx::RoundedRectFlag_NoBottomRightCap);
                }

#define EDIT_ATTRIB(name)                                                                                              \
    if constexpr (requires(const T &t) { t.name; })                                                                    \
    {                                                                                                                  \
        gui->HorizontalDrag(#name, &meshParams.name, 0.05f, 0.f, TKIT_F32_MAX);                                        \
        undoRedo_ComponentContinuous(e, prev, #name);                                                                  \
    }
                const auto edit = [&](auto &meshParams) {
                    using T = decltype(meshParams);
                    EDIT_ATTRIB(Width);
                    EDIT_ATTRIB(Height);
                    EDIT_ATTRIB(Length);
                    EDIT_ATTRIB(Radius);
                    EDIT_ATTRIB(InnerRadius);
                    EDIT_ATTRIB(OuterRadius);
                };

#undef EDIT_ATTRIB

                mc->VisitParam(edit);
            }
        }
        popTree();
        if (remove)
            registry.RemoveComponent<MeshComponent<D>>(e);
    }

    DirLightComponent<D> *dlc = registry.GetComponent<DirLightComponent<D>>(e);
    if (dlc)
    {
        if constexpr (D == D2)
            pushTree("Directional light 2D");
        else
            pushTree("Directional light 3D");

        if (open)
        {
            const DirLightComponent<D> prev = *dlc;
            Onyx::DirectionalLightParameters<D> &params = dlc->Parameters;

            gui->ColorEditor("Tint", &params.Tint);
            undoRedo_ComponentContinuous(e, prev, "Tint");

            if (gui->CheckBoxFlags("Casts shadows", &params.Flags, Onyx::LightFlag_CastShadows))
                undoRedo_Component(e, prev, *dlc, "Casts shadows");

            if (params.Flags & Onyx::LightFlag_CastShadows)
            {
                gui->HorizontalSeparator("Shadow parameters");
                if (gui->CheckBoxFlags("PCF", &params.Flags, Onyx::LightFlag_PCF))
                    undoRedo_Component(e, prev, *dlc, "PCF");
                if (gui->CheckBoxFlags("PCSS", &params.Flags, Onyx::LightFlag_PCSS))
                    undoRedo_Component(e, prev, *dlc, "PCSS");
                if constexpr (D == D2)
                {
                    gui->HorizontalSlider("Depth bias", &params.DepthBias, 0.f, 0.05f, nullptr, 1,
                                          Onyx::GuiSliderFlag_Logarithmic);
                    undoRedo_ComponentContinuous(e, prev, "Depth bias");
                    gui->HorizontalDrag("Shadow offset", &params.ShadowOffset, speed);
                    undoRedo_ComponentContinuous(e, prev, "Shadow offset");
                    gui->HorizontalDrag("Shadow extent", &params.ShadowExtent, speed, 0.f, TKIT_F32_MAX);
                    undoRedo_ComponentContinuous(e, prev, "Shadow extent");
                }
                else
                {
                    Onyx::DirectionalLightParameters<D3> &params3 = params;
                    Onyx::ShadowCascadeParameters &sparams = params3.Cascades;
                    SortedNameIds<View> labels{};
                    getScene().Viewports.IterateByInsertionOrder(
                        [&](const ViewportData &vp) { FillSortedNameIds(labels, vp.GetViews<D>(), vp.Name); });

                    u32 selected = labels.Ids.FindIndex(dlc->CascadeView);
                    if (gui->DropDown<TKit::TierString>("Cascade view", &selected, labels.Names))
                    {
                        undoRedo_Component(e, prev, *dlc, "Cascade view");
                        dlc->CascadeView = labels.GetIdentity(selected);
                    }
                    gui->HorizontalSlider("Cascade count", &sparams.Count, 0, ONYX_3D_MAX_CASCADES);
                    undoRedo_ComponentContinuous(e, prev, "Cascade count");
                    gui->HorizontalSlider("Depth bias", sparams.DepthBias.GetData(), 0.f, 0.05f, nullptr, sparams.Count,
                                          Onyx::GuiSliderFlag_Logarithmic);
                    undoRedo_ComponentContinuous(e, prev, "Depth bias");
                    gui->HorizontalSlider("ZMul", &sparams.ZMul, 0.f, 6.f);
                    undoRedo_ComponentContinuous(e, prev, "ZMul");
                    gui->HorizontalSlider("Overlap", &sparams.Overlap, 0.f, 2.f);
                    undoRedo_ComponentContinuous(e, prev, "Overlap");
                    gui->HorizontalSlider("Lambda", &sparams.Lambda, 0.f, 2.f);
                    undoRedo_ComponentContinuous(e, prev, "Lambda");
                }
                gui->HorizontalLine();
            }
            gui->HorizontalDrag("Offset", &params.Offset, speed);
            undoRedo_ComponentContinuous(e, prev, "Offset");
            gui->HorizontalDrag("Extent", &params.Extent, speed, 0.f, TKIT_F32_MAX);
            undoRedo_ComponentContinuous(e, prev, "Extent");
            gui->HorizontalSlider("Decay", &params.Decay, 0.f, 1.f);
            undoRedo_ComponentContinuous(e, prev, "Decay");

            if constexpr (D == D2)
                editDegrees("Angle", params.Angle, -180.f, 180.f);
            else
                editDegrees("Direction", params.Direction, -180.f, 180.f);
            undoRedo_ComponentContinuous(e, prev, "Direction");

            editDegrees("Angle size", params.AngleSize, -180.f, 180.f);
            undoRedo_ComponentContinuous(e, prev, "Angle size");

            gui->HorizontalSlider("Intensity", &params.Intensity, 0.f, 1.f);
            undoRedo_ComponentContinuous(e, prev, "Intensity");
        }
        popTree();
        if (remove)
            registry.RemoveComponent<DirLightComponent<D>>(e);
    }

    PointLightComponent<D> *plc = registry.GetComponent<PointLightComponent<D>>(e);
    if (plc)
    {
        if constexpr (D == D2)
            pushTree("Point light 2D");
        else
            pushTree("Point light 3D");

        if (open)
        {
            const PointLightComponent<D> prev = *plc;
            Onyx::PointLightParameters<D> &params = plc->Parameters;

            gui->HorizontalDrag("Position", &params.Position, speed);
            undoRedo_ComponentContinuous(e, prev, "Position");

            gui->ColorEditor("Tint", &params.Tint);
            undoRedo_ComponentContinuous(e, prev, "Tint");

            if (gui->CheckBoxFlags("Casts shadows", &params.Flags, Onyx::LightFlag_CastShadows))
                undoRedo_Component(e, prev, *plc, "Casts shadows");

            if (params.Flags & Onyx::LightFlag_CastShadows)
            {
                gui->HorizontalSeparator("Shadow parameters");
                if (gui->CheckBoxFlags("PCF", &params.Flags, Onyx::LightFlag_PCF))
                    undoRedo_Component(e, prev, *plc, "PCF");
                if (gui->CheckBoxFlags("PCSS", &params.Flags, Onyx::LightFlag_PCSS))
                    undoRedo_Component(e, prev, *plc, "PCSS");

                if (params.Flags & Onyx::LightFlag_PCSS)
                {
                    gui->HorizontalSlider("Light size", &params.LightSize, 0.001f, 0.1f, nullptr, 1,
                                          Onyx::GuiSliderFlag_Logarithmic);
                    undoRedo_ComponentContinuous(e, prev, "Light size");
                }

                gui->HorizontalSlider("Depth bias", &params.DepthBias, 0.f, 0.05f, nullptr, 1,
                                      Onyx::GuiSliderFlag_Logarithmic);
                undoRedo_ComponentContinuous(e, prev, "Depth bias");

                gui->HorizontalDrag("Shadow radius", &params.ShadowRadius, speed, 0.f, TKIT_F32_MAX);
                undoRedo_ComponentContinuous(e, prev, "Shadow radius");
            }
            gui->HorizontalSlider("Radius", &params.LightRadius, 0.f, 16.f);
            undoRedo_ComponentContinuous(e, prev, "Radius");
            gui->HorizontalSlider("Intensity", &params.Intensity, 0.f, 1.f);
            undoRedo_ComponentContinuous(e, prev, "Intensity");
        }
        popTree();
        if (remove)
            registry.RemoveComponent<PointLightComponent<D>>(e);
    }
    if constexpr (D == D3)
    {
        SpotLightComponent *slc = registry.GetComponent<SpotLightComponent>(e);
        if (slc)
        {
            pushTree("Spot light");

            if (open)
            {
                const SpotLightComponent prev = *slc;
                Onyx::SpotLightParameters &params = slc->Parameters;

                gui->HorizontalDrag("Position", &params.Position, speed);
                undoRedo_ComponentContinuous(e, prev, "Position");

                gui->ColorEditor("Tint", &params.Tint);
                undoRedo_ComponentContinuous(e, prev, "Tint");
                if (gui->CheckBoxFlags("Casts shadows", &params.Flags, Onyx::LightFlag_CastShadows))
                    undoRedo_Component(e, prev, *slc, "Casts shadows");

                if (params.Flags & Onyx::LightFlag_CastShadows)
                {
                    gui->HorizontalSeparator("Shadow parameters");
                    if (gui->CheckBoxFlags("PCF", &params.Flags, Onyx::LightFlag_PCF))
                        undoRedo_Component(e, prev, *slc, "PCF");
                    if (gui->CheckBoxFlags("PCSS", &params.Flags, Onyx::LightFlag_PCSS))
                        undoRedo_Component(e, prev, *slc, "PCSS");

                    if (params.Flags & Onyx::LightFlag_PCSS)
                    {
                        gui->HorizontalSlider("Light size", &params.LightSize, 0.001f, 0.1f, nullptr, 1,
                                              Onyx::GuiSliderFlag_Logarithmic);
                        undoRedo_ComponentContinuous(e, prev, "Light size");
                    }

                    gui->HorizontalSlider("Depth bias", &params.DepthBias, 0.f, 0.05f, nullptr, 1,
                                          Onyx::GuiSliderFlag_Logarithmic);
                    undoRedo_ComponentContinuous(e, prev, "Depth bias");

                    gui->HorizontalDrag("Shadow range", &params.ShadowRange, speed, 0.f, TKIT_F32_MAX);
                    undoRedo_ComponentContinuous(e, prev, "Shadow range");
                }
                editDegrees("Field of view", params.FieldOfView, 10.f, 80.f);
                undoRedo_ComponentContinuous(e, prev, "Field of view");
                gui->HorizontalSlider("Range", &params.LightRange, 0.f, 16.f);
                undoRedo_ComponentContinuous(e, prev, "Range");
                gui->HorizontalSlider("Decay", &params.Decay, 0.f, 16.f);
                undoRedo_ComponentContinuous(e, prev, "Decay");
                gui->HorizontalSlider("Intensity", &params.Intensity, 0.f, 1.f);
                undoRedo_ComponentContinuous(e, prev, "Intensity");
            }
        }
    }

    ContextComponent<D> *rc = registry.GetComponent<ContextComponent<D>>(e);
    if (rc)
    {
        if constexpr (D == D2)
            pushTree("Render context 2D");
        else
            pushTree("Render context 3D");

        if (open)
        {
            const ContextComponent<D> prev = *rc;
            const TKit::TierHive<ContextData<D>, Context> &ctxs = getScene().GetContexts<D>();
            if (!ctxs.IsEmpty())
            {
                const SortedNameIds labels = CreateSortedNameIds(ctxs);
                u32 selected = labels.Ids.FindIndex(rc->Context);
                if (gui->DropDown<TKit::TierString>("Context", &selected, labels.Names))
                {
                    undoRedo_Component(e, prev, *rc, "Context");
                    rc->Context = labels.GetIdentity(selected);
                }
            }
            else
            {
                gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Honey);
                gui->TextRaw("No context has been added. Add one from the 'Scene' tab");
                gui->PopStyleColor();
            }
        }
        popTree();
        if (remove)
            registry.RemoveComponent<ContextComponent<D>>(e);
    }
    gui->PopId();
}

static void drawEntityWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    SceneData &scene = getScene();

    PanelInfo &pinfo = s_Editor->Panels[Panel_Entity];
    const Entity e = scene.SelectedEntity;
    if (e != NullEntity && gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
    {
        TKit::Registry &r = getRegistry();
        const auto hasAllComponents = [&] {
            if (scene.HasBothDimensions())
                return r.HasAllComponents(AllComponents{}, e);
            else if (scene.HasDimension<D2>())
                return r.HasAllComponents(AllComponentsWithDimension<D2>{}, e);
            return r.HasAllComponents(AllComponentsWithDimension<D3>{}, e);
        };

        if (gui->BeginPopup("Components"))
        {
            AssetRegistry &assets = s_Editor->Project.Assets.Registry;
            const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();
            const MeshComponent<D2> defMesh2 = {assets.Load(BuiltinResource_Quad2), defRes.Resources2.Stadium};
            const MeshComponent<D3> defMesh3 = {assets.Load(BuiltinResource_Quad3), defRes.Resources3.Capsule};

            const ContextComponent<D2> defCtx2 = {scene.Contexts2.IsEmpty() ? NullIdentity
                                                                            : scene.Contexts2.AtByIndex(0).Id};
            const ContextComponent<D3> defCtx3 = {scene.Contexts3.IsEmpty() ? NullIdentity
                                                                            : scene.Contexts3.AtByIndex(0).Id};

            if (scene.HasBothDimensions())
            {
                chooseComponent<TransformComponent>(e, "Transform", r);
                chooseComponent<MeshComponent>(e, "Mesh", r, defMesh2, defMesh3);
                chooseComponent<DirLightComponent>(e, "Directional light", r);
                chooseComponent<PointLightComponent>(e, "Point light", r);
                chooseComponent<SpotLightComponent>(e, "Spot light", r);
                chooseComponent<ContextComponent>(e, "Render context", r, defCtx2, defCtx3);
            }
            else if (scene.HasDimension<D2>())
            {
                chooseComponent<TransformComponent<D2>>(e, "Transform", r);
                chooseComponent<MeshComponent<D2>>(e, "Mesh", r, defMesh2);
                chooseComponent<DirLightComponent<D2>>(e, "Directional light", r);
                chooseComponent<PointLightComponent<D2>>(e, "Point light", r);
                chooseComponent<ContextComponent<D2>>(e, "Render context", r, defCtx2);
            }
            else
            {
                chooseComponent<TransformComponent<D3>>(e, "Transform", r);
                chooseComponent<MeshComponent<D3>>(e, "Mesh", r, defMesh3);
                chooseComponent<DirLightComponent<D3>>(e, "Directional light", r);
                chooseComponent<PointLightComponent<D3>>(e, "Point light", r);
                chooseComponent<SpotLightComponent>(e, "Spot light", r);
                chooseComponent<ContextComponent<D3>>(e, "Render context", r, defCtx3);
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
    PanelInfo &pinfo = s_Editor->Panels[Panel_AssetBrowser];
    if (gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
    {
        static Onyx::CodePoint creatingIcon = Onyx::NullCodePoint;
        AssetBrowser &browser = s_Editor->Project.Assets;
        if (gui->BeginPopup("Create##Asset"))
        {
            if (gui->MenuItem("New directory"))
                creatingIcon = FolderIcon;
            gui->EndPopup();
        }
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        if (gui->Button(PlusIcon))
            gui->OpenPopup("Create##Asset");
        gui->BeginDisabled(browser.SelectedEntry.IsEmpty());
        if (gui->Button(BinIcon))
        {
            const auto res = TKit::RemoveAll(browser.SelectedEntry);
            TKIT_LOG_ERROR_IF(!res, "[ONYX][ENGINE] Failed to delete entry at '{}' with error: {}",
                              browser.SelectedEntry, TKit::ToString(res.GetError()));
            browser.SelectedEntry = {};
        }
        gui->EndDisabled();
        gui->PopPanel();

        constexpr f32 iconSize = 72.f;

        const auto forEach = [&](const TKit::TierPath &path) {
            const Onyx::CodePoint icon = TKit::IsDirectory(path) ? FolderIcon : FileIcon;
            const bool selected = path == browser.SelectedEntry;
            if (gui->BeginSelectable(path.GetString(), selected, Onyx::GuiSelectableFlag_SpanLabelWidth))
                browser.SelectedEntry = selected ? TKit::TierPath{} : path;

            gui->PushPanel(Onyx::Alignment_Center, Onyx::LayoutSizing::Fit());

            gui->PushStyleVar(Onyx::GuiStyle_UnicodeSize, iconSize);
            gui->Icon(icon);
            gui->PopStyleVar();

            gui->TextRaw(path.GetFilename().GetString());
            gui->PopPanel();

            gui->EndSelectable();
        };

        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        if (creatingIcon != Onyx::NullCodePoint)
        {
            gui->PushPanel(Onyx::Alignment_Center, Onyx::LayoutSizing::Fit());
            gui->PushStyleVar(Onyx::GuiStyle_UnicodeSize, iconSize);
            gui->Icon(creatingIcon);
            gui->PopStyleVar();

            static char buf[32] = {0};
            gui->SetNextItemActive(Onyx::GuiCondition_Appearing);
            if (gui->InputText("##Name", buf, 32, "Name",
                               Onyx::GuiInputFlag_EnterReturnsTrue | Onyx::GuiInputFlag_EscapeEndsEdit))
            {
                const TKit::TierPath path = browser.CurrentDir / buf;
                if (!path.IsEmpty())
                {
                    const auto res = TKit::CreateDirectory(path);
                    TKIT_LOG_ERROR_IF(!res, "[ONYX][ENGINE] Failed to create at '{}' directory with error: {}", path,
                                      TKit::ToString(res.GetError()));
                }
                buf[0] = 0;
                creatingIcon = Onyx::NullCodePoint;
            }
            else if (gui->IsItemDeactivated())
            {
                buf[0] = 0;
                creatingIcon = Onyx::NullCodePoint;
            }
            gui->PopPanel();
        }
        ONYX_LOG_EXPRESSION_ERROR(browser.ForEachDir(forEach));
        gui->PopPanel();

        gui->EndWindow();
    }
}
static void drawConsoleWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    PanelInfo &pinfo = s_Editor->Panels[Panel_Console];
    if (gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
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
    const TKit::TierArray<TKit::TierString> *Labels;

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
    const TKit::TierArray<TKit::TierString> &labels = *params.Labels;

    gui->PushPanel(Onyx::LayoutDirection_TopToBottom, Onyx::LayoutSizing::Fit());
    if (params.OnAdd)
    {
        const bool canAdd = params.CanAdd;
        gui->BeginDisabled(!canAdd);
        if (gui->Button(PlusIcon))
            params.OnAdd();
        gui->EndDisabled();

        if (!canAdd && !params.CannotAddTooltip.IsEmpty())
            gui->SetItemTooltipRaw(params.CannotAddTooltip, Onyx::GuiFocusFlag_NormalDelay);
    }

    if (params.OnRemove)
    {
        const bool exceeds = *selected >= labels.GetSize();
        gui->BeginDisabled(!params.CanRemove || exceeds);
        if (gui->Button(BinIcon, Onyx::GuiButtonFlag_SpanFullWidth))
            params.OnRemove();
        gui->EndDisabled();

        if (exceeds)
            gui->SetItemTooltipRaw("Select an item to remove", Onyx::GuiFocusFlag_NormalDelay);
        else if (!params.CanRemove && !params.CannotRemoveTooltip.IsEmpty())
            gui->SetItemTooltipRaw(params.CannotRemoveTooltip, Onyx::GuiFocusFlag_NormalDelay);
    }

    gui->PopPanel();

    const bool result =
        gui->ListBox<TKit::TierString>(params.Title, selected, labels, Onyx::GuiSelectableFlag_ListBoxUnselect);
    gui->PopPanel();
    return result;
}

template <Dimension D> static void displayView(ViewData<D> &view)
{
    Onyx::Gui *gui = s_Editor->Gui;

    gui->HorizontalSeparator(view.Name);
    gui->InputText("Name", &view.Name, EDITOR_NAME_BUF_SIZE);

    // Note(Isma): this is weak bc of id recycling. consider implementing a generation for ids. this only prevents
    // crashing/ub
    const Viewport vp = view.Viewport.Id;
    const View rvId = view.Id.Id;

    Onyx::RenderView<D> *rv = view.Handle;

    TKit::TierHive<EditorCamera<D>, Camera> &cams = getScene().GetCameras<D>();
    const SortedNameIds labels = CreateSortedNameIds(cams);

    u32 selected = labels.Ids.FindIndex(view.EditorCamera);
    TKIT_ASSERT(selected != TKIT_U32_MAX,
                "[ONYX][EDITOR] Could not find the camera the render view {} is associated with", view.Name);

    const u32 prev = selected;
    if (gui->DropDown<TKit::TierString>("Camera", &selected, labels.Names) && selected != prev)
    {
        const Camera prevCam = labels.Ids[prev].Id;
        const Camera nextCam = labels.Ids[selected].Id;
        --cams[prevCam].RefCount;
        ++cams[nextCam].RefCount;
        rv->SetCamera(cams[nextCam].Handle);

        const auto undoRedo = [=](const Camera toSet) {
            const Camera toRemove = prevCam == toSet ? nextCam : prevCam;
            ViewData<D> &rView = getView<D>(vp, rvId);
            EditorCamera<D> &ccam = getCamera<D>(toSet);
            EditorCamera<D> &pcam = getCamera<D>(toRemove);
            ++ccam.RefCount;
            --pcam.RefCount;
            rView.Handle->SetCamera(ccam.Handle);
        };
        s_Editor->UndoRedo.Do(LambdaValueCommand{undoRedo, prevCam, nextCam});
    }

    const Onyx::Color pClearColor = rv->ClearColor;
    gui->ColorEditor("Background color", &rv->ClearColor);
    undoRedo_ContinuousWidget([=] { getView<D>(vp, rvId).Handle->ClearColor = pClearColor; }, "View bg color");

    Onyx::RenderViewFlags flags = rv->GetFlags();
    gui->HorizontalSeparator("Viewport");

    const f32 speed = 1.f;

    Onyx::Viewport viewport = rv->GetViewport();
    Onyx::Scissor scissor = rv->GetScissor();

    const Onyx::Viewport pviewport = viewport;
    const Onyx::Scissor pscissor = scissor;

    const auto undoRedo_Viewport = [&] {
        undoRedo_ContinuousWidget(
            [=] { getView<D>(vp, rvId).Handle->SetViewport(pviewport, Onyx::SizingPolicy_Fixed); }, "Viewport");
    };
    const auto undoRedo_Scissor = [&] {
        undoRedo_ContinuousWidget([=] { getView<D>(vp, rvId).Handle->SetScissor(pscissor, Onyx::SizingPolicy_Fixed); },
                                  "Scissor");
    };

    Onyx::SizingPolicy policy = rv->GetViewportSizing();
    const auto undoRedo_PolicyDropDown = [&](const char *name, const auto setSizing) {
        if (gui->DropDown(name, &policy, "Proportional#Fixed"))
        {
            setSizing(rv, policy);
            const auto undoRedo = [=](const Onyx::SizingPolicy policy) {
                setSizing(getView<D>(vp, rvId).Handle, policy);
            };
            undoRedo_LambdaValue(policy == Onyx::SizingPolicy_Fixed ? Onyx::SizingPolicy_Proportional
                                                                    : Onyx::SizingPolicy_Fixed,
                                 policy, undoRedo, "Sizing policy");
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

        const f32v2 res = getViewport(vp).Resolution;
        if ((viewport.Position != f32v2{0.f} || viewport.Size != res) && gui->Button("Fill to parent"))
        {
            const auto undoRedo = [=](const Onyx::Viewport &viewport) {
                getView<D>(vp, rvId).Handle->SetViewport(viewport);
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

    const auto undoRedo_ViewFlags = [&](const char *name, const Onyx::RenderViewFlags bits) {
        const auto undoRedo = [=](const Onyx::RenderViewFlags flags) { getView<D>(vp, rvId).Handle->SetFlags(flags); };
        return undoRedo_CheckBoxFlags(name, &flags, bits, undoRedo, "View flags");
    };

    bool changed = undoRedo_ViewFlags("Shadows", Onyx::RenderViewFlag_Shadows);
    changed |= undoRedo_ViewFlags("Outlines", Onyx::RenderViewFlag_Outlines);

    changed |= undoRedo_ViewFlags("Hidden", Onyx::RenderViewFlag_Hidden);

    if (changed)
        rv->SetFlags(flags);
}
template <Dimension D> static void displayViews(const char *name, ViewportData &viewport)
{
    Onyx::Gui *gui = s_Editor->Gui;
    const Viewport vp = viewport.Id.Id;
    const auto createView = [=](const Identity<Camera> cam, const OptYamlTree &tree = OptYamlTree::None()) {
        if (tree)
            ONYX_CHECK_RESULT(getScene().DeserializeView<D>(*tree));
        else
            getScene().CreateView<D>(getViewport(vp), NullEntity, cam);
    };
    const auto destroyView = [=](const View rv) { getScene().DestroyView<D>(vp, rv); };

    const auto createViewWithCamera = [&](const Identity<Camera> cam) {
        const View rv = getScene().CreateView<D>(viewport, NullEntity, cam).Id;
        const auto undo = std::bind_front(destroyView, rv);
        const auto redo = std::bind_front(createView, cam);
        undoRedo_Lambda(undo, redo, "Create view");
    };
    if (gui->PushTree(name, Onyx::GuiTreeFlag_DrawLines))
    {
        TKit::TierHive<ViewData<D>, View> &views = viewport.GetViews<D>();
        const SortedNameIds labels = CreateSortedNameIds(views);

        TKit::TierHive<EditorCamera<D>, Camera> &cams = getScene().GetCameras<D>();
        if (gui->BeginPopup("Choose camera"))
        {
            Identity<Camera> camera = NullIdentity;
            cams.IterateByInsertionOrder([&](const EditorCamera<D> &cam) {
                if (gui->Button({cam.Id.Uuid.Value, cam.Name}, Onyx::GuiButtonFlag_SpanFullWidth))
                    camera = cam.Id;
            });
            TKIT_ASSERT(camera != NullIdentity);

            if (cams.Contains(camera.Id))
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
                createViewWithCamera(cams.AtByIndex(0).Id);
            else
                gui->OpenPopup("Choose camera");
        };
        lb.OnRemove = [&] {
            const View rv = labels.Ids[selected].Id;
            ViewData<D> &rview = views[rv];

            const YamlTree rvTree = getScene().SerializeView(rview);
            getScene().DestroyView<D>(vp, rv);
            const auto undo = std::bind_front(createView, NullIdentity, rvTree);
            const auto redo = std::bind_front(destroyView, rv);
            undoRedo_Lambda(undo, redo, "Remove view");
        };

        lb.CanAdd = !cams.IsEmpty();
        lb.CannotAddTooltip =
            D == D2 ? "Add a 2D camera to be able to add a view" : "Add a 3D camera to be able to add a view";

        drawListBox(lb);

        const View selectedRv = labels.GetIdentity(selected).Id;
        if (views.Contains(selectedRv))
            displayView(views[selectedRv]);
        gui->PopTree();
    }
}

template <Dimension D> static void displayCamera(EditorCamera<D> &cam)
{
    Onyx::Gui *gui = s_Editor->Gui;
    const char *elements = D == D2 ? "Orthographic#Viewport" : "Orthographic#Viewport#Perspective";

    gui->HorizontalSeparator(cam.Name);
    gui->InputText("Name", &cam.Name, EDITOR_NAME_BUF_SIZE);

    Onyx::Camera<D> *handle = cam.Handle;
    const Onyx::CameraMode prevMode = handle->Mode;
    gui->DropDown("Mode", &handle->Mode, elements);

    const Camera camId = cam.Id.Id;
    const auto undoRedo_CamParams = [&](const auto &params) {
        using T = std::remove_cvref_t<decltype(params)>;
        undoRedo_ContinuousWidget(
            [=] {
                if constexpr (std::is_same_v<T, Onyx::PerspectiveParameters>)
                {
                    if constexpr (D == D3)
                        getCamera<D>(camId).Handle->PerspParameters = params;
                }
                else
                    getCamera<D>(camId).Handle->OrthoParameters = params;
            },
            "Camera parameters");
    };

    if (handle->Mode == Onyx::CameraMode_Orthographic)
    {
        Onyx::OrthographicParameters<D> &params = handle->OrthoParameters;
        const Onyx::OrthographicParameters<D> pparams = params;

        gui->HorizontalDrag("Size", &params.Size, 0.05f, 0.f, TKIT_F32_MAX);
        undoRedo_CamParams(pparams);
        if constexpr (D == D3)
        {
            gui->HorizontalDrag("Near", &params.Near, 0.01f, 0.f, TKIT_F32_MAX);
            undoRedo_CamParams(pparams);
            gui->HorizontalDrag("Far", &params.Far, 0.1f, 0.f, TKIT_F32_MAX);
            undoRedo_CamParams(pparams);
        }
    }

    undoRedo_LambdaValue(
        prevMode, handle->Mode, [=](const Onyx::CameraMode mode) { getCamera<D>(camId).Handle->Mode = mode; },
        "Camera mode");

    if constexpr (D == D3)
        if (handle->Mode == Onyx::CameraMode_Perspective)
        {
            Onyx::PerspectiveParameters &params = handle->PerspParameters;
            const Onyx::PerspectiveParameters pparams = params;

            f32 fov = Math::Degrees(params.FieldOfView);
            if (gui->HorizontalDrag("Field of view", &fov, 0.1f, 0.f, TKIT_F32_MAX))
                params.FieldOfView = Math::Radians(fov);
            undoRedo_CamParams(pparams);

            gui->HorizontalDrag("Near", &params.Near, 0.1f, 0.001f, params.Far);
            undoRedo_CamParams(pparams);
            gui->HorizontalDrag("Far", &params.Far, 0.1f, params.Near, TKIT_F32_MAX);
            undoRedo_CamParams(pparams);
        }
}
template <Dimension D> static void displayCameras(const char *name)
{
    Onyx::Gui *gui = s_Editor->Gui;
    if (gui->PushTree(name, Onyx::GuiTreeFlag_DrawLines))
    {
        TKit::TierHive<EditorCamera<D>, Camera> &cams = getScene().GetCameras<D>();
        const SortedNameIds labels = CreateSortedNameIds(cams);

        static u32 selected = TKIT_U32_MAX;
        ListBox lb{"Cameras", &selected, &labels.Names};

        const auto createCamera = [](const OptYamlTree &tree = OptYamlTree::None()) {
            if (tree)
                ONYX_CHECK_RESULT(getScene().DeserializeCamera<D>(*tree));
            else
                getScene().CreateCamera<D>();
        };
        const auto destroyCamera = [](const Camera cam) { getScene().DestroyCamera<D>(cam); };

        lb.OnAdd = [&] {
            const Camera cam = getScene().CreateCamera<D>().Id;
            const auto undo = std::bind_front(destroyCamera, cam);
            const auto redo = createCamera;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const Camera cam = labels.Ids[selected].Id;
            EditorCamera<D> &camera = cams[cam];
            const YamlTree camTree = getScene().SerializeCamera(camera);
            getScene().DestroyCamera<D>(camera);

            const auto undo = std::bind_front(createCamera, camTree);
            const auto redo = std::bind_front(destroyCamera, cam);
            undoRedo_Lambda(undo, redo);
        };
        const Camera cam = labels.GetIdentity(selected).Id;
        lb.CanRemove = cams.Contains(cam) && cams[cam].RefCount == 0;
        lb.CannotRemoveTooltip =
            "A view is currently using this camera. Remove the view or change its camera to delete it";
        drawListBox(lb);

        if (cams.Contains(cam))
            displayCamera(cams[cam]);
        gui->PopTree();
    }
}

template <Dimension D> static void displayContext(ContextData<D> &rctx)
{
    Onyx::Gui *gui = s_Editor->Gui;

    gui->HorizontalSeparator(rctx.Name);
    gui->InputText("Name", &rctx.Name, EDITOR_NAME_BUF_SIZE);

    const Context rc = rctx.Id.Id;
    undoRedo_CheckBox("Axes", &rctx.DrawAxes, [=](const bool val) { getContext<D>(rc).DrawAxes = val; }, "Axes");
    if (gui->PushTree("Targets", Onyx::GuiTreeFlag_DrawLines))
    {
        Onyx::RenderContext<D> *context = rctx.Handle;
        for (const ViewportData &vp : getScene().Viewports)
        {
            gui->HorizontalSeparator(vp.Name);
            const TKit::TierHive<ViewData<D>, View> &views = vp.GetViews<D>();
            const TKit::StackArray<View> ids = CreateIdArray(views);
            for (const View rv : ids)
            {
                const ViewData<D> &rview = views[rv];
                gui->PushId(&rview);
                undoRedo_CheckBoxFlags(
                    rview.Name, &context->ViewMask, rview.Handle->GetViewBit(),
                    [=](const Onyx::ViewMask vmask) { getContext<D>(rc).Handle->ViewMask = vmask; }, "View target");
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
        TKit::TierHive<ContextData<D>, Context> &ctxs = getScene().GetContexts<D>();
        const SortedNameIds labels = CreateSortedNameIds(ctxs);

        static u32 selected = TKIT_U32_MAX;
        ListBox lb{"Contexts", &selected, &labels.Names};

        const auto createCtx = [](const OptYamlTree &tree = OptYamlTree::None()) {
            if (tree)
                ONYX_CHECK_RESULT(getScene().DeserializeContext<D>(*tree));
            else
                getScene().CreateContext<D>();
        };
        const auto destroyCtx = [](const Context rc) { getScene().DestroyContext<D>(rc); };

        lb.OnAdd = [&] {
            const Context rc = getScene().CreateContext<D>().Id;
            const auto undo = std::bind_front(destroyCtx, rc);
            const auto redo = createCtx;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const Context rc = labels.Ids[selected].Id;
            ContextData<D> &ctx = ctxs[rc];
            const YamlTree ctxTree = getScene().SerializeContext(ctx);
            getScene().DestroyContext(ctx);

            const auto undo = std::bind_front(createCtx, ctxTree);
            const auto redo = std::bind_front(destroyCtx, rc);
            undoRedo_Lambda(undo, redo);
        };

        drawListBox(lb);

        const Context selectedRc = labels.GetIdentity(selected).Id;
        if (ctxs.Contains(selectedRc))
            displayContext(ctxs[selectedRc]);

        gui->PopTree();
    }
}

static void displayViewport(ViewportData &viewport)
{
    Onyx::Gui *gui = s_Editor->Gui;

    const Viewport vp = viewport.Id.Id;

    gui->HorizontalSeparator(viewport.Name);
    gui->InputText("Name", &viewport.Name, EDITOR_NAME_BUF_SIZE);
    gui->Text("Resolution: {}x{}", viewport.Resolution[0], viewport.Resolution[1]);

    undoRedo_CheckBox(
        "Visible", &viewport.Visible, [=](const bool val) { getViewport(vp).Visible = val; }, "Viewport visible");

    const SceneData &scene = getScene();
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
        const SortedNameIds labels = CreateSortedNameIds(getScene().Viewports);
        static u32 selected = TKIT_U32_MAX;

        ListBox lb{"Viewports", &selected, &labels.Names};

        const auto createViewport = [](const OptYamlTree &tree = OptYamlTree::None()) {
            if (tree)
                ONYX_CHECK_RESULT(getScene().DeserializeViewport(*tree));
            else
                getScene().CreateViewport(EDITOR_DEFAULT_RESOLUTION);
        };
        const auto destroyViewport = [](const Viewport vp) { getScene().DestroyViewport(vp); };

        lb.OnAdd = [&] {
            const Viewport vp = getScene().CreateViewport(EDITOR_DEFAULT_RESOLUTION).Id;

            const auto undo = std::bind_front(destroyViewport, vp);
            const auto redo = createViewport;
            undoRedo_Lambda(undo, redo);
        };
        lb.OnRemove = [&] {
            const Viewport vp = labels.Ids[selected].Id;

            ViewportData &viewport = getScene().Viewports[vp];
            const YamlTree serViewp = getScene().SerializeViewport(viewport);
            getScene().DestroyViewport(viewport);

            const auto undo = std::bind_front(createViewport, serViewp);
            const auto redo = std::bind_front(destroyViewport, vp);
            undoRedo_Lambda(undo, redo);
        };
        drawListBox(lb);

        const Viewport selectedVp = labels.GetIdentity(selected).Id;
        if (getScene().Viewports.Contains(selectedVp))
            displayViewport(getViewport(selectedVp));
        gui->PopTree();
    }
}

static void drawSceneWindow()
{
    Onyx::Gui *gui = s_Editor->Gui;
    PanelInfo &pinfo = s_Editor->Panels[Panel_Scene];
    if (gui->BeginWindow(pinfo.Label, &pinfo.Enabled))
    {
        SceneData &scene = getScene();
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
        undoRedo_LambdaValue(prevDim, scene.Dim, [](const u32 dim) { getScene().Dim = dim; }, "Scene dimension");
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
static Onyx::RenderView<D> *getHoveredView(const ViewportData &viewport, f32v2 *outMpos = nullptr)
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
    SceneData &scene = getScene();
    for (const ViewportData &viewport : scene.Viewports)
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
    SceneData &scene = getScene();
    for (const ViewportData &viewport : scene.Viewports)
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
    SceneData &scene = getScene();
    for (const ContextData<D> &rc : scene.GetContexts<D>())
        if (rc.DrawAxes)
            rc.Handle->Axes();
}

void Run()
{
    Onyx::Gui *gui = s_Editor->Gui;
    while (Onyx::Running())
    {
        handleEvents();
        gui->FullScreenDockSpace(s_Editor->MainDockSpaceId,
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
        drawProjectSettingsWindow();

        const SceneData &scene = getScene();
        scene.FlushContexts();
        drawAxes<D2>();
        drawAxes<D3>();
        scene.Render();

        gui->Draw();

        Onyx::Transfer();
        Onyx::Render();
    }
}

void Terminate()
{
    // window and gui are destroyed automatically
    s_Editor.Destruct();
    Onyx::Terminate();
}
} // namespace Engine
