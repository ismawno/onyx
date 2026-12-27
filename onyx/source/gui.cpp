// NOLINTBEGIN(performance-unnecessary-value-param)

#include "pch.hpp"
#include "onyx/gui.hpp"
#include "onyx/onyx.hpp"
#include "onyx/resources.hpp"
#include "tkit/profiling/macros.hpp"
#ifdef TKIT_ENABLE_YAML_SERIALIZATION
#    include "tkit/serialization/yaml/tensor.hpp"
#    include "tkit/serialization/yaml/container.hpp"
#endif

TKIT_COMPILER_WARNING_IGNORE_PUSH()
TKIT_MSVC_WARNING_IGNORE(4312)

namespace Onyx
{
/////////////////////////////////////////////
/// GLOBALS
/////////////////////////////////////////////

static constexpr f32 s_CheckboardLight = 0.5f;
static constexpr f32 s_CheckboardDark = 0.3f;
static constexpr usz s_BaseId = 0xA7C3E1D9B4F20856;

static constexpr i32 s_Horizontal = 0;
static constexpr i32 s_Vertical = 1;
static constexpr i32 s_CenterAxis = -1;

static constexpr i32 s_PositiveSide = 1;
static constexpr i32 s_NegativeSide = -1;
static constexpr i32 s_CenterSide = 0;

static constexpr u32 s_Axis = 0;
static constexpr u32 s_Side = 1;

static constexpr i32v2 s_Center = {s_CenterAxis, s_CenterSide};
static constexpr i32v2 s_Left = {s_Horizontal, s_NegativeSide};
static constexpr i32v2 s_Right = {s_Horizontal, s_PositiveSide};
static constexpr i32v2 s_Bottom = {s_Vertical, s_NegativeSide};
static constexpr i32v2 s_Top = {s_Vertical, s_PositiveSide};

/////////////////////////////////////////////
/// END GLOBALS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// GENERAL
/////////////////////////////////////////////

enum StateFlagBit : StateFlags
{
    StateFlag_ActiveIdMustPersist = 1U << 0,
    StateFlag_PressedIdMustPersist = 1U << 1,
    StateFlag_DraggedIdMustPersist = 1U << 2,
    StateFlag_HoveredAllowsInteraction = 1U << 3,
    StateFlag_PressedAllowsInteraction = 1U << 4,
    StateFlag_ActiveAllowsInteraction = 1U << 5,

    StateFlag_MustCollapsePopups = 1U << 6,
    StateFlag_FocusBlockByPopupCollapse = 1U << 7,
    StateFlag_PopupProtectionForbidden = 1U << 8,
    StateFlag_MainMenuBarActive = 1U << 9,

    StateFlag_RequestCaptureMouse = 1U << 10,
    StateFlag_RequestCaptureKeyboard = 1U << 11,

    StateFlag_WantCaptureMouse = 1U << 12,
    StateFlag_WantCaptureScroll = 1U << 13,
    StateFlag_WantCaptureKeyboard = 1U << 14,

    StateFlag_DragPayloadAccepted = 1U << 15,
    StateFlag_DragPayloadRejected = 1U << 16,
    StateFlag_ActivePromotedFloatElement = 1U << 17,
    // used for widgets that use other subwidgets so that the reported LastItem id always belong to the parent widget
    StateFlag_CompositeWidget = 1U << 18,

    // we include all flags except for the active allows interaction. that one is only cleared when active id is cleared
    StateFlagPersist = StateFlag_ActiveAllowsInteraction | StateFlag_PressedAllowsInteraction |
                       StateFlag_FocusBlockByPopupCollapse | StateFlag_WantCaptureMouse | StateFlag_WantCaptureKeyboard,
};

/////////////////////////////////////////////
/// END GENERAL
/////////////////////////////////////////////

/////////////////////////////////////////////
/// STYLING
/////////////////////////////////////////////

GuiStyleVariables CreateDefaultGuiVariables()
{
    GuiStyleVariables vars;
    vars[GuiStyle_FontSize] = 14.f;
    vars[GuiStyle_UnicodeSize] = 14.f;
    vars[GuiStyle_IndentWidth] = 16.f;
    vars[GuiStyle_ChildGap] = 8.f;
    vars[GuiStyle_CursorBlinkFrequency] = 2.f;

    vars[GuiStyle_HeaderRadius] = 0.f;
    vars[GuiStyle_MenuBarRadius] = 0.f;

    vars[GuiStyle_DropDownRadius] = 0.f;
    vars[GuiStyle_DropDownPopupRadius] = 0.f;

    vars[GuiStyle_DragThreshold] = 16.f;
    vars[GuiStyle_DragOutlineWidth] = 0.3f;

    vars[GuiStyle_ScrollAreaBorderRadius] = 0.f;
    vars[GuiStyle_TreeRadius] = 0.f;
    vars[GuiStyle_InputBoxRadius] = 0.f;
    vars[GuiStyle_ButtonRadius] = 0.f;
    vars[GuiStyle_CheckBoxRadius] = 0.f;
    vars[GuiStyle_SelectableRadius] = 0.f;
    vars[GuiStyle_SelectableCheckBoxRadius] = 0.f;
    vars[GuiStyle_TooltipRadius] = 0.f;
    vars[GuiStyle_ImageRadius] = 0.f;
    vars[GuiStyle_TabRadius] = 0.f;

    vars[GuiStyle_TabPadding] = 3.f;
    vars[GuiStyle_TabGap] = 4.f;
    vars[GuiStyle_TabBarWidth] = 6.f;

    vars[GuiStyle_LineRadius] = 0.f;
    vars[GuiStyle_LineWidth] = 4.f;
    vars[GuiStyle_SeparatorTextOffset] = 20.f;

    vars[GuiStyle_SliderRadius] = 0.f;
    vars[GuiStyle_SliderInnerRadius] = 0.f;

    vars[GuiStyle_VerticalSliderWidth] = 24.f;
    vars[GuiStyle_VerticalSliderHeight] = 160.f;

    vars[GuiStyle_Alpha] = 1.f;
    vars[GuiStyle_DisabledAlpha] = 0.6f;

    vars[GuiStyle_ListBoxMaxHeight] = 140.f;

    vars[GuiStyle_TooltipOffset] = 12.f;
    vars[GuiStyle_TooltipPadding] = 2.f;

    vars[GuiStyle_MainMenuBarPadding] = 4.f;
    vars[GuiStyle_MinimumMenuWidth] = 150.f;

    vars[GuiStyle_WindowPadding] = 8.f;
    vars[GuiStyle_WindowBorderWidth] = 3.f;

    vars[GuiStyle_HeaderPadding] = 4.f;
    vars[GuiStyle_IconWidth] = 20.f;

    vars[GuiStyle_BorderHoverPadding] = 8.f;
    vars[GuiStyle_ContentAreaPadding] = 4.f;

    vars[GuiStyle_ScrollBarWidth] = 8.f;
    vars[GuiStyle_ScrollBarGap] = 4.f;
    vars[GuiStyle_ScrollSensitivity] = 64.f;

    vars[GuiStyle_WidgetSize] = 24.f;
    vars[GuiStyle_WidgetPadding] = 6.f;
    vars[GuiStyle_WidgetMinimumWidth] = 300.f;
    vars[GuiStyle_SmallButtonPadding] = 1.f;

    vars[GuiStyle_MenuPadding] = 4.f;
    vars[GuiStyle_TreeLineWidth] = 4.f;

    vars[GuiStyle_ClickMilliseconds] = 200.f;
    vars[GuiStyle_CursorWidth] = 2.f;

    vars[GuiStyle_DropDownHeightSmall] = 80.f;
    vars[GuiStyle_DropDownHeightRegular] = 200.f;

    vars[GuiStyle_HoverDelayShort] = 0.15f;
    vars[GuiStyle_HoverDelayNormal] = 0.40f;
    vars[GuiStyle_HoverStationaryThreshold] = 5.f;

    vars[GuiStyle_HintOpacity] = 0.6f;
    vars[GuiStyle_CursorOpacity] = 0.6f;

    vars[GuiStyle_ColorPreviewSize] = 64.f;
    vars[GuiStyle_ColorTooltipSize] = 96.f;
    vars[GuiStyle_ColorDragTooltipSize] = 32.f;

    vars[GuiStyle_ColorPickerSize] = 196.f;
    vars[GuiStyle_ColorPickerPreviewSize] = 64.f;
    vars[GuiStyle_ColorPickerTooltipSize] = 96.f;

    vars[GuiStyle_ColorPreviewRadius] = 0.f;
    vars[GuiStyle_WindowRadius] = 0.f;
    vars[GuiStyle_TabBarRadius] = 0.f;

    return vars;
}

static Color hex(const TKit::StringView h)
{
    return Color::FromHexadecimal(h);
}
static Color rgba(const f32 r, const f32 g, const f32 b, const f32 a = 1.f)
{
    return Color{r, g, b, a};
}

GuiPalette CreateSlateGuiPalette()
{
    GuiPalette palette;
    palette[GuiPalette_Idle0] = hex("2D3748");
    palette[GuiPalette_Idle1] = hex("3A4F6F");
    palette[GuiPalette_Idle2] = hex("384A64");

    palette[GuiPalette_Hovered0] = hex("4A5568");
    palette[GuiPalette_Hovered1] = hex("5A7A9E");
    palette[GuiPalette_Hovered2] = hex("3A4A60");
    palette[GuiPalette_Hovered3] = hex("4E6888");

    palette[GuiPalette_Pressed0] = hex("5A6A7E");
    palette[GuiPalette_Pressed1] = hex("4A5A72");
    palette[GuiPalette_Pressed2] = hex("6A7E96");

    palette[GuiPalette_Text0] = hex("E2E8F0");

    palette[GuiPalette_Inner0] = hex("4A8EC2");
    palette[GuiPalette_Inner1] = hex("5BA0D4");

    palette[GuiPalette_Background0] = hex("2A3F5F");
    palette[GuiPalette_Background1] = hex("344E6E");
    palette[GuiPalette_Background2] = hex("161F2E");

    return palette;
}

GuiPalette CreateEmberGuiPalette()
{
    GuiPalette palette;
    palette[GuiPalette_Idle0] = hex("4D3636");
    palette[GuiPalette_Idle1] = hex("6E4A4A");
    palette[GuiPalette_Idle2] = hex("5A4040");

    palette[GuiPalette_Hovered0] = hex("704E4E");
    palette[GuiPalette_Hovered1] = hex("9E6E6E");
    palette[GuiPalette_Hovered2] = hex("604848");
    palette[GuiPalette_Hovered3] = hex("806060");

    palette[GuiPalette_Pressed0] = hex("8E6464");
    palette[GuiPalette_Pressed1] = hex("7C5555");
    palette[GuiPalette_Pressed2] = hex("A07878");

    palette[GuiPalette_Text0] = hex("F5EDE6");

    palette[GuiPalette_Inner0] = hex("D4885B");
    palette[GuiPalette_Inner1] = hex("E09A6C");

    palette[GuiPalette_Background0] = hex("3A2828");
    palette[GuiPalette_Background1] = hex("4A3535");
    palette[GuiPalette_Background2] = hex("362525");

    return palette;
}

GuiPalette CreateBabyBlueGuiPalette()
{
    GuiPalette palette;
    palette[GuiPalette_Idle0] = rgba(0.20f, 0.22f, 0.27f);
    palette[GuiPalette_Idle1] = rgba(0.25f, 0.28f, 0.35f);
    palette[GuiPalette_Idle2] = rgba(0.22f, 0.24f, 0.30f);

    palette[GuiPalette_Hovered0] = rgba(0.30f, 0.33f, 0.40f);
    palette[GuiPalette_Hovered1] = rgba(0.36f, 0.40f, 0.48f);
    palette[GuiPalette_Hovered2] = rgba(0.26f, 0.29f, 0.36f);
    palette[GuiPalette_Hovered3] = rgba(0.33f, 0.37f, 0.45f);

    palette[GuiPalette_Pressed0] = rgba(0.20f, 0.38f, 0.58f);
    palette[GuiPalette_Pressed1] = rgba(0.18f, 0.34f, 0.52f);
    palette[GuiPalette_Pressed2] = rgba(0.23f, 0.42f, 0.62f);

    palette[GuiPalette_Text0] = rgba(0.86f, 0.93f, 0.89f);

    palette[GuiPalette_Inner0] = rgba(0.26f, 0.54f, 0.85f);
    palette[GuiPalette_Inner1] = rgba(0.32f, 0.60f, 0.90f);

    palette[GuiPalette_Background0] = rgba(0.13f, 0.14f, 0.17f);
    palette[GuiPalette_Background1] = rgba(0.20f, 0.22f, 0.27f);
    palette[GuiPalette_Background2] = rgba(0.10f, 0.11f, 0.14f);

    return palette;
}

GuiPalette CreateOnyxGuiPalette()
{
    GuiPalette palette;
    palette[GuiPalette_Idle0] = hex("32323A");
    palette[GuiPalette_Idle1] = hex("42424A");
    palette[GuiPalette_Idle2] = hex("38383F");

    palette[GuiPalette_Hovered0] = hex("46464E");
    palette[GuiPalette_Hovered1] = hex("5A5A64");
    palette[GuiPalette_Hovered2] = hex("3D3D44");
    palette[GuiPalette_Hovered3] = hex("505058");

    palette[GuiPalette_Pressed0] = hex("555D5F");
    palette[GuiPalette_Pressed1] = hex("4B5356");
    palette[GuiPalette_Pressed2] = hex("616A6E");

    palette[GuiPalette_Text0] = hex("E4EAEC");

    palette[GuiPalette_Inner0] = hex("5BA8A0");
    palette[GuiPalette_Inner1] = hex("6CBAB2");

    palette[GuiPalette_Background0] = hex("232328");
    palette[GuiPalette_Background1] = hex("343438");
    palette[GuiPalette_Background2] = hex("1A1A1F");

    return palette;
}
GuiColors CreateGuiColorsFromPalette(const GuiPalette &palette)
{
    GuiColors colors;

    colors[GuiColor_None] = Color_Transparent;
    colors[GuiColor_Text] = palette[GuiPalette_Text0];
    colors[GuiColor_Line] = palette[GuiPalette_Background1];

    colors[GuiColor_DockPreview] = Color{palette[GuiPalette_Inner0], 0.6f};
    colors[GuiColor_DockSpaceBackground] = palette[GuiPalette_Idle2];

    colors[GuiColor_DragOutline] = palette[GuiPalette_Background1];

    colors[GuiColor_InputCursor] = palette[GuiPalette_Text0];
    colors[GuiColor_InputHighlight] = palette[GuiPalette_Pressed0];
    colors[GuiColor_InputBackgroundIdle] = palette[GuiPalette_Background2];
    colors[GuiColor_InputBackgroundHovered] = palette[GuiPalette_Background2];
    colors[GuiColor_InputBackgroundActive] = palette[GuiPalette_Background2];

    colors[GuiColor_WindowBorderIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_WindowBorderHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_WindowBorderPressed] = palette[GuiPalette_Pressed0];
    colors[GuiColor_Header] = palette[GuiPalette_Text0];

    colors[GuiColor_ButtonIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_ButtonHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_ButtonPressed] = palette[GuiPalette_Pressed0];

    colors[GuiColor_CheckBoxIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_CheckBoxHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_CheckBoxPressed] = palette[GuiPalette_Pressed0];
    colors[GuiColor_CheckBoxInner] = palette[GuiPalette_Inner0];

    colors[GuiColor_SliderIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_SliderHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_SliderPressed] = palette[GuiPalette_Pressed0];
    colors[GuiColor_SliderInner] = palette[GuiPalette_Inner0];

    colors[GuiColor_DragIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_DragHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_DragPressed] = palette[GuiPalette_Pressed0];

    colors[GuiColor_ScrollBarIdle] = palette[GuiPalette_Idle1];
    colors[GuiColor_ScrollBarHovered] = palette[GuiPalette_Hovered1];
    colors[GuiColor_ScrollBarPressed] = palette[GuiPalette_Inner0];
    colors[GuiColor_ScrollAreaBorders] = palette[GuiPalette_Background1];

    colors[GuiColor_ProgressBarBackground] = palette[GuiPalette_Background2];
    colors[GuiColor_ProgressBarInner] = palette[GuiPalette_Pressed0];

    colors[GuiColor_TreeIdle] = palette[GuiPalette_Background1];
    colors[GuiColor_TreeHovered] = palette[GuiPalette_Hovered2];
    colors[GuiColor_TreePressed] = palette[GuiPalette_Pressed1];

    colors[GuiColor_DropDownIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_DropDownHovered] = palette[GuiPalette_Hovered0];
    colors[GuiColor_DropDownPressed] = palette[GuiPalette_Pressed0];
    colors[GuiColor_DropDownButton] = palette[GuiPalette_Inner0];

    colors[GuiColor_SelectableIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_SelectableHovered] = palette[GuiPalette_Hovered3];
    colors[GuiColor_SelectablePressed] = palette[GuiPalette_Pressed2];

    colors[GuiColor_MenuItemIdle] = palette[GuiPalette_Idle0];
    colors[GuiColor_MenuItemHovered] = palette[GuiPalette_Hovered3];
    colors[GuiColor_MenuItemPressed] = palette[GuiPalette_Pressed2];
    colors[GuiColor_MenuBoxBackground] = palette[GuiPalette_Background2];

    colors[GuiColor_PopupBackground] = palette[GuiPalette_Background2];

    colors[GuiColor_WindowBackgroundExpanded] = palette[GuiPalette_Background0];
    colors[GuiColor_WindowBackgroundCollapsed] = palette[GuiPalette_Background0];

    colors[GuiColor_HeaderBackgroundExpanded] = palette[GuiPalette_Background1];
    colors[GuiColor_HeaderBackgroundCollapsed] = palette[GuiPalette_Background1];

    colors[GuiColor_MenuBarBackground] = palette[GuiPalette_Background1];

    return colors;
}

/////////////////////////////////////////////
/// END STYLING
/////////////////////////////////////////////

/////////////////////////////////////////////
/// WINDOW FLAGS
/////////////////////////////////////////////

enum ResizeFlagBit : ResizeFlags
{
    ResizeFlag_Left = 1U << 0,
    ResizeFlag_Right = 1U << 1,
    ResizeFlag_Bottom = 1U << 2,
    ResizeFlag_Top = 1U << 3,

    ResizeFlag_DockHorizontal = 1U << 4,
    ResizeFlag_DockVertical = 1U << 5,

    ResizeFlag_WindowBorder = ResizeFlag_Left | ResizeFlag_Right | ResizeFlag_Bottom | ResizeFlag_Top,
    ResizeFlag_DockBorder = ResizeFlag_DockVertical | ResizeFlag_DockHorizontal,
};
enum NativeWindowFlagBit : NativeWindowFlags
{
    // events this frame
    NativeWindowFlag_LeftMousePressed = 1U << 0,
    NativeWindowFlag_LeftMouseReleased = 1U << 1,

    NativeWindowFlag_RightMousePressed = 1U << 2,
    NativeWindowFlag_RightMouseReleased = 1U << 3,

    // required bc immediate queries to the window cause widgets to see the mouse pressed before the actual mouse
    // pressed event. this is important for elements that if they are active think they are currently pressed,
    // causing the firs mouse click outside their bounding box to still qualify as pressed
    NativeWindowFlag_PressingLeftMouse = 1U << 4,
    //

    // used when os window updates size so that child gui window can follow along. the opposite direction (the
    // gui window changed size and the os window must follow) is WindowInternalFlag_WantUpdateSize
    NativeWindowFlag_WantUpdateSize = 1U << 6,

    // this native is the borderless os window of a float element. it draws nothing on its own and forwards mouse, char
    // and scroll events to its parent native
    NativeWindowFlag_RepresentsFloatElement = 1U << 7,
    // the float element was drawn this frame. float natives without it are destroyed in manageWindowPromotions()
    NativeWindowFlag_ActivePromotedFloatElement = 1U << 8,

    // this flag allows for persisting the m_Grabbed field when promoting windows. this currently doesnt work in linux
    // as glfw fires a mouse release event on window creation
    NativeWindowFlag_CheckParentForGrab = 1U << 9,

    NativeWindowFlagPersist = NativeWindowFlag_PressingLeftMouse | NativeWindowFlag_RepresentsFloatElement |
                              NativeWindowFlag_ActivePromotedFloatElement | NativeWindowFlag_CheckParentForGrab,
};

enum WindowInternalFlagBit : GuiWindowFlags
{
    WindowInternalFlag_Hovered = 1ULL << 0,
    WindowInternalFlag_Focused = 1ULL << 1,
    WindowInternalFlag_InputHovered = 1ULL << 2,
    WindowInternalFlag_MenuBarOpened = 1ULL << 3,
    WindowInternalFlag_Popup = 1ULL << 4,
    WindowInternalFlag_Active = 1ULL << 5,
    WindowInternalFlag_OwnsNative = 1ULL << 6,
    WindowInternalFlag_HeaderGrabbed = 1ULL << 7,
    WindowInternalFlag_IsDockTarget = 1ULL << 8,
    WindowInternalFlag_MultipleAppends = 1ULL << 9,
    WindowInternalFlag_MustUndock = 1ULL << 10,
    WindowInternalFlag_MustGrabWhenUndocked = 1ULL << 11,
    // needed specially with docking, so that inactive windows have a 0 size. need to query last frame's active because
    // the first thing drawn is always the tree structure
    WindowInternalFlag_ActiveLastFrame = 1ULL << 12,

    // when collapsed, let os window know it must adapt its size
    WindowInternalFlag_WantUpdateSize = 1ULL << 13,

    // this... is a one use flag needed because the layout system queries with one frame of delay. used when auto resize
    // is at play and we need to sync the derived size with the reported window size
    WindowInternalFlag_AllowForLayoutToCatchUp = 1ULL << 14,

    WindowInternalFlag_HasActiveChildren = 1ULL << 15,
    WindowInternalFlag_DockSpace = 1ULL << 16,
    WindowInternalFlag_DockSpaceSubmissionOrderMatters = 1ULL << 17,
    WindowInternalFlag_DockSpaceSubmitted = 1ULL << 18,

    // flags that persist when beginning a new window. essentially all private flags
    WindowInternalFlagPersist = ~(TKit::Limits<GuiWindowFlags>::Max() << 19),
};

/////////////////////////////////////////////
/// END WINDOW FLAGS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// VALIDATION
/////////////////////////////////////////////

template <typename T, typename F> static auto iterateDockTree(T *parent, F func)
{
    TKIT_EACH_LIKE_DECLARE(F, T *);
    TKit::StaticArray64<T *> nodes{};

    nodes.Append(parent);
    while (!nodes.IsEmpty())
    {
        T *node = nodes.GetBack();
        nodes.Pop();

        if (!node->IsLeaf())
        {
            T *c0 = node->Children[0];
            T *c1 = node->Children[1];

            nodes.Append(c1);
            nodes.Append(c0);
        }
        TKIT_EACH_LIKE_DECIDE(func(node));
    }
    TKIT_EACH_LIKE_END(true);
}

#ifdef TKIT_ENABLE_ENSURE
#    define ASSERT_WITH_WINDOW(win, cnd, msg)                                                                          \
        TKIT_ENSURE(cnd, "{} -- Offending window - Title: {} - Id: {}", msg,                                           \
                    (win)->Title.IsEmpty() ? "Unnamed" : (win)->Title, (win)->Id.Id);

// fyi this was generated
static void validateDockTree(const DockNode *root, const TKit::StaticArray64<DockNode *> &dockNodes,
                             const char *context)
{
    if (!root)
        return;

    const auto fptr = [](const auto p) { return TKit::FormatPointer(p); };
    const GuiWindow *host = root->Host;
    TKIT_ENSURE(host, "[ONYX][GUI][{}] Root node has no Host", context);
    TKIT_ENSURE(root->IsRoot(), "[ONYX][GUI][{}] Root node {} has a parent {}", context, fptr(root),
                fptr(root->Parent));
    TKIT_ENSURE(host->DockRoot == root, "[ONYX][GUI][{}] Host DockRoot {} != root {}", context, fptr(host->DockRoot),
                fptr(root));
    TKIT_ENSURE(!host->DockParent, "[ONYX][GUI][{}] Host DockParent must be null, but is: {}", context,
                fptr(host->DockParent));

    GuiWindow *nonRoot = nullptr;
    iterateDockTree(root, [&](const DockNode *node) {
        bool found = false;
        for (const auto &n : dockNodes)
            if (n == node)
            {
                found = true;
                break;
            }
        TKIT_ENSURE(found, "[ONYX][GUI][{}] Node {} NOT in m_DockNodes", context, fptr(node));

        TKIT_ENSURE(node->Host == host, "[ONYX][GUI][{}] Node {} has wrong Host (expected {}, got {})", context,
                    fptr(node), fptr(host), fptr(node->Host));

        if (node->IsLeaf())
        {
            for (const GuiWindow *win : node->Windows)
            {
                TKIT_ENSURE(win->DockParent == node, "[ONYX][GUI][{}] Window {} ({}) in leaf {} has DockParent {}",
                            context, win->Id.Id, win->Title, fptr(node), fptr(win->DockParent));
                TKIT_ENSURE(win->DockRoot == root, "[ONYX][GUI][{}] Window {} ({}) has DockRoot {}, expected root {}",
                            context, win->Id.Id, win->Title, fptr(win->DockRoot), fptr(root));
                TKIT_ENSURE(win->IsRoot() || win->Parent == host->Parent,
                            "[ONYX][GUI][{}] Window {} ({}) has a parent that is different from the host's parent. "
                            "In a dock tree, only one docked window may not be root, and if it is the case, the host "
                            "must not be root as well and have the same parent as that specific window",
                            context, win->Id.Id, win->Title);
                if (!win->IsRoot())
                {
                    TKIT_ENSURE(!nonRoot,
                                "[ONYX][GUI][{}] Both windows {} ({}) and {} ({}) have a parent. In a dock tree, "
                                "only one docked window may not be root, and if it is the case, the host "
                                "must not be root as well and have the same parent as that specific window",
                                context, fptr(nonRoot), nonRoot->Title, win->Id.Id, win->Title);
                }
            }
        }
        else
        {
            TKIT_ENSURE(node->Children[0] && node->Children[1], "[ONYX][GUI][{}] Interior node {} missing children",
                        context, fptr(node));
            TKIT_ENSURE(node->Children[0]->Parent == node, "[ONYX][GUI][{}] Child[0] {} of node {} has wrong parent {}",
                        context, fptr(node->Children[0]), fptr(node), fptr(node->Children[0]->Parent));
            TKIT_ENSURE(node->Children[1]->Parent == node, "[ONYX][GUI][{}] Child[1] {} of node {} has wrong parent {}",
                        context, fptr(node->Children[1]), fptr(node), fptr(node->Children[1]->Parent));
            TKIT_ENSURE(node->Windows.IsEmpty(), "[ONYX][GUI][{}] Interior node {} has {} windows", context, fptr(node),
                        node->Windows.GetSize());
        }
    });
    TKIT_ENSURE(!nonRoot || !(host->Flags & WindowInternalFlag_DockSpace),
                "[ONYX][GUI] If a dock host is a manually submitted dockspace, it cannot contain any child windows");
}
static void validateWindowHierarchy(const TKit::StaticArray32<GuiWindow *> &windows,
                                    const TKit::StaticArray32<Layout *> &layouts,
                                    const TKit::StaticArray64<DockNode *> &dockNodes, const char *context)
{
    const auto fptr = [](const auto p) { return TKit::FormatPointer(p); };

    for (const GuiWindow *win : windows)
    {
        validateDockTree(win->DockRoot, dockNodes, context);

        if (win->Parent)
        {
            TKIT_ENSURE(!win->Layout, "[ONYX][GUI][{}] Window {} has a Parent {} but also owns a Layout", context,
                        win->Id.Id, fptr(win->Parent));
        }
        else
        {
            TKIT_ENSURE(win->Layout, "[ONYX][GUI][{}] Window {} has no Parent but Layout is null", context, win->Id.Id);
        }

        if (win->Parent && win->DockRoot)
        {
            TKIT_ENSURE(win->Parent != win->DockRoot->Host, "[ONYX][GUI][{}] Window {} has Parent == DockHost ({})",
                        context, win->Id.Id, fptr(win->Parent));
        }

        if (win->Layout)
        {
            bool found = false;
            for (const auto &ly : layouts)
                if (ly == win->Layout)
                {
                    found = true;
                    break;
                }
            TKIT_ENSURE(found, "[ONYX][GUI][{}] Window {} ({}) has Layout {} not in m_Layouts", context, win->Id.Id,
                        win->Title, fptr(win->Layout));
        }
        if (win->IsDocked())
        {
            TKIT_ENSURE(win->DockRoot && win->DockRoot->Host != win,
                        "[ONYX][GUI][{}] Window {} ({}) figures as docked, but is a host", context, win->Id.Id,
                        win->Title);
            bool found = false;
            for (GuiWindow *child : win->DockParent->Windows)
                if (child == win)
                {
                    found = true;
                    break;
                }
            TKIT_ENSURE(found,
                        "[ONYX][GUI][{}] Window {} ({}) figures as docked, but is not present in the list of "
                        "windows of its dock parent",
                        context, win->Id.Id, win->Title);
        }
    }
}
#    define VALIDATE_DOCK_TREE(root, context) validateDockTree(root, m_DockNodes, context)
#    define VALIDATE_WINDOW_HIERARCHY(context) validateWindowHierarchy(m_GuiWindows, m_Layouts, m_DockNodes, context)
#else
#    define ASSERT_WITH_WINDOW(win, cnd, msg) TKIT_ASSERT(cnd, msg);
#    define VALIDATE_DOCK_TREE(root, context)
#    define VALIDATE_WINDOW_HIERARCHY(context)
#endif

// #define ENABLE_LOG_DOCK_TREE
#ifdef ENABLE_LOG_DOCK_TREE
// fyi this was generated
static void debugDumpDockTree(const TKit::TierArray<DockNode *> &dockNodes, const GuiWindow *win, const char *label)
{
    TKIT_LOG_INFO("[ONYX][GUI] === Begin {} ===", label);
#    ifdef TKIT_ENABLE_ENSURE
    validateDockTree(win->DockRoot, dockNodes, label);
#    endif

    const auto fptr = [](const auto p) { return TKit::FormatPointer(p); };
    TKIT_LOG_DEBUG("[ONYX][GUI] Window: {} (id: {:#018x})", win->Id.Id, win->Id.Id);
    TKIT_LOG_DEBUG("[ONYX][GUI]   DockRoot: {} | DockParent: {} | Flags: {:#x}", fptr(win->DockRoot),
                   fptr(win->DockParent), win->Flags);
    TKIT_LOG_DEBUG("[ONYX][GUI]   ScreenPos: ({}, {}) | Size: ({}, {})", win->ScreenPos[0], win->ScreenPos[1],
                   win->Size[0], win->Size[1]);
    TKIT_LOG_DEBUG("[ONYX][GUI] Total nodes: {}", dockNodes.GetSize());
    TKIT_LOG_DEBUG_IF(win->IsDockHost(), "[ONYX][GUI] This window figures as the dock host");

    for (u32 i = 0; i < dockNodes.GetSize(); ++i)
    {
        DockNode *n = dockNodes[i];
        const bool leafUnsafe = !n->Children[0] && !n->Children[1];
        TKIT_LOG_DEBUG("[ONYX][GUI]   Node[{}]: {} | Parent: {} | Children: [{}, {}] | Axis: {} | Ratio: {:.3f} | "
                       "Host: {} | Windows: {} | IsLeaf(unsafe): {}",
                       i, fptr(n), fptr(n->Parent), fptr(n->Children[0]), fptr(n->Children[1]), u32(n->Axis), n->Ratio,
                       fptr(n->Host), n->Windows.GetSize(), leafUnsafe);
        for (u32 j = 0; j < n->Windows.GetSize(); ++j)
        {
            GuiWindow *w = n->Windows[j];
            TKIT_LOG_DEBUG("[ONYX][GUI]     Win[{}]: {} (id: {:#018x}) | DockRoot: {} | DockParent: {}", j, fptr(w),
                           w->Id.Id, fptr(w->DockRoot), fptr(w->DockParent));
        }
    }

    // Check if DockRoot/DockParent are actually in the node list
    if (win->DockRoot)
    {
        bool found = false;
        for (u32 i = 0; i < dockNodes.GetSize(); ++i)
            if (dockNodes[i] == win->DockRoot)
            {
                found = true;
                break;
            }
        TKIT_ENSURE(found, "[ONYX][GUI]   DockRoot {} not in m_DockNodes!", fptr(win->DockRoot));
    }
    if (win->DockParent)
    {
        bool found = false;
        for (u32 i = 0; i < dockNodes.GetSize(); ++i)
            if (dockNodes[i] == win->DockParent)
            {
                found = true;
                break;
            }
        TKIT_ENSURE(found, "[ONYX][GUI]   DockParent {} not in m_DockNodes!", fptr(win->DockParent));
    }

    TKIT_LOG_INFO("[ONYX][GUI] === End {} ===", label);
}
#    define LOG_DOCK_TREE(win, label) debugDumpDockTree(m_DockNodes, win, label)
#else
#    define LOG_DOCK_TREE(win, label)
#endif

/////////////////////////////////////////////
/// END VALIDATION
/////////////////////////////////////////////

/////////////////////////////////////////////
/// INITIALIZATION
/////////////////////////////////////////////

Gui::Gui(Window *win, const GuiSpecs &specs)
    : Flags(specs.Flags), m_ContextSpecs(specs.Context), m_ViewSpecs(specs.ViewSpecs), m_LayoutSpecs(specs.Layout),
      m_Style(specs.Style), m_DefaultStyle(specs.Style)
{
    m_ViewSpecs.Flags |= RenderViewFlag_Outlines;
    TKIT_ASSERT(specs.Layout.RootAlignment[0] == Alignment_Left && specs.Layout.RootAlignment[1] == Alignment_Top,
                "[ONYX][GUI] Root alignment for layouts must be Top Left. Other alignments are not supported for root");

    m_Camera.Mode = CameraMode_Viewport;
    const Graph::PlatformBackendInfo binfo = Graph::GetPlatformBackendInfo();
    if (win)
    {
        NativeWindow *nw = createNativeWindow(win);
        nw->ScreenPos = nw->Window->GetPosition();
        nw->Size = nw->Window->GetSize();
    }
    else
    {
        TKIT_ASSERT(binfo.Platform != Graph::Platform_Wayland,
                    "[ONYX][GUI] Window promotions are not supported on wayland, and thus floating guis cannot "
                    "be used");
        Flags |= GuiFlag_WindowPromotions | GuiFlag_FloatingMode;
    }
    if (binfo.Platform == Graph::Platform_Wayland)
    {
        TKIT_LOG_ERROR_IF(Flags & GuiFlag_WindowPromotions,
                          "[ONYX][GUI] Window promotions are not supported on wayland. Disabling...");
        Flags &= ~GuiFlag_WindowPromotions;
    }

    for (u32 i = 0; i < m_DynamicMeshes.GetSize(); ++i)
        m_DynamicMeshes[i] = DynamicMesh_Register<D2>();

    Resources_Sync(SyncFlag_DynamicMeshes);
    m_FontStack.Append(Resources_GetDefault().Font);
}

Gui::~Gui()
{
#ifdef TKIT_ENABLE_YAML_SERIALIZATION
    if (Flags & GuiFlag_AutoSerialize)
    {
        [[maybe_unused]] const auto res = Serialize();
        TKIT_LOG_ERROR_IF(!res, "{}", res.GetError().ToString());
    }
#endif
    for (GuiWindow *win : m_GuiWindows)
        destroyGuiWindow(win, false);

    for (Layout *ly : m_Layouts)
        destroyLayout(ly);

    NativeWindow *mainNative = getMainNativeWindow();
    for (NativeWindow *nw : m_NativeWindows)
        if (!mainNative || nw != mainNative)
            destroyNativeWindow(nw);

    for (u32 i = 0; i < m_DynamicMeshes.GetSize(); ++i)
        if (IsResourceValid<D2>(m_DynamicMeshes[i], Resource_DynamicMesh))
            DynamicMesh_Destroy<D2>(m_DynamicMeshes[i]);
}

/////////////////////////////////////////////
/// END INITIALIZATION
/////////////////////////////////////////////

#ifdef TKIT_ENABLE_YAML_SERIALIZATION
Result<> Gui::Serialize()
{
    ONYX_RETURN_ERROR_IF(m_SerializationPath.IsEmpty(), Error_SerializationFailed,
                         "[ONYX][GUI] Cannot serialize gui: Serialization "
                         "path is empty. Set is with SetSerializationPath()");

    using YamlNode = TKit::YamlNode;
    using YamlTree = TKit::YamlTree;

    YamlTree tree{};
    YamlNode root = tree.GetRoot();

    YamlNode windows = root["Windows"];
    YamlNode dockTrees = root["DockTrees"];
    const bool isFloating = Flags & GuiFlag_FloatingMode;
    for (GuiWindow *win : m_GuiWindows)
    {
        YamlNode n = windows.ByKey(win->Id.Id);
#    ifdef TKIT_ENABLE_ENSURE
        if (!win->Title.IsEmpty())
            n["Title"] << win->Title;
#    endif
        if (!win->IsRoot())
            n["Parent"] << win->Parent->Id.Id;
        else if (win->IsDocked())
            n["Position"] << win->DockParent->ReadOnlyPosition;
        else if (isFloating && win->Native)
            n["Position"] << win->Native->ScreenPos;
        else if (!isFloating && (win->Flags & WindowInternalFlag_OwnsNative))
            n["Position"] << win->Native->ScreenPos - win->Native->Parent->ScreenPos;
        else
            n["Position"] << win->ScreenPos;

        // these flags must persist
        n["Flags"] << (win->Flags & (WindowInternalFlag_DockSpace | WindowInternalFlag_DockSpaceSubmissionOrderMatters |
                                     GuiWindowFlag_DockSpaceUndockWhenNotSubmitted));
        n["Size"] << (win->IsDocked() ? win->DockParent->ReadOnlySize : win->Size);
        n["Layer"] << win->Layer;
        n["Docked"] << win->IsDocked();
        n["DockHost"] << win->IsDockHost();

        if (win->IsDockHost())
        {
            TKit::StackArray<YamlNode> nodes{};
            nodes.Reserve(m_DockNodes.GetSize());
            nodes.Append(dockTrees.ByKey(win->Id.Id));
            iterateDockTree(win->DockRoot, [&](const DockNode *node) {
                YamlNode child = nodes.GetBack();
                nodes.Pop();

                child["Flags"] << u32(node->Flags);
                const bool leaf = node->IsLeaf();
                child["Leaf"] << leaf;
                if (leaf)
                {
                    for (GuiWindow *cwin : node->Windows)
                        child["Windows"].Append(cwin->Id.Id);
                    if (!node->Windows.IsEmpty())
                        child["Windows"] |= TKit::YamlFlagsBasedOnContainer(node->Windows.GetSize(), 4);
                }
                else
                {
                    child["Ratio"] << node->Ratio;
                    child["Axis"] << u32(node->Axis);

                    YamlNode children = child["Children"];
                    children.Append();
                    children.Append();

                    nodes.Append(children[1]);
                    nodes.Append(children[0]);
                }
            });
        }
    }

    ONYX_CHECK_FILESYSTEM_ERROR(
        tree.ToFile(m_SerializationPath),
        "[ONYX][GUI] Failed to serialize: Could not export serialized gui to '{}' with error: {}", m_SerializationPath,
        TKit::ToString(res.GetError()));

    return Result<>::Ok();
}
static const GuiDockNode *createTreeBasedOnSerialized(const TKit::ConstYamlNode n)
{
    using ConstYamlNode = TKit::ConstYamlNode;
    if (n["Leaf"].Read<bool>())
    {
        TKit::StackArray<LayoutId> windows{};
        windows.Reserve(32);
        if (n.HasChild("Windows"))
            for (const ConstYamlNode id : n["Windows"])
                windows.Append(id.Read<usz>());

        return DockTabBar(windows, n["Flags"].Read<u32>());
    }

    return DockSplit(LayoutAxis(n["Axis"].Read<u32>()), n["Ratio"].Read<f32>(),
                     createTreeBasedOnSerialized(n["Children"][0]), createTreeBasedOnSerialized(n["Children"][1]),
                     n["Flags"].Read<u32>());
}

template <typename T> ONYX_NO_DISCARD static Result<> readChild(const TKit::ConstYamlNode n, const char *key, T &out)
{
    ONYX_RETURN_ERROR_IF(!n.HasChild(key), Error_DeserializationFailed, "'{}' is missing required key '{}'",
                         TKit::YamlGeneratePath(n), key);
    const TKit::ConstYamlNode child = n[key];
    const auto res = child.TryRead(out);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed, "could not read '{}': got {} - {}",
                         TKit::YamlGeneratePath(child), TKit::YamlDescribeNode(child), res.GetError().Message);
    return Result<>::Ok();
}

// checks everything createTreeBasedOnSerialized reads, without allocating anything
ONYX_NO_DISCARD static Result<> checkDockTree(const TKit::ConstYamlNode n, TKit::TierHashSet<usz> &dockedWindows)
{
    bool leaf;
    u32 flags;
    TKIT_RETURN_IF_FAILED(readChild(n, "Leaf", leaf));
    TKIT_RETURN_IF_FAILED(readChild(n, "Flags", flags));
    if (leaf)
    {
        if (n.HasChild("Windows"))
            for (const TKit::ConstYamlNode id : n["Windows"])
            {
                usz wid;
                ONYX_RETURN_ERROR_IF(!id.TryRead(wid), Error_DeserializationFailed,
                                     "'{}' is not a valid window id: got {}", TKit::YamlGeneratePath(id),
                                     TKit::YamlDescribeNode(id));
                ONYX_RETURN_ERROR_IF(dockedWindows.Contains(wid), Error_DeserializationFailed,
                                     "Window id {} is already a window leaf in a separate dock tree. Windows can only "
                                     "be docked in a single tree",
                                     wid);
                dockedWindows.Insert(wid);
            }
        return Result<>::Ok();
    }

    u32 axis;
    f32 ratio;
    TKIT_RETURN_IF_FAILED(readChild(n, "Axis", axis));
    TKIT_RETURN_IF_FAILED(readChild(n, "Ratio", ratio));
    ONYX_RETURN_ERROR_IF(axis > u32(LayoutAxis_Vertical), Error_DeserializationFailed,
                         "'{}': axis {} is not valid (0 = horizontal, 1 = vertical)", TKit::YamlGeneratePath(n), axis);
    ONYX_RETURN_ERROR_IF(!(ratio > 0.f && ratio < 1.f), Error_DeserializationFailed,
                         "'{}': split ratio {} must be between 0 and 1", TKit::YamlGeneratePath(n), ratio);
    ONYX_RETURN_ERROR_IF(!n.HasChild("Children") || n["Children"].GetChildCount() != 2, Error_DeserializationFailed,
                         "'{}' is a split, so it needs exactly 2 'Children'", TKit::YamlGeneratePath(n));

    TKIT_RETURN_IF_FAILED(checkDockTree(n["Children"][0], dockedWindows));
    return checkDockTree(n["Children"][1], dockedWindows);
}

Result<> Gui::Deserialize()
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(m_SerializationPath, "[ONYX][GUI] Layout file '{}' does not exist",
                                       "[ONYX][GUI] Expected a layout file at '{}', but found a directory");

    using ConstYamlNode = TKit::ConstYamlNode;
    using YamlTree = TKit::YamlTree;

    const auto res = YamlTree::FromFile(m_SerializationPath);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][GUI] Failed to load layout '{}': Could not load file with error: {}",
                         m_SerializationPath, res.GetError());

    const YamlTree &tree = *res;
    const ConstYamlNode root = tree.GetRoot();
    const bool hasWindows = root.HasChild("Windows");
    const bool hasTrees = root.HasChild("DockTrees");

    struct WindowInfo
    {
        usz Id;
        bool DockHost;
        bool Docked;
        bool HasParent = false;
        usz Parent;
        f32v2 Position;
        f32v2 Size;
        u64 Layer;
        GuiWindowFlags Flags;
    };
    TKit::StackArray<WindowInfo> wins{};

    // phase 1: read and check everything. The gui is not touched
    const auto load = [&]() -> Result<> {
        if (hasWindows)
        {
            const ConstYamlNode windows = root["Windows"];
            wins.Reserve(windows.GetChildCount());
            for (const ConstYamlNode nwin : windows)
            {
                WindowInfo w{};
                ONYX_RETURN_ERROR_IF(!nwin.TryReadKey(w.Id), Error_DeserializationFailed,
                                     "'{}': '{}' is not a valid window id", TKit::YamlGeneratePath(nwin),
                                     nwin.GetKey());

                TKIT_RETURN_IF_FAILED(readChild(nwin, "DockHost", w.DockHost));
                if (w.DockHost && (!hasTrees || !root["DockTrees"].HasChild(w.Id)))
                    continue;

                if (nwin.HasChild("Parent"))
                {
                    w.HasParent = true;
                    TKIT_RETURN_IF_FAILED(readChild(nwin, "Parent", w.Parent));

                    bool known = findWindow(w.Parent);
                    if (!known)
                        for (const WindowInfo &prev : wins)
                            known |= prev.Id == w.Parent;
                    ONYX_RETURN_ERROR_IF(!known, Error_DeserializationFailed,
                                         "window {} has parent {}, but no window with that id comes before it", w.Id,
                                         w.Parent);
                }
                else
                    TKIT_RETURN_IF_FAILED(readChild(nwin, "Position", w.Position));

                TKIT_RETURN_IF_FAILED(readChild(nwin, "Size", w.Size));
                TKIT_RETURN_IF_FAILED(readChild(nwin, "Layer", w.Layer));
                TKIT_RETURN_IF_FAILED(readChild(nwin, "Flags", w.Flags));
                TKIT_RETURN_IF_FAILED(readChild(nwin, "Docked", w.Docked));
                wins.Append(w);
            }
        }
        if (hasTrees)
        {
            TKit::TierHashSet<usz> dockedWindows{};
            for (const ConstYamlNode uroot : root["DockTrees"])
            {
                usz hostId;
                ONYX_RETURN_ERROR_IF(!uroot.TryReadKey(hostId), Error_DeserializationFailed,
                                     "'{}': '{}' is not a valid dock host id", TKit::YamlGeneratePath(uroot),
                                     uroot.GetKey());
                TKIT_RETURN_IF_FAILED(checkDockTree(uroot, dockedWindows));
            }
        }
        return Result<>::Ok();
    };

    const auto lres = load();
    ONYX_RETURN_ERROR_IF(!lres, lres.GetError().GetCode(), "[ONYX][GUI] Failed to load layout '{}': {}",
                         m_SerializationPath, lres.GetError().GetMessage());

    // phase 2: apply. Everything above has been checked, so nothing here can fail
    if (hasWindows)
    {
        u64 maxLayer = 0;
        for (const WindowInfo &w : wins)
        {
            GuiWindow *parent = w.HasParent ? findWindow(w.Parent) : nullptr;
            GuiWindow *win = w.DockHost ? getOrCreateDockHost(w.Id, parent) : getOrCreateGuiWindow(w.Id, parent);
            if (!w.HasParent)
                win->ScreenPos = w.Position;

            win->AvailableConditions &= ~GuiCondition_OnBirth;
            win->Size = w.Size;
            win->Layer = w.Layer;
            win->Flags = w.Flags;

            assignNativeWindowSomehow(win, w.Docked);
            maxLayer = Math::Max(maxLayer, win->Layer);
        }
        m_LayerCount = maxLayer + 1;
    }
    if (hasTrees)
        for (const ConstYamlNode uroot : root["DockTrees"])
            ApplyDockTree(uroot.ReadKey<usz>(), createTreeBasedOnSerialized(uroot));

    return Result<>::Ok();
}
#endif

/////////////////////////////////////////////
/// WINDOWS/MENUS
/////////////////////////////////////////////

NativeWindow *GuiWindow::GetNative() const
{
    return (Flags & WindowInternalFlag_OwnsNative) ? Native : GetRoot()->Native;
}
NativeWindow *GuiWindow::GetNativeForGrab() const
{
    NativeWindow *nw = GetNative();
    const bool checkParent = nw->Flags & NativeWindowFlag_CheckParentForGrab;
    return checkParent ? nw->Parent : nw;
}

bool GuiWindow::IsHovered() const
{
    return Flags & WindowInternalFlag_Hovered;
}
bool GuiWindow::IsFocused() const
{
    return Flags & WindowInternalFlag_Focused;
}

const f32v2 &GuiWindow::GetActivePosition() const
{
    return (Flags & WindowInternalFlag_OwnsNative) ? Native->ScreenPos : ScreenPos;
}
f32v2 &GuiWindow::GetActivePosition()
{
    return (Flags & WindowInternalFlag_OwnsNative) ? Native->ScreenPos : ScreenPos;
}
void GuiWindow::SetActivePosition(const f32v2 &pos)
{
    // lol
    ((Flags & WindowInternalFlag_OwnsNative) ? Native->ScreenPos : ScreenPos) = pos;
}
void GuiWindow::ClampToNative()
{
    // only works if window does not own native. we may adapt this if we want to clamp per monitor
    const NativeWindow *nw = GetNative();
    const f32v2 size = nw->GetSize();

    const f32v2 mnlim = MinSize - Size;
    const f32v2 mxlim = size - MinSize;

    if (!(Flags & OveryalWindowFlag_DoNotRestorePositionAfterClamp))
    {
        // clamp a copy: a native window that is small for a while (a tiling compositor's first tile, a user shrinking
        // it) must not push the window in for good
        if (ScreenPos != ClampedPos)
            PreferredPos = ScreenPos;
        ScreenPos = Math::Clamp(PreferredPos, mnlim, mxlim);
        ClampedPos = ScreenPos;
    }
    else
        ScreenPos = Math::Clamp(ScreenPos, mnlim, mxlim);
}
void GuiWindow::SyncNativeSize()
{
    if (!(Flags & WindowInternalFlag_OwnsNative))
        return;

    if (!Math::Approximately(Size, GetNative()->Size, 1.f))
        Flags |= WindowInternalFlag_WantUpdateSize;
}
bool GuiWindow::IsFullscreenBlocked() const
{
    return (Flags & WindowInternalFlag_OwnsNative) && GetNative()->Window->IsFullScreen();
}
bool GuiWindow::CanResize() const
{
    return !(Flags & (GuiWindowFlag_NoResize | GuiWindowFlag_AutoResize)) && !IsFullscreenBlocked();
}
// CanMove has additional checks because windows that do not own a layout do not get automatically the _NoMove flag, but
// they do receive the _NoResize one. this is because when undocking a window, we want to be able to drag away windows
// that do not own a layout at the moment ONLY if users did not set the _NoMove flag. so we have a distinction there.
// thats why undockWindow only checks for the flag
bool GuiWindow::CanMove() const
{
    return !(Flags & GuiWindowFlag_NoMove) && OwnsActiveLayout() && !IsFullscreenBlocked();
}
bool GuiWindow::CanCollapse() const
{
    return !DockRoot && !(Flags & (GuiWindowFlag_NoCollapse | GuiWindowFlag_NoHeaderBar)) &&
           (IsRoot() || !(Flags & GuiWindowFlag_ChildGrowHeight)) && !IsFullscreenBlocked();
}

f32v2 GuiWindow::ToScreen(const f32v2 &world) const
{
    if (Flags & WindowInternalFlag_OwnsNative)
        return GetNative()->ToScreen(world);

    return ToLocalScreen(world);
}
f32v2 GuiWindow::ToWorld(const f32v2 &screen) const
{
    if (Flags & WindowInternalFlag_OwnsNative)
        return GetNative()->ToWorld(screen);

    return ToLocalWorld(screen);
}

bool Gui::BeginWindow(const GuiLabel label, bool *opened, const GuiWindowFlags flags)
{
    if (opened && !(*opened))
    {
        m_NextWindow.Flags = 0;
        return false;
    }

    const LayoutId stackedId = PushId(label.Id);
    const bool merge = flags & GuiWindowFlag_MergeIdWithStack;
    const bool popup = flags & WindowInternalFlag_Popup;
    GuiWindow *active = getOrCreateGuiWindow(merge ? stackedId : label.Id, popup ? nullptr : m_Active);
    active->MinSize = getWindowMinSize();

    ASSERT_WITH_WINDOW(
        active, active->IsRoot() || (active->Flags & WindowInternalFlag_Active) || (active->Parent == m_Active),
        "[ONYX][GUI] A child window cannot be called for the first time outside of its parent's Begin/End region");

    m_WindowStack.Append(active);
    m_Active = active;

    if (beginWindow(active, opened, flags, label.Title))
        return true;

    popWindowStack();
    PopId();
    return false;
}

void Gui::EndWindow()
{
    TKIT_ASSERT(m_Active, "[ONYX][GUI] Cannot end a window without having started one");

    Layout *ly = m_Active->GetActiveLayout();
    if (m_Active->Flags & WindowInternalFlag_MultipleAppends)
    {
        ly->EndPanel();
        popWindowStack();
        PopId();
        return;
    }

    if (m_Active->DockRoot)
    {
        GuiWindow *host = m_Active->DockRoot->Host;

        endScroll();
        endTab(&m_Active->DockParent->TabData);

        if (!(host->Flags & WindowInternalFlag_MultipleAppends))
            ly->EndPanel();
    }
    else
        endScroll();

    ly->EndPanel();
    popWindowStack();
    PopId();
}

void Gui::DeclareWindow(const LayoutId id, const LayoutId parentId)
{
    TKIT_ASSERT(!findWindow(id), "[ONYX][GUI] Cannot declare a window that already exists");
    GuiWindow *parent = parentId == NullLayoutId ? nullptr : findWindow(parentId);
    TKIT_ASSERT(parentId == NullLayoutId || parent,
                "[ONYX][GUI] If a parent is specified, it must have been previously declared as well");
    createGuiWindow(id, parent);
}

void Gui::DeclareDockSpace(const LayoutId id, const LayoutId parentId)
{
    TKIT_ASSERT(!findWindow(id), "[ONYX][GUI] Cannot declare a dock space that already exists");
    GuiWindow *parent = parentId == NullLayoutId ? nullptr : findWindow(parentId);
    TKIT_ASSERT(parentId == NullLayoutId || parent,
                "[ONYX][GUI] If a parent is specified, it must have been previously declared as well");
    createDockHost(id, parent);
}

bool Gui::BeginMenuBar()
{
    if (!(m_Active->Flags & GuiWindowFlag_MenuBar))
        return false;

    PushId(m_Active->MenuBarId);
    m_Active->GetActiveLayout()->OpenPanel(m_Active->MenuBarId);
    m_Active->Flags |= WindowInternalFlag_MenuBarOpened;
    return true;
}
void Gui::EndMenuBar()
{
    m_Active->Flags &= ~WindowInternalFlag_MenuBarOpened;
    m_Active->GetActiveLayout()->EndPanel();
    PopId();
}

bool Gui::BeginMainMenuBar()
{
    if (Flags & GuiFlag_FloatingMode)
        return false;

    const NativeWindow *nw = GetMainNativeWindow();
    const f32v2 tl = nw->GetWorldTopLeft();
    const f32v2 tr = nw->GetWorldTopRight();
    const f32 xsize = tr[0] - tl[0];

    const LayoutId id = "__onyx_id_Main_menu_bar";
    m_Active = getOrCreateGuiWindow(id);
    m_Active->Flags |= GuiWindowFlag_NoPromotion | GuiWindowFlag_NoDocking;

    m_StateFlags |= StateFlag_MainMenuBarActive;
    m_WindowStack.Append(m_Active);

    Layout *ly = m_Active->GetActiveLayout();
    const LayoutId contentId = PushId("__onyx_id_Main_menu_content_area");
    if (m_Active->Flags & WindowInternalFlag_Active)
    {
        m_Active->Flags |= WindowInternalFlag_MultipleAppends;
        ly->OpenPanel(m_Active->ContentAreaId);
        return true;
    }

    addActiveWindow(m_Active);

    ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[GuiColor_WindowBackgroundExpanded],
                               .Alignment = TopLeft,
                               .Sizing = {sfix(xsize), fit()},
                               .SelfOffset = ofix(tl),
                               .Padding = m_Style[GuiStyle_MainMenuBarPadding]});

    const LayoutElementQueryInfo *elm = ly->QueryElement(id);
    m_Active->Size = elm ? elm->Size : f32v2{xsize, getWindowMinSize()};
    if (m_MainDockSpace)
        m_MainDockSpaceOffset = m_Active->Size[1];

    m_Active->ContentAreaId = contentId;
    ly->BeginPanel(contentId, LyPnPar{.FillColor = m_Style[GuiColor_MenuBarBackground],
                                      .Direction = LayoutDirection_LeftToRight,
                                      .Alignment = CenterLeft,
                                      .Sizing = {grow(), fit()},
                                      .Shape = rect(m_Style[GuiStyle_MenuBarRadius])});
    return true;
}

void Gui::EndMainMenuBar()
{
    TKIT_ASSERT(m_Active->OwnsActiveLayout(), "[ONYX][GUI] The main menu bar window must own the active layout");

    m_StateFlags &= ~StateFlag_MainMenuBarActive;
    m_Active->Layout->EndPanel();
    if (!(m_Active->Flags & WindowInternalFlag_MultipleAppends))
        m_Active->Layout->EndPanel();
    PopId();
    popWindowStack();
}

bool Gui::BeginMenu(const GuiLabel label)
{
    Layout *ly = m_Active->GetActiveLayout();
    const LayoutId id = PushId(label.Id);

    const LayoutElementQueryInfo *elm = ly->QueryElement(id);

    const bool mmnActive = m_StateFlags & StateFlag_MainMenuBarActive;
    const bool verticalLayout =
        (mmnActive && m_CurrentPopupDepth != 0) ||
        (!mmnActive && (!(m_Active->Flags & WindowInternalFlag_MenuBarOpened) || m_CurrentPopupDepth != 0));

    GuiColor col = verticalLayout ? GuiColor_None : GuiColor_MenuItemIdle;

    const bool openOnHover = verticalLayout || checkWidgetState(m_Active->MenuBarId, WidgetStateFlag_Opened);

    const InteractionFlags interFlags =
        openOnHover ? (InteractionFlag_HoverOpensPopup | InteractionFlag_HoverRequestsPopupCollapse)
                    : InteractionFlag_LeftClickOpensPopup;

    const f32v2 hoverPad = 12.f;
    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(elm, interFlags, verticalLayout ? hoverPad : 0.f);

    const bool popupOpen = iflags & GuiInteractionQueryFlag_PopupOpen;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_MenuItemPressed;
    else if (popupOpen || (iflags & GuiInteractionQueryFlag_Hovered))
        col = GuiColor_MenuItemHovered;

    const f32 padding = m_Style[GuiStyle_MenuPadding];

    const LySz2 sizing = {verticalLayout ? flex() : fit(), verticalLayout ? fit() : flex()};
    ly->BeginPanel(id,
                   LyPnPar{.FillColor = m_Style[col], .Alignment = CenterLeft, .Sizing = sizing, .Padding = padding});

    titleText(ly, label.Title);
    if (verticalLayout)
    {
        ly->Panel(LyPnPar{.Sizing = grow()});
        ly->Unicode(NullLayoutId, getArrowRightCodePoint(), getUnicodeParams());
    }

    if (popupOpen)
    {
        if (!verticalLayout)
            m_WidgetStates[m_Active->MenuBarId] = WidgetStateFlag_Opened;

        const LayoutId bid = IdFromStack("__onyx_id_Menu_box");
        const LayoutElementQueryInfo *belm = ly->QueryElement(bid);
        const f32v2 csize = belm ? belm->Size : f32v2{0.f};

        const f32v2 &ppos = elm->Position;
        const f32v2 &psize = elm->Size;

        LyAlg2 att;
        LyAlg2 alg;
        f32v2 offset;

        const f32v4 borders = getWorldEffectiveBorders();
        const f32 lborder = borders[0];
        const f32 rborder = borders[2];
        const f32 bborder = borders[3];

        if (verticalLayout)
        {
            const bool surpasses = (ppos[0] + psize[0] + csize[0]) > rborder;
            att = LyAlg2{surpasses ? Alignment_Left : Alignment_Right, Alignment_Top};
            alg = surpasses ? TopRight : TopLeft;

            const f32 spill = ppos[1] - csize[1] + psize[1];
            const f32 yoffset = spill < bborder ? (bborder - spill) : 0.f;

            offset = {0.f, yoffset};
        }
        else
        {
            const bool surpasses = (ppos[1] - csize[1]) < bborder;
            att = LyAlg2{Alignment_Left, surpasses ? Alignment_Top : Alignment_Bottom};
            alg = surpasses ? BottomLeft : TopLeft;

            const f32 rspill = ppos[0] + csize[0];
            const f32 lspill = ppos[0];

            f32 xoffset = 0.f;
            if (rspill > rborder)
                xoffset = rborder - rspill;
            else if (lspill < lborder)
                xoffset = lborder - lspill;

            offset = {xoffset, 0.f};
        }

        ly->BeginPanel(bid, LyPnPar{.FillColor = m_Style[GuiColor_MenuBoxBackground],
                                    .Direction = LayoutDirection_TopToBottom,
                                    .Alignment = TopLeft,
                                    .Sizing = {fit(m_Style[GuiStyle_MinimumMenuWidth]), fit()},
                                    .SelfOffset = ofix(offset),
                                    .Floating = {.Enable = true, .Attachment = att, .Alignment = alg},
                                    .Padding = padding});

        PushStyleVar(GuiStyle_WidgetPadding, padding);
        ++m_CurrentPopupDepth;

        // we set an interaction status to the background so that it can register inputs and collapse/persist popups
        queryAndSetInteraction(ly->QueryElement(bid),
                               InteractionFlag_DoNotSetPressedId | InteractionFlag_DoNotSetActiveId |
                                   InteractionFlag_DoNotSetLastItem,
                               hoverPad);
        return true;
    }
    ly->EndPanel();
    PopId();
    return false;
}
void Gui::EndMenu()
{
    PopStyleVar();
    PopId();
    --m_CurrentPopupDepth;
    Layout *ly = m_Active->GetActiveLayout();
    ly->EndPanel();
    ly->EndPanel();
}

bool Gui::IsCurrentWindowPromoted() const
{
    return m_Active && (m_Active->GetRoot()->Flags & WindowInternalFlag_OwnsNative);
}

bool Gui::beginWindow(GuiWindow *active, bool *opened, const GuiWindowFlags flags, const GuiTitle &title,
                      const bool redirectedByHostedWindow)
{
    VALIDATE_WINDOW_HIERARCHY("BeginWindow()");
#ifdef TKIT_ENABLE_ENSURE
    if (!title.IsUnicode())
        active->Title = title.Text;
#endif

    const NextWindowFlags nwFlags = m_NextWindow.Flags;
    m_NextWindow.Flags = 0;

    Layout *ly = active->GetActiveLayout();
    GuiWindow *parent = active->Parent;

    const bool collapsed = active->HeaderIcon == getArrowRightCodePoint();
    if (active->Flags & WindowInternalFlag_Active)
    {
        active->Flags |= WindowInternalFlag_MultipleAppends;
        if (!collapsed)
        {
            ly->OpenPanel(active->ContentAreaId);
            return true;
        }
        return false;
    }
    const bool isDocked = active->IsDocked();
    GuiWindow *dockHost = isDocked ? active->DockRoot->Host : nullptr;

    // a docked window has no panel of its own: it opens the panel of its dock node, which the host builds when it is
    // begun, in the host's root layout. so if the host has not been begun yet this frame, someone has to begin it right
    // now, and at the spot in the layout where the host lives. can we?
    // - the host is a root: yes. its panel is a top level panel of its own layout, positioned on its own, so it can be
    // begun from anywhere. we do it below (beginDockHost(), redirected). this includes a root dockspace the user
    // stopped submitting: we keep drawing it ourselves, and undockMarked() undocks us at the end of the frame if it has
    // GuiWindowFlag_DockSpaceUndockWhenNotSubmitted. without that flag, its windows keep it alive
    // - the host is a child (a dockspace submitted inside a window, or an automatic host made from a child window): its
    // panel goes inside its parent's layout, exactly where the parent's code puts it, and that spot only exists while
    // the parent is between Begin/End, at that call. if we are a root, we are not there. so we bail and stay docked but
    // hidden this frame
    // - the host is a child and we are a child too: the invariant says a dock tree holds at most one child window, and
    // if it does, that window and the host are children of the same parent window (dockspaces hold no child windows at
    // all). child windows cannot be moved, so they are never dock sources, only targets. so this host is the automatic
    // host created when something was dropped onto us: it took our place in our parent. and child windows can only be
    // begun inside their parent, so our Begin() call is the host's spot. we can begin it right here
    if (isDocked && !dockHost->IsRoot() && !(dockHost->Flags & WindowInternalFlag_Active) && active->IsRoot())
        return false;

    active->SubmissionOrder = m_SubmissionOrder++;
    active->PopupDepth = m_CurrentPopupDepth;
    ASSERT_WITH_WINDOW(active, active->IsDockHost() || bool(active->DockRoot) == bool(active->DockParent),
                       "[ONYX][GUI] If a window is not a dock host and has a dock root, it "
                       "must have a dock parent, and vice versa");

    const bool wasAutoresize = active->Flags & GuiWindowFlag_AutoResize;

    if (redirectedByHostedWindow)
        active->Flags &= ~GuiWindowFlag_BringToTop;
    else
        active->Flags &= WindowInternalFlagPersist;

    active->Flags |= flags;
    if (active->Flags & GuiWindowFlag_NoBorders)
        active->Flags |= GuiWindowFlag_NoResize;

    if (parent)
    {
        parent->Flags |= WindowInternalFlag_HasActiveChildren;
        active->Flags |= GuiWindowFlag_NoUndocking;
    }

    const bool activeOwnsLayout = active->OwnsActiveLayout();
    active->AvailableConditions &= ~GuiCondition_Appearing;
    if (isDocked)
    {
        // auto resize is not supported with docking or in fullscreen
        active->Flags &= ~(GuiWindowFlag_AutoResize | GuiWindowFlag_MoveWithHeader);
        active->Flags |= GuiWindowFlag_NoBorders | GuiWindowFlag_NoResize;
    }
    if (activeOwnsLayout)
    {
        if (active->IsFullscreenBlocked())
            active->Flags &= ~GuiWindowFlag_AutoResize;
        if (m_FrameCount != 0 && !(active->Flags & WindowInternalFlag_ActiveLastFrame) &&
            !(active->Flags & GuiWindowFlag_NoBringToFocus))
        {
            active->Flags |= GuiWindowFlag_BringToTop;
            active->AvailableConditions |= GuiCondition_Appearing;
        }
    }
    else
    {
        active->Flags |= GuiWindowFlag_NoPromotion | GuiWindowFlag_NoBringToFocus;
        active->Flags &= ~GuiWindowFlag_PopupModal;
    }

    const bool ownsNative = active->Flags & WindowInternalFlag_OwnsNative;

    const bool hasCond = active->HasCondition(m_NextWindow.Condition);
    if ((nwFlags & NextWindowFlag_Size) && hasCond)
    {
        active->UpdateConditions(m_NextWindow.Condition);
        active->Size = m_NextWindow.Size;
        if (ownsNative)
            active->SyncNativeSize();
    }
    if (activeOwnsLayout && (nwFlags & NextWindowFlag_Position) && hasCond)
    {
        active->UpdateConditions(m_NextWindow.Condition);
        const f32v2 pos = m_NextWindow.ScreenPos + m_NextWindow.RelativeOffset * active->Size;
        if (ownsNative)
        {
            active->Native->ScreenPos = pos;
            active->Native->Window->SetPosition(i32v2{pos});
        }
        else
            active->ScreenPos = pos;
    }

    assignNativeWindowSomehow(active);

    const auto openMenuBar = [&] {
        const usz menuId = TKit::Hash(active->Id, s_BaseId);
        active->MenuBarId = menuId;
        ly->BeginPanel(menuId, LyPnPar{.FillColor = m_Style[GuiColor_MenuBarBackground],
                                       .Direction = LayoutDirection_LeftToRight,
                                       .Alignment = CenterLeft,
                                       .Sizing = {grow(), fit()},
                                       .Shape = rect(m_Style[GuiStyle_MenuBarRadius])});
        // To be opened by menu bar calls
        ly->EndPanel();
    };

    const f32 cpadding = m_Style[GuiStyle_ContentAreaPadding];
    const f32 cgap = m_Style[GuiStyle_ChildGap];

    const auto setupWindowContentArea = [&] {
        if (active->Flags & GuiWindowFlag_MenuBar)
            openMenuBar();

        // LySz2 scrollSizing;
        // if (forDocking)
        //     scrollSizing = autoResize ? flex() : grow();
        // else
        //     scrollSizing = {autoResize ? flex() : grow(), fit()};

        const bool autoResize = active->Flags & GuiWindowFlag_AutoResize;
        const LayoutId scrollId = IdFromStack(active->Id);
        const LySz2 scrollSizing = autoResize ? flex() : grow();
        GuiScrollFlags sflags = GuiScrollFlag_NoBackground;

        if (active->Flags & GuiWindowFlag_NoScrollBar)
            sflags |= GuiScrollFlag_NoScrollBar;
        if (active->Flags & GuiWindowFlag_NoVerticalScroll)
            sflags |= GuiScrollFlag_NoVerticalScroll;
        if (active->Flags & GuiWindowFlag_HorizontalScroll)
            sflags |= GuiScrollFlag_HorizontalScroll;

        return beginScroll({.Id = scrollId,
                            .OuterSizing = scrollSizing,
                            .ContentSizing = scrollSizing,
                            .ContentPadding = cpadding,
                            .ChildGap = cgap,
                            .Flags = sflags});
    };

    const bool closeButton = !(active->Flags & GuiWindowFlag_NoCloseButton);
    const auto beginDockedWindow = [&] {
        ly->OpenPanel(active->DockParent->ContentId);
        active->Size = active->DockParent->ReadOnlySize;
        // ASSERT_WITH_WINDOW(active, !title.IsEmpty(),
        //                    "[ONYX][GUI] A title must be provided if the window has a tab");

        const GuiTabBarFlags tflags = GuiTabFlag_StartOpen | GuiTabFlag_NoPushId | TabFlag_ForDocking;

        if (beginTab(&active->DockParent->TabData, {active->Id, title}, closeButton ? opened : nullptr, tflags, active))
        {
            addActiveWindow(active);
            active->ContentAreaId = setupWindowContentArea();
            return true;
        }

        ly->EndPanel();
        return false;
    };

    if (isDocked && (dockHost->Flags & WindowInternalFlag_Active))
    {
        if (beginDockedWindow())
        {
            // we use this flag as a signal in EndWindow to successfully account for layout differences
            dockHost->Flags |= WindowInternalFlag_MultipleAppends;
            return true;
        }
        return false;
    }

    if (!isDocked)
    {
        const bool isRoot = active->IsRoot();
        if (active->Flags & GuiWindowFlag_BringToTop)
            active->SetLayer(toTop());

        if (active->Flags & GuiWindowFlag_PopupModal)
            m_ModalCollapseDepth = Math::Max(m_ModalCollapseDepth, m_CurrentPopupDepth);

        addActiveWindow(active);

        const f32 wpadding = m_Style[GuiStyle_WindowPadding];
        const f32 hpadding = m_Style[GuiStyle_HeaderPadding];

        const bool autoResize = active->Flags & GuiWindowFlag_AutoResize;
        if (autoResize && !wasAutoresize)
            active->SizeBeforeAutoResize = active->Size;
        else if (!autoResize && wasAutoresize)
            active->Size = active->SizeBeforeAutoResize;

        const LayoutElementQueryInfo *elm = ly->QueryElement(active->Id);
        if (elm && isRoot)
        {
            if (autoResize)
            {
                if (!(active->Flags & WindowInternalFlag_AllowForLayoutToCatchUp))
                    active->Size = elm->Size;
                else
                    active->Flags &= ~WindowInternalFlag_AllowForLayoutToCatchUp;

                active->SyncNativeSize();
            }
            else if (wasAutoresize)
                active->SyncNativeSize();
        }

        LySz2 sizing;
        if (autoResize)
            sizing = {fit(), collapsed ? sfix(active->Size[1]) : fit()};
        else if (!isRoot && (active->Flags & GuiWindowFlag_ChildGrow))
        {
            const bool gw = active->Flags & GuiWindowFlag_ChildGrowWidth;
            const bool gh = active->Flags & GuiWindowFlag_ChildGrowHeight;
            sizing = {gw ? grow() : sfix(active->Size[0]), gh ? grow(active->MinSize[1]) : sfix(active->Size[1])};
            if (elm && gw)
                active->Size[0] = elm->Size[0];
            if (elm && gh)
                active->Size[1] = elm->Size[1];
        }
        else
            sizing = sfix(active->Size);

        NativeWindow *nw = active->GetNative();
        f32v2 pos;
        if (isRoot)
            pos = ownsNative ? nw->GetWorldTopLeft() : active->ToWorld(active->ScreenPos);
        else
        {
            pos = f32v2{0.f};
            active->ScreenPos = elm ? active->ToLocalScreen(elm->Position + f32v2{0.f, elm->Size[1]}) : f32v2{0.f};
        }
        GuiColor color = GuiColor_None;
        if (!(active->Flags & GuiWindowFlag_NoBackground))
        {
            if (active->Flags & WindowInternalFlag_DockSpace)
            {
                ASSERT_WITH_WINDOW(active, active->IsDockHost(),
                                   "[ONYX][GUI] A window cannot have the dockspace flag without being a dock host");
                color = GuiColor_DockSpaceBackground;
            }
            else
                color = collapsed ? GuiColor_WindowBackgroundCollapsed : GuiColor_WindowBackgroundExpanded;
        }

        // only non docked, non native windows are rounded: a window with a native window of its own fills it. see
        // getDockHostRadius() for dock hosts
        const bool isHost = active->IsDockHost();
        f32 radius = 0.f;
        if (isHost)
            radius = getDockHostRadius(active);
        else if (!ownsNative)
            radius = m_Style[GuiStyle_WindowRadius];

        ly->BeginPanel(active->Id, LyPnPar{.FillColor = m_Style[color],
                                           .Direction = LayoutDirection_TopToBottom,
                                           .Alignment = TopLeft,
                                           .Sizing = sizing,
                                           .SelfOffset = ofix(pos),
                                           .Shape = rect(radius),
                                           .ChildOverflow = isRoot ? LayoutOverflow_Clip : LayoutOverflow_Spill,
                                           // .SelfOverflow = isRoot ? LayoutOverflow_None : LayoutOverflow_Spill,
                                           .Padding = active->IsDockHost() ? 0.f : wpadding,
                                           .ChildGap = cgap});

        if (isRoot)
            queryAndSetInteraction(elm, InteractionFlag_DoNotSetHoveredId | InteractionFlag_DoNotSetPressedId |
                                            InteractionFlag_DoNotSetActiveId | InteractionFlag_DoNotSetDraggedId |
                                            InteractionFlag_DoNotSetLastItem);

        // the borders of a square dock host are drawn on top of its nodes instead, in beginDockHost()
        if (!(active->Flags & GuiWindowFlag_NoBorders) && (!isHost || !Math::ApproachesZero(radius)))
            drawWindowBorders(active, radius, m_Style[color]);

        if (!(active->Flags & GuiWindowFlag_NoHeaderBar))
        {
            active->HeaderId = IdFromStack("__onyx_id_Header_bar");
            ly->BeginPanel(
                active->HeaderId,
                LyPnPar{.FillColor =
                            m_Style[collapsed ? GuiColor_HeaderBackgroundCollapsed : GuiColor_HeaderBackgroundExpanded],
                        .Alignment = CenterLeft,
                        .Sizing = {flex(), fit()},
                        .Shape = rect(m_Style[GuiStyle_HeaderRadius])});

            ly->BeginPanel(LyPnPar{.Alignment = CenterLeft,
                                   .Sizing = {autoResize ? flex() : grow(), fit()},
                                   .Padding = hpadding,
                                   .ChildGap = cgap});

            if (active->CanCollapse() && iconButton(IdFromStack("__onyx_id_Collapse_button"), active->HeaderIcon))
            {
                active->Flags |= WindowInternalFlag_AllowForLayoutToCatchUp;
                if (collapsed)
                    active->Size[1] = active->LastHeight;
                else
                {
                    active->LastHeight = active->Size[1];
                    active->Size[1] = active->MinSize[1];
                }
                if (active->OwnsActiveLayout())
                    active->SyncNativeSize();
            }

            // ASSERT_WITH_WINDOW(active, !title.IsEmpty(),
            //                    "[ONYX][GUI] A title must be provided if the window has a header");
            titleText(ly, title);
            ly->EndPanel();

            if (closeButton)
            {
                const LayoutId bid = IdFromStack("__onyx_id_Close_button");
                const bool shouldClose = ownsNative && nw->Window->ShouldClose();
                if (opened && (iconButton(bid, getCrossCodePoint()) || shouldClose))
                    *opened = false;
                else if ((active->Flags & WindowInternalFlag_Popup) &&
                         (iconButton(bid, getCrossCodePoint()) || shouldClose))
                    CloseCurrentPopup();
            }

            ly->EndPanel();
        }

        if (!IsCompositeWidget())
            m_LastItem.Id = active->Id;
        if (collapsed)
        {
            ly->EndPanel();
            return false;
        }

        if (!active->IsDockHost())
            active->ContentAreaId = setupWindowContentArea();
        return true;
    }

    // if we have reached this moment, it means active is definitely docked, dock host is not null, and dock host needs
    // to be opened as well
    ASSERT_WITH_WINDOW(
        active, isDocked,
        "[ONYX][GUI] The only way root window is not active but child is, is by the child window being docked");

    beginDockHost(dockHost, 0, true);
    if (beginDockedWindow())
        return true;

    // this is the missing opened panel from the host's beginWindow. that call will always return true, but we may still
    // return false because the tab is not opened. and when returning false, no EndWindow will be called, so we have to
    // manually close this panel that would otherwise be closed automatically if beginWindow returned false
    ly->EndPanel();
    return false;
}

GuiWindow *Gui::findWindow(const LayoutId id)
{
    for (GuiWindow *win : m_GuiWindows)
        if (win->Id == id)
            return win;

    return nullptr;
}

GuiWindow *Gui::createGuiWindow(const LayoutId id, GuiWindow *parent)
{
    GuiWindow *win = createGuiWindow();
    win->Id = id;
    win->HeaderIcon = getArrowDownCodePoint();
    win->Parent = parent;
    if (parent)
    {
        win->Native = parent->GetNative();
        win->Parent = parent;
        win->Flags |= WindowInternalFlag_DockSpaceSubmissionOrderMatters;
    }
    else
    {
        win->Layout = createLayout();
        win->Native = getMainNativeWindow(); // which may be null
    }

    return win;
}

GuiWindow *Gui::getOrCreateGuiWindow(const LayoutId id, GuiWindow *parent)
{
    GuiWindow *win = findWindow(id);
    if (win)
        return win;
    return createGuiWindow(id, parent);
}

void Gui::assignNativeWindowSomehow(GuiWindow *win, const bool avoidPromotion)
{
    if (win->Native)
        return;

    win->Native = win->GetRoot()->Native;
    if (win->Native)
        return;

    win->Native = getMainNativeWindow();
    if (win->Native || avoidPromotion)
        return;

    win->Native = promoteWindow(win, win->ScreenPos, win->Size);
}

void Gui::addActiveWindow(GuiWindow *win)
{
    for (u32 i = 0; i < m_ActiveWindows.GetSize(); ++i)
        if (win->GetLayer() < m_ActiveWindows[i]->GetLayer())
        {
            m_ActiveWindows.Insert(m_ActiveWindows.begin() + i, win);
            win->Flags |= WindowInternalFlag_Active;
            return;
        }
    m_ActiveWindows.Append(win);
    win->Flags |= WindowInternalFlag_Active;
    return;
}

void Gui::drawWindowBorders(GuiWindow *win, const f32 radius, const Color &background)
{
    Layout *ly = win->GetActiveLayout();
    const GuiColor interaction = win->Grab.InteractionColor;
    const GuiColor idle = GuiColor_WindowBorderIdle;

    GrabInfo &ginfo = win->Grab;

    const bool l = ginfo.Flags & ResizeFlag_Left;
    const bool r = ginfo.Flags & ResizeFlag_Right;
    const bool b = ginfo.Flags & ResizeFlag_Bottom;
    const bool t = ginfo.Flags & ResizeFlag_Top;

    const f32 bwidth = m_Style[GuiStyle_WindowBorderWidth];
    const LySz2 hsizing = {sfix(bwidth), grow()};
    const LySz2 vsizing = {grow(), sfix(bwidth)};

    const ResizeEdge left = ResizeEdge_Left;
    const ResizeEdge right = ResizeEdge_Right;
    const ResizeEdge bottom = ResizeEdge_Bottom;
    const ResizeEdge top = ResizeEdge_Top;

    const LayoutFloatingParameters fparams = {.Enable = true, .DrawOnTop = false, .Clip = true};

    // a rounded window gets its idle border from a ring under its contents: a rounded panel of the border color with a
    // rounded panel of the window background inside it, inset by the border width. the edges then are invisible grab
    // areas, and the hover/grab highlight is drawn on top of them, stopping short of the corners so that it never
    // sticks out of the rounding
    const bool ring = !Math::ApproachesZero(radius) && !Math::ApproachesZero(background.rgba[3]);
    if (ring)
    {
        ly->BeginPanel(LyPnPar{.FillColor = m_Style[idle],
                               .Sizing = sprop(1.f),
                               .Shape = rect(radius),
                               .Floating = fparams,
                               .SelfOverflow = LayoutOverflow_Spill,
                               .Padding = bwidth});
        ly->Panel(LyPnPar{.FillColor = background, .Sizing = grow(), .Shape = rect(Math::Max(radius - bwidth, 0.f))});
        ly->EndPanel();

        // a hovered edge also lights up the rounded corners at both of its ends. a corner is a radius sized quadrant
        // aligned to the window corner, clipping a highlight ring twice its size so that only the matching arc is left
        const auto drawCorner = [&](const vec2<Alignment> &corner) {
            ly->BeginPanel(LyPnPar{
                .Alignment = corner, .Sizing = sprop(1.f), .Floating = fparams, .SelfOverflow = LayoutOverflow_Spill});
            ly->BeginPanel(LyPnPar{.Alignment = corner, .Sizing = sfix(radius)});
            // the inner panel is centered instead of padded: padding would also shrink its clip by the border width,
            // leaving highlight lines along the inner sides of the quadrant
            const f32 inner = Math::Max(radius - bwidth, 0.f);
            ly->BeginPanel(LyPnPar{.FillColor = m_Style[interaction],
                                   .Alignment = Center,
                                   .Sizing = sfix(2.f * radius),
                                   .Shape = rect(radius)});
            ly->Panel(LyPnPar{.FillColor = background, .Sizing = sfix(2.f * inner), .Shape = rect(inner)});
            ly->EndPanel();
            ly->EndPanel();
            ly->EndPanel();
        };
        if (l || t)
            drawCorner(TopLeft);
        if (r || t)
            drawCorner(TopRight);
        if (l || b)
            drawCorner(BottomLeft);
        if (r || b)
            drawCorner(BottomRight);
    }

    // user data is only used in this case for floating panel promotions not to trigger. we dont want borders promoting
    // to their own windows just because they are floats

    const bool isRoot = win->IsRoot();
    const bool gw = !isRoot && (win->Flags & GuiWindowFlag_ChildGrowWidth);
    const bool gh = !isRoot && (win->Flags & GuiWindowFlag_ChildGrowHeight);

    // draws one edge. with a null id, it is a highlight only, shortened by inset at both ends
    const auto drawEdge = [&](const ResizeEdge edge, const LayoutId id, const Color &color, const f32 inset) {
        const bool vertical = edge == left || edge == right;
        const bool atEnd = edge == right || edge == top;
        ly->BeginPanel(LyPnPar{.Direction = vertical ? LayoutDirection_LeftToRight : LayoutDirection_BottomToTop,
                               .Sizing = sprop(1.f),
                               .Floating = fparams,
                               // removed because it doesnt seem to have an effect and tampers with popup resize
                               // announcements (see processWindows() function)

                               // .ChildOverflow = LayoutOverflow_Spill,
                               .SelfOverflow = LayoutOverflow_Spill,
                               .Padding = vertical ? f32v4{0.f, 0.f, inset, inset} : f32v4{inset, inset, 0.f, 0.f}});
        if (atEnd)
            ly->Panel(LyPnPar{.Sizing = grow()});
        if (id == NullLayoutId)
            ly->Panel(LyPnPar{.FillColor = color, .Sizing = vertical ? hsizing : vsizing});
        else
            ly->Panel(id, LyPnPar{.FillColor = color, .Sizing = vertical ? hsizing : vsizing});
        ly->EndPanel();
    };
    const auto drawBorder = [&](const ResizeEdge edge, const bool hovered, const char *name, const bool grabbable) {
        const LayoutId id = IdFromStack(name);
        ginfo.Ids[edge] = grabbable ? id : LayoutId{NullLayoutId};
        if (ring)
        {
            drawEdge(edge, id, Color_Transparent, 0.f);
            if (hovered)
                drawEdge(edge, NullLayoutId, m_Style[interaction], radius);
        }
        else
            drawEdge(edge, id, m_Style[hovered ? interaction : idle], 0.f);
    };

    for (u32 pass = 0; pass < 2; ++pass)
    {
        const bool wantHovered = pass == 1;
        if (l == wantHovered)
            drawBorder(left, l, "__onyx_id_Left", isRoot);
        if (r == wantHovered)
            drawBorder(right, r, "__onyx_id_Right", !gw);
        if (b == wantHovered)
            drawBorder(bottom, b, "__onyx_id_Bottom", !gh);
        if (t == wantHovered)
            drawBorder(top, t, "__onyx_id_Top", isRoot);
    }
}

// a layout shape rounds all of its corners. this fills the current panel (which must be transparent and have no
// padding) with color, rounded by radius except on the square sides: per axis, the side to keep square, or
// Alignment_Center for neither (BottomCenter squares the bottom, BottomRight the bottom and the right). the pieces do
// not overlap, so that translucent colors do not blend twice: the rounded fill shifted by the radius toward the square
// sides, clipped to the panel, and a square strip as thick as the radius covering what is left on each square side.
// they all draw under the contents. every edge where two pieces meet is a clip edge, never the edge of a drawn shape:
// clip rects are half open, so a pixel whose center falls exactly on such an edge is drawn by exactly one piece, while
// a shape edge and a clip edge at the same spot may both leave it out (a 1px seam at half pixel positions)
void Gui::fillRoundedExcept(Layout *ly, const Color &color, const f32 radius, const LyAlg2 &square)
{
    const LayoutFloatingParameters fparams = {.Enable = true, .DrawOnTop = false, .Clip = true};
    if (Math::ApproachesZero(radius))
    {
        ly->Panel(LyPnPar{.FillColor = color, .Sizing = sprop(1.f), .Floating = fparams});
        return;
    }
    f32v2 shift{0.f};
    for (u32 axis = 0; axis < 2; ++axis)
        if (square[axis] != Alignment_Center)
            shift[axis] = square[axis] == Alignment_Canonical ? radius : -radius;

    // the clip region: the panel moved away from the square sides by the radius, so that the part of the rounded fill
    // that lies within the radius of those sides falls outside of it
    ly->BeginPanel(LyPnPar{.Sizing = sprop(1.f), .SelfOffset = ofix(shift), .Floating = fparams});
    ly->Panel(LyPnPar{.FillColor = color, .Sizing = grow(), .SelfOffset = ofix(-shift), .Shape = rect(radius)});
    ly->EndPanel();

    for (u32 axis = 0; axis < 2; ++axis)
        if (square[axis] != Alignment_Center)
        {
            LySz2 sizing = sprop(1.f);
            sizing[axis] = sfix(radius);
            LyAlg2 side = Center;
            side[axis] = square[axis];

            // with both a left/right and a top/bottom square side, the left/right strip moves off the top/bottom one by
            // the radius (and the panel clips it) so that the two strips do not overlap at the shared corner
            f32v2 offset{0.f};
            if (axis == 0)
                offset[1] = shift[1];

            // the strip is a clip region. the fill inside reaches past its inner edge (twice as thick, aligned to the
            // side) and is moved back by the same offset, so that only clip edges are left where the strip meets other
            // pieces
            LySz2 fsizing = grow();
            fsizing[axis] = sfix(2.f * radius);

            LayoutFloatingParameters sparams = fparams;
            sparams.Attachment = side;
            sparams.Alignment = side;
            ly->BeginPanel(
                LyPnPar{.Alignment = side, .Sizing = sizing, .SelfOffset = ofix(offset), .Floating = sparams});
            ly->Panel(LyPnPar{.FillColor = color, .Sizing = fsizing, .SelfOffset = ofix(-offset)});
            ly->EndPanel();
        }
}

// TODO(Isma): Too much repetition between this and Button()
GuiInteractionQueryFlags Gui::iconButtonWithInteraction(const LayoutId id, const CodePoint code, const LySz ysizing,
                                                        const GuiColor idle, const InteractionFlags flags,
                                                        const f32 radius, const LyAlg2 &square)
{
    Layout *ly = m_Active->GetActiveLayout();
    if (!IsCompositeWidget())
        m_LastItem = {id};
    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(id), flags);

    GuiColor col = idle;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_ButtonPressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        col = GuiColor_ButtonHovered;

    const bool rounded = !Math::ApproachesZero(radius);
    ly->BeginPanel(id, LyPnPar{.FillColor = rounded ? Color_Transparent : m_Style[col],
                               .Alignment = Center,
                               .Sizing = {sfix(m_Style[GuiStyle_IconWidth]), ysizing}});
    if (rounded)
        fillRoundedExcept(ly, m_Style[col], radius, square);

    ly->Unicode(NullLayoutId, code, getUnicodeParams());
    ly->EndPanel();
    return iflags;
}

void Gui::popWindowStack()
{
    m_WindowStack.Pop();
    m_Active = m_WindowStack.IsEmpty() ? nullptr : m_WindowStack.GetBack();
}

static f32 clampNodeRatio(const f32 ratio, const f32 size, const f32 minSize)
{
    const f32 minRatio = Math::Min(0.5f, minSize / size);
    return Math::Clamp(ratio, minRatio, 1.f - minRatio);
}

u32 Gui::processWindows()
{
    TKIT_PROFILE_NSCOPE("Onyx::Gui::ProcessWindows");
    TKIT_ASSERT(!m_Active, "[ONYX][GUI] Window stack not properly closed! Active window pointer is not null");
    TKIT_ASSERT(m_CurrentPopupDepth == 0, "[ONYX][GUI] Pop up stack not properly closed! {} entries remaining",
                m_CurrentPopupDepth);
    TKIT_ASSERT(m_WindowStack.IsEmpty(), "[ONYX][GUI] Window stack not properly closed! {} windows remaining",
                m_WindowStack.GetSize());
    TKIT_ASSERT(m_TabBarStack.IsEmpty(), "[ONYX][GUI] A currently opened tab bar has been detected!");
    TKIT_ASSERT(m_CompositeWidgetCounter == 0,
                "[ONYX][GUI] A PushCompositeWidget() call was not matched with a PopCompositeWidget() call, as the "
                "composite widget counter is {}",
                m_CompositeWidgetCounter);

    u32 modalWindow = 0;
    for (u32 i = 0; i < m_ActiveWindows.GetSize(); ++i)
    {
        m_Active = m_ActiveWindows[i];
        if ((m_Active->Flags & GuiWindowFlag_PopupModal) && !(m_Active->Flags & GuiWindowFlag_PopupModalNoDimming))
            modalWindow = i + 1;

        if (m_Active->IsDockHost())
            iterateDockTree(m_Active->DockRoot, [&](DockNode *node) {
                if (node->IsLeaf() && !node->Windows.IsEmpty())
                    endTabBar(&node->TabData, node);
            });
    }
    m_Active = nullptr;

    m_ActiveIdLastFrame = m_ActiveId;
    if (!(m_StateFlags & StateFlag_ActiveIdMustPersist))
    {
        m_ActiveId = NullLayoutId;
        m_StateFlags &= ~StateFlag_ActiveAllowsInteraction;
    }
    if (m_EditedId != m_ActiveId && m_EditedId != m_ActiveIdLastFrame)
        m_EditedId = NullLayoutId;

    if (!(m_StateFlags & StateFlag_PressedIdMustPersist))
    {
        m_PressedId = NullLayoutId;
        m_StateFlags &= ~StateFlag_PressedAllowsInteraction;
    }

    if (!(m_StateFlags & StateFlag_DraggedIdMustPersist))
    {
        m_DraggedId = NullLayoutId;
        m_DragDropId = NullLayoutId;
    }

    TKIT_ASSERT(m_PopupCollapseDepth <= m_PopupStack.GetSize(),
                "[ONYX][GUI] Cannot have a popup depth ({}) greater than the popup stack ({})", m_PopupCollapseDepth,
                m_PopupStack.GetSize());

    bool pressingMouse = false;

    NativeWindow *nativeHovered = m_Grabbed ? m_Grabbed->GetNative() : nullptr;
    for (NativeWindow *nw : m_NativeWindows)
    {
        // nw->ScreenPos = f32v2{nw->Window->GetPosition()};
        nw->UpdateBorders();
        if (nw->Flags & NativeWindowFlag_RepresentsFloatElement)
        {
            // forward the events to the parent
            for (const Event &ev : nw->Window->GetNewEvents())
                if (ev.Type == Event_MousePressed || ev.Type == Event_MouseReleased || ev.Type == Event_CharInput ||
                    ev.Type == Event_Scrolled)
                    nw->Parent->Window->PushEvent(ev);

            nw->Window->FlushEvents();
            continue;
        }

        const f32v2 smpos = nw->Window->GetScreenMousePosition();
        nw->ScreenMouseDelta = smpos - nw->ScreenMousePos;
        nw->ScreenMousePos = smpos;

        const f32v2 mpos = nw->ToWorld(smpos);
        nw->WorldMouseDelta = mpos - nw->WorldMouse;
        nw->WorldMouse = mpos;

        nw->EventKeys.ClearAll();
        pressingMouse |= bool(nw->Flags & NativeWindowFlag_PressingLeftMouse);
        if (!m_Grabbed && (!nativeHovered || nativeHovered->Layer < nw->Layer) && nw->Window->IsHovered())
            nativeHovered = nw;
    }

    if (m_StateFlags & StateFlag_MustCollapsePopups)
    {
        const u32 collapse = Math::Max(m_PopupCollapseDepth, m_ModalCollapseDepth);
        if (pressingMouse && collapse < m_PopupStack.GetSize())
            m_StateFlags |= StateFlag_FocusBlockByPopupCollapse;
        m_PopupStack.Resize(collapse);
    }
    if (!(m_StateFlags & StateFlag_RequestCaptureMouse))
        m_StateFlags &= ~StateFlag_WantCaptureMouse;

    if (!(m_StateFlags & StateFlag_RequestCaptureKeyboard))
        m_StateFlags &= ~StateFlag_WantCaptureKeyboard;

    const bool notAllowed =
        (m_StateFlags & StateFlag_DragPayloadRejected) && !(m_StateFlags & StateFlag_DragPayloadAccepted);

    const bool widgetBlocked = m_ActiveId != NullLayoutId && !(m_StateFlags & StateFlag_ActiveAllowsInteraction);
    const bool widgetPressed = m_PressedId != NullLayoutId && !(m_StateFlags & StateFlag_PressedAllowsInteraction);
    const bool widgetHovered = m_HoveredId != NullLayoutId && !(m_StateFlags & StateFlag_HoveredAllowsInteraction);

    m_StateFlags &= StateFlagPersist;
    m_StateFlags |= widgetBlocked * StateFlag_WantCaptureMouse;
    // if nothing is grabbed, we check mouse cursors here
    if (!m_Grabbed && nativeHovered)
    {
        Graph::MouseCursor cursor = notAllowed ? Graph::MouseCursor_NotAllowed : Graph::MouseCursor_Default;
        iterateReverseActiveWindows([&](GuiWindow *win) {
            NativeWindow *nw = win->GetNative();
            GrabInfo &ginfo = win->Grab;
            ginfo.Flags = 0;
            ginfo.DockNode = nullptr;

            // if hovering a widget or window is not hovered (mouse is not on window) remove any hovering and skip
            const bool winHovered = win->Flags & (WindowInternalFlag_Hovered | WindowInternalFlag_Focused);
            if (winHovered && (win->Flags & WindowInternalFlag_InputHovered))
            {
                cursor = Graph::MouseCursor_IBeam;
                ginfo = {};
                return false;
            }

            const bool popupBlocked = win->PopupDepth != m_PopupStack.GetSize();
            const bool modalBlocked = win->PopupDepth < m_ModalCollapseDepth;
            // if (!winHovered || widgetHovered || widgetPressed || widgetBlocked || popupBlocked || modalBlocked)
            if (!winHovered || widgetPressed || widgetBlocked || popupBlocked || modalBlocked || win->IsDocked())
            {
                ginfo = {};
                return true;
            }

            ResizeFlags rflags = 0;

            const bool canResize = win->CanResize();
            const f32 bpadding = m_Style[GuiStyle_BorderHoverPadding];
            Layout *ly = win->GetActiveLayout();
            if (canResize)
            {
                const bool hasHoverPadding = win->PopupDepth == 0 || win->PopupDepth == m_ModalCollapseDepth;
                for (u32 i = 0; i < ginfo.Ids.GetSize(); ++i)
                {
                    const LayoutId id = ginfo.Ids[i];
                    if (ly->IsHovered(id, nw->WorldMouse, bpadding,
                                      /* so that popups dont "fakingly" announce a resize*/ hasHoverPadding))
                    {
                        ginfo.InteractionColor = GuiColor_WindowBorderHovered;
                        rflags |= 1U << i;
                    }
                }
            }

            bool mustUseHand = win->GetNative()->Window->IsKeyPressed(Graph::Key_LeftControl);
            if (rflags == 0 && win->DockRoot)
                mustUseHand &= !iterateDockTree(win->DockRoot, [&](DockNode *node) {
                    const f32v2 &size = node->ReadOnlySize;

                    const LayoutId id = node->BorderId;
                    if ((!(node->Flags & GuiDockNodeFlag_NoResize) || mustUseHand) &&
                        ly->IsHovered(id, nw->WorldMouse, bpadding))
                    {
                        ginfo.InteractionColor = GuiColor_WindowBorderHovered;
                        // represents the static dock node size. check GrabInfo definition
                        // for more details
                        ginfo.Size = size;
                        ginfo.DockNode = node;
                        const u32 iaxis = 1 - node->Axis;
                        ginfo.StartRatio = clampNodeRatio(node->Ratio, size[iaxis], win->MinSize[iaxis]);
                        rflags |=
                            node->Axis == LayoutAxis_Horizontal ? ResizeFlag_DockHorizontal : ResizeFlag_DockVertical;
                        return false;
                    }
                    return true;
                });
            else if (!canResize)
                return true;

            mustUseHand &= ginfo.DockNode && ginfo.DockNode->CanUndock();
            ginfo.DockNodePull = mustUseHand;

            ginfo.Flags = rflags;
            const auto cf = [&](const ResizeFlags f) { return f & rflags; };
            if (mustUseHand && cf(ResizeFlag_DockBorder))
                cursor = Graph::MouseCursor_Hand;
            else
            {
                if ((cf(ResizeFlag_Left) && cf(ResizeFlag_Bottom)) || (cf(ResizeFlag_Right) && cf(ResizeFlag_Top)))
                    cursor = Graph::MouseCursor_NESW;

                else if ((cf(ResizeFlag_Right) && cf(ResizeFlag_Bottom)) || (cf(ResizeFlag_Left) && cf(ResizeFlag_Top)))
                    cursor = Graph::MouseCursor_NWSE;

                else if (cf(ResizeFlag_Left | ResizeFlag_Right | ResizeFlag_DockVertical))
                    cursor = Graph::MouseCursor_EW;
                else if (cf(ResizeFlag_Bottom | ResizeFlag_Top | ResizeFlag_DockHorizontal))
                    cursor = Graph::MouseCursor_NS;
            }
            return true;
        });
        nativeHovered->Window->SetMouseCursor(cursor);
    }

    // check for mouse events
    f32v2 scroll{0.f};
    for (NativeWindow *nw : m_NativeWindows)
    {
        nw->TextInput.Clear();
        nw->Flags &= NativeWindowFlagPersist;
        for (const Event &ev : nw->Window->GetNewEvents())
        {
            if (ev.Type == Event_WindowResized || ev.Type == Event_FramebufferResized ||
                ev.Type == Event_ContentScaleChanged)
            {
                nw->Size = ev.WindowSize;
                nw->Flags |= NativeWindowFlag_WantUpdateSize;
            }
            else if (ev.Type == Event_WindowMoved)
                nw->ScreenPos = ev.WindowPos;
            else if (ev.Type == Event_WindowFocused)
            {
                nw->Layer = toTop();
                if (nw->Owner)
                    nw->Owner->SetLayer(toTop());
            }
            else if (ev.Type == Event_MousePressed)
            {
                if (ev.Mouse.Button == Graph::Mouse_Button1)
                {
                    nw->Flags |= NativeWindowFlag_LeftMousePressed | NativeWindowFlag_PressingLeftMouse;
                    if (nw->PressClock.Restart().AsMilliseconds() <= m_Style[GuiStyle_ClickMilliseconds])
                        ++nw->OverflowPresses;
                }
                if (ev.Mouse.Button == Graph::Mouse_Button2)
                    nw->Flags |= NativeWindowFlag_RightMousePressed;
                requestCollapsePopups();
            }
            else if (ev.Type == Event_MouseReleased)
            {
                if (ev.Mouse.Button == Graph::Mouse_Button1)
                {
                    nw->Flags |= NativeWindowFlag_LeftMouseReleased;
                    nw->Flags &= ~NativeWindowFlag_PressingLeftMouse;

                    if (nw->ReleaseClock.Restart().AsMilliseconds() <= m_Style[GuiStyle_ClickMilliseconds])
                        ++nw->OverflowReleases;
                    m_StateFlags &= ~StateFlag_FocusBlockByPopupCollapse;

                    // NOTE(Isma, 06/08/26): I dont really like this
                    for (GuiWindow *win : m_GuiWindows)
                    {
                        const auto it = m_WidgetStates.Find(win->MenuBarId);
                        if (it != m_WidgetStates.end())
                            it->Value = 0;
                    }
                }
                if (ev.Mouse.Button == Graph::Mouse_Button2)
                    nw->Flags |= NativeWindowFlag_RightMouseReleased;
            }
            else if (ev.Type == Event_Scrolled)
                scroll += m_Style[GuiStyle_ScrollSensitivity] * ev.ScrollOffset;
            else if (ev.Type == Event_CharInput)
            {
                char buf[4];
                const u32 count = EncodeUTF8(buf, ev.Character);
                nw->TextInput.Insert(nw->TextInput.end(), buf, buf + count);
            }
            else if (ev.Type == Event_KeyPressed || ev.Type == Event_KeyRepeat)
                nw->EventKeys.Set(ev.Key);
        }
        if (!(nw->Flags & NativeWindowFlag_PressingLeftMouse))
            nw->WorldMouseOnPress = nw->WorldMouse;

        if (nw->PressClock.GetElapsed().AsMilliseconds() > m_Style[GuiStyle_ClickMilliseconds])
            nw->OverflowPresses = 0;
        if (nw->ReleaseClock.GetElapsed().AsMilliseconds() > m_Style[GuiStyle_ClickMilliseconds])
            nw->OverflowReleases = 0;
    }

    // remove some state and check whether the window is collapsed
    const bool mustClearGrabInfo = !m_Grabbed && !nativeHovered;
    for (GuiWindow *win : m_ActiveWindows)
    {
        const bool locallyCollapsed = win->CanCollapse() && Math::Approximately(win->Size[1], win->MinSize[1], 1.f);
        win->HeaderIcon = locallyCollapsed ? getArrowRightCodePoint() : getArrowDownCodePoint();

        // we dont clear _Active flag yet as its needed for multi surface later
        // REMOVED erasure of WindowInternalFlag_Popup so that we can flag their natives as _Floating windows (see
        // promoteWindow)
        win->Flags &= ~(WindowInternalFlag_Hovered | WindowInternalFlag_Focused | WindowInternalFlag_IsDockTarget |
                        WindowInternalFlag_MenuBarOpened);
        if (!(Flags & GuiFlag_WindowPromotions))
            win->ClampToNative();
        if (mustClearGrabInfo)
            win->Grab = {};
    };

    bool canAssignHover = true;

    GuiWindow *secondHovered = nullptr;
    iterateReverseActiveWindows([&](GuiWindow *win, const bool overrideHovered = false) {
        const NativeWindow *nw = win->GetNative();
        const bool popupBlocked = win->PopupDepth != m_PopupStack.GetSize();
        const bool modalBlocked = win->PopupDepth < m_ModalCollapseDepth;
        const bool hasHoverPadding = win->PopupDepth == 0 || win->PopupDepth == m_ModalCollapseDepth;
        const bool dragWithHeader = win->Flags & GuiWindowFlag_MoveWithHeader;

        const bool pressed = nw->Flags & NativeWindowFlag_LeftMousePressed;

        // if we are not popup locked, we jus check if window is hovered, which will allow grab to be set later.
        // if we are popup locked, we can still allow hovering if no depth > 0 widget previously set hovering id.
        // this is because we want to allow dragging immediately when collapsing the whole popup stack, but we dont
        // want dragging when collapsing all. thats why when popups exist, only widgets that belong to the popup
        // tree (any depth except 0) are allowed to set hovered id

        Layout *ly = win->GetActiveLayout();
        const bool bodyHovered =
            !modalBlocked && (!popupBlocked || !widgetHovered) &&
            (overrideHovered ||
             ly->IsHovered(win->Id, nw->WorldMouse, m_Style[GuiStyle_BorderHoverPadding], hasHoverPadding));

        const bool headerHovered = bodyHovered && ly->IsHovered(win->HeaderId, nw->WorldMouse);
        const bool winHovered = bodyHovered && canAssignHover;
        const bool wantsMove = (dragWithHeader ? (headerHovered && canAssignHover) : winHovered);

        const bool inputHovered = win->Flags & WindowInternalFlag_InputHovered;
        win->Flags &= ~WindowInternalFlag_InputHovered;

        if (winHovered)
        {
            win->Flags |= WindowInternalFlag_Hovered;

            if (!(win->Flags & GuiWindowFlag_MousePassThrough))
                m_StateFlags |= StateFlag_WantCaptureMouse;
            // we want to keep assigning hover flags until we reach a root. windows are carefully sorted so that, when
            // reverse-iterating, the children of a root window will come first. so we will keep assigning _Hovered
            // until we hit the parent

            canAssignHover = !win->OwnsActiveLayout();
        }
        else if (bodyHovered && !secondHovered && !win->IsDocked())
            secondHovered = win;

        GrabInfo &ginfo = win->Grab;
        const bool wantsResize = ginfo.Flags & ResizeFlag_WindowBorder;
        const bool wantsDockResize = ginfo.Flags & ResizeFlag_DockBorder;
        if (!win->IsDocked() && pressed && (wantsResize || wantsMove))
        {
            const bool allowGrab =
                (wantsMove && win->CanMove()) || (wantsResize && win->CanResize()) ||
                (wantsDockResize && (!(ginfo.DockNode->Flags & GuiDockNodeFlag_NoResize) || ginfo.DockNodePull));

            if (!(win->Flags & GuiWindowFlag_NoBringToFocus))
                win->SetLayer(toTop());

            if (!widgetHovered && !widgetPressed && !inputHovered && allowGrab)
            {
                ginfo.ScreenPos = win->GetActivePosition();

                // do not overwrite node size if it is a dock border resize
                if (!wantsDockResize)
                    ginfo.Size = win->Size;

                if (headerHovered && !wantsResize)
                    win->Flags |= WindowInternalFlag_HeaderGrabbed;

                m_Grabbed = win;
                return false;
            }
            return canAssignHover;
        }
        return true;
    });

    GuiWindow *dockTarget = secondHovered;
    if (dockTarget)
        for (;;)
        {
            if (canDockingHappen(dockTarget))
            {
                dockTarget->Flags |= WindowInternalFlag_IsDockTarget;
                break;
            }
            if (dockTarget->IsRoot())
                break;
            dockTarget = dockTarget->Parent;
        }

    iterateReverseActiveWindows([&](GuiWindow *win) {
        win->Flags |= WindowInternalFlag_Focused;
        // same logic here: keep going until we hit the parent
        return !win->OwnsActiveLayout();
    });

    const NativeWindow *gnw = m_Grabbed ? m_Grabbed->GetNativeForGrab() : nullptr;
    if (gnw && !(gnw->Flags & NativeWindowFlag_PressingLeftMouse))
    {
        NativeWindow *nw = m_Grabbed->GetNative();
        if (nw->Flags & NativeWindowFlag_CheckParentForGrab)
            nw->Flags |= NativeWindowFlag_LeftMouseReleased;

        nw->Flags &= ~NativeWindowFlag_CheckParentForGrab;
        m_Grabbed->Flags &= ~WindowInternalFlag_HeaderGrabbed;
        const bool move = m_Grabbed->Grab.Flags == 0;
        if (move)
            m_DockSource = m_Grabbed;

        m_Grabbed->Grab.Flags = 0;
        m_Grabbed->Grab.DockNode = nullptr;

        m_Grabbed = nullptr;
    }
    else if (m_Grabbed)
    {
        m_StateFlags |= StateFlag_WantCaptureMouse;
        m_Grabbed->Grab.InteractionColor = GuiColor_WindowBorderPressed;
        GrabInfo &ginfo = m_Grabbed->Grab;

        NativeWindow *nw = m_Grabbed->GetNative();

        const f32v2 &ms = m_Grabbed->MinSize;
        const f32v2 &md = gnw->ScreenMouseDelta;

        const bool move = ginfo.Flags == 0;                        // && m_Grabbed->CanMove();
        const bool resize = ginfo.Flags & ResizeFlag_WindowBorder; // && m_Grabbed->CanResize();
        const bool dockResize = ginfo.Flags & ResizeFlag_DockBorder;

        TKIT_ASSERT(bool(ginfo.Flags & ResizeFlag_DockBorder) == bool(ginfo.DockNode),
                    "[ONYX][GUI] If a dock border is being modified, the dock node pointer associated cannot be "
                    "null, and viceversa. Dock node not null: {}, border flags: {}",
                    bool(ginfo.DockNode), bool(ginfo.Flags & ResizeFlag_DockBorder));

        f32v2 &gpos = m_Grabbed->GetActivePosition();

        f32v2 &p = ginfo.ScreenPos;
        if (move)
        {
            m_DockSource = m_Grabbed;
            p += md;
            gpos = p;

            // undocking the opened tab brings up the window that was hidden behind it, which raises itself above the
            // window being dragged. doing this, we bring the dragged to front constantly
            if (m_Grabbed->GetLayer() + 1 != m_LayerCount)
                m_Grabbed->SetLayer(toTop());
        }
        else if (resize)
        {
            f32v2 &s = ginfo.Size;
            const auto handleResizeAxis = [&](const u32 idx, const ResizeFlags canonical, const ResizeFlags mirrored) {
                const f32 step = md[idx];
                if (ginfo.Flags & canonical)
                {
                    s[idx] -= step;
                    p[idx] += step;
                }
                else if (ginfo.Flags & mirrored)
                    s[idx] += step;

                if (s[idx] >= ms[idx])
                {
                    gpos[idx] = p[idx];
                    m_Grabbed->Size[idx] = s[idx];
                }
            };
            handleResizeAxis(0, ResizeFlag_Left, ResizeFlag_Right);
            handleResizeAxis(1, ResizeFlag_Top, ResizeFlag_Bottom);
        }
        else if (ginfo.DockNode->CanUndock() && nw->Window->IsKeyPressed(Graph::Key_LeftControl))
            nw->Window->SetMouseCursor(Graph::MouseCursor_Default);
        else if (dockResize)
        {
            DockNode *node = ginfo.DockNode;
            ASSERT_WITH_WINDOW(m_Grabbed, !node->IsLeaf(), "[ONYX][GUI] Node to resize must not be a leaf");

            const u32 iaxis = 1 - node->Axis;
            const f32 sign = iaxis == 0 ? 1.f : -1.f;
            const f32 drag = sign * (nw->WorldMouse[iaxis] - nw->WorldMouseOnPress[iaxis]);
            const f32 size = ginfo.Size[iaxis];

            ginfo.Ratio = ginfo.StartRatio + drag / size;

            const f32 nratio = clampNodeRatio(ginfo.Ratio, size, m_Grabbed->MinSize[iaxis]);

            DockNode *c0 = node->Children[0];
            DockNode *c1 = node->Children[1];

            iterateDockTree(c0, [&](DockNode *child) {
                if (!child->IsLeaf() && child->Axis == node->Axis)
                {
                    const f32 oldSize = node->ReadOnlySize[iaxis] * node->Ratio;
                    const f32 nsize = node->ReadOnlySize[iaxis] * nratio;
                    child->Ratio *= oldSize / nsize;
                    return false;
                }
                return true;
            });
            iterateDockTree(c1, [&](DockNode *child) {
                if (!child->IsLeaf() && child->Axis == node->Axis)
                {
                    const f32 oldSize = node->ReadOnlySize[iaxis] * (1.f - node->Ratio);
                    const f32 nsize = node->ReadOnlySize[iaxis] * (1.f - nratio);
                    child->Ratio = 1.f - (1.f - child->Ratio) * oldSize / nsize;
                    return false;
                }
                return true;
            });

            node->Ratio = nratio;
        }

        if (resize || move)
        {
            if (!(m_Grabbed->Flags & WindowInternalFlag_OwnsNative))
                m_Grabbed->ClampToNative();
            else
            {
                nw->Window->MoveAndResize(i32v2{gpos}, u32v2{m_Grabbed->Size});
                // nw->Window->SetPosition(i32v2{gpos});
                // nw->Window->SetSize(u32v2{m_Grabbed->Size});
                nw->UpdateBorders();
            }
        }
    }
    else
        m_DockSource = nullptr;

    if (!nativeHovered || !m_HoveredLayoutCandidate ||
        !m_HoveredLayoutCandidate->IsHovered(m_HoveredWidgetCandidate, nativeHovered->WorldMouse))
        m_HoveredWidgetCandidate = NullLayoutId;

    if (m_HoveredWidgetCandidate == NullLayoutId)
        m_WidgetHoverClock.Restart();

    m_HoveredId = NullLayoutId;
    m_HoveredLayoutCandidate = nullptr;

    ScrollBarInfo *vinfo = nullptr;
    ScrollBarInfo *hinfo = nullptr;

    const u32 size = m_ScrollStack.GetSize();
    for (u32 i = size - 1; i < size; --i)
    {
        const LayoutId id = m_ScrollStack[i];
        ScrollInfo &sinfo = m_Scrollables[id];
        if (!vinfo && !(sinfo.Flags & GuiWindowFlag_NoVerticalScroll))
            vinfo = &sinfo.Vertical;
        if (!hinfo && (sinfo.Flags & GuiWindowFlag_HorizontalScroll))
            hinfo = &sinfo.Horizontal;
    }

    if (vinfo || hinfo)
        m_StateFlags |= StateFlag_WantCaptureScroll;

    if (vinfo)
        vinfo->WheelOffset += scroll[1];
    if (hinfo)
        hinfo->WheelOffset += scroll[0];

    m_ScrollStack.Clear();
    m_DragDropFlags = 0;

    return modalWindow;
}

Layout *Gui::createLayout()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    return m_Layouts.Append(tier->Create<Layout>(m_LayoutSpecs));
}
void Gui::destroyLayout(const Layout *ly)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(ly);
}
void Gui::removeLayout(const Layout *ly)
{
    for (u32 i = 0; i < m_Layouts.GetSize(); ++i)
        if (m_Layouts[i] == ly)
        {
            destroyLayout(ly);
            m_Layouts.RemoveUnordered(m_Layouts.begin() + i);
            return;
        }
    TKIT_FATAL("[ONYX][GUI] Layout to remove was not found!");
}

GuiWindow *Gui::createGuiWindow()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    GuiWindow *win = tier->Create<GuiWindow>();

    win->MinSize = getWindowMinSize();
    return m_GuiWindows.Append(win);
}

void Gui::destroyGuiWindow(const GuiWindow *win, const bool scrub)
{
    if (scrub)
    {
        if (win->Flags & WindowInternalFlag_OwnsNative)
            removeNativeWindow(win->Native);
        if (win->Layout)
            removeLayout(win->Layout);
    }
    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(win);
}
void Gui::removeGuiWindow(const GuiWindow *win)
{
    if (m_Grabbed == win)
        m_Grabbed = nullptr;
    if (m_DockSource == win)
        m_DockSource = nullptr;
    if (m_Tooltip == win)
        m_Tooltip = nullptr;
    if (m_HoveredLayoutCandidate == win->Layout)
    {
        m_HoveredLayoutCandidate = nullptr;
        m_HoveredWidgetCandidate = NullLayoutId;
    }
    for (u32 i = 0; i < m_ActiveWindows.GetSize(); ++i)
        if (m_ActiveWindows[i] == win)
        {
            m_ActiveWindows.RemoveOrdered(m_ActiveWindows.begin() + i);
            break;
        }
    for (u32 i = 0; i < m_GuiWindows.GetSize(); ++i)
        if (m_GuiWindows[i] == win)
        {
            destroyGuiWindow(win);
            m_GuiWindows.RemoveUnordered(m_GuiWindows.begin() + i);
            return;
        }
    TKIT_FATAL("[ONYX][GUI] Gui window to remove was not found!");
}

NativeWindow *Gui::createNativeWindow(Window *win)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    NativeWindow *nw = tier->Create<NativeWindow>();

    m_NativeWindows.Append(nw);
    nw->Window = win;
    nw->View = win->CreateRenderView<D2>(&m_Camera, m_ViewSpecs);
    nw->View->ClearColor.rgba[3] = 0.f;

    nw->Context = CreateRenderContext<D2>(m_ContextSpecs);
    nw->Context->AddTarget(nw->View);
    nw->UpdateBorders();

    return nw;
}
NativeWindow *Gui::createNativeWindow(const f32v2 &pos, const f32v2 &size, const WindowFlags flags)
{
    WindowSpecs specs{};
    specs.Position = i32v2{pos};
    specs.ScreenSize = u32v2{size};

    const NativeWindow *mainNative = GetMainNativeWindow();
    specs.PresentMode = mainNative ? mainNative->Window->GetPresentMode() : Graph::PresentMode_Immediate;
    specs.Flags =
        flags | WindowFlag_FocusOnShow | WindowFlag_NoResize | WindowFlag_NotFocused | WindowFlag_NoDecoration;

    Window *win = OpenWindow(
        {.Window = specs, .Flags = OpenWindowFlag_DoNotDestroyOnQuit | OpenWindowFlag_DoNotDestroyOnShouldClose});
    NativeWindow *nw = createNativeWindow(win);
    nw->ScreenPos = pos;
    return nw;
}

void Gui::cleanupWindowState()
{
    for (GuiWindow *win : m_GuiWindows)
    {
        if (win->Flags & WindowInternalFlag_Active)
            win->Flags |= WindowInternalFlag_ActiveLastFrame;
        else
            win->Flags &= ~WindowInternalFlag_ActiveLastFrame;

        win->Flags &=
            ~(WindowInternalFlag_WantUpdateSize | WindowInternalFlag_Active | WindowInternalFlag_MultipleAppends |
              WindowInternalFlag_HasActiveChildren | WindowInternalFlag_DockSpaceSubmitted);
        win->SubmissionOrder = TKIT_U32_MAX;
    }
    m_SubmissionOrder = 0;
}

void Gui::destroyNativeWindow(const NativeWindow *win)
{
    DestroyRenderContext(win->Context);
    CloseWindow(win->Window);

    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(win);
}
void Gui::removeNativeWindow(const NativeWindow *nw)
{
    for (GuiWindow *win : m_GuiWindows)
        if (win->Native == nw)
            win->Native = nw->Parent;

    for (u32 i = 0; i < m_NativeWindows.GetSize(); ++i)
        if (m_NativeWindows[i] == nw)
        {
            TKIT_ASSERT((Flags & GuiFlag_FloatingMode) || i != 0,
                        "[ONYX][GUI] Main native window can never be removed when not in floating mode!");
            destroyNativeWindow(nw);
            m_NativeWindows.RemoveUnordered(m_NativeWindows.begin() + i);
            return;
        }
    TKIT_FATAL("[ONYX][GUI] Native window to remove was not found!");
}

NativeWindow *Gui::promoteWindow(GuiWindow *win, const f32v2 &pos, const f32v2 &size)
{
    ASSERT_WITH_WINDOW(win, !(win->Flags & WindowInternalFlag_OwnsNative),
                       "[ONYX][GUI] Cannot promote a window that owns a native");
    ASSERT_WITH_WINDOW(win, win->OwnsActiveLayout(), "[ONYX][GUI] Only layout owning windows can be promoted");

    NativeWindow *parent = win->Native;
    WindowFlags wflags = 0;
    if (win->Flags & WindowInternalFlag_Popup)
        wflags |= WindowFlag_Floating;
    win->Native = createNativeWindow(pos, size, wflags);
    win->Native->Parent = parent;
    win->Native->Owner = win;
    // win->Layer = toTop();
    win->Native->Layer = win->Layer;
    win->Flags |= WindowInternalFlag_OwnsNative;
    win->ScreenPos = f32v2{0.f};

    if (parent)
        parent->ScreenPos = parent->Window->GetPosition();
    if (win == m_Grabbed)
    {
        win->Native->Flags |= NativeWindowFlag_CheckParentForGrab;
        win->Grab.ScreenPos = win->GetActivePosition();
    }
    return win->Native;
}

void Gui::demoteWindow(GuiWindow *win)
{
    ASSERT_WITH_WINDOW(win, win->Flags & WindowInternalFlag_OwnsNative,
                       "[ONYX][GUI] Cannot demote a window that does not own a native");
    NativeWindow *nw = win->Native;
    NativeWindow *parent = nw->Parent;
    if (parent)
        win->ScreenPos = nw->ScreenPos - parent->ScreenPos;
    else
        win->ScreenPos = nw->ScreenPos;

    removeNativeWindow(nw);
    win->Native = parent;
    win->Flags &= ~WindowInternalFlag_OwnsNative;
}

void Gui::demoteAllWindows()
{
    for (GuiWindow *win : m_GuiWindows)
    {
        NativeWindow *nw = win->Native;
        nw->Flags &= ~NativeWindowFlag_WantUpdateSize;
        // if tooltip native parent is not null, it means the tooltip is owning the native window
        if (win->Flags & WindowInternalFlag_OwnsNative)
            demoteWindow(win);
    }
    removeAllFloatWindows();
}
void Gui::removeAllFloatWindows()
{
    for (u32 i = m_NativeWindows.GetSize() - 1; i < m_NativeWindows.GetSize(); --i)
        if (m_NativeWindows[i]->Flags & NativeWindowFlag_RepresentsFloatElement)
            removeNativeWindow(m_NativeWindows[i]);
    m_FloatWindows.Clear();
}

static bool isOutsideNative(const NativeWindow *nw, const f32v2 &pos, const f32v2 &size)
{
    const f32v2 wsize = nw->GetSize();
    const f32 l = nw->ScreenPos[0];
    const f32 t = nw->ScreenPos[1];

    const f32 r = l + wsize[0];
    const f32 b = t + wsize[1];

    const f32 wl = pos[0];
    const f32 wr = pos[0] + size[0];
    const f32 wt = pos[1];
    const f32 wb = pos[1] + size[1];
    return wl < l || wb > b || wr > r || wt < t;
}

void Gui::manageWindowPromotions()
{
    if (!(m_StateFlags & StateFlag_ActivePromotedFloatElement))
        removeAllFloatWindows();
    else
        for (auto it = m_FloatWindows.begin(); it != m_FloatWindows.end();)
        {
            NativeWindow *nw = it->Value;
#ifdef TKIT_ENABLE_ENSURE
            if (nw->Flags & NativeWindowFlag_RepresentsFloatElement)
            {
                TKIT_ENSURE(nw->Parent, "[ONYX][GUI] Float native has null parent");
                bool found = false;
                for (const NativeWindow *n : m_NativeWindows)
                    if (n == nw->Parent)
                    {
                        found = true;
                        break;
                    }
                TKIT_ENSURE(found, "[ONYX][GUI] float native's parent is not in m_NativeWindows");
            }
#endif
            if (!(nw->Flags & NativeWindowFlag_ActivePromotedFloatElement))
            {
                removeNativeWindow(nw);
                it = m_FloatWindows.Remove(it);
            }
            else
            {
                nw->Flags &= ~NativeWindowFlag_ActivePromotedFloatElement;
                ++it;
            }
        }
    m_StateFlags &= ~StateFlag_ActivePromotedFloatElement;

    for (GuiWindow *win : m_GuiWindows)
    {
        const bool active = win->Flags & WindowInternalFlag_Active;
        const bool canPromote = !(win->Flags & GuiWindowFlag_NoPromotion);

        NativeWindow *nw = win->Native;
        const bool independentlyActive = active && (!win->DockRoot || win->DockRoot->Host == win);
        // instead of hard asserting...
        // TKIT_ASSERT(!independentlyActive || nw,
        //             "[ONYX][GUI] If a window is active, it cannot have a null native window");

        if (!nw)
        {
            // ... we try to fix the issue by trying to assign a native
            if (independentlyActive)
                assignNativeWindowSomehow(win);
            continue;
        }

        const bool ownsNative = win->Flags & WindowInternalFlag_OwnsNative;
        if (ownsNative)
        {
            const bool nativeWants = nw->Flags & NativeWindowFlag_WantUpdateSize;
            const bool childWants = win->Flags & WindowInternalFlag_WantUpdateSize;
            if (nativeWants)
                win->Size = nw->Size;
            else if (childWants)
            {
                nw->Window->SetSize(u32v2{win->Size});
                nw->Size = win->Size;
            }
        }
        nw->Flags &= ~NativeWindowFlag_WantUpdateSize;

        // if a window owns a native and that native doesnt have a parent (meaning not even dockspace is parented ->
        // dockspace does not exist -> we are in floating mode, so we can only demote by explicit closure)
        if (ownsNative && !nw->Parent)
        {
            if (!independentlyActive)
                demoteWindow(win);
            continue;
        }
        const f32v2 &wsize = win->Size;
        const f32v2 wpos = ownsNative ? nw->ScreenPos : (nw->ScreenPos + win->ScreenPos);

        const bool outsideNative = isOutsideNative(ownsNative ? nw->Parent : nw, wpos, wsize);
        if (ownsNative && (!canPromote || (!independentlyActive || (m_Grabbed != win && !outsideNative))))
            demoteWindow(win);
        else if (!ownsNative && canPromote && outsideNative && independentlyActive)
            promoteWindow(win, wpos, wsize);
    }
}

/////////////////////////////////////////////
/// END WINDOWS/MENUS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// DOCKING
/////////////////////////////////////////////

const GuiDockNode *DockSplit(const LayoutAxis axis, const f32 ratio, const GuiDockNode *child0,
                             const GuiDockNode *child1, const GuiDockNodeFlags flags)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    GuiDockNode *node = tier->Create<GuiDockNode>();

    node->Children[0] = child0;
    node->Children[1] = child1;

    node->Axis = axis;
    node->Ratio = ratio;
    node->Flags = flags;

    return node;
}

const GuiDockNode *DockTabBar(const TKit::Span<const LayoutId> windows, const GuiDockNodeFlags flags)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    GuiDockNode *node = tier->Create<GuiDockNode>();

    for (const LayoutId &id : windows)
        node->Windows.Append(id);

    node->Flags = flags;
    return node;
}

void Gui::UndockWindow(const LayoutId id)
{
    if (!(Flags & GuiFlag_Docking))
        return;

    GuiWindow *win = findWindow(id);
    if (win && win->IsDocked())
        win->Flags |= WindowInternalFlag_MustUndock;
}

void Gui::ApplyDockTree(const LayoutId hostId, const GuiDockNode *uroot)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    GuiWindow *host = findWindow(hostId);
    TKIT_ASSERT(!host || !host->IsDocked(), "[ONYX][GUI] Cannot submit a window id as host that is already docked");

    DockNode *root;
    if (!host)
    {
        host = createDockHost(hostId);
        root = host->DockRoot;
    }
    else if (!host->DockRoot)
    {
        root = createDockNode();
        root->Windows.Append(host);

        host = createDockHostFromWindow(host, root);

        root->Host = host;
        host->Id = hostId;
    }
    else
        root = host->DockRoot;

    struct DockInfo
    {
        const GuiDockNode *UserNode;
        DockNode *Node;
    };

    TKit::StackArray<DockInfo> nodes{};
    nodes.Reserve(m_DockNodes.GetCapacity());
    nodes.Append(uroot, root);
    while (!nodes.IsEmpty())
    {
        const DockInfo info = nodes.GetBack();
        nodes.Pop();

        const GuiDockNode *unode = info.UserNode;
        DockNode *node = info.Node;

        node->Flags = unode->Flags;

        if (unode->IsLeaf())
            for (const LayoutId &id : unode->Windows)
            {
                GuiWindow *win = getOrCreateGuiWindow(id);
                ASSERT_WITH_WINDOW(win, !win->IsDocked() && !win->IsDockHost(),
                                   "[ONYX][GUI] Cannot submit a window to be docked that is already docked "
                                   "elsewhere or is a dock host");

                node->Windows.Append(win);
                win->DockParent = node;
                win->DockRoot = root;
            }
        else
        {
            node->Axis = unode->Axis;
            node->Ratio = unode->Ratio;

            DockNode *c0 = createDockNode();
            DockNode *c1 = createDockNode();

            c0->Parent = node;
            c1->Parent = node;

            c0->Host = host;
            c1->Host = host;

            node->Children[0] = c0;
            node->Children[1] = c1;

            nodes.Append(unode->Children[1], c1);
            nodes.Append(unode->Children[0], c0);
        }
        tier->Destroy(unode);
    }
}

LayoutId Gui::DockSpace(const LayoutId id, const GuiDockNodeFlags flags, const GuiWindowFlags wflags)
{
    GuiWindow *host = getOrCreateGuiWindow(id, m_Active);
    host->Flags &= WindowInternalFlagPersist;

    if (!host->DockRoot)
    {
        DockNode *root = createDockNode();
        root->Host = host;
        host->DockRoot = root;
        if (flags & GuiDockNodeFlag_StartWithTabBarHidden)
            root->TabData.Flags |= TabBarFlag_HideTabBar;
    }
    host->DockRoot->Flags = flags;

    m_WindowStack.Append(host);
    m_Active = host;

    beginDockHost(host, wflags | WindowInternalFlag_DockSpace | WindowInternalFlag_DockSpaceSubmissionOrderMatters |
                            WindowInternalFlag_DockSpaceSubmitted);
    ASSERT_WITH_WINDOW(host, !(host->Flags & WindowInternalFlag_MultipleAppends),
                       "[ONYX][GUI] Cannot submit the same dock host multiple times");

    host->GetActiveLayout()->EndPanel();

    popWindowStack();
    return id;
}

LayoutId Gui::FullScreenDockSpace(const LayoutId id, const GuiDockNodeFlags flags, const GuiWindowFlags wflags)
{
    TKIT_ASSERT(!(Flags & GuiFlag_FloatingMode), "[ONYX][GUI] Cannot have a full screen dockspace in floating mode");

    SetNextWindowPosition({0.f, m_MainDockSpaceOffset});
    const LayoutId did = DockSpace(id, flags,
                                   wflags | GuiWindowFlag_NoMove | GuiWindowFlag_NoPromotion |
                                       GuiWindowFlag_NoBringToFocus | GuiWindowFlag_NoBorders);

    m_MainDockSpace = findWindow(id);
    m_MainDockSpace->Size = m_MainDockSpace->Native->Size;
    m_MainDockSpace->Size[1] -= m_MainDockSpaceOffset;
    m_MainDockSpaceOffset = 0.f;

    TKIT_ASSERT(m_MainDockSpace);
    ASSERT_WITH_WINDOW(m_MainDockSpace, m_MainDockSpace->IsRoot(),
                       "[ONYX][GUI] The full screen dockspace can only be called outside a Begin/End window region");

    return did;
}

bool DockNode::IsEmpty() const
{
    if (IsLeaf())
    {
        for (GuiWindow *win : Windows)
            if (win->Flags & (WindowInternalFlag_Active | WindowInternalFlag_ActiveLastFrame))
                return false;

        // we do this because we dont actually want to collapse the whole node if there are no windows. this is because
        // the only instance where this happens is when using the main fullscreen dockspace. normal dock node leafs will
        // never have an empty window array
        return !Windows.IsEmpty();
    }
    return Children[0]->IsEmpty() && Children[1]->IsEmpty();
}

bool DockNode::CanUndock() const
{
    if (IsRoot() && !(Host->Flags & WindowInternalFlag_DockSpace))
        return false;
    if (IsLeaf())
    {
        for (GuiWindow *win : Windows)
            if (win->Flags & GuiWindowFlag_NoUndocking)
                return false;
        // we cannot undock nodes that are empty
        return !Windows.IsEmpty();
    }
    return Children[0]->CanUndock() && Children[1]->CanUndock();
}

DockNode *Gui::createDockNode()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    DockNode *node = tier->Create<DockNode>();
    return m_DockNodes.Append(node);
}

void Gui::destroyDockNode(const DockNode *node)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(node);
}

void Gui::removeDockNode(const DockNode *node)
{
    for (GuiWindow *win : m_GuiWindows)
        if (win->Grab.DockNode == node)
        {
            win->Grab.DockNode = nullptr;
            win->Grab.Flags &= ~ResizeFlag_DockBorder;
        }

    for (u32 i = 0; i < m_DockNodes.GetSize(); ++i)
        if (m_DockNodes[i] == node)
        {
            destroyDockNode(node);
            m_DockNodes.RemoveUnordered(m_DockNodes.begin() + i);
            return;
        }
    TKIT_FATAL("[ONYX][GUI] Dock node to remove was not found!");
}

GuiWindow *Gui::getOrCreateDockHost(const LayoutId id, GuiWindow *parent)
{
    GuiWindow *win = findWindow(id);
    if (win)
        return win;
    return createDockHost(id, parent);
}

GuiWindow *Gui::createDockHost(const LayoutId id, GuiWindow *parent)
{
    GuiWindow *host = createGuiWindow(id, parent);
    DockNode *root = createDockNode();
    root->Host = host;
    host->DockRoot = root;
    return host;
}

GuiWindow *Gui::createDockHost(const GuiWindow *win, DockNode *rootNode, const bool fromWindow)
{
    ASSERT_WITH_WINDOW(win, rootNode->IsRoot(),
                       "[ONYX][GUI] When creating a dock host, the passed node must be the root");
    ASSERT_WITH_WINDOW(win, !win->IsDocked(),
                       "[ONYX][GUI] When creating a dock host, the base window must not be docked");

    GuiWindow *host = createGuiWindow();
    host->Size = fromWindow ? win->Size : Math::Max(rootNode->ReadOnlySize, win->MinSize);

    if (!fromWindow || win->IsRoot())
    {
        host->Layout = createLayout();
        host->Layer = toTop();
    }
    else
    {
        host->Parent = win->Parent;
        host->Flags |= (win->Flags & GuiWindowFlag_ChildGrow) | WindowInternalFlag_DockSpaceSubmissionOrderMatters;
    }

    NativeWindow *nw = win->GetNative();
    if (win->GetRoot()->Flags & WindowInternalFlag_OwnsNative)
    {
        NativeWindow *mainNative = getMainNativeWindow();
        const f32v2 screenPos = fromWindow ? nw->ScreenPos : nw->ToScreen(rootNode->ReadOnlyPosition);

        if (!mainNative)
            promoteWindow(host, screenPos, host->Size);
        else
        {
            host->Native = mainNative;
            host->ScreenPos = screenPos - mainNative->ScreenPos;
        }
    }
    else
    {
        host->Native = nw;
        host->ScreenPos = fromWindow ? win->ScreenPos : win->ToLocalScreen(rootNode->ReadOnlyPosition);
    }
    host->DockRoot = rootNode;

    return host;
}

// this is the only function allowed to write ReadOnlyPosition and ReadOnlySize
template <typename F> auto Gui::iterateDockTreeWithLayoutUpdate(const GuiWindow *win, F func)
{
    TKIT_EACH_LIKE_DECLARE(F, DockNode *);

    const bool ownsNative = win->Flags & WindowInternalFlag_OwnsNative;
    const f32v2 wpos = ownsNative ? win->Native->GetWorldTopLeft() : win->ToWorld(win->ScreenPos);
    const f32v2 &wsize = win->Size;

    TKit::StackArray<DockNode *> nodes{};
    nodes.Reserve(m_DockNodes.GetSize());

    DockNode *root = win->DockRoot;

    root->ReadOnlyPosition = wpos;
    root->ReadOnlySize = wsize;

    nodes.Append(root);
    ASSERT_WITH_WINDOW(win, root->IsRoot(), "[ONYX][GUI] A dock root must have no parent");
    while (!nodes.IsEmpty())
    {
        DockNode *node = nodes.GetBack();
        nodes.Pop();

        const f32v2 &pos = node->ReadOnlyPosition;
        const f32v2 &size = node->ReadOnlySize;

        if (!node->IsLeaf())
        {
            ASSERT_WITH_WINDOW(win, node->Windows.IsEmpty(), "[ONYX][GUI] A parent node may not have any windows");
            DockNode *c0 = node->Children[0];
            DockNode *c1 = node->Children[1];

            const f32v2 &pos0 = pos;
            f32v2 pos1 = pos;

            f32v2 size0 = size;
            f32v2 size1 = size;

            const u32 iaxis = 1 - node->Axis;
            f32 r = node->Ratio;
            if (c0->IsEmpty())
                r = 0.f;
            else if (c1->IsEmpty())
                r = 1.f;
            else
                r = clampNodeRatio(r, size[iaxis], node->Host->MinSize[iaxis]);

            node->EffectiveRatio = r;
            size0[iaxis] *= r;
            size1[iaxis] *= 1.f - r;
            pos1[iaxis] += iaxis == 0 ? size0[0] : -size0[1];

            ASSERT_WITH_WINDOW(win, c0->Parent == node && c1->Parent == node,
                               "[ONYX][OVELAY] Parent mismatch! Children nodes must have a correct parent pointer");

            c0->ReadOnlyPosition = pos0;
            c0->ReadOnlySize = size0;

            c1->ReadOnlyPosition = pos1;
            c1->ReadOnlySize = size1;

            nodes.Append(c1);
            nodes.Append(c0);
        }

        TKIT_EACH_LIKE_DECIDE(func(node));
    }
    TKIT_EACH_LIKE_END(true);
}

bool Gui::canDockingHappen(const GuiWindow *target) const
{
    const GuiWindow *source = m_DockSource;
    const bool dockingEnabled = Flags & GuiFlag_Docking;

    // the target is the second hovered window, which is usually under the source. but if something else covers the
    // source (it can happen right after undocking, before the source is brought to top. for example when grabbing an
    // opened tab outside in a 2-tab bar, the other becomes a full window, and is brought to the top in the next frame,
    // on top of the one that just undocked), the second one is the source itself or something that lives inside of it,
    // and a window cannot be docked into itself
    for (const GuiWindow *win = target; source && win; win = win->IsDocked() ? win->DockRoot->Host : win->Parent)
        if (win == source)
            return false;

    const bool dockAttempt = dockingEnabled && source && (source->Flags & WindowInternalFlag_HeaderGrabbed);

    const bool dockAllowed = dockAttempt && !((source->Flags | target->Flags) & GuiWindowFlag_NoDocking);

    const bool submissionOk = dockAllowed && (!(target->Flags & WindowInternalFlag_DockSpaceSubmissionOrderMatters) ||
                                              target->SubmissionOrder < source->SubmissionOrder);
    return submissionOk;
}

// borderless hosts stay square, which includes the full screen dockspace. so do transparent ones, as the rounded border
// is a ring that needs a background to be drawn against
f32 Gui::getDockHostRadius(const GuiWindow *host) const
{
    if (host->Flags &
        (GuiWindowFlags(WindowInternalFlag_OwnsNative) | GuiWindowFlag_NoBorders | GuiWindowFlag_NoBackground))
        return 0.f;

    const GuiColor color =
        (host->Flags & WindowInternalFlag_DockSpace) ? GuiColor_DockSpaceBackground : GuiColor_WindowBackgroundExpanded;
    return Math::ApproachesZero(m_Style[color].rgba[3]) ? 0.f : m_Style[GuiStyle_WindowRadius];
}

// the value a variable had before any PushStyleVar()
f32 Gui::getBaseStyleVar(const GuiStyleVariable var) const
{
    for (const StyleBackup &b : m_StyleStack)
        if (b.Index == var)
            return b.Old;
    return m_Style[var];
}

void Gui::beginDockHost(GuiWindow *host, const GuiWindowFlags flags, const bool redirectedByHostedWindow)
{
    TKit::TierArray<LayoutId> backup{std::move(m_IdStack)};
    PushId(host->Id);

    TKIT_ENSURE_RETURNS(
        beginWindow(host, nullptr,
                    flags | GuiWindowFlag_NoHeaderBar | GuiWindowFlag_NoCollapse | GuiWindowFlag_NoCloseButton, {},
                    redirectedByHostedWindow),
        true, "[ONYX][GUI] If a window is docked, its parent window must not be collapsed");
    buildDockHostHierarchy(host, redirectedByHostedWindow);

    if (!(host->Flags & (GuiWindowFlags(WindowInternalFlag_MultipleAppends) | GuiWindowFlag_NoBorders)) &&
        Math::ApproachesZero(getDockHostRadius(host)))
        drawWindowBorders(host);

    PopId();
    m_IdStack = std::move(backup);
}

void Gui::buildDockHostHierarchy(GuiWindow *dockHost, const bool redirectedByHostedWindow)
{
    ASSERT_WITH_WINDOW(dockHost, !dockHost->IsDocked(), "[ONYX][GUI] A dock host cannot be directly docked");
    ASSERT_WITH_WINDOW(dockHost, dockHost->IsDockHost(), "[ONYX][GUI] Passed window must be a dock host");

    Layout *ly = dockHost->GetActiveLayout();
    // invisible header bar
    dockHost->HeaderId = IdFromStack("__onyx_id_Invisible_header_bar");
    ly->Panel(dockHost->HeaderId,
              LyPnPar{.Sizing = sfix({dockHost->Size[0], dockHost->MinSize[1]}),
                      .Floating = {.Enable = true, .DrawOnTop = false, .Attachment = TopLeft, .Alignment = TopLeft}});

    // this is the first time the dock host (the window that host all docked windows) is getting appended to.
    // before setting up the actual window that is being started by the user, we have to setup the dock tree panel
    // structure of the dockspace that will host all of them
    NativeWindow *nw = dockHost->GetNative();
    const bool hostAllowsBckg =
        dockHost->Flags & (GuiWindowFlag_NoBackground | GuiWindowFlags(WindowInternalFlag_DockSpace));

    // when redirected, the host is begun by whichever of its windows comes first, and the style the user pushed for
    // that window must not leak into the nodes of all the others
    const auto getVar = [&](const GuiStyleVariable var) {
        return redirectedByHostedWindow ? getBaseStyleVar(var) : m_Style[var];
    };
    const f32 cpadding = getVar(GuiStyle_ContentAreaPadding);
    const f32 cgap = getVar(GuiStyle_ChildGap);

    const f32 radius = getDockHostRadius(dockHost);
    const bool rounded = !Math::ApproachesZero(radius);

    // the background of a leaf node in a rounded host. it leaves the host's borders uncovered, which are drawn below,
    // and rounds the corners it shares with the host
    const auto drawRoundedBackground = [&](const DockNode *node, const Color &color) {
        const DockNode *root = dockHost->DockRoot;
        const f32v2 &rpos = root->ReadOnlyPosition;
        const f32v2 &rsize = root->ReadOnlySize;
        const f32v2 &ppos = node->Parent ? node->Parent->ReadOnlyPosition : rpos;

        // positions are top left corners, with y pointing upwards
        f32v2 pos = node->ReadOnlyPosition;
        f32v2 size = node->ReadOnlySize;

        const bool l = Math::Approximately(pos[0], rpos[0], 0.5f);
        const bool r = Math::Approximately(pos[0] + size[0], rpos[0] + rsize[0], 0.5f);
        const bool t = Math::Approximately(pos[1], rpos[1], 0.5f);
        const bool b = Math::Approximately(pos[1] - size[1], rpos[1] - rsize[1], 0.5f);

        const f32 bwidth = m_Style[GuiStyle_WindowBorderWidth];
        pos += f32v2{l ? bwidth : 0.f, t ? -bwidth : 0.f};
        size -= f32v2{f32(l + r) * bwidth, f32(t + b) * bwidth};

        LyAlg2 square = Center;
        if (l != r)
            square[0] = l ? Alignment_Right : Alignment_Left;
        if (t != b)
            square[1] = t ? Alignment_Bottom : Alignment_Top;

        const bool hasCorner = (l || r) && (t || b);
        ly->BeginPanel(LyPnPar{
            .Sizing = sfix(Math::Max(size, f32v2{0.f})),
            .SelfOffset = ofix(pos - ppos),
            .Floating = {
                .Enable = true, .DrawOnTop = false, .Clip = true, .Attachment = TopLeft, .Alignment = TopLeft}});
        fillRoundedExcept(ly, color, hasCorner ? Math::Max(radius - bwidth, 0.f) : 0.f, square);
        ly->EndPanel();
    };

    // this is done because borders must be drawn on top of everything, but cannot be floats drawn on top because they
    // would draw on top of other windows
    struct BorderData
    {
        DockNode *Node;
        LySz2 BorderSize;
        LyOf2 BorderOffset;
        GuiColor BorderColor;
    };

    TKit::StackArray<BorderData> borderData{};
    borderData.Reserve(m_DockNodes.GetSize());

    iterateDockTreeWithLayoutUpdate(dockHost, [&](DockNode *node) {
        const f32v2 &size = node->ReadOnlySize;

        const LayoutId nodeId = PushId(node);
        DockNode *p = node->Parent;
        if (p)
            ly->OpenPanel(p->ContentId);

        if (node->IsLeaf())
        {
            // if windows are empty, we dont draw any tab bars and have a transparent bckg. this happens when we are
            // the main dockspace, which is the only one allowed to have zero child windows in a node

            const bool empty = node->Windows.IsEmpty();

            TabBarData &tdata = node->TabData;
            bool childHasBckg = hostAllowsBckg && !empty && tdata.OpenId != NullLayoutId;
            if (childHasBckg)
            {
                const u32 idx = tdata.GetTabById(tdata.OpenId);
                childHasBckg = !(tdata.Tabs[idx].Window->Flags & GuiWindowFlag_NoBackground);
            }

            const Color bckg = m_Style[childHasBckg ? GuiColor_WindowBackgroundExpanded : GuiColor_None];
            LySz2 sizing;
            if (!p)
                sizing = srel(1.f);
            else
            {
                const f32 ratio = p->GetChildEffectiveRatio(node);
                sizing = p->Axis == LayoutAxis_Horizontal ? srel({1.f, ratio}) : srel({ratio, 1.f});
            }

            if (rounded && childHasBckg)
                drawRoundedBackground(node, bckg);

            node->ContentId = nodeId;
            ly->BeginPanel(nodeId, LyPnPar{.FillColor = rounded ? Color_Transparent : bckg,
                                           .Direction = LayoutDirection_TopToBottom,
                                           .Alignment = TopLeft,
                                           .Sizing = sizing,
                                           .Padding = cpadding,
                                           .ChildGap = cgap});
            if (!empty)
            {
                GuiTabBarFlags tflags = GuiTabBarFlag_Reorderable | GuiTabBarFlag_NoBottomLine | TabBarFlag_ForDocking;
                if (node->Flags & GuiDockNodeFlag_HideTabBar)
                    tflags |= GuiTabBarFlag_HideTabBar;
                if (node->Flags & GuiDockNodeFlag_NoHorizontalScroll)
                    tflags |= GuiTabBarFlag_NoHorizontalScroll;
                beginTabBar(&node->TabData, IdFromStack(nodeId), tflags);
            }
            ly->EndPanel();
        }
        else
        {
            LayoutDirection dir;
            LySz2 borderSize;
            LyOf2 borderOffset;
            const f32 bwidth = m_Style[GuiStyle_WindowBorderWidth];

            f32 boffset;
            if (p)
                boffset = 1.5f * bwidth;
            else if (dockHost->Flags & GuiWindowFlag_NoBorders)
                boffset = 0.f;
            else
                boffset = 2.f * bwidth;

            const f32 ratio = node->EffectiveRatio;
            bool resizing = dockHost->Grab.DockNode == node;
            if (node->Axis == LayoutAxis_Horizontal)
            {
                dir = LayoutDirection_TopToBottom;
                borderSize = sfix({size[0] - boffset, bwidth});
                borderOffset = ofix({p ? -0.25f * bwidth : 0.f, size[1] * (0.5f - ratio)});
                resizing &= bool(dockHost->Grab.Flags & ResizeFlag_DockHorizontal);
            }
            else
            {
                dir = LayoutDirection_LeftToRight;
                borderSize = sfix({bwidth, size[1] - boffset});
                borderOffset = ofix({size[0] * (ratio - 0.5f), p ? 0.25f * bwidth : 0.f});
                resizing &= bool(dockHost->Grab.Flags & ResizeFlag_DockVertical);
            }

            node->ContentId = nodeId;
            ly->BeginPanel(nodeId, LyPnPar{.Direction = dir, .Alignment = TopLeft, .Sizing = sfix(size)});

            if (ratio != 1.f && ratio != 0.f)
                borderData.Append(node, borderSize, borderOffset,
                                  resizing ? dockHost->Grab.InteractionColor : GuiColor_WindowBorderIdle);

            // upcoming children will open the panel and draw here

            ly->EndPanel();
        }
        if (p)
            ly->EndPanel();
        PopId();
    });

    for (const BorderData &bdata : borderData)
    {
        DockNode *node = bdata.Node;
        ly->OpenPanel(node->ContentId);

        PushId(node);
        node->BorderId = IdFromStack("__onyx_id_Dock_axis");
        ly->Panel(node->BorderId, LyPnPar{.FillColor = m_Style[bdata.BorderColor],
                                          .Sizing = bdata.BorderSize,
                                          .SelfOffset = bdata.BorderOffset,
                                          .Floating =
                                              {
                                                  .Enable = true,
                                                  .DrawOnTop = false,
                                                  .Clip = true,
                                                  .Attachment = Center,
                                                  .Alignment = Center,
                                              },
                                          .SelfOverflow = LayoutOverflow_Spill});
        if (nw->Window->IsKeyPressed(Graph::Key_LeftControl) && node->CanUndock())
        {
            const LayoutElementQueryInfo *elm = ly->QueryElement(node->BorderId);
            const GuiInteractionQueryFlags iflags = queryAndSetInteraction(
                elm,
                InteractionFlag_ActiveAllowsInteraction | InteractionFlag_PressedAllowsInteraction |
                    InteractionFlag_HoveredAllowsInteraction | InteractionFlag_DoNotSetLastItem,
                m_Style[GuiStyle_BorderHoverPadding], GuiFocusFlag_AllowBlockedByWindowGrab);

            if (iflags & GuiInteractionQueryFlag_DragSource)
                node->Flags |= DockNodeFlag_MustUndock | DockNodeFlag_MustGrabWhenUndocked;
        }

        ly->EndPanel();
        PopId();
    }
}

void Gui::detachNodeFromParent(DockNode *node)
{
    DockNode *parent = node->Parent;
    ASSERT_WITH_WINDOW(parent->Host, parent, "[ONYX][GUI] Cannot detach a root node from its parent");
    GuiWindow *host = node->Host;

    DockNode *granpa = parent->Parent;
    DockNode *otherChild = parent->OtherChild(node);
    if (granpa)
    {
        otherChild->Parent = granpa;
        granpa->Children[granpa->ChildIndex(parent)] = otherChild;
    }
    else
    {
        // otherChild is the new root
        iterateDockTree(otherChild, [&](const DockNode *n) {
            if (n->IsLeaf())
                for (GuiWindow *child : n->Windows)
                    child->DockRoot = otherChild;
        });

        otherChild->Parent = nullptr;
        host->DockRoot = otherChild;
    }
    removeDockNode(parent);
    node->Parent = nullptr;
}

void Gui::undockWindow(GuiWindow *win)
{
    ASSERT_WITH_WINDOW(win, win->DockRoot && win->DockParent,
                       "[ONYX][GUI] Cannot undock a window that doesnt have a dock root/parent");

    LOG_DOCK_TREE(win, "Before window undock");

    DockNode *root = win->DockRoot;
    DockNode *node = win->DockParent;

    win->DockRoot = nullptr;
    win->DockParent = nullptr;

    for (u32 i = 0; i < node->Windows.GetSize(); ++i)
        if (win == node->Windows[i])
        {
            node->Windows.RemoveUnordered(node->Windows.begin() + i);
            break;
        }
    ASSERT_WITH_WINDOW(win, node->IsLeaf(), "[ONYX][GUI] Window's dock parent must be a leaf node");

    GuiWindow *winRoot = root->Host->GetRoot();

    ASSERT_WITH_WINDOW(win, !(win->Flags & WindowInternalFlag_OwnsNative),
                       "[ONYX][GUI] A window about to be undocked cannot possibly own any native window");

    const auto adjustWindowPromotion = [&] {
        const bool rootOwns = winRoot->Flags & WindowInternalFlag_OwnsNative;

        win->Size = Math::Max(node->ReadOnlySize, win->MinSize);
        if (!win->Native || (rootOwns && win->Native == winRoot->Native))
        {
            win->Native = getMainNativeWindow();
            promoteWindow(win, win->ScreenPos, win->Size);
        }
        else if (rootOwns)
            win->ScreenPos -= win->Native->ScreenPos;
    };

    // when undocked, child windows need no position modifications at all, and cannot be grabbed/promoted anyways
    if (win->IsRoot())
    {
        if ((win->Flags & WindowInternalFlag_MustGrabWhenUndocked) && !(win->Flags & GuiWindowFlag_NoMove))
        {
            const f32v2 &pos = winRoot->Native->WorldMouse;

            win->ScreenPos = winRoot->ToScreen(pos + f32v2{-win->MinSize[0], 0.5f * win->MinSize[1]});

            adjustWindowPromotion();

            m_Grabbed = win;
            win->Grab.ScreenPos = win->GetActivePosition();
            win->Grab.Size = win->Size;
            win->Flags |= WindowInternalFlag_HeaderGrabbed;
            win->Layer = toTop();
        }
        else
        {
            // this position is wrt the dockspace, so the transformation must be wrt the dockspace
            const f32v2 &pos = node->ReadOnlyPosition;
            win->ScreenPos = winRoot->ToScreen(pos);
            win->Layer = winRoot->Layer;

            adjustWindowPromotion();
        }
    }

    if (node->Windows.IsEmpty() && !(node->Flags & GuiDockNodeFlag_CanBeEmpty))
    {
        if (!node->IsRoot())
            detachNodeFromParent(node);
        if (node == root)
            removeGuiWindow(root->Host);
        removeDockNode(node);
    }

    win->Flags &= ~(WindowInternalFlag_MustUndock | WindowInternalFlag_MustGrabWhenUndocked);
    LOG_DOCK_TREE(win, "After window undock");
}
void Gui::undockNode(DockNode *node)
{
    ASSERT_WITH_WINDOW(node->Host, !node->IsRoot() || (node->Host->Flags & WindowInternalFlag_DockSpace),
                       "[ONYX][GUI] Cannot undock a root node that is not a dockspace");
    LOG_DOCK_TREE(node->Host, "Before node undock");

    GuiWindow *oldHost = node->Host;
    const bool grab = node->Flags & DockNodeFlag_MustGrabWhenUndocked;
    node->Flags &= ~(DockNodeFlag_MustUndock | DockNodeFlag_MustGrabWhenUndocked);

    LayoutId id = oldHost->Id;

    if (node->IsRoot())
    {
        // means the node is a dockspace and user is trying to grab all the tabbed windows at root. we need to create a
        // new node and empty out the other
        DockNode *old = node;
        node = createDockNode();
        *node = *old;
        // reset it to factory settings except for host
        *old = DockNode{};
        old->Host = oldHost;

        if (!node->IsLeaf())
        {
            node->Children[0]->Parent = node;
            node->Children[1]->Parent = node;
        }
    }
    else
        detachNodeFromParent(node);

    const auto updateWindows = [&](DockNode *leaf) {
        ASSERT_WITH_WINDOW(node->Host, !leaf->Windows.IsEmpty(), "[ONYX][GUI] Cannot undock an empty node");
        for (GuiWindow *win : leaf->Windows)
        {
            TKit::HashCombine(id.Id, win->Id.Id);
            win->DockRoot = node;
            win->DockParent = leaf;
        }
    };

    GuiWindow *host = createDockHostFromNode(oldHost, node);
    node->Host = host;
    // we remove the can be empty flags because undocking a node means it becomes free. dock trees cannot have empty
    // nodes or you end up with holes in the tree
    if (node->IsLeaf())
    {
        node->Flags &= ~GuiDockNodeFlag_CanBeEmpty;
        updateWindows(node);
    }
    else
        iterateDockTree(node, [&](DockNode *child) {
            child->Flags &= ~GuiDockNodeFlag_CanBeEmpty;
            child->Host = host;
            if (child->IsLeaf())
                updateWindows(child);
        });

    host->Id = id;
    if (grab)
    {
        const f32v2 &pos = host->GetNative()->WorldMouse;
        host->SetActivePosition(host->ToScreen(pos + 0.5f * f32v2{-host->MinSize[0], host->MinSize[1]}));

        host->Grab.ScreenPos = host->GetActivePosition();
        host->Grab.Size = host->Size;
        host->Flags |= WindowInternalFlag_HeaderGrabbed;
        host->Layer = toTop();
        m_Grabbed = host;
    }

    LOG_DOCK_TREE(node->Host, "After node undock (new tree)");
    LOG_DOCK_TREE(oldHost, "After node undock (old tree)");
}
void Gui::undockMarked()
{
    const bool dockingEnabled = Flags & GuiFlag_Docking;
    if (dockingEnabled)
    {
        for (GuiWindow *win : m_GuiWindows)
            if ((win->Flags & WindowInternalFlag_DockSpace) && !(win->Flags & WindowInternalFlag_DockSpaceSubmitted) &&
                (win->Flags & GuiWindowFlag_DockSpaceUndockWhenNotSubmitted))
                iterateDockTree(win->DockRoot, [](DockNode *node) {
                    if (node->IsLeaf())
                        for (GuiWindow *child : node->Windows)
                            child->Flags |= WindowInternalFlag_MustUndock;
                });
        for (u32 i = m_DockNodes.GetSize() - 1; i < m_DockNodes.GetSize(); --i)
            if (m_DockNodes[i]->Flags & DockNodeFlag_MustUndock)
                undockNode(m_DockNodes[i]);
    }
    // there is a known bug here, and is seemingly mitigated when iterating this way. when trying to remove many docked
    // windows that are deeply nested (multiple nested dockspaces), the final "undocked" positions may get messed up for
    // deeply nested windows. when iterating in reverse window insertion order, this seems to happen less frequently.
    // this is not a very good fix
    const auto isTooEmpty = [](const GuiWindow *win) {
        return win->IsDocked() && win->DockRoot == win->DockParent &&
               !(win->DockParent->Host->Flags & WindowInternalFlag_DockSpace) &&
               win->DockParent->Windows.GetSize() == 1;
    };
    iterateReverseWindows(m_GuiWindows, [&](GuiWindow *win) {
        const bool isDocked = win->IsDocked();

        const bool mustUndock = win->Flags & (GuiWindowFlags(WindowInternalFlag_MustUndock) | GuiWindowFlag_NoDocking);

        if (isDocked && (!dockingEnabled || mustUndock || isTooEmpty(win)))
            undockWindow(win);
    });
    // a second sweep because last sweep may have left some windows alone that would get undocked next frame with full
    // window size
    if (dockingEnabled)
        iterateReverseWindows(m_GuiWindows, [&](GuiWindow *win) {
            if (isTooEmpty(win))
                undockWindow(win);
        });
}

// insert a new node at the target node, involving usually creating a new parent and sibling

// target and source are convenient additions to specify, respectively, the dock host (target) and the new window to be
// docked (source) what does it mean for target to be null? it means target must be derived from the target node's host

// if target is specified, targetNode can be null. this usually means a new dock tree is going to be born from 2
// windows!

// what does it mean for source to be null? it means the node inserted will be empty: no "start" window will be attached
// to it
DockNode *Gui::dockInsert(DockNode *targetNode, const i32v2 &loc, const f32 ratio, GuiWindow *source, GuiWindow *target)
{
    TKIT_ASSERT(targetNode || target,
                "[ONYX][GUI] If target is not specified when inserting, the target node must not be null");

    if (!target)
        target = targetNode->Host;
    ASSERT_WITH_WINDOW(target, !targetNode || target == targetNode->Host,
                       "[ONYX][GUI] If both targetNode and target are specified, the target window must be the "
                       "target node's host");

    LOG_DOCK_TREE(target, "Before insert");
    ASSERT_WITH_WINDOW(target, bool(target->DockRoot) == bool(targetNode),
                       "[ONYX][GUI] If target window has an active dock root, leaf node must not be null. If "
                       "it does not, target node must be null");

    ASSERT_WITH_WINDOW(target, !target->DockRoot || target->DockRoot->Host == target,
                       "[ONYX][GUI] If docking against a fully formed dock tree, the target window must be the host");

    ASSERT_WITH_WINDOW(
        source, !source || !source->DockRoot || source->IsDockHost(),
        "[ONYX][GUI] If the dock source has a dock root and is about to be docked, it must be a dock host");

    if (!target->DockRoot)
    {
        ASSERT_WITH_WINDOW(target, source, "[ONYX][GUI] If target has no dock root, source must not be null");
        targetNode = createDockNode();
        targetNode->Host = createDockHostFromWindow(target, targetNode);
        targetNode->Host->Id = TKit::Hash(target->Id, source->Id);

        targetNode->Windows.Append(target);
        target->DockRoot = targetNode;
        target->DockParent = targetNode;
    }

    DockNode *parent;
    if (loc[s_Axis] != s_CenterAxis)
    {
        parent = createDockNode();
        GuiWindow *host = targetNode->Host;
        if (target->DockRoot == targetNode)
        {
            target->DockRoot = parent;
            host->DockRoot = parent;
            iterateDockTree(targetNode, [&](DockNode *child) {
                if (child->IsLeaf())
                    for (GuiWindow *wchild : child->Windows)
                        wchild->DockRoot = parent;
            });
        }

        parent->Ratio = ratio;
        parent->Axis = LayoutAxis(1 - loc[s_Axis]);
        parent->Host = host;

        DockNode *sibling;
        if (source && source->DockRoot)
        {
            sibling = source->DockRoot;
            removeGuiWindow(sibling->Host);

            iterateDockTree(sibling, [&](DockNode *node) {
                node->Host = host;
                if (node->IsLeaf())
                    for (GuiWindow *child : node->Windows)
                        child->DockRoot = target->DockRoot;
            });
        }
        else
        {
            sibling = createDockNode();
            sibling->Host = host;
            if (source)
            {
                sibling->Windows.Append(source);
                source->DockParent = sibling;
                source->DockRoot = target->DockRoot;
            }
        }

        parent->Children[(1 + loc[s_Side]) / 2] = loc[s_Axis] == s_Horizontal ? sibling : targetNode;
        parent->Children[(1 - loc[s_Side]) / 2] = loc[s_Axis] == s_Horizontal ? targetNode : sibling;

        DockNode *granpa = targetNode->Parent;
        if (granpa)
        {
            parent->Parent = granpa;
            granpa->Children[granpa->ChildIndex(targetNode)] = parent;
        }

        targetNode->Parent = parent;
        sibling->Parent = parent;
    }
    else if (source && source->DockRoot)
    {
        DockNode *sourceRoot = source->DockRoot;
        const bool targetIsEmpty = target->DockRoot->IsLeaf() && target->DockRoot->Windows.IsEmpty();
        ASSERT_WITH_WINDOW(source, sourceRoot->IsLeaf() || targetIsEmpty,
                           "[ONYX][GUI] If the dock source has a dock parent and is being docked at the "
                           "center, the dock root must be a leaf node or the target dock tree must be empty");

        if (targetIsEmpty && !sourceRoot->IsLeaf())
        {
            ASSERT_WITH_WINDOW(target, target->IsDockHost(), "[ONYX][GUI] Target must be a dock host if it is empty");
            ASSERT_WITH_WINDOW(target, !target->DockParent,
                               "[ONYX][GUI] Target cannot possibly have a dock parent if it is empty");

            // removed bc its seemingly irrelevant
            // sourceRoot->Flags = target->DockRoot->Flags;
            // we need to assign the _CanBeEmpty flag to a leaf node so that it can propagate upwards when detaching
            // windows. having it in the root or a parent node is irrelevant because parents are destroyed when
            // deletions occur
            if (sourceRoot->Flags & GuiDockNodeFlag_CanBeEmpty)
            {
                DockNode *c = sourceRoot;
                while (!c->IsLeaf())
                    c = c->Children[0];
                c->Flags |= GuiDockNodeFlag_CanBeEmpty;
            }
            removeDockNode(target->DockRoot);
            targetNode = sourceRoot;
            target->DockRoot = sourceRoot;
            // no need to set DockParent. this branch cannot happen if target started as a free window
            iterateDockTree(target->DockRoot, [&](DockNode *node) { node->Host = target; });
        }
        else
        {
            for (GuiWindow *child : sourceRoot->Windows)
            {
                child->DockParent = targetNode;
                child->DockRoot = target->DockRoot;
                targetNode->Windows.Append(child);
            }
            removeDockNode(sourceRoot);
        }
        removeGuiWindow(source);
        parent = targetNode;
    }
    else
    {
        parent = targetNode;
        if (source)
        {
            targetNode->Windows.Append(source);
            source->DockParent = targetNode;
            source->DockRoot = target->DockRoot;
        }
    }

    LOG_DOCK_TREE(target, "After insert");
    return parent;
}

void Gui::dockInsertAndDrawPreview(GuiWindow *target, RenderContext<D2> *ctx)
{
    const bool ownsNative = target->Flags & WindowInternalFlag_OwnsNative;
    NativeWindow *nw = target->GetNative();

    const f32v2 wpos = ownsNative ? nw->GetWorldTopLeft() : target->ToWorld(target->ScreenPos);
    const f32v2 &wsize = target->Size;

    const f32v2 &mpos = nw->WorldMouse;

    const bool mreleased = (nw->Flags | m_DockSource->GetNative()->Flags) & NativeWindowFlag_LeftMouseReleased;
    bool canDrawPreview = true;
    const RenderState oldState = ctx->GetState().RenderState;
    ctx->AddRenderState(BlendMode_OIT);
    if (!target->IsRoot())
    {
        const GuiWindow *p = target->Parent;
        const Layout *ly = p->GetActiveLayout();
        const LayoutElementQueryInfo *elm = ly->QueryElement(p->ContentAreaId);

        if (elm)
        {
            const f32v2 &cpos = elm->Position;
            const f32v2 &csize = elm->Size;
            const f32v2 c = cpos + 0.5f * csize;
            ctx->Clip(c, csize);
        }
    }
    const auto drawPreviewIfHoveredAndInsert = [&](DockNode *targetNode, const f32v2 &middle, const f32v2 &pos,
                                                   const f32v2 &hitSize, const f32v2 &regionSize, const i32v2 &loc,
                                                   const f32 sign) {
        if (!canDrawPreview)
            return false;

        const f32v2 relPos = Math::Absolute(mpos - pos);
        bool hovering = relPos[0] <= hitSize[0] && relPos[1] <= hitSize[1];
        if (!hovering && loc[s_Axis] == s_CenterAxis)
        {
            const Layout *ly = target->GetActiveLayout();
            hovering = ly->IsHovered(targetNode ? targetNode->TabData.Id : target->HeaderId, nw->WorldMouse);
        }

        if (hovering)
        {
            canDrawPreview = false;
            f32v2 offset = f32v2{0.f};
            f32v2 size = 0.5f * regionSize;

            if (loc[s_Axis] != s_Horizontal)
                size[0] = regionSize[0];
            else
                offset[0] = 0.25f * sign * regionSize[0];

            if (loc[s_Axis] != s_Vertical)
                size[1] = regionSize[1];
            else
                offset[1] = 0.25f * sign * regionSize[1];

            const f32v2 previewPos = middle + offset;

            ctx->SetTranslation(0.f);
            f32m3 t = f32m3::Identity();
            Transform<D2>::ScaleExtrinsic(t, size);
            Transform<D2>::TranslateExtrinsic(t, previewPos);
            ctx->Quad(t);

            if (mreleased)
            {
                dockInsert(targetNode, loc, 0.5f, m_DockSource, target);
                return true;
            }
        }
        return false;
    };

    const f32 previewGap = 6.f;
    const auto bottomPreviewInsert = [&](const i32v2 loc, DockNode *leaf, const f32v2 &dockPos, const f32v2 &dockSize) {
        const f32v2 hsize = 0.5f * dockSize;
        const f32v2 middle = dockPos + f32v2{hsize[0], -hsize[1]};

        const f32 previewSize = Math::Min(20.f, 0.1f * Math::Min(dockSize[0], dockSize[1]));
        const f32 previewRadius = 0.4f * previewSize;

        const f32 dpos = previewSize + previewGap + 2.f * previewRadius;
        const f32 hitSize = 0.5f * previewSize + previewRadius;

        const RoundedRectParameters params = {previewSize, previewSize, previewRadius};

        f32v2 offset{0.f};

        const f32 sign = f32(loc[s_Side]);
        if (loc[s_Axis] != s_CenterAxis)
            offset[loc[s_Axis]] = sign * dpos;

        f32v2 pos = middle + offset;

        ctx->SetTranslation(pos);
        ctx->RoundedRect(params);

        return drawPreviewIfHoveredAndInsert(leaf, middle, pos, hitSize, dockSize, loc, sign);
    };

    const f32v2 whsize = 0.5f * wsize;
    const auto topPreviewInsert = [&](const i32v2 loc, DockNode *targetNode) {
        const f32v2 middle = wpos + f32v2{whsize[0], -whsize[1]};

        const f32 mul = (!targetNode || targetNode->IsLeaf()) ? 0.1f : 0.04f;
        const f32 previewSize = Math::Min(20.f, mul * Math::Min(wsize[0], wsize[1]));
        const f32 previewRadius = 0.4f * previewSize;

        const f32 dpos = previewSize + previewGap + 2.f * previewRadius;

        f32v2 offset{0.f};

        const f32 sign = f32(loc[s_Side]);
        offset[loc[s_Axis]] = sign * (whsize[loc[s_Axis]] - 0.5f * dpos);

        f32v2 pos = middle + offset;
        const f32 xmul = loc[s_Axis] == s_Horizontal ? 0.5f : 2.f;
        const f32 ymul = loc[s_Axis] == s_Vertical ? 0.5f : 2.f;

        const f32v2 psize = f32v2{xmul, ymul} * previewSize;
        const RoundedRectParameters params = {psize[0], psize[1], previewRadius};

        ctx->SetTranslation(pos);
        ctx->RoundedRect(params);

        const f32v2 hitSize = 0.5f * psize + previewRadius;
        return drawPreviewIfHoveredAndInsert(targetNode, middle, pos, hitSize, wsize, loc, sign);
    };

    constexpr TKit::FixedArray<i32v2, 4> sides = {s_Left, s_Right, s_Bottom, s_Top};
    ctx->FillColor(m_Style[GuiColor_DockPreview]);

    const auto insertAllBottoms = [&](DockNode *node, const f32v2 &pos, const f32v2 &size, const bool onlyCenter) {
        if (!onlyCenter)
            for (const i32v2 &s : sides)
                if (bottomPreviewInsert(s, node, pos, size))
                    return true;

        const bool sourceIsALeaf = !m_DockSource->DockRoot || m_DockSource->DockRoot->IsLeaf();
        const bool targetIsEmpty =
            target->DockRoot && target->DockRoot->IsLeaf() && target->DockRoot->Windows.IsEmpty();
        if (sourceIsALeaf || targetIsEmpty)
            return bottomPreviewInsert(s_Center, node, pos, size);
        return false;
    };
    const auto insertAllTops = [&] {
        for (const i32v2 &s : sides)
            if (topPreviewInsert(s, target->DockRoot))
                return true;
        return false;
    };

    if (!target->DockRoot || target->DockRoot->IsLeaf())
    {
        if (!insertAllBottoms(target->DockRoot, wpos, wsize, true))
            insertAllTops();
        return;
    }

    if (insertAllTops())
        return;

    iterateDockTree(target->DockRoot, [&](DockNode *node) {
        const f32v2 &pos = node->ReadOnlyPosition;
        const f32v2 &size = node->ReadOnlySize;
        if (!node->IsLeaf())
            return true;

        const f32v2 relPos = Math::Absolute(mpos - pos);
        if (relPos[0] <= size[0] && relPos[1] <= size[1])
        {
            insertAllBottoms(node, pos, size, false);
            return false;
        }
        return true;
    });
    ctx->SetRenderState(oldState);
}

void Gui::applyDockTrees()
{
    for (const DockTreeDescription &tree : m_DockTrees)
        ApplyDockTree(tree.HostId, tree.Root);
    m_DockTrees.Clear();
}

/////////////////////////////////////////////
/// END DOCKING
/////////////////////////////////////////////

/////////////////////////////////////////////
/// WIDGETS
/////////////////////////////////////////////

bool Gui::Button(const GuiLabel label, const GuiButtonFlags flags)
{
    Layout *ly = m_Active->GetActiveLayout();
    const LayoutId id = PushId(label.Id);
    if (!IsCompositeWidget())
        m_LastItem = {id};

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(id));

    GuiColor col = GuiColor_ButtonIdle;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_ButtonPressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        col = GuiColor_ButtonHovered;

    const bool spanFull = flags & GuiButtonFlag_SpanFullWidth;

    const bool small = flags & GuiButtonFlag_Small;
    const f32 padding = m_Style[small ? GuiStyle_SmallButtonPadding : GuiStyle_WidgetPadding];

    f32 mnSize = 0.f;
    if (flags & GuiButtonFlag_TryKeepSquare)
        mnSize = getLineHeight() + 2.f * padding;

    const LySz2 sizing = spanFull ? LySz2{flex(mnSize), fit()} : LySz2{fit(mnSize), fit()};

    ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[col],
                               .Alignment = Center,
                               .Sizing = sizing,
                               .Shape = rect(m_Style[GuiStyle_ButtonRadius]),
                               .Padding = padding});

    titleText(ly, label.Title);
    ly->EndPanel();
    PopId();
    return iflags & GuiInteractionQueryFlag_LeftClicked;
}

bool Gui::RadioButton(const GuiLabel label, const bool active)
{
    Layout *ly = m_Active->GetActiveLayout();
    const LayoutId id = PushId(label.Id);
    if (!IsCompositeWidget())
        m_LastItem = {id};

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(id));

    GuiColor col = GuiColor_CheckBoxIdle;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_CheckBoxPressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        col = GuiColor_CheckBoxHovered;

    ly->BeginPanel(id, LyPnPar{.Alignment = CenterLeft, .Sizing = fit(), .ChildGap = m_Style[GuiStyle_ChildGap]});
    ly->BeginPanel(LyPnPar{.FillColor = m_Style[col],
                           .Alignment = Center,
                           .Sizing = sfix(m_Style[GuiStyle_WidgetSize]),
                           .Shape = circle(),
                           .Padding = 6.f});

    ly->Panel(LyPnPar{.FillColor = active ? m_Style[GuiColor_CheckBoxInner] : Color_Transparent,
                      .Sizing = grow(),
                      .Shape = circle()});
    ly->EndPanel();

    titleText(ly, label.Title);

    ly->EndPanel();
    PopId();
    return iflags & GuiInteractionQueryFlag_LeftClicked;
}

// NOTE(Isma): Much repetition with radio button here
bool Gui::CheckBox(const GuiLabel label, bool *enable)
{
    Layout *ly = m_Active->GetActiveLayout();
    const LayoutId id = PushId(label.Id);
    if (!IsCompositeWidget())
        m_LastItem = {id};

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(id));

    GuiColor col = GuiColor_CheckBoxIdle;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_CheckBoxPressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        col = GuiColor_CheckBoxHovered;

    if (iflags & GuiInteractionQueryFlag_LeftClicked)
        *enable = !*enable;

    ly->BeginPanel(id, LyPnPar{.Alignment = CenterLeft, .Sizing = fit(), .ChildGap = m_Style[GuiStyle_ChildGap]});
    ly->BeginPanel(LyPnPar{.FillColor = m_Style[col],
                           .Alignment = Center,
                           .Sizing = sfix(m_Style[GuiStyle_WidgetSize]),
                           .Shape = rect(m_Style[GuiStyle_CheckBoxRadius]),
                           .Padding = 6.f});

    if (*enable)
        ly->Panel(LyPnPar{.FillColor = m_Style[GuiColor_CheckBoxInner],
                          .Sizing = grow(),
                          .Shape = rect(m_Style[GuiStyle_CheckBoxRadius])});
    ly->EndPanel();

    titleText(ly, label.Title);

    ly->EndPanel();
    PopId();
    return markItemEdited(iflags & GuiInteractionQueryFlag_LeftClicked);
}

static GuiColor getSelectableColor(const GuiInteractionQueryFlags iflags, const bool enabled,
                                   const GuiSelectableFlags flags)
{
    const bool highlight = flags & GuiSelectableFlag_Highlight;
    const bool cb = flags & GuiSelectableFlag_CheckBox;
    if (iflags & GuiInteractionQueryFlag_Pressed)
        return GuiColor_SelectablePressed;
    if (iflags & GuiInteractionQueryFlag_Hovered)
        return GuiColor_SelectableHovered;
    if (enabled && !cb)
        return GuiColor_SelectablePressed;
    return highlight ? GuiColor_SelectableHovered : GuiColor_SelectableIdle;
}

bool Gui::BeginSelectable(const LayoutId id, const bool enabled, const GuiSelectableFlags flags)
{
    return beginSelectable(id, enabled, flags, Center);
}
bool Gui::beginSelectable(LayoutId id, const bool enabled, const GuiSelectableFlags flags, const LyAlg2 &square)
{
    Layout *ly = m_Active->GetActiveLayout();
    id = PushId(id);
    if (!IsCompositeWidget())
        m_LastItem = {id};
    const LayoutElementQueryInfo *elm = ly->QueryElement(id);

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(elm);

    const bool cb = flags & GuiSelectableFlag_CheckBox;
    const GuiColor col = getSelectableColor(iflags, enabled, flags);

    const bool spanLabel = flags & GuiSelectableFlag_SpanLabelWidth;
    const bool fwidth = isAutoResize() || (flags & GuiSelectableFlag_FlexWidth);

    const LySz xsizing = fwidth ? flex() : grow();
    const LySz2 sizing = {spanLabel ? fit() : xsizing, fit()};

    const bool squared = square[0] != Alignment_Center || square[1] != Alignment_Center;
    ly->BeginPanel(id, LyPnPar{.FillColor = squared ? Color_Transparent : m_Style[col],
                               .Direction = LayoutDirection_RightToLeft,
                               .Alignment = CenterLeft,
                               .Sizing = sizing,
                               .Shape = rect(m_Style[GuiStyle_SelectableRadius])});
    if (squared)
        fillRoundedExcept(ly, m_Style[col], m_Style[GuiStyle_SelectableRadius], square);

    const f32 padding = m_Style[GuiStyle_WidgetPadding];
    if (cb)
    {
        ly->BeginPanel(LyPnPar{.Alignment = Center,
                               .Sizing = {sfix(m_Style[GuiStyle_WidgetSize]), flex()},
                               .Shape = rect(m_Style[GuiStyle_SelectableCheckBoxRadius]),
                               .Padding = padding});

        if (enabled)
            ly->Panel(LyPnPar{.FillColor = m_Style[GuiColor_CheckBoxInner],
                              .Sizing = grow(),
                              .Shape = rect(m_Style[GuiStyle_SelectableCheckBoxRadius])});
        ly->EndPanel();
    }

    const bool ltr = flags & GuiSelectableFlag_LeftToRight;
    ly->BeginPanel(LyPnPar{.Direction = ltr ? LayoutDirection_LeftToRight : LayoutDirection_TopToBottom,
                           .Alignment = CenterLeft,
                           .Sizing = sizing,
                           .Padding = padding});

    if (!enabled && (flags & GuiSelectableFlag_SelectOnDoubleClick))
        return iflags & GuiInteractionQueryFlag_DoubleClicked;

    return iflags & GuiInteractionQueryFlag_LeftClicked;
}
bool Gui::BeginSelectable(const LayoutId id, bool *enabled, const GuiSelectableFlags flags)
{
    if (BeginSelectable(id, *enabled, flags))
    {
        *enabled = !*enabled;
        return true;
    }
    return false;
}

void Gui::EndSelectable()
{
    Layout *ly = m_Active->GetActiveLayout();
    PopId();
    ly->EndPanel();
    ly->EndPanel();
}

bool Gui::Selectable(const GuiLabel label, const bool enabled, const GuiSelectableFlags flags)
{
    const bool selected = BeginSelectable(label.Id, enabled, flags);
    Layout *ly = m_Active->GetActiveLayout();
    titleText(ly, label.Title);
    EndSelectable();

    return selected;
}

bool Gui::Selectable(const GuiLabel label, bool *enabled, const GuiSelectableFlags flags)
{
    if (Selectable(label, *enabled, flags))
    {
        *enabled = !*enabled;
        return true;
    }
    return false;
}

void Gui::ProgressBar(const GuiLabel label, const TKit::StringView text, const f32 pct)
{
    beginHorizontalWidget(PushId(label.Id));

    Layout *ly = m_Active->GetActiveLayout();

    const f32 padding = m_Style[GuiStyle_WidgetPadding];
    const f32 lh = getLineHeight() + 2.f * padding;
    ly->BeginPanel(LyPnPar{
        .FillColor = m_Style[GuiColor_ProgressBarBackground], .Alignment = Center, .Sizing = {flex(), fit(lh)}});

    const bool isIndeterminate = pct < 0.f;
    const f32 idetSize = 0.4f;
    ly->Panel(
        LyPnPar{.FillColor = m_Style[GuiColor_ProgressBarInner],
                .Sizing = sprop({isIndeterminate ? idetSize : Math::Clamp(pct, 0.f, 1.f), 1.f}),
                .SelfOffset = oprop({isIndeterminate ? (Math::Modulo(-pct, 1.f + idetSize) - idetSize) : 0.f, 0.f}),
                .Floating = {.Enable = true,
                             .DrawOnTop = false,
                             .Clip = true,
                             .Attachment = {Alignment_Left, Alignment_Top},
                             .Alignment = TopLeft}});

    if (!text.IsEmpty())
        ly->Text(text, getTextParams());

    ly->EndPanel();

    endHorizontalWidget(label.Title);
    PopId();
}

void Gui::BeginTabBar(const LayoutId id, const GuiTabBarFlags flags)
{
    // actually we can now
    // TKIT_ASSERT(!m_CurrentTabBar, "[ONYX][GUI] A tab bar is already opened. Cannot nest two tab bars in one");
    const LayoutId tid = PushId(id);
    TabBarData *data = &m_TabBarData[tid];
    m_TabBarStack.Append(tid);
    beginTabBar(data, tid, flags);
}

void Gui::EndTabBar()
{
    ASSERT_WITH_WINDOW(m_Active, !m_TabBarStack.IsEmpty(),
                       "[ONYX][GUI] Cannot end a tab bar without starting one to begin with");
    endTabBar(&m_TabBarData[m_TabBarStack.GetBack()]);
    PopId();
    m_TabBarStack.Pop();
}

bool Gui::BeginTab(const GuiLabel label, bool *enabled, const GuiTabFlags flags)
{
    ASSERT_WITH_WINDOW(m_Active, !m_TabBarStack.IsEmpty(),
                       "[ONYX][GUI] Tabs can only be created inside an active tab bar");
    return beginTab(&m_TabBarData[m_TabBarStack.GetBack()], label, enabled, flags);
}
bool Gui::InputText(const GuiLabel label, char *buf, const u32 size, const TKit::StringView hint,
                    const GuiInputFlags flags)
{
    beginHorizontalWidget(PushId(label.Id));
    const bool updated = inputTextBox(buf, size, hint, flags);
    endHorizontalWidget(label.Title);
    PopId();
    return markItemEdited(updated);
}

void Gui::ColorPreviewTooltip(const GuiTitle title, const Color &col, const GuiColorFlags flags)
{
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);
    const bool tlabel = !(flags & GuiColorFlag_NoTooltipLabel);
    const f32 tooltipSize = m_Style[GuiStyle_ColorTooltipSize];

    Layout *ly = m_Active->GetActiveLayout();
    const bool info = !(flags & GuiColorFlag_NoTooltipColorInfo);
    if (info)
    {
        if (tlabel)
        {
            ly->BeginPanel({.Direction = LayoutDirection_TopToBottom,
                            .Alignment = CenterLeft,
                            .Sizing = fit(),
                            .ChildGap = m_Style[GuiStyle_ChildGap]});

            titleText(ly, title);
            HorizontalLine();
        }

        ly->BeginPanel({.Direction = LayoutDirection_LeftToRight,
                        .Alignment = CenterLeft,
                        .Sizing = fit(),
                        .ChildGap = m_Style[GuiStyle_ChildGap]});

        drawColorPreview(col, tooltipSize, alpha);

        ly->BeginPanel({.Direction = LayoutDirection_TopToBottom,
                        .Alignment = CenterLeft,
                        .Sizing = fit(),
                        .ChildGap = m_Style[GuiStyle_ChildGap]});

        const f32v4 hsv = col.ToHSV();
        if (flags & GuiColorFlag_Float)
        {
            if (alpha)
            {
                Text("RGB: {:.2f}, {:.2f}, {:.2f}, {:.2f}", col.rgba[0], col.rgba[1], col.rgba[2], col.rgba[3]);
                Text("HSV: {:.2f}, {:.2f}, {:.2f}, {:.2f}", hsv[0], hsv[1], hsv[2], hsv[3]);
            }
            else
            {
                Text("RGB: {:.2f}, {:.2f}, {:.2f}", col.rgb[0], col.rgb[1], col.rgb[2]);
                Text("HSV: {:.2f}, {:.2f}, {:.2f}", hsv[0], hsv[1], hsv[2]);
            }
        }
        else
        {
            if (alpha)
            {
                Text("RGB: {}, {}, {}, {}", col.r<u32>(), col.g<u32>(), col.b<u32>(), col.a<u32>());
                Text("HSV: {}, {}, {}, {}", u32(360.f * hsv[0]), u32(100.f * hsv[1]), u32(100.f * hsv[2]),
                     u32(255.f * hsv[3]));
            }
            else
            {
                Text("RGB: {}, {}, {}", col.r<u32>(), col.g<u32>(), col.b<u32>());
                Text("HSV: {}, {}, {}", u32(360.f * hsv[0]), u32(100.f * hsv[1]), u32(100.f * hsv[2]));
            }
        }
        if (alpha)
            Text("Hex: #{:08X}", col.ToHexadecimal<u32>(true));
        else
            Text("Hex: #{:06X}", col.ToHexadecimal<u32>(false));
        ly->EndPanel();
        ly->EndPanel();
        if (tlabel)
            ly->EndPanel();
    }
    else
    {
        ly->BeginPanel({.Direction = LayoutDirection_LeftToRight,
                        .Alignment = CenterLeft,
                        .Sizing = fit(),
                        .ChildGap = m_Style[GuiStyle_ChildGap]});
        drawColorPreview(col, tooltipSize, alpha);
        if (tlabel)
            titleText(ly, title);
        ly->EndPanel();
    }
}

void Gui::ColorPreview(const GuiLabel label, const Color &col, const GuiColorFlags flags)
{
    const f32 previewSize = m_Style[GuiStyle_ColorPreviewSize];

    PushId(label.Id);
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);

    const LayoutId id = drawColorPreview(col, previewSize, alpha);
    if (!IsCompositeWidget())
        m_LastItem = {id};
    const bool tooltip = !(flags & GuiColorFlag_NoTooltip);
    // the preview itself is queried, as the last item may be the composite widget it lives in
    if (tooltip && isElementHovered(m_Active->GetActiveLayout()->QueryElement(id), GuiFocusFlag_ShortDelay))
    {
        BeginTooltip(GuiTooltipFlag_Reset);
        ColorPreviewTooltip(label.Title, col, flags);
        EndTooltip();
    }

    PopId();
}
bool Gui::ColorPicker(const GuiLabel label, const GuiColorHandle color, const Color *original, const f32 size,
                      const GuiColorFlags flags)
{
    PushId(label.Id);
    f32 *colPtr = color.Data;

    if (!IsCompositeWidget())
        m_LastItem = {label.Id};

    PushCompositeWidget();
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);
    const Color col =
        alpha ? Color{colPtr[0], colPtr[1], colPtr[2], colPtr[3]} : Color{colPtr[0], colPtr[1], colPtr[2]};
    bool changed = colorPicker(label, colPtr, col, original, flags, size);

    const bool inputs = !(flags & GuiColorFlag_NoInput);
    if (inputs)
    {
        beginHorizontalWidget(PushId("__onyx_id_RGB"), 1.f);
        changed |= colorDrag(colPtr, col, flags);
        endHorizontalWidget();
        PopId();

        beginHorizontalWidget(PushId("__onyx_id_HSV"), 1.f);
        changed |= colorDrag(colPtr, col, flags | GuiColorFlag_HSV);
        endHorizontalWidget();
        PopId();

        changed |= colorHexInput(colPtr, col, flags);
    }
    PopCompositeWidget();
    PopId();
    return markItemEdited(changed);
}

bool Gui::ColorButton(const GuiLabel label, const GuiColorHandle color, const GuiColorFlags flags)
{
    f32 *colPtr = color.Data;
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);
    const Color col =
        alpha ? Color{colPtr[0], colPtr[1], colPtr[2], colPtr[3]} : Color{colPtr[0], colPtr[1], colPtr[2]};

    ColorPreview(label, col, flags);
    bool changed = false;

    const LayoutId id = PushId(label.Id);
    PushCompositeWidget();

    // the preview is queried directly, as the last item may be the composite widget it lives in. opening the picker is
    // not an edit, so the preview's activation is left out of the last item. edits inside the picker are reported
    const LayoutElementQueryInfo *preview = m_Active->GetActiveLayout()->QueryElement(IdFromStack("__onyx_id_Preview"));
    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(preview, InteractionFlag_DoNotSetLastItem);
    m_LastItem.InteractionFlags |= iflags & ~(GuiInteractionQueryFlag_Activated | GuiInteractionQueryFlag_Deactivated |
                                              GuiInteractionQueryFlag_DeactivatedAfterEdit);

    const bool picker = !(flags & GuiColorFlag_NoPicker);
    if (picker && (iflags & GuiInteractionQueryFlag_LeftClicked))
        OpenPopup(IdFromStack(label.Id));

    if (picker && BeginPopup(label, GuiWindowFlag_AutoResize | GuiWindowFlag_NoHeaderBar | GuiWindowFlag_BringToTop |
                                        GuiWindowFlag_MergeIdWithStack))
    {
        if (!checkWidgetState(id, WidgetStateFlag_Opened))
            m_PickerOriginal = col;

        changed = ColorPicker(label, color, &m_PickerOriginal, m_Style[GuiStyle_ColorPickerSize], flags);
        EndPopup();
        m_WidgetStates[id] = WidgetStateFlag_Opened;
    }
    else
        m_WidgetStates[id] = 0;
    PopCompositeWidget();
    PopId();

    return changed;
}

bool Gui::ColorEditor(const GuiLabel label, const GuiColorHandle color, const GuiColorFlags flags)
{
    f32 *colPtr = color.Data;
    const bool inputs = !(flags & GuiColorFlag_NoInput);

    if (inputs)
        beginHorizontalWidget(PushId(label.Id));
    else
        beginHorizontalWidget(PushId(label.Id), fit(), fit());

    const bool alpha = !(flags & GuiColorFlag_NoAlpha);
    const u32 count = 3 + alpha;
    TKIT_ENSURE(count <= color.Size, "[ONYX][GUI] Specified color has no alpha! Must pass "
                                     "GuiColorFlag_NoAlpha flag to avoid memory corruption");

    bool changed = false;
    const Color col =
        alpha ? Color{colPtr[0], colPtr[1], colPtr[2], colPtr[3]} : Color{colPtr[0], colPtr[1], colPtr[2]};

    PushCompositeWidget();
    if (inputs)
    {
        if (flags & GuiColorFlag_Hex)
            changed = colorHexInput(colPtr, col, flags);
        else
            changed = colorDrag(colPtr, col, flags);
    }

    const f32 lh = getLineHeight() + 2.f * m_Style[GuiStyle_WidgetPadding];

    if (!(flags & GuiColorFlag_NoPreview))
    {
        PushStyleVar(GuiStyle_ColorPreviewSize, lh);
        PushStyleVar(GuiStyle_ColorTooltipSize, 2.f * lh);
        changed |= ColorButton(label, color, flags);
        PopStyleVar(2);
    }

    PopCompositeWidget();
    endHorizontalWidget(label.Title);
    PopId();

    if (!(flags & GuiColorFlag_NoDragDrop))
    {
        if (BeginDragDropSource())
        {
            SetDragDropPayload("__onyx_id_Color", colPtr, count);
            PushStyleVar(GuiStyle_ColorTooltipSize, m_Style[GuiStyle_ColorDragTooltipSize]);
            ColorPreviewTooltip(label.Title, col, GuiColorFlag_NoTooltipColorInfo);
            PopStyleVar();
            EndDragDropSource();
        }
        if (BeginDragDropTarget())
        {
            if (const auto pl = AcceptDragDropPayload("__onyx_id_Color"))
            {
                const u32 size = Math::Min(count, pl.Size);
                const f32 *payload = rcast<f32 *>(pl.Data);
                for (u32 i = 0; i < size; ++i)
                    colPtr[i] = payload[i];
                changed = true;
            }
            EndDragDropTarget();
        }
    }
    return markItemEdited(changed);
}

bool Gui::colorHexInput(f32 *colPtr, const Color &col, const GuiColorFlags flags)
{
    constexpr u32 bsize = 10;
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);

    TKit::StaticString<bsize> strBuf = col.ToHexadecimal<TKit::StaticString<bsize>>(alpha);
    char *buf = strBuf.CString();

    const u32 count = 3 + alpha;

    if (inputTextBox(buf, bsize, {}, GuiInputFlag_AutoSelectAll))
    {
        TKit::StaticString<bsize> hex = buf;
        if (!hex.IsEmpty() && hex[0] == '#')
            hex = hex.SubString(1);

        const u32 hexSize = 6 + 2 * alpha;
        while (hex.GetSize() < hexSize)
            hex.Append('0');

        hex.Resize(hexSize);

        const Color fhex = Color::FromHexadecimal(hex);
        for (u32 i = 0; i < count; ++i)
            colPtr[i] = fhex.rgba[i];

        return true;
    }
    return false;
}
bool Gui::colorDrag(f32 *colPtr, const Color &col, const GuiColorFlags flags)
{
    const TKit::FixedArray4<Color> colors{Color_Red, Color_Green, Color_Blue, Color_White * 0.4f};

    const bool markers = !(flags & GuiColorFlag_NoColorMarkers) && !(flags & GuiColorFlag_HSV);
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);
    const u32 count = 3 + alpha;

    constexpr TKit::FixedArray8<const char *> rgbFormats = {"R: {:.2f}", "G: {:.2f}", "B: {:.2f}", "A: {:.2f}",
                                                            "R: {}",     "G: {}",     "B: {}",     "A: {}"};

    constexpr TKit::FixedArray8<const char *> hsvFormats = {"H: {:.2f}", "S: {:.2f}", "V: {:.2f}", "A: {:.2f}",
                                                            "H: {}",     "S: {}",     "V: {}",     "A: {}"};

    constexpr TKit::FixedArray4<f32> rgbNorm = {255.f, 255.f, 255.f, 255.f};
    constexpr TKit::FixedArray4<f32> hsvNorm = {360.f, 100.f, 100.f, 255.f};

    const bool hsv = flags & GuiColorFlag_HSV;

    f32v4 colVals = hsv ? col.ToHSV() : col.rgba;

    const TKit::FixedArray8<const char *> *formats = hsv ? &hsvFormats : &rgbFormats;
    const TKit::FixedArray4<f32> *norms = hsv ? &hsvNorm : &rgbNorm;

    Layout *ly = m_Active->GetActiveLayout();
    bool changed = false;
    for (u32 i = 0; i < count; ++i)
    {
        PushId(i);

        // the marker is a panel of the marker color with the box inside it, shifted right by the marker width. sharing
        // the box's radius, the marker follows its rounded corners instead of a square strip leaving gaps at them
        if (markers)
        {
            const f32 markerWidth = 2.f;
            ly->BeginPanel(LyPnPar{.FillColor = colors[i % 4],
                                   .Alignment = CenterLeft,
                                   .Sizing = {flex(), fit()},
                                   .Shape = rect(m_Style[GuiStyle_DragRadius]),
                                   .Padding = f32v4{markerWidth, 0.f, 0.f, 0.f}});
        }
        if (flags & GuiColorFlag_Float)
            changed |= horizontalDragBox(&colVals[i], 0.01f, 0.f, 1.f, formats->At(i), GuiSliderFlag_ClampOnInput);
        else
        {
            u32 uval = u32(colVals[i] * norms->At(i));
            if (horizontalDragBox(&uval, 0.5f, 0u, u32(norms->At(i)), formats->At(i + 4), GuiSliderFlag_ClampOnInput))
            {
                changed = true;
                colVals[i] = f32(uval) / norms->At(i);
            }
        }

        if (markers)
            ly->EndPanel();

        PopId();
    }
    if (changed)
    {
        const f32v4 rgba = hsv ? Color::FromHSV(colVals).rgba : colVals;
        for (u32 i = 0; i < count; ++i)
            colPtr[i] = rgba[i];
    }
    return changed;
}
bool Gui::colorPicker(const GuiLabel label, f32 *colPtr, const Color &col, const Color *original,
                      const GuiColorFlags flags, f32 pickerSize)
{
    Layout *ly = m_Active->GetActiveLayout();

    const LayoutId outerId = IdFromStack("__onyx_id_Outer_picker");
    const auto it = m_PickerMeshes.Find(outerId);
    const bool alpha = !(flags & GuiColorFlag_NoAlpha);

    PickerData *pdata;

    constexpr u32 pickerDivs = 10;
    constexpr u32 hueDivs = 32;

    const auto updatePickerGradient = [&](DynamicMeshData<D2> &data, const f32 hue) {
        data.Vertices.Clear();

        for (u32 y = 0; y <= pickerDivs; ++y)
            for (u32 x = 0; x <= pickerDivs; ++x)
            {
                const f32 s = 1.f - f32(x) / f32(pickerDivs);
                const f32 v = f32(y) / f32(pickerDivs);
                const f32v4 hsva{hue, s, v, 1.f};
                const u32 color = Color::FromHSV(hsva).ToLinear().Pack();
                data.Vertices.Append(f32v2{s, f32(y) / f32(pickerDivs)}, 0.f, color);
            }
    };

    const auto updateAlphaBarGradient = [&](DynamicMeshData<D2> &data) {
        data.Vertices.Clear();

        const u32 opaque = Color{col, 1.f}.ToLinear().Pack();
        const u32 transparent = Color{col, 0.f}.ToLinear().Pack();

        data.Vertices.Append(f32v2{0.f, 0.f}, 0.f, transparent);
        data.Vertices.Append(f32v2{1.f, 0.f}, 0.f, transparent);
        data.Vertices.Append(f32v2{0.f, 1.f}, 0.f, opaque);
        data.Vertices.Append(f32v2{1.f, 1.f}, 0.f, opaque);
    };

    bool changed = false;
    f32v4 hsv;
    if (it == m_PickerMeshes.end())
    {
        hsv = col.ToHSV();
        const auto updateHueBarGradient = [&](DynamicMeshData<D2> &data) {
            data.Vertices.Clear();

            for (u32 y = 0; y <= hueDivs; ++y)
            {
                const f32 h = f32(y) / f32(hueDivs);
                const u32 color = Color::FromHSV({1.f - h, 1.f, 1.f, 1.f}).ToLinear().Pack();
                data.Vertices.Append(f32v2{0.f, h}, 0.f, color);
                data.Vertices.Append(f32v2{1.f, h}, 0.f, color);
            }
        };

        PickerData ndata;
        ndata.PickerQuadDynMesh = m_DynamicMeshes[m_DynamicMeshIndex++];
        ndata.HueBarDynMesh = m_DynamicMeshes[m_DynamicMeshIndex++];
        ndata.AlphaBarDynMesh = m_DynamicMeshes[m_DynamicMeshIndex++];

        DynamicMeshData<D2> &pickerData = DynamicMesh_GetData<D2>(ndata.PickerQuadDynMesh);
        DynamicMeshData<D2> &hueBarData = DynamicMesh_GetData<D2>(ndata.HueBarDynMesh);
        DynamicMeshData<D2> &alphaBarData = DynamicMesh_GetData<D2>(ndata.AlphaBarDynMesh);

        updatePickerGradient(pickerData, hsv[0]);
        updateHueBarGradient(hueBarData);
        updateAlphaBarGradient(alphaBarData);

        for (u32 y = 0; y < pickerDivs; ++y)
            for (u32 x = 0; x < pickerDivs; ++x)
            {
                const u32 tl = y * (pickerDivs + 1) + x;
                const u32 tr = tl + 1;
                const u32 bl = tl + (pickerDivs + 1);
                const u32 br = bl + 1;

                pickerData.Indices.Append(tl);
                pickerData.Indices.Append(tr);
                pickerData.Indices.Append(bl);
                pickerData.Indices.Append(tr);
                pickerData.Indices.Append(br);
                pickerData.Indices.Append(bl);
            }

        for (u32 y = 0; y < hueDivs; ++y)
        {
            const u32 tl = y * 2;
            const u32 tr = tl + 1;
            const u32 bl = tl + 2;
            const u32 br = tl + 3;
            hueBarData.Indices.Append(tl);
            hueBarData.Indices.Append(tr);
            hueBarData.Indices.Append(bl);
            hueBarData.Indices.Append(tr);
            hueBarData.Indices.Append(br);
            hueBarData.Indices.Append(bl);
        }

        alphaBarData.Indices.Append(0);
        alphaBarData.Indices.Append(1);
        alphaBarData.Indices.Append(2);
        alphaBarData.Indices.Append(1);
        alphaBarData.Indices.Append(3);
        alphaBarData.Indices.Append(2);

        pdata = &m_PickerMeshes.Insert(outerId, ndata);
        pdata->Hsv = hsv;
        pdata->Rgb = col.rgb;
    }
    else
    {
        pdata = &it->Value;
        if (col.rgb != pdata->Rgb)
        {
            hsv = col.ToHSV();
            pdata->Rgb = col.rgb;
            pdata->Hsv = f32v3{hsv};
            updatePickerGradient(DynamicMesh_GetData<D2>(pdata->PickerQuadDynMesh), hsv[0]);
            updateAlphaBarGradient(DynamicMesh_GetData<D2>(pdata->AlphaBarDynMesh));
        }
        else
            hsv = {pdata->Hsv, col.rgba[3]};
    }

    DynamicMeshData<D2> &pickerData = DynamicMesh_GetData<D2>(pdata->PickerQuadDynMesh);
    DynamicMeshData<D2> &alphaBarData = DynamicMesh_GetData<D2>(pdata->AlphaBarDynMesh);

    const LayoutId pickerId = IdFromStack("__onyx_id_Picker");
    const LayoutId hueBarId = IdFromStack("__onyx_id_Hue_bar");
    const LayoutId alphaBarId = IdFromStack("__onyx_id_Alpha_bar");

    const LayoutElementQueryInfo *pickerElm = ly->QueryElement(pickerId);
    const LayoutElementQueryInfo *hueBarElm = ly->QueryElement(hueBarId);
    const LayoutElementQueryInfo *alphaBarElm = ly->QueryElement(alphaBarId);

    PushCompositeWidget();
    const InteractionFlags pickerFlags =
        queryAndSetInteraction(pickerElm, InteractionFlag_PressedEvenWhenAwayFromHover);
    const InteractionFlags hueBarFlags =
        queryAndSetInteraction(hueBarElm, InteractionFlag_PressedEvenWhenAwayFromHover);
    const InteractionFlags alphaBarFlags =
        queryAndSetInteraction(alphaBarElm, InteractionFlag_PressedEvenWhenAwayFromHover);
    PopCompositeWidget();

    constexpr f32 barWidth = 32.f;

    const bool drawPreview = !(flags & GuiColorFlag_NoPreview);
    const f32 previewSize = m_Style[GuiStyle_ColorPickerPreviewSize];

    const f32 cgap = m_Style[GuiStyle_ChildGap];
    const bool inferPickerSize = pickerSize < 0.f;
    if (inferPickerSize)
    {
        const LayoutElementQueryInfo *elm = ly->QueryElement(pickerId);
        pickerSize = elm ? elm->Size[0] : m_Active->Size[0];
    }

    f32 circleSize = 32.f;

    const f32 rodHeight = 4.f;

    const f32 posOffset = 0.5f * pickerSize;

    const NativeWindow *nw = m_Active->GetNative();
    if (pickerFlags & GuiInteractionQueryFlag_Pressed)
    {
        circleSize *= 1.2f;
        pdata->CirclePos = nw->WorldMouse - pickerElm->Position - posOffset;
        pdata->CirclePos = Math::Clamp(pdata->CirclePos, -posOffset, posOffset);

        const f32v2 prev = {hsv[1], hsv[2]};
        hsv[1] = 0.5f + pdata->CirclePos[0] / pickerSize;
        hsv[2] = 0.5f + pdata->CirclePos[1] / pickerSize;
        updateAlphaBarGradient(alphaBarData);

        changed = hsv[1] != prev[0] || hsv[2] != prev[1];
    }
    else
    {
        pdata->CirclePos[0] = pickerSize * (hsv[1] - 0.5f);
        pdata->CirclePos[1] = pickerSize * (hsv[2] - 0.5f);
    }

    if (hueBarFlags & GuiInteractionQueryFlag_Pressed)
    {
        pdata->HueRodPos = nw->WorldMouse[1] - hueBarElm->Position[1] - posOffset;
        pdata->HueRodPos = Math::Clamp(pdata->HueRodPos, -posOffset, posOffset);

        const f32 prev = hsv[0];
        hsv[0] = 0.5f - pdata->HueRodPos / pickerSize;
        updatePickerGradient(pickerData, hsv[0]);
        updateAlphaBarGradient(alphaBarData);

        changed = hsv[0] != prev;
    }
    else
        pdata->HueRodPos = pickerSize * (0.5f - hsv[0]);

    if (alphaBarFlags & GuiInteractionQueryFlag_Pressed)
    {
        pdata->AlphaRodPos = nw->WorldMouse[1] - alphaBarElm->Position[1] - posOffset;
        pdata->AlphaRodPos = Math::Clamp(pdata->AlphaRodPos, -posOffset, posOffset);

        const f32 prev = hsv[3];
        hsv[3] = 0.5f + pdata->AlphaRodPos / pickerSize;
        changed = hsv[3] != prev;
    }
    else
        pdata->AlphaRodPos = pickerSize * (hsv[3] - 0.5f);

    ly->BeginPanel(outerId, LyPnPar{.Direction = LayoutDirection_LeftToRight,
                                    .Alignment = TopLeft,
                                    .Sizing = {inferPickerSize ? grow() : fit(), fit()},
                                    .ChildGap = cgap});

    ly->BeginPanel(pickerId, LyPnPar{.FillColor = Color_White,
                                     .Alignment = Center,
                                     .Sizing = {inferPickerSize ? grow() : sfix(pickerSize), sfix(pickerSize)},
                                     .Shape = dynamic(pdata->PickerQuadDynMesh)});

    ly->BeginPanel(LyPnPar{.FillColor = Color_White,
                           .Alignment = Center,
                           .Sizing = sfix(circleSize),
                           .SelfOffset = ofix(pdata->CirclePos),
                           .Shape = circle()});

    ly->Panel(LyPnPar{.FillColor = Color{col, 1.f}, .Sizing = sfix(circleSize - 4.f), .Shape = circle()});

    ly->EndPanel();

    ly->EndPanel();

    ly->BeginPanel(hueBarId, LyPnPar{.FillColor = Color_White,
                                     .Alignment = Center,
                                     .Sizing = sfix({barWidth, pickerSize}),
                                     .Shape = dynamic(pdata->HueBarDynMesh),
                                     .ChildOverflow = LayoutOverflow_Spill});

    ly->Panel(LyPnPar{.FillColor = Color_White,
                      .Sizing = {srel(1.2f), sfix(rodHeight)},
                      .SelfOffset = ofix({0.f, pdata->HueRodPos})});

    ly->EndPanel();

    if (alpha)
    {
        constexpr u32 tileCount = 16;
        const f32 hsize = 0.5f * barWidth;
        const f32 vsize = pickerSize / f32(tileCount);

        const LySz2 barSizing = sfix({barWidth, pickerSize});
        const LySz2 stripSizing = sfix({hsize, pickerSize});
        const LySz2 tileSizing = sfix({hsize, vsize});

        constexpr TKit::FixedArray<f32, 2> checkboard = {s_CheckboardLight, s_CheckboardDark};

        ly->BeginPanel(LyPnPar{
            .Direction = LayoutDirection_LeftToRight, .Sizing = barSizing, .ChildOverflow = LayoutOverflow_Spill});

        // left horizontal checkboard strip
        ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom, .Sizing = stripSizing});

        for (u32 i = 0; i < tileCount; ++i)
            ly->Panel(LyPnPar{.FillColor = Color{checkboard[i & 1]}, .Sizing = tileSizing});

        ly->EndPanel();

        // right horizontal checkboard strip
        ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom, .Sizing = stripSizing});

        for (u32 i = 0; i < tileCount; ++i)
            ly->Panel(LyPnPar{.FillColor = Color{checkboard[(i + 1) & 1]}, .Sizing = tileSizing});

        ly->EndPanel();

        ly->BeginPanel(alphaBarId, LyPnPar{.FillColor = Color_White,
                                           .Alignment = Center,
                                           .Sizing = barSizing,
                                           .SelfOffset = ofix({-barWidth, 0.f}),
                                           .Shape = dynamic(pdata->AlphaBarDynMesh),
                                           .ChildOverflow = LayoutOverflow_Spill,
                                           .ForceBlend = true});

        ly->Panel(LyPnPar{.FillColor = Color_White,
                          .Sizing = {srel(1.2f), sfix(rodHeight)},
                          .SelfOffset = ofix({0.f, pdata->AlphaRodPos})});

        ly->EndPanel();
        ly->EndPanel();
    }

    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom,
                           .Alignment = TopLeft,
                           .Sizing = fit(),
                           .ChildGap = m_Style[GuiStyle_ChildGap]});

    titleText(ly, original ? "Current" : label.Title);
    if (drawPreview)
    {
        PushStyleVar(GuiStyle_ColorPreviewSize, previewSize);
        PushStyleVar(GuiStyle_ColorTooltipSize, m_Style[GuiStyle_ColorPickerTooltipSize]);
        ColorPreview(label, col, flags);
        if (original)
        {
            ly->Text("Original", getTextParams());
            ColorPreview("Original", *original, flags);
        }
        PopStyleVar(2);
    }
    ly->EndPanel();

    ly->EndPanel();

    if (changed)
    {
        const u32 count = 3 + alpha;
        const f32v4 rgba = Color::FromHSV(hsv).rgba;
        for (u32 i = 0; i < count; ++i)
            colPtr[i] = rgba[i];
        pdata->Hsv = hsv;
        pdata->Rgb = f32v3{rgba};
    }

    return changed;
}

LayoutId Gui::drawColorPreview(const Color &col, const f32 size, bool alpha)
{
    Layout *ly = m_Active->GetActiveLayout();
    const f32 hsize = 0.5f * size;
    const f32 radius = Math::Min(m_Style[GuiStyle_ColorPreviewRadius], hsize);
    if (alpha)
    {
        // the light squares are the rounded background itself. a dark square must only be rounded at its outer corner,
        // so it is drawn larger than its quadrant, aligned to that corner, and the quadrant clips the other three
        const auto darkSquare = [&](const vec2<Alignment> &outerCorner) {
            ly->BeginPanel(LyPnPar{.Alignment = outerCorner, .Sizing = sfix(hsize)});
            ly->Panel(
                LyPnPar{.FillColor = Color{s_CheckboardDark}, .Sizing = sfix(hsize + radius), .Shape = rect(radius)});
            ly->EndPanel();
        };
        ly->BeginPanel(LyPnPar{.FillColor = Color{s_CheckboardLight},
                               .Direction = LayoutDirection_TopToBottom,
                               .Alignment = TopLeft,
                               .Sizing = sfix(size),
                               .Shape = rect(radius)});

        // top horizontal checkboard strip
        ly->BeginPanel(LyPnPar{.Sizing = sfix({size, hsize})});
        ly->Panel(LyPnPar{.Sizing = sfix(hsize)});
        darkSquare(TopRight);
        ly->EndPanel();

        // bottom horizontal checkboard strip
        ly->BeginPanel(LyPnPar{.Sizing = sfix({size, hsize})});
        darkSquare(BottomLeft);
        ly->EndPanel();

        const LayoutId id = IdFromStack("__onyx_id_Preview");
        ly->Panel(id, {.FillColor = col, .Sizing = sfix(size), .SelfOffset = ofix({0.f, size}), .Shape = rect(radius)});

        ly->EndPanel();
        return id;
    }
    const LayoutId id = IdFromStack("__onyx_id_Preview");
    ly->Panel(id, {.FillColor = Color{col, 1.f}, .Sizing = sfix(size), .Shape = rect(radius)});
    return id;
}

void Gui::beginTabBar(TabBarData *data, const LayoutId id, const GuiTabBarFlags flags)
{
    const LySz2 scrollSizing = {isAutoResize() ? fit() : grow(), fit()};

    Layout *ly = m_Active->GetActiveLayout();
    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom,
                           .Alignment = CenterLeft,
                           .Sizing = {grow(), fit()},
                           .Shape = rect(m_Style[GuiStyle_ScrollAreaBorderRadius])});

    const bool permaHide = flags & GuiTabBarFlag_HideTabBar;
    const LayoutId hideId = permaHide ? LayoutId{NullLayoutId} : IdFromStack("__onyx_id_Tab_bar_hide_button");

    GuiColor col = GuiColor_SelectablePressed;

    if (!permaHide)
    {
        const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(hideId));
        if (iflags & GuiInteractionQueryFlag_Pressed)
            col = GuiColor_SelectableIdle;
        else if (iflags & GuiInteractionQueryFlag_Hovered)
            col = GuiColor_SelectableHovered;
        if (iflags & GuiInteractionQueryFlag_LeftClicked)
        {
            if (data->Flags & TabBarFlag_HideTabBar)
                data->Flags &= ~TabBarFlag_HideTabBar;
            else
                data->Flags |= TabBarFlag_HideTabBar;
        }
    }

    // the id that will need to be opened by tab items to keep appending

    data->Flags = flags | (data->Flags & TabBarFlag_HideTabBar);
    if (!(data->Flags & (TabBarFlag_HideTabBar | GuiTabBarFlag_HideTabBar)))
    {
        // if this is false, could actually just replace this begin scroll for a trivial panel
        const bool hscroll = data->Tabs.GetSize() > 1 && !(flags & GuiTabBarFlag_NoHorizontalScroll);
        GuiScrollFlags sflags = GuiScrollFlag_NoVerticalScroll;
        if (hscroll)
            sflags |= GuiScrollFlag_HorizontalScroll;
        data->Id = beginScroll({.Id = id,
                                .Direction = LayoutDirection_LeftToRight,
                                .OuterSizing = scrollSizing,
                                .ContentSizing = scrollSizing,
                                .ContentPadding = 0.f,
                                .ChildGap = m_Style[GuiStyle_TabGap],
                                .Flags = sflags});

        endScroll();
    }

    const f32 lwidth = m_Style[GuiStyle_TabBarWidth];
    ly->BeginPanel(hideId, LyPnPar{.Sizing = {grow(), sfix(lwidth)}});
    fillRoundedExcept(ly, m_Style[col], Math::Min(m_Style[GuiStyle_TabBarRadius], 0.5f * lwidth), TopCenter);
    ly->EndPanel();

    ly->EndPanel();
}

void Gui::endTabBar(TabBarData *data, DockNode *node)
{
    Layout *ly = m_Active->GetActiveLayout();

    if (!(data->Flags & (TabBarFlag_HideTabBar | GuiTabBarFlag_HideTabBar)))
    {
        ly->OpenPanel(data->Id);

        PushId(data->Id);
        if (data->Flags & TabBarFlag_ForDocking)
        {
            ASSERT_WITH_WINDOW(
                node->Host, node && node->IsLeaf(),
                "[ONYX][GUI] If the _ForDocking tab flag is set, endTabBar() must take a non null dock node leaf");

            const GuiFocusQueryFlags iflags =
                iconButtonWithInteraction(IdFromStack("__onyx_id_Tab_header_button"), getArrowDownCodePoint(), grow());

            if ((iflags & GuiInteractionQueryFlag_DragSource) && node->CanUndock())
            {
                if (node->Windows.GetSize() != 1)
                    node->Flags |= DockNodeFlag_MustUndock | DockNodeFlag_MustGrabWhenUndocked;
                else if (iflags & GuiInteractionQueryFlag_DragSource)
                    node->Windows[0]->Flags |= WindowInternalFlag_MustUndock | WindowInternalFlag_MustGrabWhenUndocked;
            }
        }

        PushStyleVar(GuiStyle_SelectableRadius, m_Style[GuiStyle_TabRadius]);
        PushStyleVar(GuiStyle_WidgetPadding, m_Style[GuiStyle_TabPadding]);

        struct Permutation
        {
            u32 Order1;
            u32 Order2;
            bool Permuted = false;
        };

        Permutation perm{};
        auto &order = data->Order;
        auto &tabs = data->Tabs;

        const bool reorderable = data->Flags & GuiTabBarFlag_Reorderable;

        const NativeWindow *nw = m_Active->GetNative();
        const f32 mydelta = Math::Absolute(nw->WorldMouse[1] - nw->WorldMouseOnPress[1]);
        const f32 th = m_Style[GuiStyle_DragThreshold];
        const bool ydragging = mydelta > th;

        for (u32 i = 0; i < order.GetSize(); ++i)
        {
            const u32 idx = reorderable ? order[i] : i;
            Tab &tab = tabs[idx];

            const bool opened = data->OpenId == tab.Id;

            const auto lookForAnotherOpenTab = [&] {
                bool found = false;
                for (u32 i = idx + 1; i < tabs.GetSize(); ++i)
                    if (tabs[i].Flags & TabFlag_Enabled)
                    {
                        data->OpenId = tabs[i].Id;
                        found = true;
                        break;
                    }

                if (!found)
                    for (u32 i = 0; i < idx; ++i)
                        if (tabs[i].Flags & TabFlag_Enabled)
                        {
                            data->OpenId = tabs[i].Id;
                            break;
                        }
            };

            if (!(tab.Flags & TabFlag_Enabled))
            {
                if (opened)
                    lookForAnotherOpenTab();
                continue;
            }

            const bool button = tab.Flags & TabFlag_DrawCloseButton;

            if (button)
                ly->BeginPanel(
                    LyPnPar{.Direction = LayoutDirection_LeftToRight, .Alignment = CenterLeft, .Sizing = fit()});

            PushId(tab.Id);
            const LayoutId butId = IdFromStack("__onyx_id_Tab_close");
            PopId();

            // with a close button, the tab and the button read as one shape: the tab squares its right side to meet
            // the button, and the button rounds only its top right corner. it takes the tab's color unless it is
            // hovered or pressed itself
            const GuiSelectableFlags sflags = GuiSelectableFlag_SpanLabelWidth | GuiSelectableFlag_LeftToRight;
            if (beginSelectable(IdFromStack(tab.Id), opened, sflags, button ? BottomRight : BottomCenter))
            {
                if (tab.Flags & TabFlag_Unselectable)
                    tab.Flags &= ~TabFlag_Unselectable;
                else
                    data->OpenId = tab.Id;
            }

            titleText(ly, {tab.TitleText, tab.TitleCodePoint});
            EndSelectable();

            const LayoutElementQueryInfo *elm = m_LastItem.Element;
            const GuiInteractionQueryFlags iflags = m_LastItem.InteractionFlags;

            const bool dragSource = iflags & GuiInteractionQueryFlag_DragSource;
            const bool canUndock = tab.Window && !(tab.Window->Flags & GuiWindowFlag_NoUndocking);

            if (dragSource && reorderable)
                tab.Flags |= TabFlag_Unselectable;

            if (dragSource && canUndock && ydragging)
                tab.Window->Flags |= WindowInternalFlag_MustUndock | WindowInternalFlag_MustGrabWhenUndocked;

            if (reorderable && !perm.Permuted && dragSource)
            {
                const LayoutElementQueryInfo *belm = button ? ly->QueryElement(butId) : nullptr;

                const f32 cgap = 0.5f * m_Style[GuiStyle_ChildGap];
                const f32 mpos = nw->WorldMouse[0];

                const f32 pos = elm->Position[0] - cgap;
                const f32 size = elm->Size[0] + (belm ? belm->Size[0] : 0.f) + cgap;

                if (!(tab.Flags & TabFlag_JustPermuted))
                {
                    const u32 lastIndex = order.GetSize() - 1;
                    if (mpos > pos + size)
                    {
                        if (i == lastIndex && canUndock)
                            tab.Window->Flags |=
                                WindowInternalFlag_MustUndock | WindowInternalFlag_MustGrabWhenUndocked;
                        else if (i != lastIndex)
                        {
                            tab.Flags |= TabFlag_JustPermuted;
                            perm.Permuted = true;
                            perm.Order1 = i;
                            perm.Order2 = i + 1;
                        }
                    }
                    else if (mpos < pos)
                    {
                        if (i == 0 && canUndock)
                            tab.Window->Flags |=
                                WindowInternalFlag_MustUndock | WindowInternalFlag_MustGrabWhenUndocked;
                        else if (i != 0)
                        {
                            tab.Flags |= TabFlag_JustPermuted;
                            perm.Permuted = true;
                            perm.Order1 = i;
                            perm.Order2 = i - 1;
                        }
                    }
                }
                else if (mpos <= pos + size && mpos > pos)
                    tab.Flags &= ~TabFlag_JustPermuted;
            }

            if (button && iconButton(butId, getCrossCodePoint(), grow(), getSelectableColor(iflags, opened, sflags), 0,
                                     m_Style[GuiStyle_SelectableRadius], BottomLeft))
            {
                tab.Flags |= TabFlag_RequestClose;
                if (opened)
                    lookForAnotherOpenTab();
            }

            if (button)
                ly->EndPanel();
        }
        PopId();

        if (perm.Permuted)
            std::swap(data->Order[perm.Order1], data->Order[perm.Order2]);

        PopStyleVar(2);

        ly->EndPanel();
    }

    for (Tab &tab : data->Tabs)
        tab.Flags &= ~TabFlag_Enabled;

    if (!(data->Flags & GuiTabBarFlag_NoBottomLine))
        HorizontalLine();
}

bool Gui::beginTab(TabBarData *data, const GuiLabel label, bool *enabled, const GuiTabFlags flags, GuiWindow *window)
{
    const bool forDocking = flags & TabFlag_ForDocking;
    const LayoutId tabId = forDocking ? label.Id : IdFromStack(label.Id);

    u32 idx = data->GetTabById(tabId);
    Layout *ly = m_Active->GetActiveLayout();
    // should be tabId maybe??
    if (!IsCompositeWidget())
        m_LastItem = {label.Id};

    if (idx == TKIT_U32_MAX)
    {
        idx = data->Tabs.GetSize();
        data->Tabs.Append(tabId, window, label.Title.Text, label.Title.CodePoint, flags);
        data->Order.Append(idx);
    }

    Tab &tab = data->Tabs[idx];
    tab.Id = tabId;
    tab.TitleText = label.Title.Text;
    tab.TitleCodePoint = label.Title.CodePoint;

    const bool mustStartOpen = (flags & GuiTabFlag_StartOpen) && data->OpenId == NullLayoutId;
    const bool opened = data->OpenId == tabId || mustStartOpen;
    const bool pushId = !(flags & GuiTabFlag_NoPushId);

    if (mustStartOpen)
        data->OpenId = tabId;

    if (tab.Flags & TabFlag_Enabled)
    {
        if (opened)
        {
            if (pushId)
                PushId(tabId);
            ly->OpenPanel(tabId);
            data->Current = idx;
            return true;
        }
        return false;
    }

    tab.Flags |= flags;
    if (enabled)
    {
        tab.Flags |= TabFlag_DrawCloseButton;
        if (!*enabled)
            return false;

        if (tab.Flags & TabFlag_RequestClose)
        {
            tab.Flags &= ~TabFlag_RequestClose;
            *enabled = false;
        }
    }
    else
        tab.Flags &= ~TabFlag_DrawCloseButton;

    tab.Flags |= TabFlag_Enabled;
    if (data->OpenId != tabId)
        return false;

    if (pushId)
        PushId(tabId);
    TKIT_ASSERT(forDocking == bool(window),
                "[ONYX][GUI] If the _ForDocking tab flag is set, beginTab() must take a non null window");
    ly->BeginPanel(tabId, LyPnPar{.Direction = LayoutDirection_TopToBottom,
                                  .Alignment = TopLeft,
                                  .Sizing = {isAutoResize() ? fit() : grow(), forDocking ? grow() : fit()},
                                  .ChildGap = m_Style[GuiStyle_ChildGap]});

    data->Current = idx;
    return true;
}

void Gui::endTab(TabBarData *data)
{
    if (!(data->Tabs[data->Current].Flags & GuiTabFlag_NoPushId))
        PopId();
    m_Active->GetActiveLayout()->EndPanel();
}

void Gui::beginHorizontalWidget(const LayoutId id, const LySz2 &outerSizing, const LySz2 &innerSizing)
{
    Layout *ly = m_Active->GetActiveLayout();
    ly->BeginPanel(id, LyPnPar{.Alignment = CenterLeft, .Sizing = outerSizing, .ChildGap = m_Style[GuiStyle_ChildGap]});
    if (!IsCompositeWidget())
        m_LastItem = {id};

    ly->BeginPanel(LyPnPar{.Alignment = CenterLeft, .Sizing = innerSizing, .ChildGap = m_Style[GuiStyle_ChildGap]});
}
void Gui::beginHorizontalWidget(const LayoutId id, const f32 normSize)
{
    const bool autoResize = isAutoResize();
    const bool isFloat = m_CurrentPopupDepth != m_Active->PopupDepth;
    const f32 wsize = m_Active->Size[0];
    const f32 effW = isFloat ? TKIT_F32_MAX : (normSize * wsize);

    const f32 mnw = m_Style[GuiStyle_WidgetMinimumWidth];

    const LySz2 outerSizing = {autoResize ? fit(mnw) : grow(), fit()};
    const LySz2 innerSizing = {autoResize ? fit(mnw) : flex(0.f, Math::Max(mnw, effW)), fit()};

    return beginHorizontalWidget(id, outerSizing, innerSizing);
}
void Gui::endHorizontalWidget(const GuiTitle &title)
{
    Layout *ly = m_Active->GetActiveLayout();
    ly->EndPanel();
    titleText(ly, title);
    ly->EndPanel();
}
bool Gui::inputTextBox(char *buf, const u32 capacity, const TKit::StringView hint, const GuiInputFlags flags,
                       const InputConvertInfoFlags cflags)
{
    TKIT_ASSERT(capacity != 0, "[ONYX][GUI] Buffer capacity for text input cannot be zero");
    TextInputInfo &m = m_TextInputInfo;

    Layout *ly = m_Active->GetActiveLayout();
    const u32 bufSize = u32(std::strlen(buf));
    TKIT_ASSERT(bufSize < capacity,
                "[ONYX][GUI] The input character length ({}) must be lower than buffer capacity ({}) as the latter "
                "must to account for the null terminator",
                bufSize, capacity);

    const LayoutId iboxId = IdFromStack("__onyx_id_Input_box");
    const LayoutElementQueryInfo *ibox = ly->QueryElement(iboxId);
    const bool mustConvert = cflags & InputConvertFlag_MustConvert;

    InteractionFlags interFlags = InteractionFlag_ClickedOnMousePress | InteractionFlag_KeepActiveOnRelease |
                                  InteractionFlag_KeepActiveOnPressed | InteractionFlag_ActiveAllowsInteraction |
                                  InteractionFlag_PressedEvenWhenAwayFromHover;
    if (mustConvert)
        interFlags |= InteractionFlag_AllowPressedOnEnter;

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ibox, interFlags);
    const bool pressed = iflags & GuiInteractionQueryFlag_Pressed;
    const bool hovered = iflags & GuiInteractionQueryFlag_Hovered;
    const bool active = iflags & GuiInteractionQueryFlag_Active;

    GuiColor col = GuiColor_InputBackgroundIdle;
    if (active)
        col = GuiColor_InputBackgroundActive;
    else if (hovered)
        col = GuiColor_InputBackgroundHovered;

    ly->BeginPanel(iboxId, LyPnPar{.FillColor = m_Style[col],
                                   .Direction = LayoutDirection_TopToBottom,
                                   .Alignment = CenterLeft,
                                   .Sizing = {grow(), fit()},
                                   .Shape = rect(m_Style[GuiStyle_InputBoxRadius]),
                                   .Padding = m_Style[GuiStyle_WidgetPadding]});

    // This input text box may be a "converted" slider/drag. this means that the first frame (where layout
    // element querying is not available) must be valid in the sense that we need valid queries. boxPos is very
    // important. without it, we cannot auto highlight. so we try this proxy, by trying to get the position of
    // the parent box if thats the case
    // EDIT: this is no longer true! codebase has gone through many changes so now that query trick causes a bug. i wish
    // i knew why :) const LayoutElementQueryInfo *box =
    //     mustConvert ? ly->QueryElement(IdFromStack("__onyx_id_Drag/Slider_hbox")) : ibox;
    const LayoutElementQueryInfo *box = ibox;
    const f32 boxSize = ibox ? (ibox->Size[0] - 2.f * m_Style[GuiStyle_WidgetPadding]) : 0.f;

    const FontInfo &finfo = getFontInfo();
    const f32 fs = m_Style[GuiStyle_FontSize];

    LyTxPar tparams = getTextParams();
    if (pressed || hovered)
        m_Active->Flags |= WindowInternalFlag_InputHovered;

    const bool multiline = flags & GuiInputFlag_MultiLine;
    bool updated = false;
    if ((iflags & GuiInteractionQueryFlag_Active) || mustConvert)
    {
        m_StateFlags |= StateFlag_RequestCaptureKeyboard | StateFlag_WantCaptureKeyboard;

        NativeWindow *nw = m_Active->GetNative();
        const bool ctrl = nw->Window->IsKeyPressed(Graph::Key_LeftControl);
        const bool lshift = nw->Window->IsKeyPressed(Graph::Key_LeftShift);

        TKit::TierString &str = m.InputWidgetBuffer;

        const bool overrideHighlight = cflags & InputConvertFlag_MustOverrideHighlight;
        const bool activated = (iflags & GuiInteractionQueryFlag_Activated) || overrideHighlight;
        if (activated)
        {
            m = {};
            str.Insert(str.end(), buf, buf + bufSize);
            str.Replace("\r\n", "\n");
            str.Replace('\r', '\n');
            if (!multiline)
                str.Replace('\n', ' ');
        }

        const bool undoRedo = !(flags & GuiInputFlag_NoUndoRedo);
        const auto popUndoRedo = [&](TKit::TierArray<TextInputState> &popper, TKit::TierArray<TextInputState> &pusher,
                                     const Graph::Key key) {
            if (undoRedo && ctrl && !popper.IsEmpty() && nw->EventKeys[key])
            {
                const TextInputState &state = popper.GetBack();
                pusher.Append(state);

                m.Cursor = state.Cursor;
                m.Grouping = UndoGrouping_None;
                str = state.Text;
                popper.Pop();
                updated = true;
            }
        };
        popUndoRedo(m.UndoStack, m.RedoStack, Graph::Key_Z);
        popUndoRedo(m.RedoStack, m.UndoStack, Graph::Key_Y);
        struct Line
        {
            f32 Width;
            u32 CharStart;
            u32 CharCount;

            TKit::TierArray<f32> Advances{};
            TKit::TierArray<f32> MidAdvances{};
        };

        TKit::TierArray<Line> lines{};
        TKit::TierArray<u32> byteOffsets{};
        const auto generateLines = [&] {
            lines.Clear();
            byteOffsets.Clear();

            Line current{};
            current.Advances.Append(0.f);
            current.MidAdvances.Append(0.f);

            f32 cumAdv = 0.f;

            u32 charStart = 0;
            u32 lastEndOfLineCharIdx = TKIT_U32_MAX;
            finfo.WalkText(str, [&](const WalkInfo &info) {
                if (info.EndOfLine)
                {
                    Line &l = lines.Append(current);
                    l.Width = fs * info.ComputeWidth();
                    if (lastEndOfLineCharIdx != TKIT_U32_MAX && str[lastEndOfLineCharIdx] == '\n')
                    {
                        ++charStart;
                        // --l.CharCount;
                    }
                    l.CharStart = charStart;
                    charStart += l.CharCount;

                    lastEndOfLineCharIdx = info.CodeIndex;
                    cumAdv = 0.f;
                    current = {};
                    current.Advances.Append(0.f);
                    current.MidAdvances.Append(0.f);
                }
                else
                {
                    const f32 adv = fs * info.Advance;
                    ++current.CharCount;
                    current.MidAdvances.Append(cumAdv + 0.5f * adv);
                    cumAdv += adv;
                    current.Advances.Append(cumAdv);
                }
                byteOffsets.Append(info.CodeIndex == TKIT_U32_MAX ? str.GetSize() : info.CodeIndex);
            });
        };
        generateLines();

        const auto pushUndo = [&](const UndoGrouping group, const bool force = false) {
            if (undoRedo && (force || m.Grouping != group || group == UndoGrouping_None))
            {
                m.Grouping = group;
                m.UndoStack.Append(str, m.Cursor);
                m.RedoStack.Clear();
            }
        };

        const bool escapeEnds = flags & GuiInputFlag_EscapeEndsEdit;
        const bool enterEnds = flags & GuiInputFlag_EnterEndsEdit;
        const bool pressedEnter = nw->EventKeys[Graph::Key_Enter] || nw->EventKeys[Graph::Key_KPEnter];
        if ((escapeEnds && nw->EventKeys[Graph::Key_Escape]) || (enterEnds && pressedEnter))
            m_StateFlags &= ~StateFlag_ActiveIdMustPersist;

        const bool escapeClears = flags & GuiInputFlag_EscapeClearsAll;
        if (escapeClears && nw->EventKeys[Graph::Key_Escape])
        {
            pushUndo(UndoGrouping_None);
            str.Clear();
            updated = true;
            m.Cursor = {};
            generateLines();
        }

        if (nw->EventKeys[Graph::Key_Home])
        {
            if (ctrl)
                m.Cursor.End = {0, 0};
            else
                m.Cursor.End[0] = 0;
            if (!lshift)
                m.Cursor.Start = m.Cursor.End;
        }

        if (nw->EventKeys[Graph::Key_End])
        {
            if (ctrl)
                m.Cursor.End = {lines.GetBack().CharCount, lines.GetSize() - 1};
            m.Cursor.End[0] = lines[m.Cursor.End[1]].CharCount;
            if (!lshift)
                m.Cursor.Start = m.Cursor.End;
        }

        const f32v2 boxPos = box ? (box->Position + m_Style[GuiStyle_WidgetPadding]) : f32v2{0.f};
        const bool clicked = iflags & GuiInteractionQueryFlag_LeftClicked;

        const bool autoSelectAll = flags & GuiInputFlag_AutoSelectAll;

        const f32 cwidth = m_Style[GuiStyle_CursorWidth];
        const bool horScroll = ibox && !(flags & GuiInputFlag_NoHorizontalScroll);
        // const f32 textOffset =
        //     noHorScroll ? 0.f : Math::Min(0.f, boxSize - textWidth - m_Style[GuiStyle_CursorWidth]);

        const auto scrollLeftIfNeeded = [&] {
            if (horScroll)
            {
                const u32v2 &cursor = m.Cursor.Start[0] <= m.Cursor.End[0] ? m.Cursor.Start : m.Cursor.End;
                m.InputTextScroll -= Math::Min(0.f, lines[cursor[1]].Advances[cursor[0]] + m.InputTextScroll);
            }
        };
        const auto scrollRightIfNeeded = [&] {
            if (horScroll)
            {
                const u32v2 &cursor = m.Cursor.Start[0] <= m.Cursor.End[0] ? m.Cursor.End : m.Cursor.Start;
                m.InputTextScroll -=
                    Math::Max(0.f, lines[cursor[1]].Advances[cursor[0]] - boxSize + m.InputTextScroll + cwidth);
            }
        };

        const auto locateCursorChar = [&](u32v2 &cursor, const f32 pixelPos) {
            const u32 lidx = cursor[1];
            const Line &line = lines[lidx];
            const u32 advCount = line.CharCount + 1;
            for (u32 i = 0; i < advCount; ++i)
            {
                const f32 hadv = line.MidAdvances[i];
                if (hadv >= pixelPos)
                {
                    cursor[0] = i == 0 ? 0 : (i - 1);
                    return;
                }
            }
            cursor[0] = line.CharCount;
        };

        const auto xmoveCursor = [&](u32v2 &cursor, i32 diff) {
            const bool left = diff < 0;
            const i32 sign = left ? -1 : 1;

            u32 &lineIdx = cursor[1];
            while (lineIdx < lines.GetSize())
            {
                // always >= 0
                const i32 remaining = left ? cursor[0] : (lines[lineIdx].CharCount - cursor[0]);
                //
                if (remaining >= sign * diff)
                {
                    cursor[0] += diff;
                    return;
                }
                if ((left && lineIdx == 0) || (!left && lineIdx == lines.GetSize() - 1))
                    break;

                // why +1? because the effect of jumping a line also expends a move. this is because in the lines we
                // dont count the \n characters
                diff -= sign * (remaining + 1);
                lineIdx += sign;
                cursor[0] = left ? lines[lineIdx].CharCount : 0;
                if (diff == 0)
                    return;
            }
            cursor[0] = left ? 0 : lines.GetBack().CharCount;
        };

        const auto ymoveCursor = [&](u32v2 &cursor, const i32 diff) {
            const bool up = diff < 0;
            u32 &lineIdx = cursor[1];
            if ((up && lineIdx == 0) || (!up && lineIdx == lines.GetSize() - 1))
                return;

            const f32 refAdv = lines[lineIdx].Advances[cursor[0]];
            lineIdx += diff;
            locateCursorChar(cursor, refAdv);
        };

        if (pressed || clicked)
        {
            m.CursorVisible = true;
            m.CursorBlinkClock.Restart();

            const f32v2 onPress = nw->WorldMouseOnPress - boxPos - f32v2{m.InputTextScroll, 0.f};
            const f32v2 mpos = nw->WorldMouse - boxPos - f32v2{m.InputTextScroll, 0.f};

            const bool mustUseCurrent = !multiline && !clicked && Math::Approximately(mpos, onPress, 1.f);
            const f32v2 pixelStartPos = mustUseCurrent ? lines[m.Cursor.Start[1]].Advances[m.Cursor.Start[0]] : onPress;
            const f32v2 pixelEndPos = mustUseCurrent ? lines[m.Cursor.End[1]].Advances[m.Cursor.End[0]] : mpos;

            const u32 lcount = lines.GetSize();
            m.Cursor = {};

            const auto locateCursorLine = [&](u32 &lineCursor, const f32 pixelPos) {
                for (u32 i = 0; i < lcount; ++i)
                {
                    const f32 halfHeight = fs * f32(i + 1) * finfo.LineHeight;
                    if (halfHeight >= pixelPos)
                    {
                        lineCursor = lcount - i - 1;
                        return;
                    }
                }
                lineCursor = 0;
            };
            locateCursorLine(m.Cursor.Start[1], pixelStartPos[1]);
            locateCursorLine(m.Cursor.End[1], pixelEndPos[1]);

            locateCursorChar(m.Cursor.Start, pixelStartPos[0]);
            locateCursorChar(m.Cursor.End, pixelEndPos[0]);
        }

        // useful when checking whether the start cursor is ahead of the end cursor. we first need to compare the lines,
        // and if they are equal, the chars
        const auto getCursorCompIdx = [&] { return m.Cursor.Start[1] == m.Cursor.End[1] ? 0 : 1; };

        const auto moveCursorWithKeys = [&](const Graph::Key negKey, const auto moveFunc) {
            const bool neg = nw->EventKeys[negKey];
            const u32 compIdx = getCursorCompIdx();
            const i32 hlen = i32(m.Cursor.End[compIdx]) - i32(m.Cursor.Start[compIdx]);

            const i32 diff = neg ? -1 : 1;
            if (!lshift && hlen != 0)
            {
                if (diff * hlen > 0)
                    m.Cursor.Start = m.Cursor.End;
                else
                    m.Cursor.End = m.Cursor.Start;
            }
            else
            {
                moveFunc(m.Cursor.End, diff);
                if (!lshift)
                    moveFunc(m.Cursor.Start, diff);
            }
        };

        bool tripleClick = false;
        bool doubleClick = false;
        if (nw->OverflowReleases == 2 || (activated && autoSelectAll))
        {
            tripleClick = m.CanGetTriples;
            m.CanGetTriples = false;
        }
        else if (nw->OverflowReleases == 1)
        {
            doubleClick = m.CanGetDoubles;
            m.CanGetDoubles = false;
        }
        else
        {
            m.CanGetDoubles = true;
            m.CanGetTriples = true;
        }

        if (ctrl && nw->EventKeys[Graph::Key_A])
        {
            m.Cursor.Start = {0, 0};
            m.Cursor.End = {lines.GetBack().CharCount, lines.GetSize() - 1};
        }
        else if (tripleClick)
        {
            m.Cursor.Start[0] = 0;
            m.Cursor.End[0] = lines[m.Cursor.End[1]].CharCount;
        }
        else if (doubleClick)
        {
            const u32 lidx = m.Cursor.End[1]; // really doesnt matter much start or end
            const Line &line = lines[lidx];

            u32 &cstart = m.Cursor.Start[0];
            u32 &cend = m.Cursor.End[0];
            if (cend != 0)
            {
                u32 start = line.CharStart + cend;
                while (start != 0 && str[start - 1] != ' ' && str[start - 1] != '\n')
                    --start;
                cstart = start - line.CharStart;
            }
            if (cend != line.CharCount)
            {
                u32 end = line.CharStart + cend;
                while (end != str.GetSize() && str[end] != ' ' && str[end] != '\n')
                    ++end;
                cend = end - line.CharStart;
            }
        }
        else if (nw->EventKeys[Graph::Key_Left] || nw->EventKeys[Graph::Key_Right])
            moveCursorWithKeys(Graph::Key_Left, xmoveCursor);
        else if (nw->EventKeys[Graph::Key_Up] || nw->EventKeys[Graph::Key_Down])
            moveCursorWithKeys(Graph::Key_Up, ymoveCursor);

        const u32 compIdx = getCursorCompIdx();
        const bool hasHighlight = m.Cursor.Start != m.Cursor.End;
        const bool negSel = m.Cursor.Start[compIdx] > m.Cursor.End[compIdx];

        // these are global, indices to str array

        const bool useHint = str.IsEmpty() && !hint.IsEmpty();
        u32v2 &cursorStart = negSel ? m.Cursor.End : m.Cursor.Start;
        u32v2 &cursorEnd = negSel ? m.Cursor.Start : m.Cursor.End;
        for (u32 i = 0; i < lines.GetSize(); ++i)
        {
            const Line &line = lines[i];

            u32 lineSelStart;
            u32 lineSelEnd;

            const bool onEndCursor = i == m.Cursor.End[1];
            bool lineHasHighlight = hasHighlight;
            // why the + i on the selStart and selEnd? line ranges dont include the \n char. each line we are missing an
            // actual character from str. 0 for first line, 1 for the second etc. so we adjust selStart and selEnd
            // exactly when the start and end cursor match
            if (i == cursorStart[1])
                lineSelStart = cursorStart[0];
            else if (i < cursorStart[1])
                lineHasHighlight = false;
            else
                lineSelStart = 0;

            if (i == cursorEnd[1])
                lineSelEnd = cursorEnd[0];
            else if (i < cursorEnd[1])
                lineSelEnd = line.CharCount;
            else
                lineHasHighlight = false;

            tparams.Offset[0] = ofix(m.InputTextScroll);
            ly->BeginPanel(LyPnPar{.Sizing = {grow(), fit()}});
            if (useHint)
            {
                tparams.FillColor.rgba[3] = m_Style[GuiStyle_HintOpacity];
                // tparams.FillColor *= m_Style[GuiStyle_HintOpacity];
                ly->Text(hint, tparams);
            }
            else
                ly->Text(str.SubString(byteOffsets[line.CharStart], byteOffsets[line.CharCount]), tparams);

            // the 0.1f is because some rounding errors clipping the cursor against the left edge of the input
            // box
            f32 cursorOffset = m.InputTextScroll;
            if (onEndCursor)
            {
                // bc of layout solving, cursor is gonna be offsetted by the text. we have to work out how much to
                // "bring it back", that is, if cursor is in front of the first char (advance == 0), we need to offset
                // it by -textWidth. same goes for highlight

                cursorOffset += line.Advances[m.Cursor.End[0]] - line.Width;
                if (useHint)
                    cursorOffset -= fs * finfo.ComputeTextWidth(hint);

                const bool blink = flags & GuiInputFlag_CursorBlink;
                const bool visible = !blink || m.CursorVisible;
                if (m.CursorBlinkClock.GetElapsed().AsSeconds() >= 1.f / m_Style[GuiStyle_CursorBlinkFrequency])
                {
                    m.CursorVisible = !m.CursorVisible;
                    m.CursorBlinkClock.Restart();
                }

                ly->Panel(
                    LyPnPar{.FillColor = visible ? Color{m_Style[GuiColor_InputCursor], m_Style[GuiStyle_CursorOpacity]}
                                                 : Color_Transparent,
                            .Sizing = {sfix(cwidth), grow()},
                            .SelfOffset = ofix({cursorOffset, 0.f})});
            }
            else if (negSel)
                cursorOffset -= line.Width;

            if (lineHasHighlight)
            {
                f32 hLen;
                if (line.CharCount == 0)
                    hLen = fs * finfo.GetGlyphData(' ')->Advance;
                else
                    hLen = line.Advances[lineSelEnd] - line.Advances[lineSelStart];

                f32 hoffset = (negSel || line.CharCount == 0) ? cursorOffset : (cursorOffset - hLen);
                if (onEndCursor)
                    hoffset -= cwidth;

                ly->Panel(LyPnPar{.FillColor = Color{m_Style[GuiColor_InputHighlight], 0.4f},
                                  .Sizing = {sfix(hLen), grow()},
                                  .SelfOffset = ofix({hoffset, 0.f})});
            }
            ly->EndPanel();
        }

        u32 selStart = lines[cursorStart[1]].CharStart + cursorStart[0];
        u32 selEnd = lines[cursorEnd[1]].CharStart + cursorEnd[0];

        const u32 toRemoveBegin = hasHighlight ? selStart : (selStart - 1);
        const u32 toRemoveEnd = selEnd;

        const auto copyToClipboard = [&] {
            const TKit::StackString clipboard{str.begin() + byteOffsets[toRemoveBegin],
                                              str.begin() + byteOffsets[toRemoveEnd]};
            Graph::SetClipboard(clipboard.CString());
        };

        const auto pasteFromClipboard = [&] {
            const char *cp = Graph::GetClipboard();
            // could maybe append one by one, as that = operator is constructing a TKit::TierString temp
            if (cp && cp[0])
            {
                nw->TextInput = cp;
                nw->TextInput.Replace("\r\n", "\n");
                nw->TextInput.Replace('\r', '\n');
                if (!multiline)
                    nw->TextInput.Replace('\n', ' ');
            }
        };

        if (ctrl && nw->EventKeys[Graph::Key_V])
            pasteFromClipboard();

        if (!str.IsEmpty())
        {
            bool cut = false;
            if (hasHighlight && ctrl && (nw->EventKeys[Graph::Key_C] || nw->EventKeys[Graph::Key_X]))
            {
                copyToClipboard();
                cut = nw->EventKeys[Graph::Key_X];
            }

            const bool backSpace = nw->EventKeys[Graph::Key_Backspace];
            const bool del = nw->EventKeys[Graph::Key_Delete];
            const auto eraseRange = [&](const u32 begin, const u32 end, const UndoGrouping group,
                                        const bool shiftCursor) {
                pushUndo(group);

                updated = true;
                str.RemoveOrdered(str.begin() + byteOffsets[begin], str.begin() + byteOffsets[end]);

                if (shiftCursor)
                {
                    const u32 removeCount = end - begin;
                    if (!hasHighlight || negSel)
                        xmoveCursor(m.Cursor.Start, -i32(removeCount));
                    if (!hasHighlight || !negSel)
                        xmoveCursor(m.Cursor.End, -i32(removeCount));
                }
                generateLines();
                selEnd = toRemoveBegin;
            };
            // when at the start of the string, toRemoveBegin is u32 max, and so backspace cannot go through. however,
            // del does. and precisely, adding 1 to u32 max brings us back to 0
            const bool legalBackRemove = toRemoveBegin < toRemoveEnd;
            const bool singleBackRemove = backSpace || cut;
            const bool highlightRemove = hasHighlight && (del || !nw->TextInput.IsEmpty());

            const bool legalForwRemove = toRemoveEnd < str.GetSize();
            const bool singleForwRemove = del;
            if (legalBackRemove && (singleBackRemove || highlightRemove))
                eraseRange(toRemoveBegin, toRemoveEnd, singleBackRemove ? UndoGrouping_Backspace : UndoGrouping_None,
                           true);
            else if (legalForwRemove && singleForwRemove)
                eraseRange(toRemoveBegin + 1, toRemoveEnd + 1, UndoGrouping_Delete, false);
        }

        if (multiline && pressedEnter)
            nw->TextInput.Append('\n');

        const u32 insertionsLeft = capacity - 1 - str.GetSize();
        const u32 insertions = Math::Min(nw->TextInput.GetSize(), insertionsLeft);

        if (insertions != 0)
        {
            pushUndo(UndoGrouping_Typing, nw->TextInput.Contains(' ') || nw->TextInput.Contains('\n'));
            for (u32 i = 0; i < insertions; ++i)
                str.Insert(str.begin() + byteOffsets[selEnd] + i, nw->TextInput[i]);
            updated = true;
            generateLines();
            xmoveCursor(m.Cursor.Start, insertions);
            xmoveCursor(m.Cursor.End, insertions);
        }

        const bool enterCommits = !multiline && (flags & GuiInputFlag_EnterCommitsBuffer);
        if (enterCommits)
            updated = pressedEnter;
        if (updated)
        {
            // copy the new string into the buffer and we are done :)
            for (u32 i = 0; i < str.GetSize(); ++i)
                buf[i] = str[i];

            buf[str.GetSize()] = '\0';
        }

        if (!enterCommits)
        {
            const bool enterTrue = flags & GuiInputFlag_EnterReturnsTrue;
            if (enterTrue)
                updated = pressedEnter;
        }
        scrollLeftIfNeeded();
        scrollRightIfNeeded();
    }
    else
    {
        const bool elide = flags & GuiInputFlag_ElideLeft;
        const f32 textOffset =
            elide ? Math::Min(0.f, boxSize - fs * finfo.ComputeTextWidth(buf) - m_Style[GuiStyle_CursorWidth]) : 0.f;
        const bool useHint = bufSize == 0 && !hint.IsEmpty();

        tparams.Offset[0] = ofix(textOffset);
        // note that to draw this text, we are not looping over the lines. we are letting the draw itself use the \n
        // characters to create the lines themselves
        if (useHint)
        {
            tparams.FillColor.rgba[3] = m_Style[GuiStyle_HintOpacity];
            // tparams.FillColor *= m_Style[GuiStyle_HintOpacity];
            ly->Text(hint, tparams);
        }
        else if (multiline)
            ly->Text(buf, tparams);
        else
        {
            TKit::StackString str = buf;
            str.Replace('\n', ' ');
            ly->Text(str, tparams);
        }
    }

    ly->EndPanel();

    return updated;
}

/////////////////////////////////////////////
/// END WIDGETS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// DISPLAY
/////////////////////////////////////////////

void Gui::TextRaw(const LayoutTextMode mode, const TKit::StringView text)
{
    LyTxPar params = getTextParams();
    params.Mode = mode;

    Layout *ly = m_Active->GetActiveLayout();
    const bool hasId = m_NextItem.Flags & NextItemFlag_HasTextId;
    const LayoutId id = hasId ? m_NextItem.TextId : LayoutId{NullLayoutId};
    ly->Text(id, text, params);
    if (hasId)
        m_LastItem = {id};
    m_NextItem.Flags = 0;
}
void Gui::TextIconRaw(const CodePoint icon, const LayoutTextMode mode, const TKit::StringView text)
{
    PushPanel(LayoutDirection_LeftToRight);

    Layout *ly = m_Active->GetActiveLayout();
    ly->Unicode(NullLayoutId, icon, getUnicodeParams());
    TextRaw(mode, text);
    PopPanel();
}

bool Gui::BeginDisabled(const bool enabled)
{
    m_DisabledStack.Append(m_Style[GuiStyle_Alpha], u32(enabled));
    if (enabled)
    {
        ++m_DisabledDepth;
        m_Style.Variables[GuiStyle_Alpha] *= m_Style[GuiStyle_DisabledAlpha];
    }
    return enabled;
}
void Gui::EndDisabled()
{
    const DisableInfo &dinfo = m_DisabledStack.GetBack();
    m_Style.Variables[GuiStyle_Alpha] = dinfo.Alpha;
    m_DisabledDepth -= dinfo.Depth;

    m_DisabledStack.Pop();
}

bool Gui::BeginReadOnly(const bool enabled)
{
    m_ReadOnlyStack.Append(u32(enabled));
    m_ReadOnlyDepth += enabled;
    return enabled;
}
void Gui::EndReadOnly()
{
    m_ReadOnlyDepth -= m_ReadOnlyStack.GetBack();
    m_ReadOnlyStack.Pop();
}

/////////////////////////////////////////////
/// END DISPLAY
/////////////////////////////////////////////

/////////////////////////////////////////////
/// POPUPS
/////////////////////////////////////////////

void Gui::OpenPopup(const LayoutId id)
{
    if ((m_StateFlags & StateFlag_MainMenuBarActive) || (m_Active->Flags & WindowInternalFlag_MenuBarOpened))
        m_PopupToOpenFromMenuBar = id;
    else
        openPopup(id);
}

void Gui::CloseCurrentPopup()
{
    TKIT_ASSERT(m_CurrentPopupDepth != 0, "[ONYX][GUI] CloseCurrentPopup() can only be called inside an active popup");
    closePopup(m_CurrentPopupDepth - 1);
}
void Gui::CloseChildPopup()
{
    closePopup(m_CurrentPopupDepth);
}
void Gui::CollapsePopups()
{
    closePopup(0);
}

bool Gui::BeginPopup(const GuiLabel label, const GuiWindowFlags flags)
{
    const LayoutId id = (flags & GuiWindowFlag_MergeIdWithStack) ? IdFromStack(label.Id) : label.Id;
    if (m_CurrentPopupDepth == m_PopupStack.GetSize() || m_PopupStack[m_CurrentPopupDepth] != id)
    {
        m_WidgetStates[id] = 0;
        m_NextWindow.Flags = 0;
        return false;
    }

    ++m_CurrentPopupDepth;
    if (getWidgetState(id) == 0)
    {
        GuiWindow *win = getOrCreateGuiWindow(id);
        if (!(win->Flags & WindowInternalFlag_OwnsNative))
            // we dont handle size because BeginWindow does that for us
            win->Native = m_Active->GetNative();

        if (!(flags & GuiWindowFlag_PopupDoNotPlaceAtMouse))
            win->SetActivePosition(win->ToScreen(
                computeMouseAlignedPosition(win->Native, win->Size, !(flags & GuiWindowFlag_NoPromotion))));
    }
    m_WidgetStates[id] = WidgetStateFlag_Opened;
    return BeginWindow(label, flags | GuiWindowFlag_NoCollapse | WindowInternalFlag_Popup | GuiWindowFlag_NoDocking |
                                  GuiWindowFlag_BringToTop);
}

void Gui::EndPopup()
{
    --m_CurrentPopupDepth;
    EndWindow();
}
bool Gui::BeginDropDown(const GuiLabel label, const TKit::StringView preview, const GuiDropDownFlags flags)
{
    Layout *ly = m_Active->GetActiveLayout();
    beginHorizontalWidget(PushId(label.Id), 1.f);

    const LayoutId id = IdFromStack("__onyx_id__Drop_down_box");
    const LayoutElementQueryInfo *elm = ly->QueryElement(id);
    GuiColor boxCol = GuiColor_DropDownIdle;

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(elm, InteractionFlag_LeftClickOpensPopup);

    if (iflags & GuiInteractionQueryFlag_Pressed)
        boxCol = GuiColor_DropDownPressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        boxCol = GuiColor_DropDownHovered;

    const bool hasPreview = !(flags & GuiDropDownFlag_NoPreview);
    const f32 padding = m_Style[GuiStyle_WidgetPadding];

    const f32 maxWidth = m_CurrentPopupDepth == 0 ? (0.5f * m_Active->Size[0]) : TKIT_F32_MAX;
    ly->BeginPanel(id,
                   LyPnPar{.FillColor = m_Style[boxCol],
                           .Alignment = CenterLeft,
                           .Sizing = {flex(0.f, maxWidth), hasPreview ? fit() : sfix(getLineHeight() + 2.f * padding)},
                           .Shape = rect(m_Style[GuiStyle_DropDownRadius])});

    if (hasPreview)
    {
        ly->BeginPanel(
            LyPnPar{.Alignment = CenterLeft, .Sizing = {grow(), fit()}, .Padding = m_Style[GuiStyle_WidgetPadding]});

        ly->Text(preview, getTextParams());
        ly->EndPanel();
    }

    // ly->Panel(IdFromStack("__onyx_id_Push"), LyPnPar{.Sizing = grow()});

    const bool dropDownActive = iflags & GuiInteractionQueryFlag_PopupOpen;
    if (!(flags & GuiDropDownFlag_NoArrowButton))
    {
        GuiColor buttonCol = dropDownActive ? GuiColor_DropDownButton : GuiColor_DropDownHovered;
        // the button closes the box on the right, so it rounds like it. with a preview to its left, its left corners
        // stay square
        const f32 radius = m_Style[GuiStyle_DropDownRadius];
        ly->BeginPanel(LyPnPar{.FillColor = hasPreview ? Color_Transparent : m_Style[buttonCol],
                               .Alignment = Center,
                               .Sizing = {sfix(m_Style[GuiStyle_IconWidth]), flex()},
                               .Shape = rect(radius)});
        if (hasPreview)
            fillRoundedExcept(ly, m_Style[buttonCol], radius, CenterLeft);
        ly->Unicode(NullLayoutId, getArrowDownCodePoint(), getUnicodeParams());
        ly->EndPanel();
    }

    if (dropDownActive)
    {
        endHorizontalWidget(label.Title);

        const LayoutId did = IdFromStack("__onyx_id_Drop_down");
        const LayoutElementQueryInfo *delm = ly->QueryElement(did);
        const f32 csize = delm ? delm->Size[1] : 0.f;

        const f32 ppos = elm->Position[1];
        const f32 psize = elm->Size[0];

        const bool tight = flags & GuiDropDownFlag_Tight;
        // a tight popup still keeps its contents inside its rounded corners: inset by the difference between its
        // radius and the selectables', their corners run parallel to the popup's
        const f32 tightPadding =
            Math::Max(m_Style[GuiStyle_DropDownPopupRadius] - m_Style[GuiStyle_SelectableRadius], 0.f);

        const f32v4 borders = getWorldEffectiveBorders();
        const f32 bborder = borders[3];

        const bool surpasses = (ppos - csize) < bborder;
        const LyAlg2 att = {Alignment_Left, surpasses ? Alignment_Top : Alignment_Bottom};
        const LyAlg2 alg = surpasses ? BottomLeft : TopLeft;

        ly->BeginPanel(did, LyPnPar{.FillColor = m_Style[GuiColor_PopupBackground],
                                    .Direction = LayoutDirection_TopToBottom,
                                    .Alignment = TopLeft,
                                    .Sizing = {fit(psize), fit()},
                                    .Shape = rect(m_Style[GuiStyle_DropDownPopupRadius]),
                                    .Floating = {.Enable = true, .Attachment = att, .Alignment = alg},
                                    .Padding = tight ? tightPadding : m_Style[GuiStyle_WidgetPadding]});

        const f32 height = (flags & GuiDropDownFlag_HeightSmall) ? m_Style[GuiStyle_DropDownHeightSmall]
                                                                 : m_Style[GuiStyle_DropDownHeightRegular];
        const bool largest = flags & GuiDropDownFlag_HeightLargest;

        const LayoutId sid = IdFromStack("__onyx_id_Scroll");
        const LySz2 osizing = flex();
        const LySz2 csizing = {flex(), largest ? fit() : fit(0.f, height)};
        const f32 cgap = tight ? 0.f : m_Style[GuiStyle_ChildGap];

        ++m_CurrentPopupDepth;
        PushStyleVar(GuiStyle_ScrollBarGap, 0.f);
        beginScroll({.Id = sid,
                     .OuterSizing = osizing,
                     .ContentSizing = csizing,
                     .ContentPadding = 0.f,
                     .ChildGap = cgap,
                     .Flags = GuiScrollFlag_NoBackground});

        // we set an interaction status to the dropdown so that it can register inputs and collapse/persist popups
        queryAndSetInteraction(delm, InteractionFlag_DoNotSetPressedId | InteractionFlag_DoNotSetActiveId |
                                         InteractionFlag_DoNotSetLastItem);
        return true;
    }
    endHorizontalWidget(label.Title);
    ly->EndPanel();
    PopId();
    return false;
}

void Gui::closePopup(const u32 depth)
{
    m_StateFlags |= StateFlag_PopupProtectionForbidden | StateFlag_MustCollapsePopups;
    m_PopupCollapseDepth = depth;
    // this means only the topmost modal can be collapsed
    m_ModalCollapseDepth = Math::Min(m_ModalCollapseDepth, depth);
    m_WidgetStates[m_Active->MenuBarId] = 0;
}
void Gui::requestCollapsePopups()
{
    m_StateFlags |= StateFlag_MustCollapsePopups;
    m_PopupCollapseDepth = 0;
}
static f32v2 getMonitorSize()
{
    return f32v2{Graph::Monitor_GetVideoMode(Graph::Monitor_GetPrimary()).Size};
}
f32v2 Gui::computeMouseAlignedPosition(const NativeWindow *win, const f32v2 &size, const bool allowPromotions) const
{
    const f32 toffset = m_Style[GuiStyle_TooltipOffset];
    const f32v2 offset = f32v2{toffset, -2.f * toffset};

    f32v2 pos = win->WorldMouse + offset;
    const bool windowPromotions = allowPromotions && (Flags & GuiFlag_WindowPromotions);

    const f32v2 br = windowPromotions ? win->ToWorld(getMonitorSize()) : win->WorldBottomRightBorder;
    const f32 rt = win->WorldMouse[0] + offset[0] + size[0];
    const f32 rb = win->WorldMouse[1] + offset[1] - size[1];
    if (rt > br[0])
        pos[0] -= rt - br[0];
    if (rb < br[1])
        pos[1] -= rb - br[1];

    return pos;
}

/////////////////////////////////////////////
/// END POPUPS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// TOOLTIPS
/////////////////////////////////////////////
void Gui::BeginTooltip(const GuiTooltipFlags flags)
{
    m_LastItemTooltipBackup = m_LastItem;
    if (flags & GuiTooltipFlag_Reset)
        trashTooltip();

    const LayoutId id = "__onyx_id_Tooltip";
    GuiWindow *parent = m_Active;

    m_Active = getOrCreateGuiWindow(id);
    m_Active->Flags |= GuiWindowFlag_AutoResize;

    PushId(id);

    m_Tooltip = m_Active;
    m_WindowStack.Append(m_Active);

    if (m_Active->Flags & WindowInternalFlag_Active)
        return;

    m_Active->Flags |= WindowInternalFlag_Active;
    m_Active->Flags |= GuiWindowFlag_NoDocking;

    Layout *ly = m_Active->GetActiveLayout();

    const LayoutElementQueryInfo *elm = ly->QueryElement(id);

    const f32v2 size = elm ? elm->Size : m_Active->Size;

    const bool ownsNative = m_Active->Flags & WindowInternalFlag_OwnsNative;
    NativeWindow *pnw = parent->GetNative();
    if (!ownsNative)
        m_Active->Native = pnw;

    const bool noProm = flags & GuiTooltipFlag_NoPromotion;
    if (noProm)
        m_Active->Flags |= GuiWindowFlag_NoPromotion;

    const f32v2 pos = computeMouseAlignedPosition(pnw, size, !noProm);
    if (Flags & GuiFlag_WindowPromotions)
    {
        // we dont care about the window's actual position (as the tooltip is just visually driven, there is no active
        // interaction for which we would need to store its position) EXCEPT when multi window is involved. thats why we
        // only set the position here

        const f32v2 scpos = parent->ToScreen(pos);
        const bool parentOwns = parent->Flags & WindowInternalFlag_OwnsNative;
        if (ownsNative)
            m_Active->GetNative()->ScreenPos = parentOwns ? scpos : (pnw->ScreenPos + scpos);
        else
            m_Active->ScreenPos = parentOwns ? (scpos - pnw->ScreenPos) : scpos;

        if (!Math::Approximately(m_Active->Size, size, 1.f))
        {
            m_Active->Size = size;
            if (ownsNative)
                m_Active->Flags |= WindowInternalFlag_WantUpdateSize;
        }
    }

    ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[GuiColor_WindowBorderIdle],
                               .Sizing = fit(),
                               .SelfOffset = ofix(ownsNative ? m_Active->GetNative()->GetWorldTopLeft() : pos),
                               .Shape = rect(m_Style[GuiStyle_TooltipRadius]),
                               .Padding = m_Style[GuiStyle_TooltipPadding]});

    ly->BeginPanel(LyPnPar{.FillColor = m_Style[GuiColor_WindowBackgroundExpanded],
                           .Direction = LayoutDirection_TopToBottom,
                           .Alignment = TopLeft,
                           .Sizing = fit(),
                           .Shape = rect(m_Style[GuiStyle_TooltipRadius]),
                           .Padding = m_Style[GuiStyle_ContentAreaPadding],
                           .ChildGap = m_Style[GuiStyle_ChildGap]});
}

bool Gui::BeginItemTooltip(const GuiFocusFlags flags)
{
    if (!IsItemHovered(flags))
        return false;

    BeginTooltip(GuiTooltipFlag_Reset);
    return true;
}

void Gui::EndTooltip()
{
    PopId();
    popWindowStack();
    m_LastItem = m_LastItemTooltipBackup;
}

void Gui::trashTooltip()
{
    if (!m_Tooltip)
        return;
    m_Tooltip->Layout->Reset();

    if (m_Tooltip->Flags & WindowInternalFlag_OwnsNative)
        removeNativeWindow(m_Tooltip->Native);

    if (m_Tooltip->Flags & WindowInternalFlag_Active)
        m_Tooltip->Flags |= WindowInternalFlag_ActiveLastFrame;
    else
        m_Tooltip->Flags &= ~WindowInternalFlag_ActiveLastFrame;

    m_Tooltip->Flags &= ~(WindowInternalFlag_Active | WindowInternalFlag_OwnsNative);
    m_Tooltip->Native = getMainNativeWindow();
    m_Tooltip = nullptr;
}
void Gui::resetTooltip()
{
    if (!m_Tooltip)
        return;
    m_Tooltip->Layout->Reset();
    if (m_Tooltip->Flags & WindowInternalFlag_Active)
        m_Tooltip->Flags |= WindowInternalFlag_ActiveLastFrame;
    else
        m_Tooltip->Flags &= ~WindowInternalFlag_ActiveLastFrame;
    m_Tooltip->Flags &= ~WindowInternalFlag_Active;
    m_Tooltip = nullptr;
}

/////////////////////////////////////////////
/// END TOOLTIPS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// LAYOUT
/////////////////////////////////////////////

void Gui::BeginScroll(const GuiLabel label, const f32v2 &maxSize, const GuiScrollFlags flags)
{
    const LayoutId id = PushId(label.Id);
    const bool autoResize = isAutoResize();

    const f32 padding = m_Style[GuiStyle_ContentAreaPadding];

    const bool borders = flags & GuiScrollFlag_Borders;
    const bool tight = flags & GuiScrollFlag_Tight;
    const bool flexWidth = flags & GuiScrollFlag_FlexWidth;

    LySz2 outer;
    LySz2 content;
    const f32 omw = maxSize[0] == TKIT_F32_MAX ? TKIT_F32_MAX : (maxSize[0] + 2.f * padding);
    if (autoResize)
    {
        outer[0] = flexWidth ? flex() : fit();
        content[0] = flexWidth ? flex(0.f, maxSize[0]) : fit(0.f, maxSize[0]);
    }
    else
    {
        outer[0] = flexWidth ? flex(0.f, omw) : grow(0.f, omw);
        content[0] = flexWidth ? flex(0.f, maxSize[0]) : grow(0.f, maxSize[0]);
    }

    outer[1] = fit();
    content[1] = fit(0.f, maxSize[1]);

    Layout *ly = m_Active->GetActiveLayout();
    ly->BeginPanel(LyPnPar{.FillColor = borders ? m_Style[GuiColor_ScrollAreaBorders] : Color_Transparent,
                           .Direction = LayoutDirection_TopToBottom,
                           .Alignment = CenterLeft,
                           .Sizing = outer,
                           .Shape = rect(m_Style[GuiStyle_ScrollAreaBorderRadius]),
                           .Padding = borders ? padding : 0.f});

    if (flags & GuiScrollFlag_Title)
        titleText(ly, label.Title);

    const LayoutId scid = beginScroll({.Id = id,
                                       .OuterSizing = outer,
                                       .ContentSizing = content,
                                       .ContentPadding = tight ? 0.f : padding,
                                       .ChildGap = tight ? 0.f : m_Style[GuiStyle_ChildGap],
                                       .Flags = flags});
    m_LastItem = {scid};
}
void Gui::HorizontalSeparator(const TKit::StringView title)
{
    Layout *ly = m_Active->GetActiveLayout();
    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_LeftToRight,
                           .Alignment = CenterLeft,
                           .Sizing = {flex(), fit()},
                           .ChildGap = m_Style[GuiStyle_ChildGap]});

    const f32 textOffset = m_Style[GuiStyle_SeparatorTextOffset];
    const f32 width = m_Style[GuiStyle_LineWidth];

    ly->Panel(LyPnPar{.FillColor = m_Style[GuiColor_Line], .Sizing = sfix({textOffset, width}), .Shape = rect(width)});

    ly->Text(title, getTextParams());
    ly->Panel(
        LyPnPar{.FillColor = m_Style[GuiColor_Line], .Sizing = {grow(textOffset), sfix(width)}, .Shape = rect(width)});
    ly->EndPanel();
}

void Gui::PushCompositeWidget()
{
    if (!IsCompositeWidget())
        m_LastItem.Element = m_Active->GetActiveLayout()->QueryElement(m_LastItem.Id);
    m_StateFlags |= StateFlag_CompositeWidget;
    ++m_CompositeWidgetCounter;
}
void Gui::PopCompositeWidget()
{
    if (--m_CompositeWidgetCounter == 0)
        m_StateFlags &= ~StateFlag_CompositeWidget;
}
bool Gui::IsCompositeWidget() const
{
    return m_StateFlags & StateFlag_CompositeWidget;
}

bool Gui::PushTree(const GuiLabel label, const GuiTreeFlags flags)
{
    const LayoutId id = PushId(label.Id);
    Layout *ly = m_Active->GetActiveLayout();
    const bool framed = flags & GuiTreeFlag_Framed;
    if (!IsCompositeWidget())
        m_LastItem = {id};

    GuiColor col = framed ? GuiColor_TreeIdle : GuiColor_None;

    const GuiInteractionQueryFlags iflags = queryAndSetInteraction(ly->QueryElement(id));
    if (iflags & GuiInteractionQueryFlag_Pressed)
        col = GuiColor_TreePressed;
    else if (iflags & GuiInteractionQueryFlag_Hovered)
        col = GuiColor_TreeHovered;

    const bool horScroll = m_Active->Flags & GuiWindowFlag_HorizontalScroll;
    const bool autoResize = isAutoResize();
    const LySz growOrFlex = (horScroll || autoResize) ? flex() : grow();

    const bool spanLabel = flags & GuiTreeFlag_SpanLabelWidth;
    const LySz2 sizing = {spanLabel ? fit() : growOrFlex, fit()};

    // NOTE(Isma): we add this extra panel because outer panel (the one existing before this widget was called) may have
    // a direction that is not TopToBottom, which breaks this widget layout. this however is a pretty late addition and
    // may break stuff!! i hope not
    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom,
                           .Alignment = TopLeft,
                           .Sizing = sizing,
                           .ChildGap = m_Style[GuiStyle_ChildGap]});

    ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[col],
                               .Alignment = CenterLeft,
                               .Sizing = sizing,
                               .Shape = rect(m_Style[GuiStyle_TreeRadius]),
                               .Padding = m_Style[GuiStyle_HeaderPadding],
                               .ChildGap = m_Style[GuiStyle_ChildGap]});

    const bool startOpen = flags & GuiTreeFlag_StartOpen;
    const bool opened = checkWidgetState(id, WidgetStateFlag_Opened, startOpen ? WidgetStateFlag_Opened : 0);

    const LayoutId buttonId = IdFromStack("__onyx_id_Tree_collapse");
    ly->BeginPanel(buttonId, LyPnPar{.Alignment = Center, .Sizing = {sfix(m_Style[GuiStyle_IconWidth]), fit()}});

    bool toggleOpen = iflags & GuiInteractionQueryFlag_LeftClicked;
    if (toggleOpen)
    {
        const bool onArrow = flags & GuiTreeFlag_ToggleOnArrow;
        const bool onDoubleClick = !opened && (flags & GuiTreeFlag_OpenOnDoubleClick);
        const bool doubleClicked = iflags & GuiInteractionQueryFlag_DoubleClicked;
        const NativeWindow *nw = m_Active->GetNative();
        if (onArrow)
            toggleOpen = ly->IsHovered(buttonId, nw->WorldMouse) || (onDoubleClick && doubleClicked);
        else if (onDoubleClick)
            toggleOpen = doubleClicked;
    }

    const CodePoint code = opened ? getArrowDownCodePoint() : getArrowRightCodePoint();
    ly->Unicode(NullLayoutId, code, getUnicodeParams());

    ly->EndPanel();

    titleText(ly, label.Title);
    ly->EndPanel();

    if (toggleOpen)
        toggleWidgetState(id, WidgetStateFlag_Opened);

    if (!opened)
    {
        ly->EndPanel();
        PopId();
        return false;
    }

    const bool indent = !(flags & GuiTreeFlag_NoIndent);

    const FontInfo &finfo = getFontInfo();
    const f32 fs = m_Style[GuiStyle_FontSize];

    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_LeftToRight, .Alignment = TopLeft, .Sizing = sizing});

    if (indent)
    {
        const f32 iconWidth =
            Math::Max(fs * finfo.GetGlyphData(getArrowDownCodePoint())->Advance, m_Style[GuiStyle_IconWidth]);
        const f32 treeIndent = iconWidth + 2.f * m_Style[GuiStyle_HeaderPadding];

        ly->BeginPanel(LyPnPar{
            .Direction = LayoutDirection_TopToBottom, .Alignment = Center, .Sizing = {sfix(treeIndent), flex()}});

        if (flags & GuiTreeFlag_DrawLines)
            VerticalLine();

        ly->EndPanel();
    }

    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom,
                           .Alignment = TopLeft,
                           .Sizing = sizing,
                           .ChildGap = m_Style[GuiStyle_ChildGap]});

    return true;
}
LayoutId Gui::beginScroll(const ScrollParameterSpecs &specs)
{
    Layout *ly = m_Active->GetActiveLayout();
    ScrollInfo &sinfo = m_Scrollables[specs.Id];
    sinfo.Flags = specs.Flags;

    const bool noHeader = m_Active->Flags & GuiWindowFlag_NoHeaderBar;
    const bool collapsed = !noHeader && m_Active->HeaderIcon == getArrowRightCodePoint();
    const bool drawBar = !(specs.Flags & GuiScrollFlag_NoScrollBar);

    const bool borders = specs.Flags & GuiScrollFlag_Borders;
    const f32 cpadding = m_Style[GuiStyle_ContentAreaPadding];
    const bool bckg = !(specs.Flags & GuiScrollFlag_NoBackground);
    ly->BeginPanel(specs.Id, LyPnPar{.FillColor = bckg ? m_Style[GuiColor_WindowBackgroundExpanded] : Color_Transparent,
                                     .Direction = LayoutDirection_BottomToTop,
                                     .Alignment = TopLeft,
                                     .Sizing = specs.OuterSizing,
                                     .Shape = rect(m_Style[GuiStyle_ScrollAreaBorderRadius]),
                                     .Padding = borders ? cpadding : 0.f,
                                     .ChildGap = m_Style[GuiStyle_ScrollBarGap]});

    const LayoutId contentId = IdFromStack("__onyx_id_Content_area");
    bool appendStack = false;
    if (!collapsed && (specs.Flags & GuiScrollFlag_HorizontalScroll))
        appendStack |= performScroll(contentId, sinfo.Horizontal, LayoutAxis_Horizontal, specs.ContentPadding, drawBar);

    ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_RightToLeft,
                           .Alignment = TopLeft,
                           .Sizing = specs.OuterSizing,
                           .ChildGap = m_Style[GuiStyle_ScrollBarGap]});

    if (!collapsed && !(specs.Flags & GuiScrollFlag_NoVerticalScroll))
        appendStack |= performScroll(contentId, sinfo.Vertical, LayoutAxis_Vertical, specs.ContentPadding, drawBar);

    ly->BeginPanel(contentId, LyPnPar{.Direction = specs.Direction,
                                      .Alignment = TopLeft,
                                      .Sizing = specs.ContentSizing,
                                      .ChildOffset = ofix({-sinfo.Horizontal.ElementOffset,
                                                           -sinfo.Vertical.ElementOffset + specs.VerticalOffset}),
                                      .Padding = specs.ContentPadding,
                                      .ChildGap = specs.ChildGap});

    if (appendStack && isElementHovered(ly->QueryElement(specs.Id),
                                        GuiFocusFlag_AllowBlockedByPressedItem | GuiFocusFlag_AllowBlockedByActiveItem |
                                            GuiFocusFlag_AllowBlockedByDrag | standardHoverAllowance()))
        m_ScrollStack.Append(specs.Id);

    return contentId;
}

void Gui::endScroll()
{
    Layout *ly = m_Active->GetActiveLayout();
    ly->EndPanel();
    ly->EndPanel();
    ly->EndPanel();
}
bool Gui::performScroll(const LayoutId contentAreaId, ScrollBarInfo &sinfo, const LayoutAxis axis,
                        const f32 contentPadding, const bool drawBar)
{
    Layout *ly = m_Active->GetActiveLayout();
    const LayoutElementQueryInfo *contentArea = ly->QueryElement(contentAreaId);

    if (contentArea && contentArea->ChildrenSize[axis] > contentArea->Size[axis])
    {
        const f32 size = contentArea->Size[axis];
        const f32 csize = contentArea->ChildrenSize[axis] + 2.f * contentPadding;
        GuiColor col = GuiColor_ScrollBarIdle;

        const char *name =
            axis == LayoutAxis_Horizontal ? "__onyx_id_Horizontal_scroll_bar" : "__onyx_id_Vertical_scroll_bar";
        const LayoutId scrollId = IdFromStack(name);

        const LayoutElementQueryInfo *scrollBar = ly->QueryElement(scrollId);
        const f32 sign = axis == LayoutAxis_Horizontal ? -1.f : 1.f;

        const f32 sw = m_Style[GuiStyle_ScrollBarWidth];
        const f32 mw = 2.f * sw;

        const f32 barSize = Math::Max(mw, size * size / csize);

        const f32 maxBarTravel = size - barSize;
        const f32 maxElementTravel = csize - size;
        const f32 barToElement = maxBarTravel > TKIT_F32_EPSILON ? (maxElementTravel / maxBarTravel) : 0.f;

        const GuiInteractionQueryFlags iflags = queryAndSetInteraction(
            scrollBar, InteractionFlag_PressedEvenWhenAwayFromHover | InteractionFlag_DoNotSetLastItem);

        const bool pressed = iflags & GuiInteractionQueryFlag_Pressed;
        const bool hovered = iflags & GuiInteractionQueryFlag_Hovered;
        if (pressed || !Math::ApproachesZero(sinfo.WheelOffset))
        {
            const f32 wheel = barToElement > TKIT_F32_EPSILON ? (sinfo.WheelOffset / barToElement) : 0.f;
            const f32 unbounded = sinfo.CursorOffset + wheel;
            const f32 bounded = Math::Clamp(unbounded, -maxBarTravel, 0.f);

            sinfo.BarOffset = sign * bounded;
            sinfo.ElementOffset = barToElement * sinfo.BarOffset;

            if (pressed)
            {
                col = GuiColor_ScrollBarPressed;
                const NativeWindow *nw = m_Active->GetNative();
                sinfo.CursorOffset += sign * nw->WorldMouseDelta[axis];
            }
            else
            {
                sinfo.CursorOffset = sign * sinfo.BarOffset; // this indirectly saves the WheelOffset state
                sinfo.WheelOffset = 0.f;
            }
        }
        else
        {
            sinfo.ElementOffset = sign * Math::Clamp(sign * sinfo.ElementOffset, -maxElementTravel, 0.f);
            sinfo.BarOffset = barToElement > TKIT_F32_EPSILON ? sinfo.ElementOffset / barToElement : 0.f;
            sinfo.CursorOffset = sign * sinfo.BarOffset; // this indirectly saves the WheelOffset state
        }
        if (!pressed && hovered)
            col = GuiColor_ScrollBarHovered;

        if (drawBar)
        {
            LySz2 sizing;
            sizing[axis] = sfix(barSize);
            sizing[1 - axis] = sfix(sw);

            LyOf2 offset;
            offset[axis] = ofix(sinfo.BarOffset);
            offset[1 - axis] = ofix(0.f);

            ly->Panel(scrollId, LyPnPar{.FillColor = m_Style[col],
                                        .Sizing = sizing,
                                        .SelfOffset = offset,
                                        .Shape = rect(m_Style[GuiStyle_ScrollBarWidth])});
        }
        return true;
    }

    sinfo = ScrollBarInfo{};
    return false;
}

/////////////////////////////////////////////
/// END LAYOUT
/////////////////////////////////////////////

/////////////////////////////////////////////
/// INTERACTION/INPUT
/////////////////////////////////////////////

bool Gui::BeginDragDropSource(const GuiDragDropFlags flags)
{
    const LayoutElementQueryInfo *elm = QueryLastItem();
    // we need to query and set explicitly bc for the case of sliders for example, whose interaction box is different
    // from the whole item id, the desired interaction in this case is from the whole item id
    const InteractionFlags iflags = queryAndSetInteraction(elm, InteractionFlag_DoNotSetLastItem);

    if (iflags & GuiInteractionQueryFlag_DragSource)
    {
        BeginTooltip();

        m_DragDropFlags |= flags;
        m_DragDropId = m_DraggedId;
        return true;
    }
    return false;
}
void Gui::EndDragDropSource()
{
    EndTooltip();
    if (m_DragDropFlags & (GuiDragDropFlag_SourceNoTooltip | DragDropFlag_MustClearTooltip))
        trashTooltip();

    m_DragDropFlags = 0;
}
bool Gui::BeginDragDropTarget(const GuiDragDropFlags flags)
{
    if (m_DragDropId == NullLayoutId)
        return false;

    const LayoutElementQueryInfo *elm = QueryLastItem();
    const InteractionFlags iflags = queryAndSetInteraction(elm, InteractionFlag_DoNotSetLastItem);

    m_DragDropFlags = flags;
    const bool target = iflags & GuiInteractionQueryFlag_DragTarget;
    if (target)
    {
        if (!(flags & GuiDragDropFlag_TargetNoOutline))
        {
            Layout *ly = m_Active->GetActiveLayout();
            LayoutElement *mod = ly->ModifyElement(m_LastItem.Id);
            mod->OutlineColor = m_Style[GuiColor_DragOutline];
            mod->OutlineWidth = m_Style[GuiStyle_DragOutlineWidth];
        }
        if (flags & GuiDragDropFlag_TargetNoTooltip)
        {
            trashTooltip();
            m_DragDropFlags |= DragDropFlag_MustClearTooltip;
        }
    }

    if (iflags & GuiInteractionQueryFlag_DragPayloadDropped)
    {
        m_DragDropFlags |= DragDropFlag_PayloadDropped;
        return true;
    }
    return target;
}

GuiDragDropPayload Gui::AcceptDragDropPayload(const TKit::StringView identifier)
{
    if (!m_DragDropPayload)
        return {};

    const bool canAccept = m_DragDropFlags & (GuiDragDropFlag_TargetAcceptOnHover | DragDropFlag_PayloadDropped);
    const bool isValid = m_DragDropPayload.Identifier == identifier;
    if (isValid)
    {
        m_StateFlags |= StateFlag_DragPayloadAccepted;
        if (canAccept)
            return m_DragDropPayload;
    }
    else if (!(m_DragDropFlags & GuiDragDropFlag_TargetNoNotAllowedCursor))
        m_StateFlags |= StateFlag_DragPayloadRejected;

    return {};
}

bool Gui::WantCaptureMouse() const
{
    return m_StateFlags & StateFlag_WantCaptureMouse;
}
bool Gui::WantCaptureScroll() const
{
    return m_StateFlags & StateFlag_WantCaptureScroll;
}
bool Gui::WantCaptureKeyboard() const
{
    return m_StateFlags & StateFlag_WantCaptureKeyboard;
}

GuiFocusQueryFlags Gui::queryFocus(const LayoutElementQueryInfo *elm, const f32v2 &padding) const
{
    GuiFocusQueryFlags flags = GuiFocusQueryFlag_Queried;
    const LayoutId id = elm ? elm->Id : LayoutId{NullLayoutId};

    const NativeWindow *nw = m_Active->GetNative();
    const bool hovered = elm && elm->IsHovered(nw->WorldMouse, padding);
    const bool windowBlock =
        !(m_Active->Flags & WindowInternalFlag_Focused) && !(m_Active->Flags & WindowInternalFlag_Hovered);
    const bool grabBlock = m_Grabbed;
    const bool pressBlock = m_PressedId != NullLayoutId && m_PressedId != id;
    const bool activeBlocked =
        !(m_StateFlags & StateFlag_ActiveAllowsInteraction) && m_ActiveId != NullLayoutId && m_ActiveId != id;
    const bool popupBlocked = m_CurrentPopupDepth != m_PopupStack.GetSize();
    const bool popupCollapseBlocked = m_StateFlags & StateFlag_FocusBlockByPopupCollapse;
    // TODO(Isma): Move readonly to its own flag?
    const bool disabledBlocked = m_DisabledDepth != 0 || m_ReadOnlyDepth != 0;
    const bool dragBlocked = m_DraggedId != NullLayoutId && m_DraggedId != id;

    flags |= GuiFocusQueryFlag_Hovered * hovered;
    flags |= GuiFocusQueryFlag_BlockedByWindow * windowBlock;
    flags |= GuiFocusQueryFlag_BlockedByWindowGrab * grabBlock;
    flags |= GuiFocusQueryFlag_BlockedByPressedItem * pressBlock;
    flags |= GuiFocusQueryFlag_BlockedByActiveItem * activeBlocked;
    flags |= GuiFocusQueryFlag_BlockedByPopup * popupBlocked;
    flags |= GuiFocusQueryFlag_BlockedByPopupCollapse * popupCollapseBlocked;
    flags |= GuiFocusQueryFlag_BlockedByDisabled * disabledBlocked;
    flags |= GuiFocusQueryFlag_BlockedByDrag * dragBlocked;

    return flags;
}

bool Gui::isElementHovered(const LayoutElementQueryInfo *elm, const GuiFocusFlags flags, const f32v2 &padding)
{
    const GuiFocusQueryFlags qflags = queryFocus(elm, padding);
    const bool candidate = isElementHovered(qflags, flags);

    const bool shortDelay = flags & GuiFocusFlag_ShortDelay;
    const bool normalDelay = flags & GuiFocusFlag_NormalDelay;
    const bool stationary = flags & GuiFocusFlag_Stationary;
    TKIT_ASSERT(normalDelay + shortDelay != 2,
                "[ONYX][GUI] Cannot have short delay and normal delay at the same time in tooltip");

    const Layout *ly = m_Active->GetActiveLayout();
    if (candidate)
    {
        const f32 statThres = stationary ? m_Style[GuiStyle_HoverStationaryThreshold] : TKIT_F32_MAX;
        const NativeWindow *nw = m_Active->GetNative();
        if (Math::NormSquared(nw->WorldMouseDelta) > statThres)
        {
            m_WidgetHoverClock.Restart();
            return false;
        }
        if (!shortDelay && !normalDelay)
            return true;

        const f32 delay = shortDelay ? m_Style[GuiStyle_HoverDelayShort] : m_Style[GuiStyle_HoverDelayNormal];
        const bool wasCandidate = m_HoveredWidgetCandidate == m_LastItem.Id;
        const bool noShared = flags & GuiFocusFlag_NoSharedDelay;

        m_HoveredWidgetCandidate = m_LastItem.Id;
        m_HoveredLayoutCandidate = ly;

        if (noShared && !wasCandidate)
            m_WidgetHoverClock.Restart();

        const f32 seconds = m_WidgetHoverClock.GetElapsed().AsSeconds();
        return seconds >= delay;
    }
    return false;
}

InputConvertInfoFlags Gui::mustConvertToInputBox(const InputConvertInfoFlags flags)
{
    InputConvertInfoFlags outFlags = flags;
    const bool allowDoubleClick = flags & InputConvertFlag_AllowDoubleClick;
    const bool hovered = flags & InputConvertFlag_Hovered;

    Layout *ly = m_Active->GetActiveLayout();

    const LayoutId iboxId = IdFromStack("__onyx_id_Input_box");
    const LayoutElementQueryInfo *ibox = ly->QueryElement(iboxId);

    const NativeWindow *nw = m_Active->GetNative();
    const bool ctrl = nw->Window->IsKeyPressed(Graph::Key_LeftControl);
    const bool dclick = allowDoubleClick && (nw->OverflowPresses == 1);

    const bool triggered = hovered && (dclick || (ctrl && (nw->Flags & NativeWindowFlag_LeftMousePressed)));
    const bool persisted =
        ibox && (m_ActiveId == iboxId || (m_ActiveIdLastFrame == iboxId && ibox->IsHovered(nw->WorldMouse)));

    const bool mustConvert =
        (triggered || persisted) && !nw->EventKeys[Graph::Key_Enter] && !nw->EventKeys[Graph::Key_Escape];
    if (mustConvert)
        outFlags |= InputConvertFlag_MustConvert;
    if (m_ActiveId != iboxId && m_ActiveIdLastFrame != iboxId)
        outFlags |= InputConvertFlag_MustOverrideHighlight;

    // the input box becomes active here, so its own query never sees the activation. and once it stops being drawn,
    // its query does not run to see the deactivation. both are reported on the owning (composite) widget from here
    if (mustConvert && triggered && m_ActiveId != iboxId && m_ActiveIdLastFrame != iboxId)
        m_LastItem.InteractionFlags |= GuiInteractionQueryFlag_Activated;
    else if (!mustConvert && m_ActiveIdLastFrame == iboxId && m_ActiveId != iboxId)
    {
        m_LastItem.InteractionFlags |= GuiInteractionQueryFlag_Deactivated;
        if (m_EditedId == iboxId)
            m_LastItem.InteractionFlags |= GuiInteractionQueryFlag_DeactivatedAfterEdit;
    }

    if (triggered)
    {
        m_ActiveId = iboxId;
        m_StateFlags |= StateFlag_ActiveIdMustPersist;
    }
    return outFlags;
}

GuiInteractionQueryFlags Gui::queryAndSetInteraction(const LayoutElementQueryInfo *elm, const InteractionFlags flags,
                                                     const f32v2 &padding, const GuiFocusFlags focusFlags)
{
    GuiInteractionQueryFlags outFlags = GuiInteractionQueryFlag_Queried;
    GuiFocusQueryFlags fflags = GuiFocusQueryFlag_Queried;

    const auto finish = [&] {
        m_NextItem.Flags &= ~(NextItemFlag_HasActivationKey | NextItemFlag_Active);
        if (flags & InteractionFlag_DoNotSetLastItem)
            return outFlags;

        if (IsCompositeWidget())
        {
            m_LastItem.InteractionFlags |= outFlags;
            m_LastItem.FocusFlags |= fflags;
        }
        else
        {
            m_LastItem.InteractionFlags = outFlags;
            m_LastItem.FocusFlags = fflags;
            m_LastItem.Element = elm;
        }
        return outFlags;
    };
    if (!elm)
    {
        if (m_NextItem.Flags & NextItemFlag_Active)
            m_NextItem.AvailableConditions |= GuiCondition_Appearing;
        return finish();
    }

    TKIT_ASSERT(m_CurrentPopupDepth <= m_PopupStack.GetSize(),
                "[ONYX][GUI] Popup depth ({}) must not be greater than popup stack ({})", m_CurrentPopupDepth,
                m_PopupStack.GetSize());

    const bool evenWhenAway = flags & InteractionFlag_PressedEvenWhenAwayFromHover;

    const NativeWindow *nw = m_Active->GetNative();
    fflags = queryFocus(elm, padding);

    const bool hasActKey = m_NextItem.Flags & NextItemFlag_HasActivationKey;
    const bool actBlocked =
        !hasActKey || isElementBlocked(fflags, m_NextItem.ActivationFlags | standardHoverAllowance());
    const bool actKeyPressed =
        !actBlocked && m_NextItem.ActivationKey != Graph::Key_None && nw->EventKeys[m_NextItem.ActivationKey];
    const bool actKeyPressing = !actBlocked && m_NextItem.ActivationKey != Graph::Key_None &&
                                nw->Window->IsKeyPressed(m_NextItem.ActivationKey);

    const bool lmpressed = actKeyPressed || (nw->Flags & NativeWindowFlag_LeftMousePressed);
    const bool lmreleased = actKeyPressed || (nw->Flags & NativeWindowFlag_LeftMouseReleased);

    const bool interactionHovered = actKeyPressing || isElementHovered(fflags, focusFlags | standardHoverAllowance());

    const bool setHovered = !(flags & InteractionFlag_DoNotSetHoveredId);
    const bool setPressed = !actKeyPressing && !(flags & InteractionFlag_DoNotSetPressedId);
    const bool setActive = !actKeyPressing && !(flags & InteractionFlag_DoNotSetActiveId);
    const bool setDragged = !(flags & InteractionFlag_DoNotSetDraggedId);
    const bool protectPopup =
        !(flags & InteractionFlag_DoNotProtectPopup) && !(m_StateFlags & StateFlag_PopupProtectionForbidden);

    bool lclicked = interactionHovered;
    // NOTE(Isma): Could add a _ClickedOnMousePress for right clicks as well
    if (flags & InteractionFlag_ClickedOnMousePress)
        lclicked &= lmpressed;
    else
        // NOTE(Isma, 03/07/25): If we are not allowed to set pressed id, there is no way we can report left clicks on
        // release. thats why we allow setting a click event even if pressed id is not set. should not break any widget
        // interaction related deal. this is mostly done for user facing read only queries
        lclicked &= lmreleased && (!setPressed || m_PressedId == elm->Id);

    lclicked |= actKeyPressed;

    // we leniently allow setting hovered id even when blocked by popups, so that windows dont eat into widget hover
    // signals
    // we additionally allow grab blocks here. this is required for window popups: their own grab event would block
    // this hover check, thus disallowing the popup itself to protect itself because of its own interaction
    const GuiFocusFlags popHoverFlags = GuiFocusFlag_AllowBlockedByPopup | GuiFocusFlag_AllowBlockedByPopupCollapse |
                                        GuiFocusFlag_AllowBlockedByWindow | GuiFocusFlag_AllowBlockedByWindowGrab;

    const bool popupHovered = actKeyPressing || isElementHovered(fflags, popHoverFlags);
    if (popupHovered && protectPopup)
    {
        const bool hoverOpens = flags & InteractionFlag_HoverOpensPopup;
        if (hoverOpens)
        {
            TKIT_ASSERT(flags & InteractionFlag_HoverRequestsPopupCollapse,
                        "[ONYX][GUI] Causing hover to open a popup without forcing a collapse on this level "
                        "will cause the popup stack to grow indefinitely");
            // the popup takes this level, replacing what was open there (another header's menu and its submenus)
            // instead of being appended once more every frame
            const u32 depth = m_CurrentPopupDepth;
            if (depth >= m_PopupStack.GetSize() || m_PopupStack[depth] != elm->Id)
            {
                if (depth < m_PopupStack.GetSize())
                    m_PopupStack.Resize(depth);
                openPopup(elm->Id);
            }
            outFlags |= GuiInteractionQueryFlag_PopupOpen;
        }
        if (flags & InteractionFlag_HoverRequestsPopupCollapse)
            requestCollapsePopups();
        // a popup the hover just opened survives the collapse: without it, the menu lived on only while its box was
        // hovered too, and a cursor crossing the gap below the header in one frame closed it
        m_PopupCollapseDepth = Math::Max(m_PopupCollapseDepth, m_CurrentPopupDepth + (hoverOpens ? 1u : 0u));
    }

    if (m_CurrentPopupDepth != m_PopupStack.GetSize())
    {
        if (m_PopupStack[m_CurrentPopupDepth] == elm->Id)
            outFlags |= GuiInteractionQueryFlag_PopupOpen;

        // hover id is essentially used to stop windows from moving/resizing when a widget is being hovered. we
        // want to allow immediate dragging when out of the popup, and close everything, except for intermediate
        // popups. those must still prevent windows from moving, because the popup hierarchy is still not completely
        // collapsed. note that we dont allow grab blocks here. we dont want windows to set hovered id
        //
        // this not only stopped working, but caused a bug (back widgets reporting as hovered), and removing this
        // section fixed it. i think this part of the codebase changed enough so that this was no longer necessary if
        // (setHovered && popupHovered && m_CurrentPopupDepth != 0)
        // {
        //     m_HoveredId = elm->Id;
        //     if (flags & InteractionFlag_HoveredAllowsInteraction)
        //         m_StateFlags |= StateFlag_HoveredAllowsInteraction;
        //     else
        //         m_StateFlags &= ~StateFlag_HoveredAllowsInteraction;
        // }

        return finish();
    }

    const bool allowOnEnter = flags & InteractionFlag_AllowPressedOnEnter;
    const bool rclicked = interactionHovered && (nw->Flags & NativeWindowFlag_RightMouseReleased);
    const bool pressingMouse = nw->Flags & NativeWindowFlag_PressingLeftMouse;

    const bool pressed = actKeyPressing || ((interactionHovered || (evenWhenAway && m_PressedId == elm->Id)) &&
                                            pressingMouse && (allowOnEnter || lmpressed || m_PressedId == elm->Id));

    if (interactionHovered && setHovered)
    {
        m_HoveredId = elm->Id;
        outFlags |= GuiInteractionQueryFlag_Hovered;
    }

    const bool dragged = (interactionHovered && lmpressed) || (m_PressedId == elm->Id && pressingMouse);
    if (dragged)
    {
        const f32 drag = Math::NormSquared(nw->WorldMouse - nw->WorldMouseOnPress);
        const f32 th = m_Style[GuiStyle_DragThreshold];
        if (setDragged && drag >= th * th)
            m_DraggedId = elm->Id;
    }
    const bool dragHovered =
        isElementHovered(fflags, GuiFocusFlag_AllowBlockedByPressedItem | GuiFocusFlag_AllowBlockedByActiveItem |
                                     GuiFocusFlag_AllowBlockedByDrag);
    if (dragHovered && m_DraggedId != NullLayoutId && m_DraggedId != elm->Id)
    {
        outFlags |= GuiInteractionQueryFlag_DragTarget;
        if (lmreleased)
            outFlags |= GuiInteractionQueryFlag_DragPayloadDropped;
    }

    if (pressed)
    {
        if (m_ActiveId != elm->Id && m_ActiveIdLastFrame != elm->Id)
            outFlags |= GuiInteractionQueryFlag_Activated;

        if (setActive && !(flags & InteractionFlag_SetActiveOnRelease))
            m_ActiveId = elm->Id;
        if (setPressed && !(flags & InteractionFlag_DoNotSetPressedId))
            m_PressedId = elm->Id;
        outFlags |= GuiInteractionQueryFlag_Pressed;
    }
    if (lclicked)
    {
        outFlags |= GuiInteractionQueryFlag_LeftClicked;
        if (nw->OverflowReleases == 1)
            outFlags |= GuiInteractionQueryFlag_DoubleClicked;

        if (setActive)
        {
            if (flags & InteractionFlag_ToggleActiveOnRelease)
                m_ActiveId = m_ActiveId == elm->Id ? LayoutId{NullLayoutId} : elm->Id;
            else
                m_ActiveId = elm->Id;
        }
        if (flags & InteractionFlag_LeftClickOpensPopup)
        {
            openPopup(elm->Id);
            outFlags |= GuiInteractionQueryFlag_PopupOpen;
        }
    }
    // no rclicked if lclicked, so that popup doesnt increase twice
    else if (rclicked)
    {
        outFlags |= GuiInteractionQueryFlag_RightClicked;
        if (flags & InteractionFlag_RightClickOpensPopup)
        {
            openPopup(elm->Id);
            outFlags |= GuiInteractionQueryFlag_PopupOpen;
        }
    }

    if (m_PressedId == elm->Id && !lmreleased)
    {
        m_StateFlags |= StateFlag_PressedIdMustPersist;
        if (flags & InteractionFlag_PressedAllowsInteraction)
            m_StateFlags |= StateFlag_PressedAllowsInteraction;
        else
            m_StateFlags &= ~StateFlag_PressedAllowsInteraction;
    }
    if (m_HoveredId == elm->Id)
    {
        if (flags & InteractionFlag_HoveredAllowsInteraction)
            m_StateFlags |= StateFlag_HoveredAllowsInteraction;
        else
            m_StateFlags &= ~StateFlag_HoveredAllowsInteraction;
    }
    if (m_DraggedId == elm->Id && !lmreleased)
    {
        m_StateFlags |= StateFlag_DraggedIdMustPersist;
        outFlags |= GuiInteractionQueryFlag_DragSource;
    }
    if ((m_NextItem.Flags & NextItemFlag_Active) && m_NextItem.ConditionsMet())
    {
        m_NextItem.UpdateConditions();
        m_ActiveId = elm->Id;
    }

    if (m_ActiveId == elm->Id)
    {
        const bool unclaimOnPress =
            lmpressed && (!interactionHovered || !(flags & InteractionFlag_KeepActiveOnPressed));
        const bool unclaimOnRelease = lmreleased && !(flags & InteractionFlag_KeepActiveOnRelease);

        // NOTE(Isma, 25/06/06): I dont remember what i meant by that
        // NOTE(Isma): Should allow flagging as active still?
        if (!unclaimOnPress && !unclaimOnRelease)
        {
            m_StateFlags |= StateFlag_ActiveIdMustPersist;
            outFlags |= GuiInteractionQueryFlag_Active;

            if ((flags & InteractionFlag_ActiveAllowsInteraction) && !pressed)
                m_StateFlags |= StateFlag_ActiveAllowsInteraction;
            // NOTE(Isma, 25/06/06): Should consider unsetting this only on setActive bool var
            else
                m_StateFlags &= ~StateFlag_ActiveAllowsInteraction;
        }
    }
    else if (m_ActiveIdLastFrame == elm->Id)
    {
        outFlags |= GuiInteractionQueryFlag_Deactivated;
        if (m_EditedId == elm->Id)
            outFlags |= GuiInteractionQueryFlag_DeactivatedAfterEdit;
    }

    return finish();
}

/////////////////////////////////////////////
/// END INTERACTION/INPUT
/////////////////////////////////////////////

/////////////////////////////////////////////
/// RENDERING
/////////////////////////////////////////////

void Gui::Draw()
{
    ++m_FrameCount;
    TKIT_PROFILE_NSCOPE("Onyx::Gui::Draw");
    TKIT_ASSERT(m_IdStack.IsEmpty(),
                "[ONYX][GUI] Id stack size mismatch (size = {}, should be 0). For every PushId(), there must "
                "be a PopId()",
                m_IdStack.GetSize());

    const u32 modalWindow = processWindows();
    const bool windowPromotions = Flags & GuiFlag_WindowPromotions;

    for (const NativeWindow *nw : m_NativeWindows)
    {
        nw->Context->Flush();
        // removed bc of lack of effect??
        // if (modalWindow != 0)
        //     nw->View->ClearColor.rgba[3] = 1.f;
        // else
        //     nw->View->ClearColor.rgba[3] = 0.f;
    }

    u32 idx = 0;

    GuiWindow *dockTargetWin = nullptr;
    RenderContext<D2> *dockTargetCtx = nullptr;

    const auto tryAssignDockTarget = [&](GuiWindow *win, RenderContext<D2> *ctx) {
        if (win->Flags & WindowInternalFlag_IsDockTarget)
        {
            dockTargetWin = win;
            dockTargetCtx = ctx;
        }
    };

    u32 depthCounter = 0;
    u32 floatDepthCounter = 0;
    for (const Layout *ly : m_Layouts)
        floatDepthCounter += ly->GetElements().GetSize();

    for (GuiWindow *win : m_ActiveWindows)
    {
        NativeWindow *nw = win->GetNative();
        RenderContext<D2> *ctx = nw->Context;
        tryAssignDockTarget(win, ctx);
        if (++idx == modalWindow)
            for (const NativeWindow *native : m_NativeWindows)
            {
                RenderContext<D2> *context = native->Context;
                context->Push();
                context->Scale(native->GetSize());
                context->AddRenderState(BlendMode_OIT);
                context->Alpha(0.2f);
                context->Quad();
                context->Pop();
            }

        if (!win->OwnsActiveLayout())
            continue;

        win->Layout->Compile(&depthCounter, &floatDepthCounter);

        if (windowPromotions)
        {
            const bool useDepthCounter = win->Layout->HasCustomDepthCounter();
            ctx->BeginLayoutElements();

            struct FloatRedirect
            {
                RenderContext<D2> *Context;
                f32v2 Offset;
                u32 Depth;
            };

            TKit::StaticArray<FloatRedirect, ONYX_MAX_VIEWS> stack{};

            u32 depth = 0;
            f32v2 offset{0.f};
            for (const LayoutDrawInfo &info : win->Layout->GetDrawInfo())
            {
                while (info.Depth <= depth && !stack.IsEmpty())
                {
                    ctx->EndLayoutElements();

                    const FloatRedirect &rd = stack.GetBack();
                    ctx = rd.Context;
                    offset = rd.Offset;
                    depth = rd.Depth;
                    stack.Pop();
                }
                const LayoutElementFlags relFlags =
                    LayoutElementFlag_FloatEnable | LayoutElementFlag_FloatDrawOnTop | LayoutElementFlag_FloatClip;
                const LayoutElementFlags reqFlags = LayoutElementFlag_FloatEnable | LayoutElementFlag_FloatDrawOnTop;

                if ((info.Flags & relFlags) == reqFlags)
                {
                    const f32v2 &size = info.Size;
                    // subtract size bc real positions are at bottom left
                    const f32v2 scpos = nw->ToScreen(f32v2{info.Position[0], info.Position[1] + size[1]});

                    if (!Math::ApproachesZero(size[0], 1.f) && !Math::ApproachesZero(size[1], 1.f) &&
                        (!stack.IsEmpty() || isOutsideNative(nw, scpos, size)))
                    {
                        m_StateFlags |= StateFlag_ActivePromotedFloatElement;
                        const auto it = m_FloatWindows.Find(info.Id);
                        NativeWindow *floatNative;
                        if (it == m_FloatWindows.end())
                        {
                            floatNative = createNativeWindow(scpos, size, WindowFlag_Floating);
                            floatNative->Parent = nw;
                            floatNative->Flags |=
                                NativeWindowFlag_RepresentsFloatElement | NativeWindowFlag_ActivePromotedFloatElement;
                            m_FloatWindows[info.Id] = floatNative;
                        }
                        else
                        {
                            floatNative = it->Value;
                            floatNative->Flags |= NativeWindowFlag_ActivePromotedFloatElement;
                            const i32v2 ipos = i32v2{scpos};
                            const i32v2 wpos = floatNative->Window->GetPosition();
                            if (ipos[0] != wpos[0] || ipos[1] != wpos[1])
                                floatNative->Window->SetPosition(ipos);
                        }

                        stack.Append(ctx, offset, depth);
                        depth = info.Depth;

                        ctx = floatNative->Context;
                        offset = floatNative->GetWorldBottomLeft() - info.Position;

                        ctx->Flush();
                        ctx->BeginLayoutElements();
                    }
                }
                if (!(info.Flags & LayoutElementFlag_Drawable))
                    continue;

                if (stack.IsEmpty())
                    ctx->LayoutElement(info, nullptr, useDepthCounter);
                else
                {
                    LayoutDrawInfo elm = info;
                    elm.Position += offset;
                    if (elm.ClipMin[0] != TKIT_F32_MAX)
                    {
                        elm.ClipMax += offset;
                        elm.ClipMin += offset;
                    }
                    ctx->LayoutElement(elm, nullptr, useDepthCounter);
                }
            }
            for (const FloatRedirect &rd : stack)
                rd.Context->EndLayoutElements();
            ctx->EndLayoutElements();
        }
        else
            ctx->Layout(*win->Layout);
    }

    if (m_Tooltip)
    {
        m_Tooltip->Layout->EndPanel();
        m_Tooltip->Layout->EndPanel();
        m_Tooltip->Layout->Compile(&depthCounter, &floatDepthCounter);
        m_Tooltip->Native->Context->Layout(*m_Tooltip->Layout);
        if (windowPromotions && (m_Tooltip->Flags & WindowInternalFlag_OwnsNative))
            m_Tooltip->Native->Window->SetPosition(i32v2{m_Tooltip->Native->ScreenPos});
    }

    const auto runDocking = [&] {
        if (dockTargetWin)
            dockInsertAndDrawPreview(dockTargetWin, dockTargetCtx);
    };

    const auto runWindowPromotions = [&] {
        if (!windowPromotions)
            demoteAllWindows();
        else
            manageWindowPromotions();
    };

    const bool floating = Flags & GuiFlag_FloatingMode;
    if (floating)
    {
        runWindowPromotions();
        runDocking();
    }
    else
    {
        runDocking();
        runWindowPromotions();
    }

    m_ActiveWindows.Clear();

    undockMarked();
    applyDockTrees();
    cleanupWindowState();
    resetTooltip();

    if (m_PopupToOpenFromMenuBar != NullLayoutId)
    {
        openPopup(m_PopupToOpenFromMenuBar);
        m_PopupToOpenFromMenuBar = NullLayoutId;
    }
}

/////////////////////////////////////////////
/// END RENDERING
/////////////////////////////////////////////

/////////////////////////////////////////////
/// HELPERS
/////////////////////////////////////////////

f32 Gui::getLineHeight() const
{
    return m_Style[GuiStyle_FontSize] * getFontInfo().LineHeight;
}

// used when having menu bars with windows that are not brought to focus when grabbed. in those cases popups created by
// such window will be blocked if there is another window existing with a greater layer. so in that case, we allow the
// hover, apart from additional overloads used sometimes
GuiFocusFlags Gui::standardHoverAllowance() const
{
    return (m_Active->PopupDepth != m_CurrentPopupDepth &&
                    (m_Active->Flags &
                     (GuiWindowFlag_NoBringToFocus | GuiWindowFlags(WindowInternalFlag_HasActiveChildren)))
                ? GuiFocusFlag_AllowBlockedByWindow
                : 0);
}

bool Gui::isAutoResize() const
{
    return m_CurrentPopupDepth == m_Active->PopupDepth && (m_Active->Flags & GuiWindowFlag_AutoResize) &&
           !(m_Active->Flags & WindowInternalFlag_MenuBarOpened);
}
u32 Gui::getFormatDecimals(const char *format)
{
    for (const char *cc = format; *cc != 0; ++cc)
    {
        const char c0 = cc[0];
        const char c1 = cc[1];
        if (c0 == '.' && c1 >= '0' && c1 <= '9')
            return c1 - '0';
    }
    return 0;
}

f32v4 Gui::getWorldEffectiveBorders() const
{
    const NativeWindow *nw = m_Active->GetNative();
    const bool windowPromotions = Flags & GuiFlag_WindowPromotions;
    f32v2 topLeft;
    f32v2 bottomRight;
    if (windowPromotions)
    {
        const f32v2 mdims = getMonitorSize();
        topLeft = nw->ToWorld(f32v2{0.f});
        bottomRight = nw->ToWorld(mdims);
    }
    else
    {
        topLeft = nw->GetWorldTopLeft();
        bottomRight = nw->GetWorldBottomRight();
    }
    return f32v4{topLeft[0], topLeft[1], bottomRight[0], bottomRight[1]};
}

/////////////////////////////////////////////
/// END HELPERS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// DEMO
/////////////////////////////////////////////

#define DEMO_MAX_OPEN_DEPTH 3
// #define DEMO_START_OPEN

#ifdef DEMO_START_OPEN
static bool s_EnableSettings = true;
static bool s_EnableRenderer = true;
static bool s_EnableStyleEditor = true;
#    ifdef TKIT_ENABLE_ENSURE
static bool s_EnableTier = true;
#    endif
#else
static bool s_EnableSettings = false;
static bool s_EnableRenderer = false;
static bool s_EnableStyleEditor = false;
#    ifdef TKIT_ENABLE_ENSURE
static bool s_EnableTier = false;
#    endif
#endif
static bool s_EnableMainMenu = false;
static bool s_FullScreenDockSpace = false;

static void editDemoWindowFlags(Gui *gui, GuiWindowFlags *flags)
{
    gui->CheckBoxFlags("GuiWindowFlag_DockSpaceUndockWhenNotSubmitted", flags,
                       Onyx::GuiWindowFlag_DockSpaceUndockWhenNotSubmitted);
    gui->CheckBoxFlags("GuiWindowFlag_MousePassThrough", flags, Onyx::GuiWindowFlag_MousePassThrough);
    gui->CheckBoxFlags("GuiWindowFlag_ChildGrowWidth", flags, Onyx::GuiWindowFlag_ChildGrowWidth);
    gui->CheckBoxFlags("GuiWindowFlag_ChildGrowHeight", flags, Onyx::GuiWindowFlag_ChildGrowHeight);
    gui->CheckBoxFlags("GuiWindowFlag_NoUndocking", flags, Onyx::GuiWindowFlag_NoUndocking);
    gui->CheckBoxFlags("GuiWindowFlag_NoBackground", flags, Onyx::GuiWindowFlag_NoBackground);
    gui->CheckBoxFlags("GuiWindowFlag_NoBorders", flags, Onyx::GuiWindowFlag_NoBorders);
    gui->CheckBoxFlags("GuiWindowFlag_NoDocking", flags, Onyx::GuiWindowFlag_NoDocking);
    gui->CheckBoxFlags("GuiWindowFlag_NoResize", flags, Onyx::GuiWindowFlag_NoResize);
    gui->CheckBoxFlags("GuiWindowFlag_NoMove", flags, Onyx::GuiWindowFlag_NoMove);
    gui->CheckBoxFlags("GuiWindowFlag_NoCollapse", flags, Onyx::GuiWindowFlag_NoCollapse);
    gui->CheckBoxFlags("GuiWindowFlag_NoScrollBar", flags, Onyx::GuiWindowFlag_NoScrollBar);
    gui->CheckBoxFlags("GuiWindowFlag_NoHeaderBar", flags, Onyx::GuiWindowFlag_NoHeaderBar);
    gui->CheckBoxFlags("GuiWindowFlag_NoBringToFocus", flags, Onyx::GuiWindowFlag_NoBringToFocus);
    gui->CheckBoxFlags("GuiWindowFlag_NoPromotion", flags, Onyx::GuiWindowFlag_NoPromotion);
    gui->CheckBoxFlags("GuiWindowFlag_NoVerticalScroll", flags, Onyx::GuiWindowFlag_NoVerticalScroll);
    gui->CheckBoxFlags("GuiWindowFlag_HorizontalScroll", flags, Onyx::GuiWindowFlag_HorizontalScroll);
    gui->CheckBoxFlags("GuiWindowFlag_AutoResize", flags, Onyx::GuiWindowFlag_AutoResize);
    gui->CheckBoxFlags("GuiWindowFlag_BringToTop", flags, Onyx::GuiWindowFlag_BringToTop);
    gui->CheckBoxFlags("GuiWindowFlag_PopupModal", flags, Onyx::GuiWindowFlag_PopupModal);
    gui->CheckBoxFlags("GuiWindowFlag_NoCloseButton", flags, Onyx::GuiWindowFlag_NoCloseButton);
    gui->CheckBoxFlags("GuiWindowFlag_MenuBar", flags, Onyx::GuiWindowFlag_MenuBar);
    gui->CheckBoxFlags("GuiWindowFlag_MoveWithHeader", flags, Onyx::GuiWindowFlag_MoveWithHeader);
}

static void drawDemoMenus(Gui *gui)
{
    if (gui->BeginMenu("Options"))
    {
        gui->MenuItem("Window settings", &s_EnableSettings);
        gui->MenuItem("Renderer stats", &s_EnableRenderer);
        gui->MenuItem("Style editor", &s_EnableStyleEditor);
#ifdef TKIT_ENABLE_ENSURE
        gui->MenuItem("Tier stats", &s_EnableTier);
#endif
        gui->MenuItem("Main menu bar", &s_EnableMainMenu);
        gui->EndMenu();
    }
    if (gui->BeginMenu("Menu"))
    {
        static bool selected = false;
        gui->HorizontalSeparator("This is a demo menu");
        gui->MenuItem("New");
        gui->MenuItem("Open");
        if (gui->BeginMenu("Open as..."))
        {
            gui->MenuItem("File 1");
            gui->MenuItem("File 2");
            gui->MenuItem("File 3");
            gui->MenuItem("File 4");
            if (gui->BeginMenu("More..."))
            {
                gui->MenuItem("Nothing to see here");
                gui->EndMenu();
            }
            gui->EndMenu();
        }
        if (gui->BeginMenu("Options"))
        {
            static f32 val = 3.f;
            gui->HorizontalSlider("Slider", &val, -10.f, 10.f);
            gui->Button("Press me");

            gui->BeginScroll("Scroll", 100.f, Onyx::GuiScrollFlag_Borders);
            for (u32 i = 0; i < 10; ++i)
                gui->Text("Bla bla");
            gui->EndScroll();

            static u32 element = 0;
            gui->DropDown("Drop down", &element, "Hello 1#Hello 2#Hello 3");
            gui->EndMenu();
        }
        if (gui->BeginMenu("Recurse"))
        {
            drawDemoMenus(gui);
            gui->EndMenu();
        }
        gui->MenuItem("Select", &selected);
        gui->EndMenu();
    }
}

static void drawDemoContents(Gui *gui, GuiFlags &flags, const GuiWindowFlags wflags, const u32 depth)
{
#ifdef DEMO_START_OPEN
    const Onyx::GuiTreeFlags drawLines = Onyx::GuiTreeFlag_DrawLines | Onyx::GuiTreeFlag_StartOpen;
#else
    const Onyx::GuiTreeFlags drawLines = Onyx::GuiTreeFlag_DrawLines;
#endif
    static bool disableGlobal = false;
    if (gui->PushTree("Configuration"))
    {
        const Graph::PlatformBackendInfo binfo = Graph::GetPlatformBackendInfo();
        gui->BeginDisabled((flags & Onyx::GuiFlag_FloatingMode) || binfo.Platform == Graph::Platform_Wayland);
        gui->CheckBoxFlags("GuiFlag_WindowPromotions", &flags, Onyx::GuiFlag_WindowPromotions);
        gui->EndDisabled();

        if (flags & Onyx::GuiFlag_FloatingMode)
            gui->SetItemTooltipRaw("When in floating mode, window promotions must be on or terrible things will happen",
                                   Onyx::GuiFocusQueryFlag_BlockedByDisabled);

        if (binfo.Platform == Graph::Platform_Wayland)
            gui->SetItemTooltipRaw("Window promotions are not supported on wayland",
                                   Onyx::GuiFocusQueryFlag_BlockedByDisabled);

        gui->CheckBoxFlags("GuiFlag_Docking", &flags, Onyx::GuiFlag_Docking);
        gui->PopTree();
    }

    const Onyx::GuiTreeFlags tcflags =
        depth > DEMO_MAX_OPEN_DEPTH ? (drawLines & ~Onyx::GuiTreeFlag_StartOpen) : drawLines;
    if (gui->PushTree("Child windows", tcflags))
    {
        static bool enableChild = true;
        gui->CheckBox("Enable child", &enableChild);
        if (gui->BeginWindow("Gui demo child", &enableChild,
                             wflags | Onyx::GuiWindowFlag_MenuBar | Onyx::GuiWindowFlag_MergeIdWithStack))
        {
            drawDemoContents(gui, flags, wflags, depth + 1);
            gui->EndWindow();
        }

        gui->PopTree();
    }

    const NativeWindow *nw = gui->GetMainNativeWindow();
    const f32 ftime = nw ? Onyx::GetDeltaTime(nw->Window).AsMilliseconds() : Onyx::GetDeltaTime().AsMilliseconds();
    if (gui->PushTree("General", drawLines))
    {
        gui->SetNextTextId(gui->IdFromStack("Delta time"));
        gui->Text("Delta time: {:.2f} ms", ftime);
        if (gui->BeginItemTooltip())
        {
            gui->TextRaw("I am a tooltip!");
            gui->TextRaw("And this is the time that passes between frames");
            gui->EndTooltip();
        }
        static bool disableLocal = false;
        static bool dummy = false;

        gui->CheckBox("Disable other sections", &disableGlobal);
        gui->CheckBox("Disable items below", &disableLocal);

        gui->BeginDisabled(disableLocal);
        gui->TextRaw("I can be disabled");
        gui->CheckBox("I can be disabled##CB", &dummy);
        gui->Button("I can be disabled##gui->Button");
        gui->EndDisabled();

        gui->PopTree();
    }

    if (gui->BeginMenuBar())
    {
        drawDemoMenus(gui);
        gui->EndMenuBar();
    }

    gui->BeginDisabled(disableGlobal);
    if (gui->PushTree("Buttons", drawLines))
    {
        static bool helloText = false;
        gui->SetNextActivationKey(Graph::Key_B);
        if (gui->Button("This is a button"))
            helloText = !helloText;
        gui->SetItemTooltipRaw("You can also press 'B' to activate this button");

        if (helloText)
            gui->Text("Hi!");

        gui->Button("I have a twin##Cant see me");
        gui->Button("I have a twin##Cant see me eiter");
        gui->Button("I am a long button", Onyx::GuiButtonFlag_SpanFullWidth);

        gui->PushStyleVar(GuiStyle_ChildGap, 0.f);
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        gui->PopStyleVar();
        gui->TextRaw("A small button can be easily ");
        gui->Button("embedded", Onyx::GuiButtonFlag_Small);
        gui->TextRaw(" in text");
        gui->PopPanel();

        static u32 radio = 0;
        gui->PushPanel(Onyx::LayoutDirection_LeftToRight);
        gui->RadioButton("I am enabled!", &radio, 0);
        gui->RadioButton("I am not :(", &radio, 1);

        gui->PopPanel();
        gui->PopTree();
    }

    if (gui->PushTree("Color editor", drawLines))
    {
        static Onyx::GuiColorFlags cflags = 0;
        gui->CheckBoxFlags("GuiColorFlag_NoAlpha", &cflags, Onyx::GuiColorFlag_NoAlpha);
        gui->CheckBoxFlags("GuiColorFlag_NoInput", &cflags, Onyx::GuiColorFlag_NoInput);
        gui->CheckBoxFlags("GuiColorFlag_NoColorMarkers", &cflags, Onyx::GuiColorFlag_NoColorMarkers);
        gui->CheckBoxFlags("GuiColorFlag_NoPicker", &cflags, Onyx::GuiColorFlag_NoPicker);
        gui->CheckBoxFlags("GuiColorFlag_NoTooltip", &cflags, Onyx::GuiColorFlag_NoTooltip);
        gui->CheckBoxFlags("GuiColorFlag_NoPreview", &cflags, Onyx::GuiColorFlag_NoPreview);
        gui->CheckBoxFlags("GuiColorFlag_NoTooltipLabel", &cflags, Onyx::GuiColorFlag_NoTooltipLabel);
        gui->CheckBoxFlags("GuiColorFlag_HSV", &cflags, Onyx::GuiColorFlag_HSV);
        gui->CheckBoxFlags("GuiColorFlag_Hex", &cflags, Onyx::GuiColorFlag_Hex);
        gui->CheckBoxFlags("GuiColorFlag_Float", &cflags, Onyx::GuiColorFlag_Float);

        static Onyx::Color col = Onyx::Color_Red;
        gui->ColorEditor("Color", &col, cflags);
        gui->ColorPreview("Preview", col, cflags);
        gui->ColorButton("Button", &col, cflags);
        gui->ColorPicker("Picker", &col, cflags);
        gui->PopTree();
    }

    if (gui->PushTree("Docking", drawLines))
    {
        static Onyx::GuiDockNodeFlags dflags = Onyx::GuiDockNodeFlag_CanBeEmpty;
        static Onyx::GuiWindowFlags windowFlags = 0;

        gui->BeginDisabled(flags & Onyx::GuiFlag_FloatingMode);
        gui->CheckBox("Enable full screen dock space", &s_FullScreenDockSpace);
        gui->EndDisabled();
        if (flags & Onyx::GuiFlag_FloatingMode)
            gui->SetItemTooltipRaw("When in floating mode, full screen dockspaces cannot exist");

        gui->HorizontalSeparator("Dock node flags");

        gui->CheckBoxFlags("GuiDockNodeFlag_CanBeEmpty", &dflags, Onyx::GuiDockNodeFlag_CanBeEmpty);
        gui->SetItemTooltipRaw("It is strongly recommended you leave this on");
        gui->CheckBoxFlags("GuiDockNodeFlag_NoResize", &dflags, Onyx::GuiDockNodeFlag_NoResize);
        gui->CheckBoxFlags("GuiDockNodeFlag_HideTabBar", &dflags, Onyx::GuiDockNodeFlag_HideTabBar);
        gui->CheckBoxFlags("GuiDockNodeFlag_NoHorizontalScroll", &dflags, Onyx::GuiDockNodeFlag_NoHorizontalScroll);

        if (gui->PushTree("Window flags", drawLines))
        {
            editDemoWindowFlags(gui, &windowFlags);
            gui->PopTree();
        }

        gui->TextRaw("This is an example dock space. You may dock windows here");
        gui->DockSpace(gui->IdFromStack("My dock host"), dflags, windowFlags);

        gui->PopTree();
    }

    if (gui->PushTree("Drag & Drop", drawLines))
    {
        gui->TextRaw(
            TextMode_Wrapped,
            "Generally drag & drop is enabled by default in color editors. Here it is "
            "disabled explicitly by using GuiColorFlag_NoDragDrop for demonstration "
            "purposes through the user-facing API. Color editors are the only widgets (for "
            "now) that provide drag & drop capabilities out of the box, but they can be set up for any UI element");

        static Onyx::GuiDragDropFlags dflags = 0;
        gui->CheckBoxFlags("GuiDragDropFlag_SourceNoTooltip", &dflags, Onyx::GuiDragDropFlag_SourceNoTooltip);

        gui->CheckBoxFlags("GuiDragDropFlag_TargetNoTooltip", &dflags, Onyx::GuiDragDropFlag_TargetNoTooltip);
        gui->CheckBoxFlags("GuiDragDropFlag_TargetNoOutline", &dflags, Onyx::GuiDragDropFlag_TargetNoOutline);
        gui->CheckBoxFlags("GuiDragDropFlag_TargetNoNotAllowedCursor", &dflags,
                           Onyx::GuiDragDropFlag_TargetNoNotAllowedCursor);
        gui->CheckBoxFlags("GuiDragDropFlag_TargetAcceptOnHover", &dflags, Onyx::GuiDragDropFlag_TargetAcceptOnHover);

        static Onyx::Color col1 = Color_Orange;
        static Onyx::Color col2 = Color_Cyan;

        gui->ColorEditor("Pick me up!", &col1, GuiColorFlag_NoDragDrop);
        if (gui->BeginDragDropSource(dflags))
        {
            gui->SetDragDropPayload("COLOR", &col1);
            gui->PushStyleVar(GuiStyle_ColorTooltipSize, 32.f);
            gui->ColorPreviewTooltip("Color", col1, GuiColorFlag_NoTooltipColorInfo);
            gui->PopStyleVar();
            gui->EndDragDropSource();
        }

        gui->ColorEditor("Drop something on me!", &col2, GuiColorFlag_NoDragDrop);
        if (gui->BeginDragDropTarget(dflags))
        {
            if (const auto pl = gui->AcceptDragDropPayload("COLOR"))
                col2 = *rcast<Color *>(pl.Data);
            gui->EndDragDropTarget();
        }

        static f32 val1 = 1.f;
        static f32 val2 = 2.f;
        static f32 val3 = 3.f;

        gui->HorizontalSlider("Pick me up!##Slider", &val1, 0.f, 10.f);
        if (gui->BeginDragDropSource(dflags))
        {
            gui->SetDragDropPayload("VALUE", &val1);
            gui->Text("Value: {}", val1);
            gui->EndDragDropSource();
        }

        gui->HorizontalSlider("Drop something on me!##Slider", &val2, 0.f, 10.f);
        if (gui->BeginDragDropTarget(dflags))
        {
            if (const auto pl = gui->AcceptDragDropPayload("VALUE"))
                val2 = *rcast<f32 *>(pl.Data);
            gui->EndDragDropTarget();
        }

        gui->HorizontalDrag("You can do both here!##Drag", &val3, 0.1f, 0.f, 10.f);
        if (gui->BeginDragDropSource(dflags))
        {
            gui->SetDragDropPayload("VALUE", &val3);
            gui->Text("Value: {}", val3);
            gui->EndDragDropSource();
        }
        if (gui->BeginDragDropTarget(dflags))
        {
            if (const auto pl = gui->AcceptDragDropPayload("VALUE"))
                val3 = *rcast<f32 *>(pl.Data);
            gui->EndDragDropTarget();
        }

        gui->PopTree();
    }

    if (gui->PushTree("Dropdowns", drawLines))
    {
        static Onyx::GuiDropDownFlags dflags = 0;
        gui->CheckBoxFlags("GuiDropDownFlag_NoArrowButton", &dflags, Onyx::GuiDropDownFlag_NoArrowButton);
        gui->CheckBoxFlags("GuiDropDownFlag_NoPreview", &dflags, Onyx::GuiDropDownFlag_NoPreview);
        gui->CheckBoxFlags("GuiDropDownFlag_HeightSmall", &dflags, Onyx::GuiDropDownFlag_HeightSmall);
        gui->CheckBoxFlags("GuiDropDownFlag_HeightRegular", &dflags, Onyx::GuiDropDownFlag_HeightRegular);
        gui->CheckBoxFlags("GuiDropDownFlag_HeightLargest", &dflags, Onyx::GuiDropDownFlag_HeightLargest);
        gui->CheckBoxFlags("GuiDropDownFlag_Tight", &dflags, Onyx::GuiDropDownFlag_Tight);
        if (gui->BeginDropDown("Hello", "Some preview", dflags))
        {
            static bool dummy = false;
            gui->TextRaw("Some text");
            gui->Button("I am a button in a drop down!");
            gui->CheckBox("You can pretty much put whatever you want in here...", &dummy);

            if (gui->BeginDropDown("Even another dropdown!", "I am another preview", dflags))
            {
                for (u32 i = 0; i < 10; ++i)
                    gui->TextRaw("Bla bla");
                gui->EndDropDown();
            }

            gui->EndDropDown();
        }
        const TKit::FixedArray<TKit::StringView, 8> elements{"Element 1", "Element 2", "Element 3", "Element 4",
                                                             "Element 5", "Element 6", "Element 7", "Element 8"};
        static u32 idx = 0;
        gui->DropDown<TKit::StringView>("One-liner 1", &idx, elements, dflags);
        gui->DropDown("One-liner 2##You should not see this", &idx, "I am#part of#the same#string", dflags);
        gui->PopTree();
    }

    if (gui->PushTree("Inputs", drawLines))
    {
        static Onyx::GuiInputFlags iflags = 0;
        gui->CheckBoxFlags("GuiInputFlag_EnterReturnsTrue", &iflags, Onyx::GuiInputFlag_EnterReturnsTrue);
        gui->CheckBoxFlags("GuiInputFlag_EnterCommitsBuffer", &iflags, Onyx::GuiInputFlag_EnterCommitsBuffer);
        gui->CheckBoxFlags("GuiInputFlag_EscapeClearsAll", &iflags, Onyx::GuiInputFlag_EscapeClearsAll);
        gui->CheckBoxFlags("GuiInputFlag_EscapeEndsEdit", &iflags, Onyx::GuiInputFlag_EscapeEndsEdit);
        gui->CheckBoxFlags("GuiInputFlag_EnterEndsEdit", &iflags, Onyx::GuiInputFlag_EnterEndsEdit);
        gui->CheckBoxFlags("GuiInputFlag_AutoSelectAll", &iflags, Onyx::GuiInputFlag_AutoSelectAll);
        gui->CheckBoxFlags("GuiInputFlag_NoHorizontalScroll", &iflags, Onyx::GuiInputFlag_NoHorizontalScroll);
        gui->CheckBoxFlags("GuiInputFlag_ElideLeft", &iflags, Onyx::GuiInputFlag_ElideLeft);
        gui->CheckBoxFlags("GuiInputFlag_StepButtons", &iflags, Onyx::GuiInputFlag_StepButtons);
        gui->CheckBoxFlags("GuiInputFlag_NoUndoRedo", &iflags, Onyx::GuiInputFlag_NoUndoRedo);
        gui->CheckBoxFlags("GuiInputFlag_CursorBlink", &iflags, Onyx::GuiInputFlag_CursorBlink);
        gui->CheckBoxFlags("GuiInputFlag_MultiLine", &iflags, Onyx::GuiInputFlag_MultiLine);

        static char buf1[128] = "This is some nice text";
        gui->InputText("Text 1", buf1, 128, "I am a little hint", iflags);

        static char buf2[128] = "This is some\nmultiline\ntext\n(enable the flag!)";
        gui->InputText("Text 2", buf2, 128, {}, iflags);

        static i32 iival = 4;
        gui->InputNumeric("Some integer", &iival, "{}", "Add a number!", iflags);

        static f32 ifval = 8.f;
        gui->InputNumeric("Some float", &ifval, "{:.3f}", nullptr, iflags);
        gui->PopTree();
    }

    if (gui->PushTree("Progress bars", drawLines))
    {
        constexpr u32 top = 1200;
        static u32 current = 0;
        static f32 time = 0.f;
        static TKit::Clock clock{};
        static bool manual = false;

        gui->CheckBox("Manual", &manual);
        if (manual)
            gui->HorizontalSlider("AAA", &current, 0u, top);
        else
        {
            time += clock.Restart().AsSeconds();
            current = u32(0.5f * (1.f - Math::Sine(time)) * top);
        }
        const f32 pct = f32(current) / f32(top);

        gui->ProgressBar("PB 1", pct, "{:.1f}%", 100.f * pct);
        gui->ProgressBar("PB 2", pct, "{}/{}", current, top);
        gui->ProgressBar("Indeterminate", "Waiting...", -time);

        gui->PopTree();
    }

    if (gui->PushTree("Popups", drawLines))
    {
        static Onyx::GuiWindowFlags pflags = Onyx::GuiWindowFlag_BringToTop | Onyx::GuiWindowFlag_AutoResize;
        editDemoWindowFlags(gui, &pflags);

        if (gui->Button("Open popup"))
            gui->OpenPopup("Popup example");

        if (gui->BeginPopup("Popup example", pflags))
        {
            gui->TextRaw("I am a popup");
            if (gui->Button("Another one?"))
                gui->OpenPopup("Yes, another one");

            gui->SetItemTooltipRaw("This will open another popup!");

            if (gui->BeginPopup("Yes, another one", pflags))
            {
                gui->TextRaw("Hi!");

                static u32 value = 3;
                gui->SetNextTextId(gui->IdFromStack("Text id"));
                gui->Text("Right click me and change the value!: {}", value);
                if (gui->BeginPopupContextItem("Value edit",
                                               Onyx::GuiWindowFlag_AutoResize | Onyx::GuiWindowFlag_BringToTop))
                {
                    gui->InputNumeric("Value", &value);
                    gui->EndPopup();
                }

                if (gui->Button("Close##Two"))
                    gui->CloseCurrentPopup();
                gui->EndPopup();
            }

            if (gui->Button("Close##One"))
                gui->CloseCurrentPopup();
            gui->EndPopup();
        }
        gui->PopTree();
    }

    if (gui->PushTree("Queries", drawLines))
    {
        gui->HorizontalSeparator("Focus flags");
        static Onyx::GuiFocusFlags qflags = 0;

        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByWindow", &qflags, Onyx::GuiFocusFlag_AllowBlockedByWindow);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByWindowGrab", &qflags,
                           Onyx::GuiFocusFlag_AllowBlockedByWindowGrab);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByPressedItem", &qflags,
                           Onyx::GuiFocusFlag_AllowBlockedByPressedItem);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByActiveItem", &qflags,
                           Onyx::GuiFocusFlag_AllowBlockedByActiveItem);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByPopup", &qflags, Onyx::GuiFocusFlag_AllowBlockedByPopup);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByPopupCollapse", &qflags,
                           Onyx::GuiFocusFlag_AllowBlockedByPopupCollapse);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByDisabled", &qflags, Onyx::GuiFocusFlag_AllowBlockedByDisabled);
        gui->CheckBoxFlags("GuiFocusFlag_AllowBlockedByDrag", &qflags, Onyx::GuiFocusFlag_AllowBlockedByDrag);
        gui->CheckBoxFlags("GuiFocusFlag_NoSharedDelay", &qflags, Onyx::GuiFocusFlag_NoSharedDelay);

        gui->BeginDisabled(qflags & Onyx::GuiFocusFlag_NormalDelay);
        gui->CheckBoxFlags("GuiFocusFlag_ShortDelay", &qflags, Onyx::GuiFocusFlag_ShortDelay);
        gui->EndDisabled();

        gui->BeginDisabled(qflags & Onyx::GuiFocusFlag_ShortDelay);
        gui->CheckBoxFlags("GuiFocusFlag_NormalDelay", &qflags, Onyx::GuiFocusFlag_NormalDelay);
        gui->EndDisabled();

        gui->CheckBoxFlags("GuiFocusFlag_Stationary", &qflags, Onyx::GuiFocusFlag_Stationary);

        gui->HorizontalSeparator("Interaction flags");
        static Onyx::GuiInteractionFlags interFlags = 0;
        gui->CheckBoxFlags("GuiInteractionFlag_PressedEvenWhenAwayFromHover", &interFlags,
                           Onyx::GuiInteractionFlag_PressedEvenWhenAwayFromHover);

        gui->HorizontalSeparator("The experiment");
        static u32 widget = 0;
        gui->DropDown("Widget", &widget,
                      "Button#CheckBox#RadioButton#Tree#Selectable#HorizontalSlider#HorizontalDrag#"
                      "VerticalSlider#VerticalDrag#ColorEditor#ColorButton#DropDown#InputText#InputNumeric#"
                      "Text#ColorPreview#ColorPicker");

        enum : u32
        {
            Widget_Button,
            Widget_CheckBox,
            Widget_RadioButton,
            Widget_Tree,
            Widget_Selectable,
            Widget_HorizontalSlider,
            Widget_HorizontalDrag,
            Widget_VerticalSlider,
            Widget_VerticalDrag,
            Widget_ColorEditor,
            Widget_ColorButton,
            Widget_DropDown,
            Widget_InputText,
            Widget_InputNumeric,
            Widget_Text,
            Widget_ColorPreview,
            Widget_ColorPicker
        };

        static bool qbool = false;
        static u32 qradio = 0;
        static f32v2 qvec = 5.f;
        static i32 qint = 3;
        static Onyx::Color qcolor = Onyx::Color_Sky;
        static char qbuf[32] = "Hello";
        static u32 qdropdown = 0;

        switch (widget)
        {
        case Widget_Button:
            gui->Button("I am to be queried");
            break;
        case Widget_CheckBox:
            gui->CheckBox("I am to be queried", &qbool);
            break;
        case Widget_RadioButton:
            gui->RadioButton("I am to be queried", &qradio, 0);
            break;
        case Widget_Tree:
            if (gui->PushTree("I am to be queried"))
                gui->PopTree();
            break;
        case Widget_Selectable:
            gui->Selectable("I am to be queried", &qbool);
            break;
        case Widget_HorizontalSlider:
            gui->HorizontalSlider("I am to be queried", &qvec, 0.f, 10.f);
            break;
        case Widget_HorizontalDrag:
            gui->HorizontalDrag("I am to be queried", &qvec, 0.1f, 0.f, 10.f);
            break;
        case Widget_VerticalSlider:
            gui->VerticalSlider("I am to be queried", &qvec, 0.f, 10.f);
            break;
        case Widget_VerticalDrag:
            gui->VerticalDrag("I am to be queried", &qvec, 0.1f, 0.f, 10.f);
            break;
        case Widget_ColorEditor:
            gui->ColorEditor("I am to be queried", &qcolor);
            break;
        case Widget_ColorButton:
            gui->ColorButton("I am to be queried", &qcolor);
            break;
        case Widget_DropDown:
            gui->DropDown("I am to be queried", &qdropdown, "Option A#Option B#Option C");
            break;
        case Widget_InputText:
            gui->InputText("I am to be queried", qbuf, 32);
            break;
        case Widget_InputNumeric:
            gui->InputNumeric("I am to be queried", &qint);
            break;
        case Widget_Text:
            gui->SetNextTextId(gui->IdFromStack("QueryText"));
            gui->TextRaw("I am to be queried");
            break;
        case Widget_ColorPreview:
            gui->ColorPreview("I am to be queried", qcolor);
            break;
        case Widget_ColorPicker:
            gui->ColorPicker("I am to be queried", &qcolor);
            break;
        }

        const bool hovered = gui->IsItemHovered(qflags);
        const bool opened = gui->IsItemOpened();
        const Onyx::GuiFocusQueryFlags fqflags = gui->QueryItemFocusStatus();
        const Onyx::GuiInteractionQueryFlags iqflags = gui->QueryItemInteraction(interFlags);

        gui->HorizontalSeparator("Hovering info");
        gui->Text("Hovered: {}", hovered);
        gui->Text("Natively hovered: {}", bool(fqflags & Onyx::GuiFocusQueryFlag_Hovered));
        gui->Text("Blocked by window: {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByWindow));
        gui->Text("Blocked by window grab: {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByWindowGrab));
        gui->Text("Blocked by pressed item: {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByPressedItem));
        gui->Text("Blocked by active item: {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByActiveItem));
        gui->Text("Blocked by popup : {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByPopup));
        gui->Text("Blocked by popup collapse : {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByPopupCollapse));
        gui->Text("Blocked by disabled : {}", bool(fqflags & Onyx::GuiFocusQueryFlag_BlockedByDisabled));

        gui->HorizontalSeparator("Interaction info");

        static TKit::Clock lclickClock{};
        static TKit::Clock rclickClock{};
        static TKit::Clock dclickClock{};
        static TKit::Clock actClock{};
        static TKit::Clock deactClock{};
        static TKit::Clock deactAeClock{};

        if (iqflags & Onyx::GuiInteractionQueryFlag_LeftClicked)
            lclickClock.Restart();
        if (iqflags & Onyx::GuiInteractionQueryFlag_RightClicked)
            rclickClock.Restart();
        if (iqflags & Onyx::GuiInteractionQueryFlag_DoubleClicked)
            dclickClock.Restart();
        if (iqflags & Onyx::GuiInteractionQueryFlag_Activated)
            actClock.Restart();
        if (iqflags & Onyx::GuiInteractionQueryFlag_Deactivated)
            deactClock.Restart();
        if (iqflags & Onyx::GuiInteractionQueryFlag_DeactivatedAfterEdit)
            deactAeClock.Restart();

        gui->Text("Natively hovered: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_Hovered));
        gui->Text("Pressed: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_Pressed));
        gui->Text("Left clicked: {:.1f} seconds ago", lclickClock.GetElapsed().AsSeconds());
        gui->Text("Right clicked: {:.1f} seconds ago", rclickClock.GetElapsed().AsSeconds());
        gui->Text("Double clicked: {:.1f} seconds ago", dclickClock.GetElapsed().AsSeconds());
        gui->Text("Active: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_Active));
        gui->Text("Activated: {:.1f} seconds ago", actClock.GetElapsed().AsSeconds());
        gui->Text("Deactivated: {:.1f} seconds ago", deactClock.GetElapsed().AsSeconds());
        gui->Text("Deactivated after edit: {:.1f} seconds ago", deactAeClock.GetElapsed().AsSeconds());
        gui->Text("Dragged: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_DragSource));
        gui->Text("Drag hovered: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_DragTarget));
        gui->Text("Popup open: {}", bool(iqflags & Onyx::GuiInteractionQueryFlag_PopupOpen));

        gui->HorizontalSeparator("State info");
        gui->Text("Opened: {}", opened);

        gui->HorizontalSeparator("Interaction info");
        gui->Text("Want capture mouse: {}", gui->WantCaptureMouse());
        gui->Text("Want capture scroll: {}", gui->WantCaptureScroll());
        gui->Text("Want capture keyboard: {}", gui->WantCaptureKeyboard());

        gui->PopTree();
    }

    if (gui->PushTree("Selectables", drawLines))
    {
        static Onyx::GuiSelectableFlags sflags = 0;

        gui->CheckBoxFlags("GuiSelectableFlag_SpanLabelWidth", &sflags, Onyx::GuiSelectableFlag_SpanLabelWidth);
        gui->CheckBoxFlags("GuiSelectableFlag_SelectOnDoubleClick", &sflags,
                           Onyx::GuiSelectableFlag_SelectOnDoubleClick);
        gui->CheckBoxFlags("GuiSelectableFlag_Highlight", &sflags, Onyx::GuiSelectableFlag_Highlight);
        gui->CheckBoxFlags("GuiSelectableFlag_CheckBox", &sflags, Onyx::GuiSelectableFlag_CheckBox);

        gui->Selectable("I am not selected at all##One", false, sflags);
        gui->Selectable("I am permanently selected", true, sflags);
        gui->Selectable("I am not selected at all##Two", false, sflags);

        static bool enabled[3] = {false, false, false};
        gui->Selectable("I can be toggled on and off##One", &enabled[0], sflags);
        gui->Selectable("I can be toggled on and off##Two", &enabled[1], sflags);

        gui->BeginSelectable(&enabled[2], sflags);
        gui->TextRaw("I am a fancy selectable");
        gui->TextRaw("I even have multiple lines");
        gui->EndSelectable();

        const TKit::FixedArray<TKit::StringView, 8> elements{"Element 1", "Element 2", "Element 3", "Element 4",
                                                             "Element 5", "Element 6", "Element 7", "Element 8"};

        static u32 idx = 0;
        gui->ListBox<TKit::StringView>("List box 1", &idx, elements, sflags);
        gui->ListBox("List box 2##You should not see this", &idx, "I am#part of#the same#string", sflags);

        gui->PopTree();
    }

    if (gui->PushTree("Scroll area", drawLines))
    {
        static f32v2 dimensions = {400.f, 200.f};
        static bool xunlim = true;
        static Onyx::GuiScrollFlags sflags = 0;
        gui->CheckBoxFlags("GuiScrollFlag_Borders", &sflags, Onyx::GuiScrollFlag_Borders);
        gui->CheckBoxFlags("GuiScrollFlag_Title", &sflags, Onyx::GuiScrollFlag_Title);
        gui->CheckBoxFlags("GuiScrollFlag_NoBackground", &sflags, Onyx::GuiScrollFlag_NoBackground);
        gui->CheckBoxFlags("GuiScrollFlag_NoScrollBar", &sflags, Onyx::GuiScrollFlag_NoScrollBar);
        gui->CheckBoxFlags("GuiScrollFlag_NoVerticalScroll", &sflags, Onyx::GuiScrollFlag_NoVerticalScroll);
        gui->CheckBoxFlags("GuiScrollFlag_HorizontalScroll", &sflags, Onyx::GuiScrollFlag_HorizontalScroll);

        gui->CheckBox("Unlimited width", &xunlim);
        if (xunlim)
            gui->HorizontalSlider("Maximum height", &dimensions[1], 50.f, 800.f, "{:.0f}");
        else
            gui->HorizontalSlider("Maximum dimensions", &dimensions, 50.f, 800.f, "{:.0f}");

        gui->BeginScroll("Title", {xunlim ? TKIT_F32_MAX : dimensions[0], dimensions[1]}, sflags);

        // gui->TextRaw("I am a long text that will require you to scroll horizontally to read fully, allowing me to "
        //             "showcase the feature");
        gui->Button("I am a useless button");
        if (gui->PushTree("Some content", Onyx::GuiTreeFlag_StartOpen))
        {
            for (u32 i = 0; i < 10; ++i)
                gui->Text("Bla bla");
            gui->PopTree();
        }

        gui->BeginScroll("I am yet another scroll", {200.f, 200.f}, sflags);
        if (gui->PushTree("Some more content"))
        {
            for (u32 i = 0; i < 10; ++i)
                gui->Text("Bla bla");
            gui->PopTree();
        }
        gui->EndScroll();

        gui->EndScroll();
        gui->PopTree();
    }

    if (gui->PushTree("Sliders/Drags", drawLines))
    {
        static Onyx::GuiSliderFlags sflags = 0;
        gui->CheckBoxFlags("GuiSliderFlag_ClampOnInput", &sflags, Onyx::GuiSliderFlag_ClampOnInput);
        gui->CheckBoxFlags("GuiSliderFlag_Logarithmic", &sflags, Onyx::GuiSliderFlag_Logarithmic);
        gui->CheckBoxFlags("GuiSliderFlag_NoRoundToFormat", &sflags, Onyx::GuiSliderFlag_NoRoundToFormat);
        gui->CheckBoxFlags("GuiSliderFlag_NoInput", &sflags, Onyx::GuiSliderFlag_NoInput);
        gui->CheckBoxFlags("GuiSliderFlag_NoValueLabelClamp", &sflags, Onyx::GuiSliderFlag_NoValueLabelClamp);

        gui->HorizontalSeparator("Horizontal sliders");
        static f32 fval[2] = {4, 7};
        gui->Text("Underlying values: {:.2f}, {:.2f}", fval[0], fval[1]);

        gui->HorizontalSlider("My slider float", fval, 0.f, 10.f, "Value: {:.1f}", 2, sflags);
        gui->HorizontalSlider("My other slider float", fval, -10.f, 20.f, "{:.2f}", 1, sflags);

        static i32 ival = 7;
        gui->Text("Underlying value: {}", ival);
        gui->HorizontalSlider("My slider int", &ival, -3, 28, nullptr, 1, sflags);
        gui->HorizontalSlider("My small slider int", &ival, 0, 2, nullptr, 1, sflags);

        gui->HorizontalSeparator("Horizontal drags");
        static f32 speed = 0.1f;
        gui->HorizontalSlider("Drag speed", &speed, 1e-2f, 10.f, "{:.2f}", 1, Onyx::GuiSliderFlag_Logarithmic);

        gui->HorizontalDrag("My drag float", fval, speed, 0.f, 10.f, "Value: {:.1f}", 2, sflags);
        gui->HorizontalDrag("My other drag float", fval, speed, -10.f, 20.f, "{:.2f}", 1, sflags);

        gui->HorizontalDrag("My drag int", &ival, speed, -3, 28, nullptr, 1, sflags);
        gui->HorizontalDrag("My small drag int", &ival, speed, 0, 2, nullptr, 1, sflags);

        static u32 uval2[3] = {7, 2, 5};
        gui->HorizontalDrag("My drag uint", uval2, speed, 1, 87, nullptr, 3, sflags);

        gui->PushId("Vertical");

        gui->HorizontalSeparator("Vertical sliders");

        gui->PushPanel(LayoutDirection_LeftToRight);

        gui->VerticalSlider("My slider float", fval, 0.f, 10.f, "Value: {:.1f}", 2, sflags);
        gui->VerticalSlider("My other slider float", fval, -10.f, 20.f, "{:.2f}", 1, sflags);

        gui->VerticalSlider("My slider int", &ival, -3, 28, nullptr, 1, sflags);
        gui->VerticalSlider("My small slider int", &ival, 0, 2, nullptr, 1, sflags);

        gui->PopPanel();

        gui->HorizontalSeparator("Vertical drags");

        gui->PushPanel(LayoutDirection_LeftToRight);

        gui->VerticalDrag("My drag float", fval, speed, 0.f, 10.f, "Value: {:.1f}", 2, sflags);
        gui->VerticalDrag("My other drag float", fval, speed, -10.f, 20.f, "{:.2f}", 1, sflags);

        gui->VerticalDrag("My drag int", &ival, speed, -3, 28, nullptr, 1, sflags);
        gui->VerticalDrag("My small drag int", &ival, speed, 0, 2, nullptr, 1, sflags);

        gui->VerticalDrag("My drag uint", uval2, speed, 1, 87, nullptr, 3, sflags);

        gui->PopPanel();
        gui->PopId();

        gui->PopTree();
    }

    if (gui->PushTree("Tabs", drawLines))
    {
        static Onyx::GuiTabBarFlags tflags = 0;
        static bool tab1 = true;
        static bool tab3 = true;
        gui->CheckBoxFlags("GuiTabBarFlag_Reorderable", &tflags, Onyx::GuiTabBarFlag_Reorderable);
        gui->CheckBoxFlags("GuiTabBarFlag_NoBottomLine", &tflags, Onyx::GuiTabBarFlag_NoBottomLine);
        gui->CheckBoxFlags("GuiTabBarFlag_HideTabBar", &tflags, Onyx::GuiTabBarFlag_HideTabBar);
        gui->CheckBoxFlags("GuiTabBarFlag_NoHorizontalScroll", &tflags, Onyx::GuiTabBarFlag_NoHorizontalScroll);
        gui->CheckBox("Enable tab 1", &tab1);
        gui->CheckBox("Enable tab 3", &tab3);

        gui->BeginTabBar("Example", tflags);
        if (gui->BeginTab("Tab 1", &tab1, Onyx::GuiTabFlag_StartOpen))
        {
            gui->TextRaw("I am tab 1");
            gui->EndTab();
        }
        if (gui->BeginTab("Tab 2"))
        {
            gui->TextRaw("I am tab 2");
            gui->BeginTabBar("Nested");

            if (gui->BeginTab("Hello", Onyx::GuiTabFlag_StartOpen))
            {
                gui->TextRaw("I am text inside a nested tab");
                gui->EndTab();
            }
            if (gui->BeginTab("Hi!"))
            {
                gui->TextRaw("I am also text inside a nested tab");
                gui->EndTab();
            }
            gui->EndTabBar();

            gui->EndTab();
        }
        if (gui->BeginTab("Tab 3", &tab3))
        {
            gui->TextRaw("I am tab 3");
            gui->EndTab();
        }
        gui->EndTabBar();
        gui->PopTree();
    }

    if (gui->PushTree("Text", drawLines))
    {
        gui->TextRaw("This is some raw text");
        gui->TextRaw(Onyx::TextMode_Wrapped,
                     "This is some text that should wrap because it is too long to fit into the width of the window");
        gui->TextIconRaw(0x2A, "A bullet!");
        gui->TextIcon(0x3E, "Here is the delta time again: {:.2f} ms", ftime);
        gui->PopTree();
    }

    if (gui->PushTree("Tooltips", drawLines))
    {
        static Onyx::GuiTooltipFlags tflags = 0;
        gui->CheckBoxFlags("GuiTooltipFlag_NoPromotion", &tflags, Onyx::GuiTooltipFlag_NoPromotion);

        gui->Button("I am an instant tooltip", Onyx::GuiButtonFlag_SpanFullWidth);
        if (gui->IsItemHovered())
            gui->SetTooltip(tflags, "I am instant!");

        gui->Button("I am a short-delayed tooltip", Onyx::GuiButtonFlag_SpanFullWidth);
        if (gui->IsItemHovered(Onyx::GuiFocusFlag_ShortDelay))
            gui->SetTooltip(tflags, "I am a bit delayed!");

        gui->Button("I am a normal-delayed tooltip", Onyx::GuiButtonFlag_SpanFullWidth);
        if (gui->IsItemHovered(Onyx::GuiFocusFlag_NormalDelay))
            gui->SetTooltip(tflags, "I am delayed!");

        gui->Button("I am a stationary tooltip", Onyx::GuiButtonFlag_SpanFullWidth);
        if (gui->IsItemHovered(Onyx::GuiFocusFlag_Stationary | Onyx::GuiFocusFlag_NormalDelay))
            gui->SetTooltip(tflags, "I am stationary!");
        gui->PopTree();
    }

    if (gui->PushTree("Trees", drawLines))
    {
        static Onyx::GuiTreeFlags tflags = 0;
        gui->CheckBoxFlags("GuiTreeFlag_DrawLines", &tflags, drawLines);
        gui->CheckBoxFlags("GuiTreeFlag_ToggleOnArrow", &tflags, Onyx::GuiTreeFlag_ToggleOnArrow);
        gui->CheckBoxFlags("GuiTreeFlag_OpenOnDoubleClick", &tflags, Onyx::GuiTreeFlag_OpenOnDoubleClick);
        gui->CheckBoxFlags("GuiTreeFlag_SpanLabelWidth", &tflags, Onyx::GuiTreeFlag_SpanLabelWidth);
        gui->CheckBoxFlags("GuiTreeFlag_Framed", &tflags, Onyx::GuiTreeFlag_Framed);
        gui->CheckBoxFlags("GuiTreeFlag_NoIndent", &tflags, Onyx::GuiTreeFlag_NoIndent);

        if (gui->PushTree("Click me", tflags))
        {
            if (gui->PushTree("Simple example", tflags))
            {
                gui->Button("Hello");
                gui->PopTree();
            }
            if (gui->PushTree("I am open", tflags | Onyx::GuiTreeFlag_StartOpen))
            {
                gui->Text("You can see me");
                gui->PopTree();
            }
            gui->PopTree();
        }
        gui->PopTree();
    }
    gui->EndDisabled();
}

void Gui::ShowDemo(bool *enabled)
{
    TKIT_PROFILE_NSCOPE("Onyx::Gui::Demo");
    static Onyx::GuiWindowFlags wflags = 0;

    Gui *gui = this;

    if (gui->Flags & GuiFlag_FloatingMode)
        s_FullScreenDockSpace = false;
    if (s_FullScreenDockSpace)
        gui->FullScreenDockSpace(Onyx::GuiDockNodeFlag_CanBeEmpty,
                                 Onyx::GuiWindowFlag_NoBackground | Onyx::GuiWindowFlag_MousePassThrough |
                                     Onyx::GuiWindowFlag_DockSpaceUndockWhenNotSubmitted);

    if (s_EnableMainMenu && gui->BeginMainMenuBar())
    {
        drawDemoMenus(gui);
        gui->EndMainMenuBar();
    }

    if (gui->BeginWindow("Gui demo", enabled, wflags | Onyx::GuiWindowFlag_MenuBar))
    {
        drawDemoContents(gui, gui->Flags, wflags, 0);
        gui->EndWindow();
    }

    if (gui->BeginWindow("Window settings", &s_EnableSettings, wflags))
    {
        if (gui->BeginMenuBar())
        {
            drawDemoMenus(gui);
            gui->EndMenuBar();
        }
        editDemoWindowFlags(gui, &wflags);
        gui->EndWindow();
    }
    if (gui->BeginWindow("Style editor", &s_EnableStyleEditor, wflags))
    {
        gui->ShowStyleEditor();
        gui->EndWindow();
    }
#ifdef TKIT_ENABLE_ENSURE
    if (gui->BeginWindow("Tier allocator statistics", &s_EnableTier, wflags))
    {
        gui->ShowTierAllocatorStatistics();
        gui->EndWindow();
    }
#endif

    if (gui->BeginWindow("Gui demo"))
    {
        if (gui->PushTree("Miscellaneous", Onyx::GuiTreeFlag_DrawLines))
        {
            gui->TextRaw(Onyx::TextMode_Wrapped, "Nothing to see here! This is extra content to demonstrate "
                                                 "appending multiple times to a window after it has "
                                                 "been closed");
            if (gui->BeginMenu("A rogue menu item"))
            {
                drawDemoMenus(gui);
                gui->EndMenu();
            }
            gui->PopTree();
        }
        gui->EndWindow();
    }
}

template <typename... Args> static TKit::StackString fmt(const fmt::format_string<Args...> str, Args &&...args)
{
    return TKit::StackString::Format(str, std::forward<Args>(args)...);
}

#ifdef TKIT_ENABLE_ENSURE
static TKit::StackString fmts(const usz bytes)
{
    if (bytes > 1_gib)
        return fmt("{:.2f} gib", f32(bytes) / f32(1_gib));
    if (bytes > 1_mib)
        return fmt("{:.2f} mib", f32(bytes) / f32(1_mib));
    if (bytes > 1_kib)
        return fmt("{:.2f} kib", f32(bytes) / f32(1_kib));
    return fmt("{:L} b", bytes);
}
void Gui::ShowTierAllocatorStatistics()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    const auto &tiers = tier->GetTiers();
    Text("Allocations: {:L}", tier->GetAllocationCount());
    Text("Deallocations: {:L}", tier->GetDeallocationCount());
    Text("Net: {:L}", tier->GetAllocationCount() - tier->GetDeallocationCount());
    Text("Memory used by the allocator: {}", fmts(tier->GetBufferSize()));
    usz totMem = 0;
    for (u32 i = 0; i < tiers.GetSize(); ++i)
    {
        const auto &t = tiers[i];
        const u32 usedSlots = t.Allocations - t.Deallocations;
        const u32 slots = t.Slots;
        const f32 pct = f32(usedSlots) / f32(slots);

        using String = TKit::StackString;

        const String text = String::Format("Slots: {}/{}", usedSlots, slots);
        const String title = String::Format("Tier: {}/{}", i + 1, tiers.GetSize());

        ProgressBar({&t, title}, text, pct);
        const usz usedMem = t.AllocationSize * usedSlots;
        totMem += usedMem;
        if (BeginItemTooltip())
        {
            const String fmtUsedMem = fmts(usedMem);
            const String fmtTotalMem = fmts(t.Size);

            const String fmtRangeUpper = fmts(t.AllocationSize);
            const String fmtRangeLower = fmts(i == (tiers.GetSize() - 1) ? 0 : tiers[i + 1].AllocationSize + 1);

            Text("Used memory: {}/{}", fmtUsedMem, fmtTotalMem);
            Text("Allocation range: {} - {}", fmtRangeLower, fmtRangeUpper);
            Text("Slots stolen: {}", t.SlotsStolen);
            Text("Slots removed: {}", t.SlotsRemoved);
            EndTooltip();
        }
    }
    Text("Total memory usage: {}/{}", fmts(totMem), fmts(tier->GetBufferSize()));
}
#endif

void Gui::ShowStyleEditor()
{
    TKIT_PROFILE_NSCOPE("Onyx::Gui::StyleEditor");
    Layout *ly = m_Active->GetActiveLayout();

    constexpr u32 bufSize = 128;
    static char colorFilter[bufSize] = {0};

    TextRaw("Welcome to the (pretty minimal) style editor! Right click any item to reset it to default");

    BeginTabBar("Style");

    if (BeginTab("Colors", GuiTabFlag_StartOpen))
    {
        const auto colorEditor = [&](const TKit::StringView str, const u32 col) {
            if (colorFilter[0] != 0 && !str.Contains(colorFilter))
                return;

            static TKit::Clock flashClock{};
            static GuiColors backup;
            static u32 flashing = TKIT_U32_MAX;

            ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_LeftToRight,
                                   .Alignment = TopLeft,
                                   .Sizing = {grow(), fit()},
                                   .ChildGap = m_Style[GuiStyle_ChildGap]});
            PushId(str);
            if (Button("?"))
            {
                flashing = col;
                backup[col] = m_Style.Colors[col];
                flashClock.Restart();
            }
            if (BeginItemTooltip(GuiFocusFlag_ShortDelay))
            {
                TextRaw("Press this button to flash this color and easily identify where it is used");
                EndTooltip();
            }

            if (flashing == col)
            {
                const f32 elapsed = flashClock.GetElapsed().AsSeconds();
                if (elapsed < 1.f)
                {
                    const f32 t = 0.5f * (1.f - Math::Sine(10.f * elapsed));
                    m_Style.Colors[col] = Color{t, 4.f * t * (1.f - t), 1.f - t};
                }
                else if (flashing == col)
                {
                    m_Style.Colors[col] = backup[col];
                    flashing = TKIT_U32_MAX;
                }
            }

            ColorEditor(fmt("[{}] {}", col, str), &m_Style.Colors[col]);
            if (BeginPopupContextItem({IdFromStack(col), "Default"},
                                      GuiWindowFlag_AutoResize | GuiWindowFlag_BringToTop | GuiWindowFlag_NoHeaderBar))
            {
                if (Button("Reset to default"))
                {
                    m_Style.Colors[col] = m_DefaultStyle.Colors[col];
                    CloseCurrentPopup();
                }

                EndPopup();
            }
            PopId();
            ly->EndPanel();
        };

        InputText("Filter##Colors", colorFilter, bufSize);

        colorEditor("None", GuiColor_None);
        colorEditor("Text", GuiColor_Text);
        colorEditor("Line", GuiColor_Line);
        colorEditor("DockPreview", GuiColor_DockPreview);
        colorEditor("DockSpaceBackground", GuiColor_DockSpaceBackground);
        colorEditor("DragOutline", GuiColor_DragOutline);
        colorEditor("InputCursor", GuiColor_InputCursor);
        colorEditor("InputHighlight", GuiColor_InputHighlight);
        colorEditor("InputBackgroundIdle", GuiColor_InputBackgroundIdle);
        colorEditor("InputBackgroundHovered", GuiColor_InputBackgroundHovered);
        colorEditor("InputBackgroundActive", GuiColor_InputBackgroundActive);
        colorEditor("WindowBorderIdle", GuiColor_WindowBorderIdle);
        colorEditor("WindowBorderHovered", GuiColor_WindowBorderHovered);
        colorEditor("WindowBorderPressed", GuiColor_WindowBorderPressed);
        colorEditor("Header", GuiColor_Header);
        colorEditor("ButtonIdle", GuiColor_ButtonIdle);
        colorEditor("ButtonHovered", GuiColor_ButtonHovered);
        colorEditor("ButtonPressed", GuiColor_ButtonPressed);
        colorEditor("CheckBoxIdle", GuiColor_CheckBoxIdle);
        colorEditor("CheckBoxHovered", GuiColor_CheckBoxHovered);
        colorEditor("CheckBoxPressed", GuiColor_CheckBoxPressed);
        colorEditor("CheckBoxInner", GuiColor_CheckBoxInner);
        colorEditor("SliderIdle", GuiColor_SliderIdle);
        colorEditor("SliderHovered", GuiColor_SliderHovered);
        colorEditor("SliderPressed", GuiColor_SliderPressed);
        colorEditor("SliderInner", GuiColor_SliderInner);
        colorEditor("DragIdle", GuiColor_DragIdle);
        colorEditor("DragHovered", GuiColor_DragHovered);
        colorEditor("DragPressed", GuiColor_DragPressed);
        colorEditor("TreeIdle", GuiColor_TreeIdle);
        colorEditor("TreeHovered", GuiColor_TreeHovered);
        colorEditor("TreePressed", GuiColor_TreePressed);
        colorEditor("DropDownIdle", GuiColor_DropDownIdle);
        colorEditor("DropDownHovered", GuiColor_DropDownHovered);
        colorEditor("DropDownPressed", GuiColor_DropDownPressed);
        colorEditor("DropDownButton", GuiColor_DropDownButton);
        colorEditor("SelectableIdle", GuiColor_SelectableIdle);
        colorEditor("SelectableHovered", GuiColor_SelectableHovered);
        colorEditor("SelectablePressed", GuiColor_SelectablePressed);
        colorEditor("MenuItemIdle", GuiColor_MenuItemIdle);
        colorEditor("MenuItemHovered", GuiColor_MenuItemHovered);
        colorEditor("MenuItemPressed", GuiColor_MenuItemPressed);
        colorEditor("MenuBoxBackground", GuiColor_MenuBoxBackground);
        colorEditor("ScrollBarIdle", GuiColor_ScrollBarIdle);
        colorEditor("ScrollBarHovered", GuiColor_ScrollBarHovered);
        colorEditor("ScrollBarPressed", GuiColor_ScrollBarPressed);
        colorEditor("ScrollAreaBorders", GuiColor_ScrollAreaBorders);
        colorEditor("ProgressBarBackground", GuiColor_ProgressBarBackground);
        colorEditor("ProgressBarInner", GuiColor_ProgressBarInner);
        colorEditor("PopupBackground", GuiColor_PopupBackground);
        colorEditor("WindowBackgroundExpanded", GuiColor_WindowBackgroundExpanded);
        colorEditor("WindowBackgroundCollapsed", GuiColor_WindowBackgroundCollapsed);
        colorEditor("HeaderBackgroundExpanded", GuiColor_HeaderBackgroundExpanded);
        colorEditor("HeaderBackgroundCollapsed", GuiColor_HeaderBackgroundCollapsed);
        colorEditor("MenuBarBackground", GuiColor_MenuBarBackground);
        EndTab();
    }

    if (BeginTab("Variables"))
    {
        static char varFilter[bufSize] = {0};
        const auto varSlider = [&](const TKit::StringView str, const u32 var, const f32 mn, const f32 mx) {
            if (varFilter[0] != 0 && !str.Contains(varFilter))
                return;

            PushId(str);
            HorizontalSlider(fmt("[{}] {}", var, str), &m_Style.Variables[var], mn, mx);
            if (BeginPopupContextItem({IdFromStack(var), "Default"},
                                      GuiWindowFlag_AutoResize | GuiWindowFlag_BringToTop | GuiWindowFlag_NoHeaderBar))
            {
                if (Button("Reset to default"))
                {
                    m_Style.Variables[var] = m_DefaultStyle.Variables[var];
                    CloseCurrentPopup();
                }

                EndPopup();
            }
            PopId();
        };

        InputText("Filter##Variables", varFilter, bufSize);

        varSlider("FontSize", GuiStyle_FontSize, 1.f, 100.f);
        varSlider("UnicodeSize", GuiStyle_UnicodeSize, 1.f, 100.f);
        varSlider("IndentWidth", GuiStyle_IndentWidth, 1.f, 100.f);
        varSlider("ChildGap", GuiStyle_ChildGap, 0.f, 50.f);
        varSlider("CursorBlinkFrequency", GuiStyle_CursorBlinkFrequency, 0.f, 50.f);
        varSlider("HeaderRadius", GuiStyle_HeaderRadius, 0.f, 50.f);
        varSlider("MenuBarRadius", GuiStyle_MenuBarRadius, 0.f, 50.f);
        varSlider("DropDownRadius", GuiStyle_DropDownRadius, 0.f, 50.f);
        varSlider("DropDownPopupRadius", GuiStyle_DropDownPopupRadius, 0.f, 50.f);
        varSlider("DragThreshold", GuiStyle_DragThreshold, 0.f, 50.f);
        varSlider("DragOutlineWidth", GuiStyle_DragOutlineWidth, 0.f, 1.f);
        varSlider("ScrollAreaBorderRadius", GuiStyle_ScrollAreaBorderRadius, 0.f, 50.f);
        varSlider("TreeRadius", GuiStyle_TreeRadius, 0.f, 50.f);
        varSlider("InputBoxRadius", GuiStyle_InputBoxRadius, 0.f, 50.f);
        varSlider("ButtonRadius", GuiStyle_ButtonRadius, 0.f, 50.f);
        varSlider("CheckBoxRadius", GuiStyle_CheckBoxRadius, 0.f, 50.f);
        varSlider("SelectableRadius", GuiStyle_SelectableRadius, 0.f, 50.f);
        varSlider("SelectableCheckBoxRadius", GuiStyle_SelectableCheckBoxRadius, 0.f, 50.f);
        varSlider("TooltipRadius", GuiStyle_TooltipRadius, 0.f, 50.f);
        varSlider("ImageRadius", GuiStyle_ImageRadius, 0.f, 50.f);
        varSlider("TabRadius", GuiStyle_TabRadius, 0.f, 50.f);
        varSlider("TabPadding", GuiStyle_TabPadding, 0.f, 50.f);
        varSlider("TabGap", GuiStyle_TabGap, 0.f, 50.f);
        varSlider("TabBarWidth", GuiStyle_TabBarWidth, 0.f, 50.f);
        varSlider("TabBarRadius", GuiStyle_TabBarRadius, 0.f, 50.f);
        varSlider("LineRadius", GuiStyle_LineRadius, 0.f, 50.f);
        varSlider("LineWidth", GuiStyle_LineWidth, 0.f, 50.f);
        varSlider("SeparatorTextOffset", GuiStyle_SeparatorTextOffset, 0.f, 50.f);
        varSlider("SliderRadius", GuiStyle_SliderRadius, 0.f, 50.f);
        varSlider("SliderInnerRadius", GuiStyle_SliderInnerRadius, 0.f, 50.f);
        varSlider("VerticalSliderWidth", GuiStyle_VerticalSliderWidth, 0.f, 50.f);
        varSlider("VerticalSliderHeight", GuiStyle_VerticalSliderHeight, 0.f, 300.f);
        varSlider("Alpha", GuiStyle_Alpha, 0.f, 1.f);
        varSlider("DisabledAlpha", GuiStyle_DisabledAlpha, 0.f, 1.f);
        varSlider("ListBoxMaxHeight", GuiStyle_ListBoxMaxHeight, 20.f, 500.f);
        varSlider("TooltipOffset", GuiStyle_TooltipOffset, 0.f, 100.f);
        varSlider("TooltipPadding", GuiStyle_TooltipPadding, 0.f, 50.f);
        varSlider("MainMenuBarPadding", GuiStyle_MainMenuBarPadding, 0.f, 50.f);
        varSlider("MinimumMenuWidth", GuiStyle_MinimumMenuWidth, 50.f, 500.f);
        varSlider("WindowPadding", GuiStyle_WindowPadding, 0.f, 50.f);
        varSlider("WindowBorderWidth", GuiStyle_WindowBorderWidth, 0.f, 20.f);
        varSlider("WindowRadius", GuiStyle_WindowRadius, 0.f, 50.f);
        varSlider("HeaderPadding", GuiStyle_HeaderPadding, 0.f, 50.f);
        varSlider("IconWidth", GuiStyle_IconWidth, 0.f, 100.f);
        varSlider("BorderHoverPadding", GuiStyle_BorderHoverPadding, 0.f, 50.f);
        varSlider("ContentAreaPadding", GuiStyle_ContentAreaPadding, 0.f, 50.f);
        varSlider("ScrollBarWidth", GuiStyle_ScrollBarWidth, 1.f, 50.f);
        varSlider("ScrollBarGap", GuiStyle_ScrollBarGap, 0.f, 50.f);
        varSlider("ScrollSensitivity", GuiStyle_ScrollSensitivity, 1.f, 200.f);
        varSlider("WidgetSize", GuiStyle_WidgetSize, 1.f, 100.f);
        varSlider("WidgetPadding", GuiStyle_WidgetPadding, 0.f, 50.f);
        varSlider("WidgetMinimumWidth", GuiStyle_WidgetMinimumWidth, 50.f, 1000.f);
        varSlider("SmallButtonPadding", GuiStyle_SmallButtonPadding, 0.f, 50.f);
        varSlider("MenuPadding", GuiStyle_MenuPadding, 0.f, 50.f);
        varSlider("TreeLineWidth", GuiStyle_TreeLineWidth, 0.f, 20.f);
        varSlider("ClickMilliseconds", GuiStyle_ClickMilliseconds, 50.f, 1000.f);
        varSlider("CursorWidth", GuiStyle_CursorWidth, 0.5f, 10.f);
        varSlider("HoverDelayShort", GuiStyle_HoverDelayShort, 0.f, 2.f);
        varSlider("HoverDelayNormal", GuiStyle_HoverDelayNormal, 0.f, 2.f);
        varSlider("HoverStationaryThreshold", GuiStyle_HoverStationaryThreshold, 0.f, 50.f);
        varSlider("DropDownHeightSmall", GuiStyle_DropDownHeightSmall, 20.f, 500.f);
        varSlider("DropDownHeightRegular", GuiStyle_DropDownHeightRegular, 50.f, 1000.f);
        varSlider("HintOpacity", GuiStyle_HintOpacity, 0.f, 1.f);
        varSlider("CursorOpacity", GuiStyle_CursorOpacity, 0.f, 1.f);
        varSlider("ColorPreviewSize", GuiStyle_ColorPreviewSize, 10.f, 300.f);
        varSlider("ColorPreviewRadius", GuiStyle_ColorPreviewRadius, 0.f, 50.f);
        varSlider("ColorTooltipSize", GuiStyle_ColorTooltipSize, 10.f, 300.f);
        varSlider("ColorDragTooltipSize", GuiStyle_ColorDragTooltipSize, 10.f, 300.f);
        varSlider("ColorPickerSize", GuiStyle_ColorPickerSize, 50.f, 500.f);
        EndTab();
    }

    EndTabBar();
}

/////////////////////////////////////////////
/// END DEMO
/////////////////////////////////////////////
} // namespace Onyx
// NOLINTEND(performance-unnecessary-value-param)
TKIT_COMPILER_WARNING_IGNORE_POP()
