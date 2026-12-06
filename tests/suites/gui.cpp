// The gui, used the way a person uses it. Every test declares a small gui and the gui test engine (engine.hpp)
// plays the user: it finds widgets by path ("Test/Press me"), moves the mouse onto them, clicks, drags, scrolls and
// types, through a window with virtual input. Then the test checks what the gui reported back (a button press, a new
// value) and how windows reacted.

#include "engine.hpp"
#include <cmath>

using namespace OnyxTest;

// most tests use a single window of a known size, at the default position. only the size is set: setting position and
// size together loses the position (gui.next_window_position_and_size_apply_together covers that bug)
static bool beginTestWindow(Onyx::Gui *gui, const char *title = "Test", const f32v2 &size = {320.f, 260.f},
                            Onyx::GuiWindowFlags flags = 0)
{
    gui->SetNextWindowSize(size, Onyx::GuiCondition_OnBirth);
    return gui->BeginWindow(title, flags);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Resources
// ---------------------------------------------------------------------------------------------------------------------

ONYX_TEST(gui, guis_register_their_dynamic_meshes,
          .Description = "Every gui registers ONYX_GUI_REGISTERED_DYNAMIC_MESHES 2D dynamic meshes, and gives "
                         "them back when destroyed")
{
    Onyx::Window *win = OpenTestWindow();
    const u32 before = Onyx::DynamicMesh_GetCount<D2>();
    const Onyx::Gui *gui = win->CreateGui();
    CHECK((Onyx::DynamicMesh_GetCount<D2>()) == before + u32(ONYX_GUI_REGISTERED_DYNAMIC_MESHES));
    CHECK((Onyx::DynamicMesh_GetCount<D2>()) <= u32(ONYX_MAX_MESH_IDS_PER_POOL));
    win->DestroyGui(gui);
    CHECK((Onyx::DynamicMesh_GetCount<D2>()) == before);
    Onyx::CloseWindow(win);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Windows
// ---------------------------------------------------------------------------------------------------------------------

// Fails until fixed: every frame, processWindows calls ClampToNative on each window (without promotions), and it writes
// the clamped position back into ScreenPos. A native window that is small for a while (a tiling compositor's first
// tile, the 2x2 placeholder before the first render, a user shrinking it) pushes windows in for good: they stay against
// the edge when it grows again. On Hyprland this is what sends the gui demo's window into a corner. Clamping the
// position a window is drawn at, while keeping the one it was given (or dragged to), fixes it
ONYX_TEST(gui, windows_keep_their_place_through_a_native_resize,
          .Description = "A window near the bottom right corner of its native window goes back to the same place after "
                         "the native window shrinks and grows again, as a tiling compositor does to new windows")
{
    UiEngine ui{{640, 480}};
    ui.Func = [&](Onyx::Gui *gui) {
        // position only: setting position and size together loses the position
        // (gui.next_window_position_and_size_apply_together)
        gui->SetNextWindowPosition({400.f, 300.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("Corner"))
        {
            gui->Text("Bottom right");
            gui->EndWindow();
        }
    };
    ui.Yield(2);
    const WindowInfo before = ui.GetWindowInfo("Corner");
    REQUIRE(before.Found);
    REQUIRE_THAT(before.Min, IsNear(f32v2{400.f, 300.f}, 2.f));

    REQUIRE(ui.ResizeNative({320, 240}));
    REQUIRE(ui.ResizeNative({640, 480}));
    const f32v2 after = ui.GetWindowInfo("Corner").Min;
    CHECK_MSG(Math::Norm(after - before.Min) < 2.f,
              "The window was at {} before the native window shrank, and is at {} once it grew back", before.Min,
              after);
}

ONYX_TEST(gui, windows_appear_where_placed,
          .Description = "A window placed with SetNextWindowPosition shows there, and captures the mouse only while "
                         "the mouse is over it")
{
    UiEngine ui{};
    bool capturing = false;
    ui.Func = [&](Onyx::Gui *gui) {
        gui->SetNextWindowPosition({50.f, 60.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("Placed"))
        {
            gui->Text("Hello");
            gui->EndWindow();
        }
        capturing = gui->WantCaptureMouse();
    };
    ui.Yield(2);
    const WindowInfo win = ui.GetWindowInfo("Placed");
    REQUIRE(win.Found);
    CHECK_THAT(win.Min, IsNear(f32v2(50.f, 60.f), 2.f));

    ui.MouseMove(0.5f * (win.Min + win.Max));
    CHECK(capturing);
    ui.MouseMove(f32v2{500.f, 400.f});
    CHECK(!capturing);
}

ONYX_TEST(gui, window_sizes_apply,
          .Description = "SetNextWindowSize gives a window its size when it is born, and leaves it alone afterwards")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        gui->SetNextWindowSize({300.f, 200.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("Sized"))
            gui->EndWindow();
    };
    ui.Yield(2);
    const WindowInfo win = ui.GetWindowInfo("Sized");
    REQUIRE(win.Found);
    CHECK_THAT(win.Size(), IsNear(f32v2(300.f, 200.f), 1.f));
}

// Fails until fixed: the next window data has one condition for both, and BeginWindow consumes it when it applies the
// size, before it looks at the position: the position is dropped for any condition but Always. Checking the condition
// once for both fixes it
ONYX_TEST(gui, next_window_position_and_size_apply_together,
          .Description = "SetNextWindowPosition and SetNextWindowSize with the same condition both apply")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        gui->SetNextWindowPosition({50.f, 60.f}, Onyx::GuiCondition_OnBirth);
        gui->SetNextWindowSize({300.f, 200.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("Placed and sized"))
            gui->EndWindow();
    };
    ui.Yield(2);
    const WindowInfo win = ui.GetWindowInfo("Placed and sized");
    REQUIRE(win.Found);
    CHECK_THAT(win.Size(), IsNear(f32v2(300.f, 200.f), 1.f));
    CHECK_THAT(win.Min, IsNear(f32v2(50.f, 60.f), 1.f));
}

// Fails until fixed: render views only get a viewport on their first render. Until then the gui's native world is a
// 2x2 placeholder and ClampToNative pushes windows off to the top left (120, 120 becomes about -43, -47). Sizing views
// on creation, or not clamping against an unsized view, fixes it
ONYX_TEST(gui, windows_declared_before_the_first_render_keep_their_place,
          .Description = "A window declared on the very first frame, before anything was rendered, is placed where "
                         "asked")
{
    // no engine and no render before the gui on purpose: the engine's own first render is what avoids the bug
    // everywhere else
    Onyx::Window *win = OpenTestWindow({.Size = {640, 480}, .Flags = Onyx::WindowFlag_VirtualInput});
    Onyx::Gui *gui = win->CreateGui();
    f32v2 position{0.f};
    for (u32 i = 0; i < 3; ++i)
    {
        Onyx::Running();
        gui->SetNextWindowPosition({200.f, 150.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("Early"))
        {
            position = gui->GetActiveWindow()->ScreenPos;
            gui->EndWindow();
        }
        gui->Draw();
        Onyx::Transfer();
        Onyx::Render();
    }
    CHECK_THAT(position, IsNear(f32v2(200.f, 150.f), 1.f));
}

ONYX_TEST(gui, its_view_covers_the_window,
          .Description = "The gui draws through a view of its own that spans the whole window and follows resizes")
{
    UiEngine ui{{500, 400}};
    const Onyx::RenderView<D2> *view = ui.GetGui()->GetMainNativeWindow()->View;
    ui.Yield(2);
    CHECK_THAT(view->GetViewport().Position, IsNear(f32v2(0.f), 0.5f));
    CHECK_THAT(view->GetViewport().Size, IsNear(f32v2(500.f, 400.f), 0.5f));
    REQUIRE(ui.ResizeNative({600, 300}));
    CHECK_THAT(view->GetViewport().Size, IsNear(f32v2(600.f, 300.f), 0.5f));
}

ONYX_TEST(gui, windows_move_by_their_header,
          .Description = "Dragging a window by its header moves it by the same amount")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui, "Movable", {240.f, 180.f}))
            return;
        gui->Text("Drag me by the header");
        gui->EndWindow();
    };
    const WindowInfo before = ui.GetWindowInfo("Movable");
    REQUIRE(before.Found);
    const f32v2 target = before.Min + f32v2{80.f, 50.f};
    ui.WindowMove("Movable", target);
    CHECK_THAT(ui.GetWindowInfo("Movable").Min, IsNear(target, 3.f));
}

ONYX_TEST(gui, windows_resize_by_their_corner,
          .Description = "Dragging a window's bottom right corner grows it by the same amount")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui, "Resizable", {240.f, 180.f}))
            return;
        gui->EndWindow();
    };
    const WindowInfo before = ui.GetWindowInfo("Resizable");
    REQUIRE(before.Found);
    const f32v2 target = before.Size() + f32v2{60.f, 40.f};
    ui.WindowResize("Resizable", target);
    CHECK_THAT(ui.GetWindowInfo("Resizable").Size(), IsNear(target, 3.f));
}

ONYX_TEST(gui, front_windows_take_the_clicks,
          .Description = "Where two windows overlap, the one on top gets the click")
{
    UiEngine ui{};
    u32 back = 0;
    u32 front = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (beginTestWindow(gui, "Back", {300.f, 200.f}))
        {
            if (gui->Button("Back button", Onyx::GuiButtonFlag_SpanFullWidth))
                ++back;
            gui->EndWindow();
        }
        if (beginTestWindow(gui, "Front", {300.f, 200.f}))
        {
            if (gui->Button("Front button", Onyx::GuiButtonFlag_SpanFullWidth))
                ++front;
            gui->EndWindow();
        }
    };
    // the later window is on top, and both buttons sit at the same place
    ui.ItemClick("Front/Front button");
    CHECK(front == 1u);
    CHECK(back == 0u);
}

ONYX_TEST(gui, scrolling_moves_the_contents,
          .Description = "The mouse wheel scrolls a window that holds more than it can show")
{
    UiEngine ui{};
    Array<String> labels{};
    for (u32 i = 0; i < 30; ++i)
        labels.Append(String::Format("Item {}", i));
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui, "Scroll", {240.f, 160.f}))
            return;
        for (const String &label : labels)
            gui->Button(label.CString());
        gui->EndWindow();
    };
    ui.SetRef("Scroll");
    const ItemInfo before = ui.GetItem("Item 0");
    REQUIRE(before.Found);
    ui.ItemHover("Item 0");
    for (u32 i = 0; i < 5; ++i)
        ui.MouseWheel(f32v2{0.f, -1.f});
    ui.Yield(2);
    const ItemInfo after = ui.GetItem("Item 0");
    CHECK_MSG((!after.Found || after.FullMin[1] < before.FullMin[1] - 5.f),
              "The first item did not move up: from {} to {}", before.FullMin[1], after.FullMin[1]);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Docking. Windows dock by hand (one is dragged by its header and dropped on another) or through a submitted dock
//  tree. A docked window is laid out by its dock node and does not update its own position, so docked windows are
//  measured through a widget that spans their width. The engine reaches what docking adds to a window through it:
//  "Window/##DockTab" is its tab, "Window/##DockDivider" the divider of the split it sits in
// ---------------------------------------------------------------------------------------------------------------------

ONYX_TEST(gui, dock_trees_lay_windows_out,
          .Description = "A submitted dock tree splits a dockspace between its windows: they share it without "
                         "overlapping and report being docked")
{
    UiEngine ui{{640, 480}, Onyx::GuiFlag_Docking};
    bool submitted = false;
    bool leftDocked = false;
    bool rightDocked = false;
    ui.Func = [&](Onyx::Gui *gui) {
        const Onyx::LayoutId host = gui->FullScreenDockSpace();
        if (!submitted)
        {
            gui->SubmitDockTree(host, Onyx::DockSplit(Onyx::LayoutAxis_Vertical, 0.5f, Onyx::DockTabBar("Left"),
                                                     Onyx::DockTabBar("Right")));
            submitted = true;
        }
        // docked windows are laid out by their dock node and do not update their own position: measure them through
        // a widget that spans their width
        if (gui->BeginWindow("Left"))
        {
            gui->Button("Left fill", Onyx::GuiButtonFlag_SpanFullWidth);
            leftDocked = gui->IsCurrentWindowDocked();
            gui->EndWindow();
        }
        if (gui->BeginWindow("Right"))
        {
            gui->Button("Right fill", Onyx::GuiButtonFlag_SpanFullWidth);
            rightDocked = gui->IsCurrentWindowDocked();
            gui->EndWindow();
        }
    };
    ui.Yield(5);
    const ItemInfo left = ui.GetItem("Left/Left fill");
    const ItemInfo right = ui.GetItem("Right/Right fill");
    REQUIRE((left.Found && right.Found));
    CHECK(leftDocked);
    CHECK(rightDocked);
    const bool apart = left.Max[0] <= right.Min[0] + 2.f || right.Max[0] <= left.Min[0] + 2.f ||
                       left.Max[1] <= right.Min[1] + 2.f || right.Max[1] <= left.Min[1] + 2.f;
    CHECK_MSG(apart, "Left {}..{} overlaps right {}..{}", left.Min, left.Max, right.Min, right.Max);
    // side by side or stacked, each gets a good share of the dockspace
    const f32 lw = left.Size()[0];
    const f32 rw = right.Size()[0];
    const bool sideBySide = left.Max[0] <= right.Min[0] + 2.f || right.Max[0] <= left.Min[0] + 2.f;
    CHECK_MSG((sideBySide ? (lw > 200.f && rw > 200.f) : (lw > 500.f && rw > 500.f)), "Widths {} and {}", lw, rw);
}

// two floating windows apart from each other, each with a button as wide as the window
struct DockPair
{
    u32 InA = 0;
    u32 InB = 0;
    Onyx::GuiWindowFlags FlagsB = 0;
};
static void dockPairGui(UiEngine &ui, DockPair &state)
{
    ui.Func = [&state](Onyx::Gui *gui) {
        gui->SetNextWindowPosition({40.f, 60.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("A"))
        {
            if (gui->Button("In A", Onyx::GuiButtonFlag_SpanFullWidth))
                ++state.InA;
            gui->EndWindow();
        }
        gui->SetNextWindowPosition({360.f, 240.f}, Onyx::GuiCondition_OnBirth);
        if (gui->BeginWindow("B", state.FlagsB))
        {
            if (gui->Button("In B", Onyx::GuiButtonFlag_SpanFullWidth))
                ++state.InB;
            gui->EndWindow();
        }
    };
}
// where a window that is not docked yet takes another one (Gui::dockInsertAndDrawPreview): dropped on its middle
// (or on its header) the other becomes a tab next to it, and dropped on the mark near the middle of an edge it takes
// that half. the marks sit about 20 pixels inside the edge
static f32v2 middleOf(const WindowInfo &win)
{
    return 0.5f * (win.Min + win.Max);
}
static f32v2 rightEdgeOf(const WindowInfo &win)
{
    return f32v2{win.Max[0] - 21.f, 0.5f * (win.Min[1] + win.Max[1])};
}
static bool isInside(const ItemInfo &item, const WindowInfo &win, const f32 slack = 2.f)
{
    return item.Min[0] >= win.Min[0] - slack && item.Min[1] >= win.Min[1] - slack &&
           item.Max[0] <= win.Max[0] + slack && item.Max[1] <= win.Max[1] + slack;
}

ONYX_TEST(gui, windows_dropped_on_the_middle_of_another_dock_as_tabs,
          .Description = "A window dragged by its header and dropped on the middle of another docks with it: they "
                         "share its place as tabs, one shows at a time and a click on a tab brings its window up")
{
    UiEngine ui{{800, 600}, Onyx::GuiFlag_Docking};
    DockPair state{};
    dockPairGui(ui, state);
    const WindowInfo a = ui.GetWindowInfo("A");
    REQUIRE((a.Found && ui.GetWindowInfo("B").Found));
    REQUIRE((!a.Docked && !ui.GetWindowInfo("B").Docked));

    ui.WindowDrop("B", middleOf(a));
    REQUIRE(ui.GetWindowInfo("A").Docked);
    REQUIRE(ui.GetWindowInfo("B").Docked);
    REQUIRE((ui.ItemExists("A/##DockTab") && ui.ItemExists("B/##DockTab")));

    // B's tab brings B up, where A was, and A's contents are gone from the screen
    ui.ItemClick("B/##DockTab");
    const ItemInfo inB = ui.GetItem("B/In B");
    REQUIRE(inB.Found);
    CHECK(!ui.ItemExists("A/In A"));
    CHECK_MSG(isInside(inB, a), "B shows at {}..{}, outside of where A was: {}..{}", inB.Min, inB.Max, a.Min, a.Max);
    ui.ItemClick("B/In B");
    CHECK(state.InB == 1u);
    CHECK(state.InA == 0u);

    // and A's tab brings A back
    ui.ItemClick("A/##DockTab");
    CHECK(ui.ItemExists("A/In A"));
    CHECK(!ui.ItemExists("B/In B"));
    ui.ItemClick("A/In A");
    CHECK(state.InA == 1u);
    CHECK(state.InB == 1u);
}

ONYX_TEST(gui, windows_dropped_on_an_edge_of_another_split_its_space,
          .Description = "A window dropped on the right edge of another docks beside it: both show at once, side by "
                         "side in the space the other had, and both still take clicks")
{
    UiEngine ui{{800, 600}, Onyx::GuiFlag_Docking};
    DockPair state{};
    dockPairGui(ui, state);
    const WindowInfo a = ui.GetWindowInfo("A");
    REQUIRE((a.Found && ui.GetWindowInfo("B").Found));

    ui.WindowDrop("B", rightEdgeOf(a));
    REQUIRE(ui.GetWindowInfo("A").Docked);
    REQUIRE(ui.GetWindowInfo("B").Docked);

    const ItemInfo inA = ui.GetItem("A/In A");
    const ItemInfo inB = ui.GetItem("B/In B");
    REQUIRE((inA.Found && inB.Found));
    CHECK_MSG(inA.Max[0] <= inB.Min[0] + 2.f, "A ({}..{}) is not to the left of B ({}..{})", inA.Min[0], inA.Max[0],
              inB.Min[0], inB.Max[0]);
    CHECK_MSG((isInside(inA, a) && isInside(inB, a)), "A at {}..{} and B at {}..{} do not share where A was: {}..{}",
              inA.Min, inA.Max, inB.Min, inB.Max, a.Min, a.Max);
    // an even split
    CHECK_THAT(inA.Size()[0], IsNear(inB.Size()[0], 4.f));
    // the split has a divider, between the two
    const ItemInfo divider = ui.GetItem("A/##DockDivider");
    REQUIRE(divider.Found);
    CHECK_MSG((divider.Center()[0] > inA.Max[0] - 1.f && divider.Center()[0] < inB.Min[0] + 1.f),
              "The divider is at {}, A ends at {} and B starts at {}", divider.Center()[0], inA.Max[0], inB.Min[0]);

    ui.ItemClick("A/In A");
    ui.ItemClick("B/In B");
    CHECK(state.InA == 1u);
    CHECK(state.InB == 1u);
}

ONYX_TEST(gui, dock_dividers_resize_both_sides,
          .Description = "Dragging the divider between two docked windows takes from one what it gives to the other")
{
    UiEngine ui{{800, 600}, Onyx::GuiFlag_Docking};
    DockPair state{};
    dockPairGui(ui, state);
    const WindowInfo a = ui.GetWindowInfo("A");
    REQUIRE(a.Found);
    ui.WindowDrop("B", rightEdgeOf(a));
    const ItemInfo beforeA = ui.GetItem("A/In A");
    const ItemInfo beforeB = ui.GetItem("B/In B");
    REQUIRE((beforeA.Found && beforeB.Found));

    ui.ItemDrag("A/##DockDivider", f32v2{-40.f, 0.f});
    const ItemInfo afterA = ui.GetItem("A/In A");
    const ItemInfo afterB = ui.GetItem("B/In B");
    REQUIRE((afterA.Found && afterB.Found));
    CHECK_THAT(afterA.Size()[0], IsNear(beforeA.Size()[0] - 40.f, 4.f));
    CHECK_THAT(afterB.Size()[0], IsNear(beforeB.Size()[0] + 40.f, 4.f));
    // the far sides did not move
    CHECK_THAT(afterA.Min[0], IsNear(beforeA.Min[0], 1.f));
    CHECK_THAT(afterB.Max[0], IsNear(beforeB.Max[0], 1.f));
}

ONYX_TEST(gui, tabs_dragged_off_their_bar_undock,
          .Description = "Dragging the tab of a docked window off its tab bar undocks it: it floats again under the "
                         "mouse, and the window it left is back to a window of its own, where it was")
{
    UiEngine ui{{800, 600}, Onyx::GuiFlag_Docking};
    DockPair state{};
    dockPairGui(ui, state);
    const WindowInfo a = ui.GetWindowInfo("A");
    REQUIRE(a.Found);
    ui.WindowDrop("B", middleOf(a));
    REQUIRE((ui.GetWindowInfo("A").Docked && ui.GetWindowInfo("B").Docked));

    ui.ItemDrag("B/##DockTab", f32v2{220.f, 200.f});
    const WindowInfo afterA = ui.GetWindowInfo("A");
    const WindowInfo afterB = ui.GetWindowInfo("B");
    REQUIRE((afterA.Found && afterB.Found));
    CHECK(!afterA.Docked);
    CHECK(!afterB.Docked);
    // floating windows have a header to drag them by, docked ones a tab
    CHECK(afterA.Header.Found);
    CHECK(afterB.Header.Found);
    CHECK(!ui.ItemExists("B/##DockTab"));
    CHECK_THAT(afterA.Min, IsNear(a.Min, 2.f));
    const f32v2 mouse = ui.GetMousePosition();
    CHECK_MSG((mouse[0] >= afterB.Min[0] && mouse[0] <= afterB.Max[0] && mouse[1] >= afterB.Min[1] &&
               mouse[1] <= afterB.Max[1]),
              "B was left at {}..{}, away from the mouse at {}", afterB.Min, afterB.Max, mouse);
    // both are whole windows again
    ui.ItemClick("B/In B");
    ui.ItemClick("A/In A");
    CHECK(state.InA == 1u);
    CHECK(state.InB == 1u);
}

ONYX_TEST(gui, windows_only_dock_when_allowed,
          .Description = "A window dropped on another just moves there when the gui has docking off, or when the "
                         "window has GuiWindowFlag_NoDocking")
{
    const auto dropBOnA = [](const Onyx::GuiFlags guiFlags, const Onyx::GuiWindowFlags windowFlags,
                             const char *what) {
        UiEngine ui{{800, 600}, guiFlags};
        DockPair state{.FlagsB = windowFlags};
        dockPairGui(ui, state);
        const WindowInfo a = ui.GetWindowInfo("A");
        const WindowInfo b = ui.GetWindowInfo("B");
        REQUIRE((a.Found && b.Found));
        ui.WindowDrop("B", middleOf(a));
        const WindowInfo afterB = ui.GetWindowInfo("B");
        CHECK_MSG(!ui.GetWindowInfo("A").Docked, "{}: A is docked", what);
        CHECK_MSG(!afterB.Docked, "{}: B is docked", what);
        CHECK_MSG(Math::Norm(afterB.Min - b.Min) > 50.f, "{}: B did not move, it is still at {}", what, afterB.Min);
    };
    dropBOnA(0, 0, "Docking off");
    dropBOnA(Onyx::GuiFlag_Docking, Onyx::GuiWindowFlag_NoDocking, "NoDocking");
}

ONYX_TEST(gui, undocked_windows_leave_their_space_to_the_rest,
          .Description = "UndockWindow takes a window out of its dock tree: it floats again, and the window it was "
                         "split with takes the space it left")
{
    UiEngine ui{{640, 480}, Onyx::GuiFlag_Docking};
    bool submitted = false;
    bool undock = false;
    ui.Func = [&](Onyx::Gui *gui) {
        const Onyx::LayoutId host = gui->FullScreenDockSpace();
        if (!submitted)
        {
            gui->SubmitDockTree(host, Onyx::DockSplit(Onyx::LayoutAxis_Vertical, 0.5f, Onyx::DockTabBar("Left"),
                                                     Onyx::DockTabBar("Right")));
            submitted = true;
        }
        if (undock)
        {
            gui->UndockWindow("Left");
            undock = false;
        }
        if (gui->BeginWindow("Left"))
        {
            gui->Button("Left fill", Onyx::GuiButtonFlag_SpanFullWidth);
            gui->EndWindow();
        }
        if (gui->BeginWindow("Right"))
        {
            gui->Button("Right fill", Onyx::GuiButtonFlag_SpanFullWidth);
            gui->EndWindow();
        }
    };
    ui.Yield(5);
    REQUIRE((ui.GetWindowInfo("Left").Docked && ui.GetWindowInfo("Right").Docked));
    const ItemInfo before = ui.GetItem("Right/Right fill");
    REQUIRE(before.Found);
    REQUIRE_MSG(before.Size()[0] < 400.f, "Right already spans the dockspace: {} wide", before.Size()[0]);

    undock = true;
    ui.Yield(4);
    const WindowInfo left = ui.GetWindowInfo("Left");
    REQUIRE(left.Found);
    CHECK(!left.Docked);
    CHECK(left.Header.Found);
    CHECK(ui.GetWindowInfo("Right").Docked);
    const ItemInfo after = ui.GetItem("Right/Right fill");
    REQUIRE(after.Found);
    CHECK_MSG(after.Size()[0] > 600.f, "Right is {} wide after Left undocked, it was {}", after.Size()[0],
              before.Size()[0]);
}

// Fails until fixed: PushStyleColor saves m_Style[color], which carries the current alpha (GuiStyle_Alpha), and
// PopStyleColor writes that back as the color itself. Inside BeginDisabled the alpha is 0.6, so every push and pop
// there takes 40% off the color for good: a gui that does it every frame fades the color out in a few frames, and with
// GuiColor_Text every widget title disappears (the control center's tests window did, while a run was going).
// Saving m_Style.Colors[color] fixes it
ONYX_TEST(gui, style_colors_survive_a_push_inside_a_disabled_region,
          .Description = "Pushing and popping a style color between BeginDisabled and EndDisabled leaves the color as "
                         "it was")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->BeginDisabled();
        gui->PushStyleColor(Onyx::GuiColor_Text, Onyx::Color_Red);
        gui->Text("Red, and dimmed as disabled");
        gui->PopStyleColor();
        gui->EndDisabled();
        gui->EndWindow();
    };
    const f32 before = ui.GetGui()->GetColor(Onyx::GuiColor_Text).rgba[3];
    ui.Yield(10);
    const f32 after = ui.GetGui()->GetColor(Onyx::GuiColor_Text).rgba[3];
    CHECK_MSG(Math::Approximately(after, before, 1e-3f), "The text color's alpha went from {} to {} in 10 frames",
              before, after);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Buttons and toggles
// ---------------------------------------------------------------------------------------------------------------------

ONYX_TEST(gui, buttons_fire_once_per_click,
          .Description = "A click on a button reports one press. Hovering does not, and neither does a press that "
                         "starts elsewhere")
{
    UiEngine ui{};
    u32 presses = 0;
    bool hovered = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Press me"))
            ++presses;
        hovered = gui->IsItemHovered();
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemHover("Press me");
    CHECK(hovered);
    CHECK(presses == 0u);

    ui.ItemClick("Press me");
    CHECK(presses == 1u);
    ui.Yield(3);
    CHECK(presses == 1u);

    // a press outside every window, released over the button
    ui.MouseMove(f32v2{600.f, 450.f});
    ui.MouseDragTo(ui.GetItem("Press me").Center());
    CHECK(presses == 1u);
}

// Fails until fixed: both events are consumed by the same Draw, so the widget never sees the press before the release
// and the click is lost. It shows on slow frames: under a software rasterizer (about 9 fps) the control center drops
// quick clicks
ONYX_TEST(gui, clicks_shorter_than_a_frame_count,
          .Description = "A press and its release that arrive within the same frame (a quick tap, a slow frame) still "
                         "click the button under the mouse",
          .KnownIssue = "Requires a bit of a messy fix (queuing clicks) for an issue that is non-lethal and happens "
                        "only in 'extreme' scenarion")
{
    UiEngine ui{};
    u32 presses = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Tap me"))
            ++presses;
        gui->EndWindow();
    };
    ui.ItemHover("Test/Tap me");
    ui.GetWindow()->InjectMouseButton(Onyx::Mouse_ButtonLeft, true);
    ui.GetWindow()->InjectMouseButton(Onyx::Mouse_ButtonLeft, false);
    ui.Yield(4);
    CHECK(presses == 1u);
}

ONYX_TEST(gui, clicks_land_while_the_native_window_resizes,
          .Description = "A button is clicked right after the native window changed size, as a tiling compositor does "
                         "to a window it just mapped: the engine waits for the layout to settle")
{
    UiEngine ui{};
    u32 presses = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Press me"))
            ++presses;
        gui->EndWindow();
    };
    ui.GetWindow()->SetSize({900, 700});
    ui.ItemClick("Test/Press me");
    CHECK(presses == 1u);
    ui.GetWindow()->SetSize({500, 400});
    ui.ItemClick("Test/Press me");
    CHECK(presses == 2u);
}

ONYX_TEST(gui, checkboxes_toggle, .Description = "Each click on a checkbox flips its value")
{
    UiEngine ui{};
    bool value = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->CheckBox("Enabled", &value);
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Enabled");
    CHECK(value);
    ui.ItemClick("Enabled");
    CHECK(!value);
}

ONYX_TEST(gui, radio_buttons_select_one, .Description = "Clicking a radio button selects its value")
{
    UiEngine ui{};
    u32 choice = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->RadioButton("First", &choice, 0u);
        gui->RadioButton("Second", &choice, 1u);
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Second");
    CHECK(choice == 1u);
    ui.ItemClick("First");
    CHECK(choice == 0u);
}

ONYX_TEST(gui, selectables_toggle, .Description = "A selectable bound to a bool flips it on click")
{
    UiEngine ui{};
    bool selected = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->Selectable("Pick me", &selected);
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Pick me");
    CHECK(selected);
    ui.ItemClick("Pick me");
    CHECK(!selected);
}

ONYX_TEST(gui, disabled_widgets_ignore_input,
          .Description = "Between BeginDisabled and EndDisabled clicks do nothing; after EndDisabled they work")
{
    UiEngine ui{};
    u32 disabledPresses = 0;
    u32 enabledPresses = 0;
    bool box = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->BeginDisabled();
        if (gui->Button("Disabled"))
            ++disabledPresses;
        gui->CheckBox("Disabled box", &box);
        gui->EndDisabled();
        if (gui->Button("Enabled"))
            ++enabledPresses;
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Disabled");
    ui.ItemClick("Disabled box");
    ui.ItemClick("Enabled");
    CHECK(disabledPresses == 0u);
    CHECK(!box);
    CHECK(enabledPresses == 1u);
}

ONYX_TEST(gui, equal_labels_have_distinct_ids,
          .Description = "Two buttons with the same visible label but different ids (##) react separately")
{
    UiEngine ui{};
    u32 a = 0;
    u32 b = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Same##a"))
            ++a;
        if (gui->Button("Same##b"))
            ++b;
        gui->EndWindow();
    };
    ui.SetRef("Test");
    const ItemInfo first = ui.GetItem("Same##a");
    const ItemInfo second = ui.GetItem("Same##b");
    REQUIRE((first.Found && second.Found));
    CHECK(!Math::Approximately(first.Center(), second.Center(), 1.f));
    ui.ItemClick("Same##b");
    CHECK(a == 0u);
    CHECK(b == 1u);
}

ONYX_TEST(gui, scopes_tell_equal_labels_apart,
          .Description = "Buttons with the same label under different id scopes (PushId, a tree node) are reached by "
                         "their paths and react separately")
{
    UiEngine ui{};
    u32 plain = 0;
    u32 grouped = 0;
    u32 nested = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Go"))
            ++plain;
        gui->PushId("Group");
        if (gui->Button("Go"))
            ++grouped;
        gui->PopId();
        if (gui->PushTree("Node", Onyx::GuiTreeFlag_StartOpen))
        {
            if (gui->Button("Go"))
                ++nested;
            gui->PopTree();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Group/Go");
    ui.ItemClick("Node/Go");
    ui.ItemClick("Node/Go");
    ui.ItemClick("Go");
    CHECK(grouped == 1u);
    CHECK(nested == 2u);
    CHECK(plain == 1u);
}

ONYX_TEST(gui, activation_keys_press_buttons,
          .Description = "A button given an activation key fires when that key is pressed")
{
    UiEngine ui{};
    u32 presses = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->SetNextActivationKey(Onyx::Key_B);
        if (gui->Button("Press B"))
            ++presses;
        gui->EndWindow();
    };
    // the key works while the window can take input: hover it
    ui.ItemHover("Test/Press B");
    ui.KeyPress(Onyx::Key_B);
    CHECK_MSG(presses >= 1u, "Pressing B did not press the button");
}

// ---------------------------------------------------------------------------------------------------------------------
//  Sliders, drags and text
// ---------------------------------------------------------------------------------------------------------------------

// a slider with its value, in a window of known size
static void sliderGui(UiEngine &ui, f32 &value)
{
    ui.Func = [&value](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->HorizontalSlider("Slider", &value, 0.f, 1.f);
        gui->EndWindow();
    };
    ui.SetRef("Test");
}

// Fails until fixed: mustConvertToInputBox gives the box the active id, but on that frame the box has no layout yet,
// so queryAndSetInteraction leaves early and nothing marks the id to persist: processWindows clears it. The box then
// lives one more frame while hovered and turns back into a slider. A click that lasts more than a frame keeps it, as
// the press makes the box active again. Setting StateFlag_ActiveIdMustPersist where the conversion is triggered fixes
// it
ONYX_TEST(gui, ctrl_click_turns_a_slider_into_a_text_box,
          .Description =
              "A quick ctrl+click on a slider opens a text box with the value's text, which stays open to be "
              "edited: End, a 5 and Enter turn 0.250 into 0.2505")
{
    UiEngine ui{};
    f32 value = 0.25f;
    sliderGui(ui, value);
    ui.ItemCtrlClick("Slider");
    // a click with ctrl held edits the value as text instead of dragging it
    REQUIRE_MSG(value == 0.25f, "Ctrl+click moved the slider to {}", value);

    ui.KeyPress(Onyx::Key_End);
    ui.KeyChars("5");
    ui.KeyPress(Onyx::Key_Enter);
    ui.Yield(2);
    CHECK_MSG(std::fabs(value - 0.2505f) < 1e-5f, "Editing the text gave {}: the box closed before it was typed into",
              value);
}

// Fails until fixed: on the frame a slider turns into a text box, the box has no layout yet and inputTextBox works
// with a box 0 pixels wide. scrollRightIfNeeded then scrolls the text by its whole width to show the cursor, and on
// later frames, with the real width, nothing scrolls it back: the box shows empty (the text is there, out of view) and
// clicks land a text width away from the character under the mouse. Leaving the scroll alone while the box has no
// layout (horScroll && ibox) fixes it
ONYX_TEST(gui, slider_text_boxes_show_their_text,
          .Description =
              "The text box a ctrl+click opens on a slider scrolls to its text: a click at its left edge puts "
              "the cursor before the first character, so a 9 typed there turns 0.250 into 90.25")
{
    UiEngine ui{};
    f32 value = 0.25f;
    sliderGui(ui, value);
    // held, so the box stays open whatever gui.ctrl_click_turns_a_slider_into_a_text_box finds
    ui.ItemCtrlClick("Slider", 6);
    REQUIRE(value == 0.25f);
    const ItemInfo box = ui.GetItem("Slider");
    REQUIRE(box.Found);
    ui.MouseClickAt(f32v2{box.Min[0] + 3.f, box.Center()[1]});
    ui.KeyChars("9");
    ui.KeyPress(Onyx::Key_Enter);
    ui.Yield(2);
    CHECK_MSG(std::fabs(value - 90.25f) < 1e-3f,
              "A 9 typed after a click at the left edge gave {}: 0.2509 means the click landed a text width to the "
              "right, the text scrolled out of view",
              value);
}

ONYX_TEST(gui, sliders_follow_the_mouse,
          .Description = "Dragging a slider moves its value toward the mouse and clamps it to the range")
{
    UiEngine ui{};
    f32 value = 5.f;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->HorizontalSlider("Slider", &value, 0.f, 10.f);
        gui->EndWindow();
    };
    ui.SetRef("Test");
    const ItemInfo slider = ui.GetItem("Slider");
    REQUIRE(slider.Found);
    const f32 width = slider.Size()[0];

    ui.ItemDrag("Slider", f32v2{0.25f * width, 0.f});
    CHECK_MSG((value > 5.5f && value < 9.5f), "A quarter width to the right gave {}", value);
    ui.ItemDrag("Slider", f32v2{4.f * width, 0.f});
    CHECK_THAT(value, IsNear(10.f, 1e-4f));
    ui.ItemDrag("Slider", f32v2{-4.f * width, 0.f});
    CHECK_THAT(value, IsNear(0.f, 1e-4f));
}

ONYX_TEST(gui, drags_change_values_by_mouse_motion,
          .Description = "A drag widget changes its value as the mouse moves while held, in the direction of the "
                         "motion")
{
    UiEngine ui{};
    f32 value = 0.f;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->HorizontalDrag("Drag", &value, 0.1f, -100.f, 100.f);
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemDrag("Drag", f32v2{60.f, 0.f});
    CHECK_MSG(value > 0.f, "Dragging right gave {}", value);
    const f32 after = value;
    ui.ItemDrag("Drag", f32v2{-120.f, 0.f});
    CHECK_MSG(value < after, "Dragging left went from {} to {}", after, value);
}

ONYX_TEST(gui, text_inputs_take_typing,
          .Description = "A text input takes focus on click, accepts typed characters and deletes with backspace")
{
    UiEngine ui{};
    char buffer[64] = "";
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->InputText("Name", buffer, sizeof(buffer));
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Name");
    ui.KeyChars("hello");
    CHECK(Text(buffer) == "hello");
    ui.KeyPress(Onyx::Key_Backspace);
    CHECK(Text(buffer) == "hell");
}

ONYX_TEST(gui, text_inputs_ignore_typing_without_focus,
          .Description = "Typing goes nowhere until a text input is clicked, and stops once the click lands elsewhere")
{
    UiEngine ui{};
    char buffer[64] = "";
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->InputText("Name", buffer, sizeof(buffer));
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemHover("Name");
    ui.KeyChars("lost");
    CHECK_MSG(buffer[0] == '\0', "Typed without focus, the buffer is '{}'", buffer);

    ui.ItemClick("Name");
    ui.KeyChars("ok");
    ui.MouseClickAt(f32v2{600.f, 450.f});
    ui.KeyChars("x");
    CHECK(Text(buffer) == "ok");
}

ONYX_TEST(gui, read_only_inputs_keep_their_text,
          .Description = "A read only text input can be clicked but typing does not change it")
{
    UiEngine ui{};
    char buffer[32] = "fixed";
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->BeginReadOnly();
        gui->InputText("Read only", buffer, sizeof(buffer));
        gui->EndReadOnly();
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Read only");
    ui.KeyChars("abc");
    ui.KeyPress(Onyx::Key_Backspace);
    CHECK(Text(buffer) == "fixed");
}

ONYX_TEST(gui, numeric_inputs_parse_what_is_typed,
          .Description = "A numeric input replaces its value with the number typed into it")
{
    UiEngine ui{};
    i32 value = 7;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->InputNumeric("Count", &value);
        gui->EndWindow();
    };
    ui.ItemInput("Test/Count", "42");
    CHECK(value == 42);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Dropdowns, menus, popups, tooltips, tabs and trees
// ---------------------------------------------------------------------------------------------------------------------

ONYX_TEST(gui, dropdowns_open_and_select,
          .Description = "A dropdown opens on click, shows its options and closes once one is picked")
{
    UiEngine ui{};
    u32 picked = 0;
    const char *options[] = {"Apple", "Banana", "Cherry"};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->BeginDropDown("Fruit", options[picked]))
        {
            for (u32 i = 0; i < 3; ++i)
                if (gui->Selectable(options[i], picked == i))
                {
                    picked = i;
                    // closing is up to the caller, as the one line DropDown does
                    gui->CloseCurrentPopup();
                }
            gui->EndDropDown();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    CHECK(!ui.ItemExists("Fruit/Banana"));
    ui.ItemClick("Fruit");
    REQUIRE_MSG(ui.ItemExists("Fruit/Banana"), "The options did not appear");
    ui.ItemClick("Fruit/Banana");
    CHECK(picked == 1u);
    CHECK_MSG(!ui.ItemExists("Fruit/Banana"), "The dropdown stayed open after picking");
}

// a window with a menu bar holding a "File" menu with an "Open" item
static void menuGui(Onyx::Gui *gui, u32 &opened)
{
    if (!beginTestWindow(gui, "Test", {320.f, 260.f}, Onyx::GuiWindowFlag_MenuBar))
        return;
    if (gui->BeginMenuBar())
    {
        if (gui->BeginMenu("File"))
        {
            if (gui->MenuItem("Open"))
                ++opened;
            gui->EndMenu();
        }
        gui->EndMenuBar();
    }
    gui->EndWindow();
}

ONYX_TEST(gui, menus_open_and_activate_items,
          .Description = "A menu bar menu opens on click, its items report clicks, and it closes once one is clicked")
{
    UiEngine ui{};
    u32 opened = 0;
    ui.Func = [&](Onyx::Gui *gui) { menuGui(gui, opened); };
    ui.SetRef("Test");
    // the engine takes the careful way into the menu: straight down from the header, a few pixels a frame. a quicker
    // move closes the menu (the next test)
    ui.MenuClick("File/Open");
    CHECK(opened == 1u);
    CHECK_MSG(!ui.ItemExists("##MenuBar/File/Open"), "The menu stayed open after one of its items was clicked");
}

// Fails until fixed: while the bar is open, the hovered header reopens its menu every frame and asks for a collapse to
// its own level, so the menu outlives Draw only while the menu box is hovered too. The box is hovered up to 6 px around
// it (IsHovered applies half of BeginMenu's 12 px padding), which covers just the bottom 6 px of the header: a cursor
// that skips that strip in one frame (over about 6 px a frame, a normal flick at 60 fps) closes the menu. That collapse
// skips closePopup, so the bar also stays open and hovering the header reopens the menu without a click. Both reproduce
// with a real mouse in the gui demo
ONYX_TEST(gui, menus_survive_a_quick_move_onto_their_items,
          .Description = "An open menu bar menu stays open when the cursor goes from its header to one of its items "
                         "in a single frame")
{
    UiEngine ui{};
    u32 opened = 0;
    ui.Func = [&](Onyx::Gui *gui) { menuGui(gui, opened); };
    ui.SetRef("Test");
    ui.ItemClick("##MenuBar/File");
    REQUIRE_MSG(ui.ItemExists("##MenuBar/File/Open"), "The menu did not open");
    const ItemInfo header = ui.GetItem("##MenuBar/File");
    ui.MouseMove(f32v2{header.Center()[0], header.Min[1] + 2.f}, 1);
    ui.Yield(2);
    REQUIRE_MSG(ui.ItemExists("##MenuBar/File/Open"), "The menu closed while the cursor was on its header");
    ui.MouseMove(ui.GetItem("##MenuBar/File/Open").Center(), 1);
    ui.Yield(2);
    REQUIRE_MSG(ui.ItemExists("##MenuBar/File/Open"), "The menu closed when the cursor went onto its item");
    ui.ItemClick("##MenuBar/File/Open");
    CHECK(opened == 1u);
}

ONYX_TEST(gui, popups_open_and_close,
          .Description = "OpenPopup shows a popup, CloseCurrentPopup hides it, and a click outside dismisses it")
{
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        if (gui->Button("Open"))
            gui->OpenPopup("Popup");
        if (gui->BeginPopup("Popup"))
        {
            gui->Text("I am a popup");
            if (gui->Button("Close"))
                gui->CloseCurrentPopup();
            gui->EndPopup();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    CHECK(!ui.ItemExists("Popup/Close"));
    ui.ItemClick("Open");
    REQUIRE_MSG(ui.ItemExists("Popup/Close"), "The popup did not open");
    ui.ItemClick("Popup/Close");
    ui.Yield(2);
    CHECK_MSG(!ui.ItemExists("Popup/Close"), "CloseCurrentPopup left it open");

    ui.ItemClick("Open");
    REQUIRE(ui.ItemExists("Popup/Close"));
    ui.MouseClickAt(f32v2{600.f, 450.f});
    ui.Yield(2);
    CHECK_MSG(!ui.ItemExists("Popup/Close"), "A click outside left it open");
}

ONYX_TEST(gui, context_menus_open_on_right_click,
          .Description = "A context popup opens when its item is right clicked, not on a left click")
{
    UiEngine ui{};
    u32 actions = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->Button("Target");
        if (gui->BeginPopupContextItem("Context"))
        {
            if (gui->Button("Action"))
                ++actions;
            gui->EndPopup();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemClick("Target");
    CHECK_MSG(!ui.ItemExists("Context/Action"), "A left click opened the context popup");
    ui.ItemClick("Target", Onyx::Mouse_ButtonRight);
    REQUIRE_MSG(ui.ItemExists("Context/Action"), "A right click did not open the context popup");
    ui.ItemClick("Context/Action");
    CHECK(actions == 1u);
}

ONYX_TEST(gui, tooltips_show_while_hovering,
          .Description = "An item tooltip shows while its item is hovered and hides when the mouse leaves")
{
    UiEngine ui{};
    bool shown = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->Button("Hover me");
        shown = gui->SetItemTooltipRaw("A tooltip");
        gui->EndWindow();
    };
    ui.Yield(2);
    CHECK(!shown);
    ui.ItemHover("Test/Hover me");
    // tooltips may wait a moment before they show
    CHECK_MSG(ui.YieldUntil([&] { return shown; }, 120), "The tooltip never showed while hovering");
    ui.MouseMove(f32v2{600.f, 450.f});
    ui.Yield(2);
    CHECK(!shown);
}

ONYX_TEST(gui, tabs_switch_on_click,
          .Description = "Only the open tab's contents are declared (the StartOpen one at first), and clicking another "
                         "tab's header opens it")
{
    UiEngine ui{};
    bool firstShown = false;
    bool secondShown = false;
    ui.Func = [&](Onyx::Gui *gui) {
        firstShown = secondShown = false;
        if (!beginTestWindow(gui))
            return;
        gui->BeginTabBar("Tabs");
        if (gui->BeginTab("One", Onyx::GuiTabFlag_StartOpen))
        {
            firstShown = true;
            gui->EndTab();
        }
        if (gui->BeginTab("Two"))
        {
            secondShown = true;
            gui->EndTab();
        }
        gui->EndTabBar();
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.Yield(2);
    CHECK(firstShown);
    CHECK(!secondShown);
    // "Tabs/Two" is the header of the tab "Two" of the tab bar "Tabs"
    ui.ItemClick("Tabs/Two");
    CHECK(secondShown);
    CHECK(!firstShown);
    ui.ItemClick("Tabs/One");
    CHECK(firstShown);
}

ONYX_TEST(gui, trees_expand_and_collapse,
          .Description = "A tree node toggles open and closed on click, and its children exist only while open")
{
    UiEngine ui{};
    bool open = false;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        open = gui->PushTree("Node");
        if (open)
        {
            gui->Button("Child");
            gui->PopTree();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.Yield(2);
    CHECK(!open);
    CHECK(!ui.ItemExists("Node/Child"));
    ui.ItemClick("Node");
    CHECK(open);
    CHECK(ui.ItemExists("Node/Child"));
    ui.ItemClick("Node");
    CHECK(!open);
}

ONYX_TEST(gui, drag_and_drop_delivers_payloads,
          .Description = "A payload dragged from a source and released over a target is accepted by the target")
{
    UiEngine ui{};
    i32 sent = 1234;
    i32 received = 0;
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui))
            return;
        gui->Button("Source");
        if (gui->BeginDragDropSource())
        {
            gui->SetDragDropPayload("INT", &sent);
            gui->Text("Dragging {}", sent);
            gui->EndDragDropSource();
        }
        gui->Button("Target");
        if (gui->BeginDragDropTarget())
        {
            if (const auto payload = gui->AcceptDragDropPayload("INT"))
                received = *static_cast<const i32 *>(payload.Data);
            gui->EndDragDropTarget();
        }
        gui->EndWindow();
    };
    ui.SetRef("Test");
    ui.ItemDragAndDrop("Source", "Target");
    CHECK(received == 1234);
}

// ---------------------------------------------------------------------------------------------------------------------
//  Scenarios: a person going through a whole gui
// ---------------------------------------------------------------------------------------------------------------------

ONYX_TEST(gui, a_settings_form_is_filled_in_and_applied,
          .Description = "A form with a text input, a numeric input, a checkbox and a dropdown is filled in, and Apply "
                         "hands over everything that was entered")
{
    struct Settings
    {
        char Name[32] = "";
        i32 Age = 0;
        bool Subscribe = false;
        u32 Plan = 0;
    };
    const char *plans[] = {"Free", "Pro", "Team"};
    Settings editing{};
    Settings applied{};
    u32 applies = 0;
    UiEngine ui{};
    ui.Func = [&](Onyx::Gui *gui) {
        if (!beginTestWindow(gui, "Settings", {360.f, 300.f}))
            return;
        gui->InputText("Name", editing.Name, sizeof(editing.Name));
        gui->InputNumeric("Age", &editing.Age);
        gui->CheckBox("Subscribe", &editing.Subscribe);
        if (gui->BeginDropDown("Plan", plans[editing.Plan]))
        {
            for (u32 i = 0; i < 3; ++i)
                if (gui->Selectable(plans[i], editing.Plan == i))
                {
                    editing.Plan = i;
                    gui->CloseCurrentPopup();
                }
            gui->EndDropDown();
        }
        if (gui->Button("Apply"))
        {
            applied = editing;
            ++applies;
        }
        gui->EndWindow();
    };
    ui.SetRef("Settings");
    ui.ItemInput("Name", "Ada");
    ui.ItemInput("Age", "36");
    ui.ItemClick("Subscribe");
    ui.ItemClick("Plan");
    ui.ItemClick("Plan/Pro");
    ui.ItemClick("Apply");

    REQUIRE(applies == 1u);
    CHECK(Text(applied.Name) == "Ada");
    CHECK(applied.Age == 36);
    CHECK(applied.Subscribe);
    CHECK_MSG(applied.Plan == 1u, "The plan is '{}'", plans[applied.Plan]);
}
// a menu bar with two menus, "File" (with "Open") and "Edit" (with "Undo")
static void twoMenusGui(Onyx::Gui *gui, u32 &opened, u32 &undone)
{
    if (!beginTestWindow(gui, "Test", {320.f, 260.f}, Onyx::GuiWindowFlag_MenuBar))
        return;
    if (gui->BeginMenuBar())
    {
        if (gui->BeginMenu("File"))
        {
            if (gui->MenuItem("Open"))
                ++opened;
            gui->EndMenu();
        }
        if (gui->BeginMenu("Edit"))
        {
            if (gui->MenuItem("Undo"))
                ++undone;
            gui->EndMenu();
        }
        gui->EndMenuBar();
    }
    gui->EndWindow();
}

ONYX_TEST(gui, hovering_another_header_switches_menus,
          .Description = "With a menu open, hovering another header of the bar opens that one's menu instead")
{
    UiEngine ui{};
    u32 opened = 0;
    u32 undone = 0;
    ui.Func = [&](Onyx::Gui *gui) { twoMenusGui(gui, opened, undone); };
    ui.SetRef("Test");
    ui.ItemClick("##MenuBar/File");
    REQUIRE_MSG(ui.ItemExists("##MenuBar/File/Open"), "The File menu did not open");
    ui.ItemHover("##MenuBar/Edit");
    ui.Yield(2);
    CHECK_MSG(ui.ItemExists("##MenuBar/Edit/Undo"), "Hovering Edit did not open its menu");
    CHECK_MSG(!ui.ItemExists("##MenuBar/File/Open"), "The File menu stayed open under the Edit one");
    ui.MenuClick("Edit/Undo");
    CHECK(undone == 1u);
    CHECK(opened == 0u);
}

ONYX_TEST(gui, menu_bars_close_with_their_menus,
          .Description = "Once a menu item is clicked and the menu closes, hovering a header again does not reopen it "
                         "without a click")
{
    UiEngine ui{};
    u32 opened = 0;
    u32 undone = 0;
    ui.Func = [&](Onyx::Gui *gui) { twoMenusGui(gui, opened, undone); };
    ui.SetRef("Test");
    ui.MenuClick("File/Open");
    REQUIRE(opened == 1u);
    ui.MouseMove(f32v2{600.f, 450.f});
    ui.Yield(2);
    ui.ItemHover("##MenuBar/File");
    ui.Yield(3);
    CHECK_MSG(!ui.ItemExists("##MenuBar/File/Open"), "Hovering File reopened its menu without a click");
    ui.ItemHover("##MenuBar/Edit");
    ui.Yield(3);
    CHECK_MSG(!ui.ItemExists("##MenuBar/Edit/Undo"), "Hovering Edit opened its menu without a click");
}
