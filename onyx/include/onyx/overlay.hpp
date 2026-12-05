// NOLINTBEGIN(performance-unnecessary-value-param)
#pragma once

#include "onyx/layout.hpp"
#include "onyx/context.hpp"
#include "onyx/window.hpp"
#include "tkit/profiling/clock.hpp"
#include "tkit/container/bit_set.hpp"
#ifdef TKIT_ENABLE_YAML_SERIALIZATION
#    include "tkit/filesystem/filesystem.hpp"
#endif

#ifndef ONYX_OVERLAY_REGISTERED_DYNAMIC_MESHES
#    define ONYX_OVERLAY_REGISTERED_DYNAMIC_MESHES 96
#endif

// in general, elements beginning with OverlayXXX are to be used by the public
// note that ive used llms support to help me with the documentation

// important overlay concepts:
// - Layout: turns the panels and text appended during a frame into positioned elements. every root window owns one, and
// everything begun inside a window (widgets, child windows, docked windows) ends up in its root's layout. queries
// return last frame's results, which is why a lot of things here run one frame behind
//
// - OverlayWindow: a window managed by the overlay system driven by a Layout object. it persists across frames and is
// found by its id, so beginning the same id in two places means the same window (unless
// OverlayWindowFlag_MergeIdWithStack is set)
//
// - root window: a window without a parent. it owns its layout, its layer and its position, so while undocked it is
// the only kind of window that can be moved, brought to focus or promoted. once docked, it appends to its host's root
// layout instead, and loses all of that until undocked
//
// - child window: a window begun for the first time inside another window's Begin/End region. its parent is fixed at
// that moment. it has no layout of its own: it is just a panel in its root's layout, at the spot where it is begun. so
// it can only be begun inside its parent, and it cannot move, be promoted, be brought to focus or be undocked
//
// - active layout: the layout a window appends to (GetActiveLayout()). a root's own one, its root's for a child window,
// and its dock host's root's for a docked window. a window "owns the active layout" when that layout is its own
//
// - NativeWindow: an OS window, with a view and a render context, able to draw geometry. it can either host multiple
// OverlayWindows or dedicate itself to a single one, adapting its size and position to it. this feature can be enabled
// with OverlayFlag_WindowPromotions
//
// - main native window: the native of the window the overlay was created on. there is none in floating mode
// (CreateFloatingOverlay()), where every root window gets a native of its own
//
// - promotion: a root window dragged out of its native gets a native of its own (it now owns its native). dragging it
// back in demotes it
//
// - float element: a floating panel drawn on top (drop downs, menus) that sticks out of its native. it gets a
// borderless OS window for as long as it is drawn so that it does not get clipped, and that window forwards its input
// to the parent
//
// - active window: a window begun this frame that is on screen. collapsed windows are active (their header shows), a
// docked window whose tab is not selected is not. most per frame state is cleared and rebuilt from active windows
//
// - layer: the draw and hover order of root windows. pressing a window brings it to the top layer, so does appearing.
// child and docked windows use their root's layer
//
// - hovered window: the top most window under the mouse, plus the windows sharing its layout up to the layout owner
//
// - focused window: the top most layered window, plus the windows sharing its layout. nothing to do with keyboard
// focus. widgets of a window that is neither hovered nor focused are blocked
//
// - popup: a root window opened by id that stays open across frames until a press lands outside of it or it is closed.
// popups stack, and every window and widget has a popup depth (0 for regular windows). only widgets at the deepest
// depth interact, so an open popup blocks everything below it
//
// - hovered/pressed/active/dragged ids: the widget under the mouse, the one held by the mouse, the one owning input (an
// input box being typed into, a slider being dragged) and the one dragged past the drag threshold. one of each at most.
// they block other widgets and window grabs, unless that widget allows it with the _AllowsInteraction flags
// - last item: the last widget submitted, along with its interaction and focus results. IsItem*() queries read it
//
// docking:
// - dock tree: a binary tree of dock nodes describing how windows are split and tabbed inside a dock host
// - dock node: an interior node splits its area in two, along an axis and with a ratio. a leaf holds windows as tabs. a
// node is not a window, just panel structure its host draws
// - dock host: the window owning a dock tree (DockRoot->Host == window), never docked itself. when begun, it builds one
// panel per node, and docked windows draw inside those. there are two kinds:
//   - dockspace: a host submitted by the user with DockSpace() or FullScreenDockSpace(). it is a root if submitted
//   outside any window (FullScreenDockSpace() always is) and a child if submitted inside one. it draws a background,
//   its nodes may be left empty (OverlayDockNodeFlag_CanBeEmpty) and it cannot hold child windows
//   - automatic dock host: an invisible host created when a window is dropped onto an undocked window, taking the
//   target's place. it is a root if the target was a root. if the target was a child, it becomes a child of the same
//   parent and sits exactly where the target is begun. it goes away once a single window is left in it
// - docked window: a window living in a leaf of a dock tree (DockParent set). it has no panel of its own: it opens its
// leaf's panel and draws in it as a tab, in its host's root layout. so its host must be begun before it every frame
// - dock source/target: the window being dragged by its header, and the window under it that would take it on release
// - submission order: the order windows are begun in a frame. docking into a child window or a dockspace is only
// allowed if the target is begun before the source, otherwise the source could not draw into it (see beginWindow())

#ifndef ONYX_INPUT_NUMERIC_BUFFER_SIZE
#    define ONYX_INPUT_NUMERIC_BUFFER_SIZE 128
#endif

namespace Onyx
{
// important overlay concepts:
// - OverlayWindow: a window managed by the overlay system driven by a Layout object
// - NativeWindow: an OS window, with a view and a render context, able to draw geometry. it can either host multiple
// OverlayWindows or dedicate itself to a single one, adapting its size and position to it. this feature can be enabled
// with OverlayFlag_WindowPromotions

/////////////////////////////////////////////
/// FLAG DEFINITIONS
/////////////////////////////////////////////

using OverlayButtonFlags = u8;
using OverlayColorFlags = u16;
using OverlayDockNodeFlags = u8;
using OverlayDragDropFlags = u8;
using OverlayDropDownFlags = u8;
using OverlayFlags = u8;
using OverlayInteractionQueryFlags = u16;
using OverlayInteractionFlags = u32;
using OverlayFocusFlags = u16;
using OverlayFocusQueryFlags = OverlayFocusFlags;
using OverlayInputFlags = u16;
using OverlayPopupFlags = OverlayInteractionQueryFlags;
using OverlayScrollFlags = u8;
using OverlaySelectableFlags = u8;
using OverlaySliderFlags = u8;
using OverlayTabBarFlags = u8;
using OverlayTabFlags = u8;
using OverlayTreeFlags = u8;
using OverlayTooltipFlags = u8;
using OverlayWindowFlags = u64;

using InteractionFlags = OverlayInteractionFlags;
using InputConvertInfoFlags = u8;
using NativeWindowFlags = u16;
using NextItemFlags = u8;
using NextWindowFlags = u8;
using ResizeFlags = u8;
using StateFlags = u32;
using WidgetStateFlags = u8;

/////////////////////////////////////////////
/// END FLAG DEFINITIONS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// GENERAL
/////////////////////////////////////////////

template <typename T>
concept RadioButtonType = TKit::IntegerOrEnum<T> || std::is_same_v<std::remove_cvref_t<T>, bool>;

struct OverlayWindow;
struct DockNode;

// a title is the text that will be displayed that represents the name of a specific widget or ui element. it does not
// represent an id
struct OverlayTitle
{
    OverlayTitle() = default;

    OverlayTitle(const TKit::StringView text, const u32 cp) : Text(text), CodePoint(cp)
    {
    }
    OverlayTitle(const u32 cp) : CodePoint(cp)
    {
    }
    OverlayTitle(const TKit::StringView text) : Text(text)
    {
    }
    OverlayTitle(const char *text) : OverlayTitle(TKit::StringView{text})
    {
    }
    template <typename AllocState>
    OverlayTitle(const TKit::String<AllocState> &text) : OverlayTitle(TKit::StringView(text))
    {
    }

    bool IsUnicode() const
    {
        return CodePoint != TKIT_U32_MAX;
    }
    bool IsEmpty() const
    {
        return !IsUnicode() && Text.IsEmpty();
    }

    TKit::StringView Text{};
    u32 CodePoint = TKIT_U32_MAX;
};

// a label is the combination of two parts: the id and title of a ui element. it has several constructors to ease out
// the extraction of boths, so that an id and title can be derived from multiple ways
struct OverlayLabel
{
    OverlayLabel() = default;
    OverlayLabel(const LayoutId id, const OverlayTitle title) : Id(id), Title(title)
    {
    }
    OverlayLabel(const TKit::StringView label)
    {
        const usize idx = label.Find("##");
        if (idx != TKit::StringView::npos && idx + 2 < label.GetSize() && label[idx + 2] == '#')
            Id = label.SubString(idx + 3);
        else
            Id = label;
        Title = label.SubString(0, idx);
    }
    OverlayLabel(const char *label) : OverlayLabel(TKit::StringView(label))
    {
    }
    template <typename AllocState>
    OverlayLabel(const TKit::String<AllocState> &str) : OverlayLabel(TKit::StringView(str))
    {
    }
    OverlayLabel(const u32 cp) : Id(cp), Title(cp)
    {
    }

    LayoutId Id;
    OverlayTitle Title{};
};

enum OverlayFlagBit : OverlayFlags
{
    // enables windows to be able to be promoted to their own OS windows when they clip against the main window they are
    // hosted in
    OverlayFlag_WindowPromotions = 1U << 0,
    // enables the docking feature: dock windows into other windows or into the main OS window, submit custom dockspaces
    // etc.
    OverlayFlag_Docking = 1U << 1,
#ifdef TKIT_ENABLE_YAML_SERIALIZATION
    // auto serialize window and dockspace positions on shutdown (overlay destructor)
    OverlayFlag_AutoSerialize = 1U << 2,
#endif
    // internal. enables floating mode, meaning the overlay does not live in any OS main window. all overlay windows are
    // automatically promoted and independent
    OverlayFlag_FloatingMode = 1U << 4,
};

/////////////////////////////////////////////
/// END GENERAL
/////////////////////////////////////////////

/////////////////////////////////////////////
/// STYLING
/////////////////////////////////////////////

enum OverlayPaletteType : u8
{
    OverlayPalette_Idle0,
    OverlayPalette_Idle1,
    OverlayPalette_Idle2,

    OverlayPalette_Hovered0,
    OverlayPalette_Hovered1,
    OverlayPalette_Hovered2,
    OverlayPalette_Hovered3,

    OverlayPalette_Pressed0,
    OverlayPalette_Pressed1,
    OverlayPalette_Pressed2,

    OverlayPalette_Text0,

    OverlayPalette_Inner0,
    OverlayPalette_Inner1,

    OverlayPalette_Background0,
    OverlayPalette_Background1,
    OverlayPalette_Background2,

    OverlayPalette_Count,
};

enum OverlayColor : u8
{
    OverlayColor_None,
    OverlayColor_Text,
    OverlayColor_Line,

    OverlayColor_DockPreview,
    OverlayColor_DockSpaceBackground,

    OverlayColor_DragOutline,

    OverlayColor_InputCursor,
    OverlayColor_InputHighlight,

    OverlayColor_InputBackgroundIdle,
    OverlayColor_InputBackgroundHovered,
    OverlayColor_InputBackgroundActive,

    OverlayColor_WindowBorderIdle,
    OverlayColor_WindowBorderHovered,
    OverlayColor_WindowBorderPressed,

    OverlayColor_Header,

    OverlayColor_ButtonIdle,
    OverlayColor_ButtonHovered,
    OverlayColor_ButtonPressed,

    OverlayColor_CheckBoxIdle,
    OverlayColor_CheckBoxHovered,
    OverlayColor_CheckBoxPressed,
    OverlayColor_CheckBoxInner,

    OverlayColor_SliderIdle,
    OverlayColor_SliderHovered,
    OverlayColor_SliderPressed,
    OverlayColor_SliderInner,

    OverlayColor_DragIdle,
    OverlayColor_DragHovered,
    OverlayColor_DragPressed,

    OverlayColor_TreeIdle,
    OverlayColor_TreeHovered,
    OverlayColor_TreePressed,

    OverlayColor_DropDownIdle,
    OverlayColor_DropDownHovered,
    OverlayColor_DropDownPressed,
    OverlayColor_DropDownButton,

    OverlayColor_SelectableIdle,
    OverlayColor_SelectableHovered,
    OverlayColor_SelectablePressed,

    OverlayColor_MenuItemIdle,
    OverlayColor_MenuItemHovered,
    OverlayColor_MenuItemPressed,
    OverlayColor_MenuBoxBackground,

    OverlayColor_ScrollBarIdle,
    OverlayColor_ScrollBarHovered,
    OverlayColor_ScrollBarPressed,
    OverlayColor_ScrollAreaBorders,

    OverlayColor_ProgressBarBackground,
    OverlayColor_ProgressBarInner,

    OverlayColor_PopupBackground,

    OverlayColor_WindowBackgroundExpanded,
    OverlayColor_WindowBackgroundCollapsed,

    OverlayColor_HeaderBackgroundExpanded,
    OverlayColor_HeaderBackgroundCollapsed,

    OverlayColor_MenuBarBackground,

    OverlayColor_Count,
};

enum OverlayStyleVariable : u8
{
    OverlayStyle_FontSize,
    OverlayStyle_UnicodeSize,
    OverlayStyle_IndentWidth,
    OverlayStyle_ChildGap,
    OverlayStyle_CursorBlinkFrequency,

    OverlayStyle_HeaderRadius,
    OverlayStyle_MenuBarRadius,

    OverlayStyle_DropDownRadius,
    OverlayStyle_DropDownPopupRadius,

    OverlayStyle_DragThreshold,
    OverlayStyle_DragOutlineWidth,

    OverlayStyle_ScrollAreaBorderRadius,
    OverlayStyle_TreeRadius,
    OverlayStyle_InputBoxRadius,
    OverlayStyle_ButtonRadius,
    OverlayStyle_CheckBoxRadius,
    OverlayStyle_SelectableRadius,
    OverlayStyle_SelectableCheckBoxRadius,
    OverlayStyle_TooltipRadius,
    OverlayStyle_ImageRadius,
    OverlayStyle_TabRadius,

    OverlayStyle_TabPadding,
    OverlayStyle_TabGap,
    OverlayStyle_TabBarWidth,

    OverlayStyle_LineRadius,
    OverlayStyle_LineWidth,
    OverlayStyle_SeparatorTextOffset,

    OverlayStyle_SliderRadius,
    OverlayStyle_SliderInnerRadius,

    OverlayStyle_VerticalSliderWidth,
    OverlayStyle_VerticalSliderHeight,

    OverlayStyle_Alpha,
    OverlayStyle_DisabledAlpha,

    OverlayStyle_ListBoxMaxHeight,

    OverlayStyle_TooltipOffset,
    OverlayStyle_TooltipPadding,

    OverlayStyle_MainMenuBarPadding,
    OverlayStyle_MinimumMenuWidth,

    OverlayStyle_WindowPadding,
    OverlayStyle_WindowBorderWidth,

    OverlayStyle_HeaderPadding,
    OverlayStyle_IconWidth,

    OverlayStyle_BorderHoverPadding,
    OverlayStyle_ContentAreaPadding,

    OverlayStyle_ScrollBarWidth,
    OverlayStyle_ScrollBarGap,
    OverlayStyle_ScrollSensitivity,

    OverlayStyle_WidgetSize,
    OverlayStyle_WidgetPadding,
    OverlayStyle_WidgetMinimumWidth,
    OverlayStyle_SmallButtonPadding,

    OverlayStyle_MenuPadding,

    OverlayStyle_TreeLineWidth,

    OverlayStyle_ClickMilliseconds,
    OverlayStyle_CursorWidth,

    OverlayStyle_HoverDelayShort,
    OverlayStyle_HoverDelayNormal,
    OverlayStyle_HoverStationaryThreshold,

    OverlayStyle_DropDownHeightSmall,
    OverlayStyle_DropDownHeightRegular,

    OverlayStyle_HintOpacity,
    OverlayStyle_CursorOpacity,

    OverlayStyle_ColorPreviewSize,
    OverlayStyle_ColorTooltipSize,
    OverlayStyle_ColorDragTooltipSize,

    OverlayStyle_ColorPickerSize,
    OverlayStyle_ColorPickerPreviewSize,
    OverlayStyle_ColorPickerTooltipSize,

    OverlayStyle_Count,

    OverlayStyle_DragRadius = OverlayStyle_SliderRadius,
    OverlayStyle_VerticalDragWidth = OverlayStyle_VerticalSliderWidth,
    OverlayStyle_VerticalDragHeight = OverlayStyle_VerticalSliderHeight,
};

using OverlayPalette = TKit::FixedArray<Color, OverlayPalette_Count>;
using OverlayColors = TKit::FixedArray<Color, OverlayColor_Count>;
using OverlayStyleVariables = TKit::FixedArray<f32, OverlayStyle_Count>;

OverlayStyleVariables CreateDefaultOverlayVariables();
OverlayPalette CreateSlateOverlayPalette();
OverlayPalette CreateEmberOverlayPalette();
OverlayPalette CreateBabyBlueOverlayPalette();
OverlayPalette CreateOnyxOverlayPalette();

OverlayColors CreateOverlayColorsFromPalette(const OverlayPalette &palette);

struct ColorBackup
{
    Color Old;
    OverlayColor Index;
};

struct StyleBackup
{
    f32 Old;
    OverlayStyleVariable Index;
};

struct OverlayStyle
{
    OverlayStyleVariables Variables = CreateDefaultOverlayVariables();
    OverlayColors Colors = CreateOverlayColorsFromPalette(CreateOnyxOverlayPalette());

    constexpr f32 operator[](const OverlayStyleVariable idx) const
    {
        return Variables[idx];
    }

    Color operator[](const OverlayColor idx) const
    {
        const Color &col = Colors[idx];
        return Color{col, col.rgba[3] * Variables[OverlayStyle_Alpha]};
    }
};

struct OverlayColorHandle
{
    OverlayColorHandle() = default;
    OverlayColorHandle(f32 *data) : Data(data)
    {
    }
    OverlayColorHandle(f32v3 *data) : Data(&data->At(0))
    {
#ifdef TKIT_ENABLE_ENSURE
        Size = 3;
#endif
    }
    OverlayColorHandle(f32v4 *data) : Data(&data->At(0))
    {
    }
    OverlayColorHandle(Color *data) : Data(&data->rgba.At(0))
    {
    }
    f32 *Data;
#ifdef TKIT_ENABLE_ENSURE
    u32 Size = 4;
#endif
};

/////////////////////////////////////////////
/// END STYLING
/////////////////////////////////////////////

/////////////////////////////////////////////
/// DOCKING
/////////////////////////////////////////////

enum OverlayDockNodeFlagBit : OverlayDockNodeFlags
{
    // the node stays when its last window leaves. dockspace nodes only, other nodes are removed when emptied
    OverlayDockNodeFlag_CanBeEmpty = 1U << 0,
    // the axis between its children cannot be dragged
    OverlayDockNodeFlag_NoResize = 1U << 1,
    // tab bar hidden for good, with no strip to bring it back
    OverlayDockNodeFlag_HideTabBar = 1U << 2,
    // tab bar starts hidden, but the strip under it can still toggle it
    OverlayDockNodeFlag_StartWithTabBarHidden = 1U << 3,
    OverlayDockNodeFlag_NoHorizontalScroll = 1U << 4,

    // deferred undock of the whole node, processed at the end of the frame (undocking mid frame would break the layout
    // being built). set when ctrl dragging a dock axis
    DockNodeFlag_MustUndock = 1U << 5,
    // after undocking, the node's new host is grabbed under the mouse so that the drag goes on
    DockNodeFlag_MustGrabWhenUndocked = 1U << 6,
};

struct Tab
{
    LayoutId Id;
    // only used for docking
    OverlayWindow *Window = nullptr;
    //
    TKit::TierString TitleText{};
    u32 TitleCodePoint = TKIT_U32_MAX;
    OverlayTabFlags Flags = 0;
};

struct TabBarData
{
    LayoutId Id;
    LayoutId OpenId = NullLayoutId;

    u32 Current = TKIT_U32_MAX;

    TKit::TierArray<Tab> Tabs{};
    TKit::TierArray<u32> Order{};
    OverlayTabBarFlags Flags = 0;

    u32 GetTabById(const LayoutId id) const
    {
        for (u32 i = 0; i < Tabs.GetSize(); ++i)
            if (Tabs[i].Id == id)
                return i;
        return TKIT_U32_MAX;
    }
    u32 GetTabByWindow(const OverlayWindow *win) const
    {
        for (u32 i = 0; i < Tabs.GetSize(); ++i)
            if (Tabs[i].Window == win)
                return i;
        return TKIT_U32_MAX;
    }
};

// public representation of a docknode, it is mostly use to declare a dock layout
struct OverlayDockNode
{
    TKit::FixedArray<const OverlayDockNode *, 2> Children{nullptr, nullptr};
    TKit::TierArray<LayoutId> Windows{};

    LayoutAxis Axis;
    f32 Ratio;
    OverlayDockNodeFlags Flags = 0;

    bool IsLeaf() const
    {
        return !Children[0];
    }
};

// you can build a dock layout with these
const OverlayDockNode *DockSplit(LayoutAxis axis, f32 ratio, const OverlayDockNode *child0,
                                 const OverlayDockNode *child1, OverlayDockNodeFlags flags = 0);
const OverlayDockNode *DockTabBar(TKit::Span<const LayoutId> windows, OverlayDockNodeFlags flags = 0);

inline const OverlayDockNode *DockTabBar(const LayoutId window, const OverlayDockNodeFlags flags = 0)
{
    return DockTabBar(TKit::Span<const LayoutId>(&window, 1), flags);
}
//

struct DockTreeDescription
{
    LayoutId HostId;
    const OverlayDockNode *Root;
};

// private (internal) representation of a dock node
struct DockNode
{
    LayoutId ContentId = NullLayoutId;
    LayoutId BorderId = NullLayoutId;

    DockNode *Parent = nullptr;
    // the host window is the window (which can be a manually submitted dockspace) that owns the tree that this docknode
    // belongs to
    OverlayWindow *Host = nullptr;

    TKit::FixedArray<DockNode *, 2> Children{nullptr, nullptr};

    // should only be used to query. these are derived everytime iterateDockTreeWithLayoutUpdate() is called, which is
    // the only placed where these two fields are allowed to be changed
    // position is in world coords, not screen
    f32v2 ReadOnlyPosition;
    f32v2 ReadOnlySize;
    //

    // the Ratio is the real ratio this split node holds. however, if one of its children is empty (meaning none of
    // their windows, recursively, are active), we want the other children to take up the whole space. we declare
    // EffectiveRatio to be 0 or 1 when this happens, and Ratio otherwise
    f32 Ratio;
    f32 EffectiveRatio;
    //
    LayoutAxis Axis;

    TabBarData TabData{};

    TKit::TierArray<OverlayWindow *> Windows;

    OverlayDockNodeFlags Flags = 0;

    bool IsLeaf() const
    {
        TKIT_ASSERT(bool(Children[0]) == bool(Children[1]), "[ONYX][OVERLAY] Dock node may not have only one children");
        return !Children[0];
    }
    bool IsRoot() const
    {
        return !Parent;
    }

    // a dock node is empty when all of its windows (recursively down the tree) are not active
    bool IsEmpty() const;

    bool CanUndock() const;

    u32 ChildIndex(const DockNode *child) const
    {
        return child == Children[1];
    }
    DockNode *OtherChild(const DockNode *child) const
    {
        return Children[1 - ChildIndex(child)];
    }
    f32 GetChildEffectiveRatio(const DockNode *child) const
    {
        TKIT_ASSERT(!IsLeaf(), "[ONYX][OVERLAY] Can only get effective ratio from a parent node");
        return Children[0] == child ? EffectiveRatio : (1.f - EffectiveRatio);
    }
};

/////////////////////////////////////////////
/// END DOCKING
/////////////////////////////////////////////

/////////////////////////////////////////////
/// WINDOWS
/////////////////////////////////////////////

enum ResizeEdge : u8
{
    ResizeEdge_Left,
    ResizeEdge_Right,
    ResizeEdge_Bottom,
    ResizeEdge_Top,
    ResizeEdge_Count
};

enum NextWindowFlagBit : NextWindowFlags
{
    NextWindowFlag_Position = 1U << 0,
    NextWindowFlag_Size = 1U << 1,
};

using OverlayConditions = u8;
enum OverlayCondition : OverlayConditions
{
    OverlayCondition_Always = 0,
    OverlayCondition_OncePerRuntime = 1U << 1,
    OverlayCondition_OnBirth = 1U << 2,
    OverlayCondition_Appearing = 1U << 3,
};

// some of these are forced by the overlay: docked windows get _NoBorders and _NoResize and lose _AutoResize and
// _MoveWithHeader, windows that do not own their layout get _NoPromotion and _NoBringToFocus and lose _PopupModal, and
// child windows get _NoUndocking
enum OverlayWindowFlagBit : OverlayWindowFlags
{
    // by default, when the window position is clamped by a native window shrink, its original position will be restored
    // if the native window grows back and the overlay window was not moved. this flag disables that behaviour
    OveryalWindowFlag_DoNotRestorePositionAfterClamp = 1ULL << 37,
    // dockspaces only. if DockSpace() is not called during a frame, all its docked windows will be undocked at the end
    // of it. careful: a dockspace inside a window that is not drawn (collapsed, or an unselected tab) is not submitted
    // either
    OverlayWindowFlag_DockSpaceUndockWhenNotSubmitted = 1ULL << 38,
    // by default, a window's id is just its label's, so beginning it from anywhere gives the same window. this flag
    // merges it with the id stack, so that the same label under different PushId() calls gives different windows
    OverlayWindowFlag_MergeIdWithStack = 1ULL << 39,
    // window will not report WantCaptureMouse if not explicitly activating a widget. useful for full screen dockspaces
    // drawn over a scene
    OverlayWindowFlag_MousePassThrough = 1ULL << 40,
    // child windows only. take the parent's remaining width/height instead of the window's own size. growing in height
    // also disables collapsing
    OverlayWindowFlag_ChildGrowWidth = 1ULL << 41,
    OverlayWindowFlag_ChildGrowHeight = 1ULL << 42,
    OverlayWindowFlag_ChildGrow = OverlayWindowFlag_ChildGrowWidth | OverlayWindowFlag_ChildGrowHeight,
    // tab cannot be torn off its dock node, and the nodes holding it cannot be pulled out
    OverlayWindowFlag_NoUndocking = 1ULL << 43,
    OverlayWindowFlag_NoBackground = 1ULL << 44,
    // implies _NoResize, as resizing is done by grabbing the borders
    OverlayWindowFlag_NoBorders = 1ULL << 45,
    // cannot be docked nor docked into. if already docked, it will be undocked at the end of the frame
    OverlayWindowFlag_NoDocking = 1ULL << 46,
    OverlayWindowFlag_NoScrollBar = 1ULL << 47,
    OverlayWindowFlag_NoVerticalScroll = 1ULL << 48,
    // horizontal scrolling is off by default
    OverlayWindowFlag_HorizontalScroll = 1ULL << 49,
    OverlayWindowFlag_NoResize = 1ULL << 50,
    OverlayWindowFlag_NoMove = 1ULL << 51,
    OverlayWindowFlag_NoCollapse = 1ULL << 52,
    OverlayWindowFlag_NoHeaderBar = 1ULL << 53,
    // pressing the window or it appearing does not bring it to the top layer
    OverlayWindowFlag_NoBringToFocus = 1ULL << 54,
    // never gets its own native, even when dragged out of it
    OverlayWindowFlag_NoPromotion = 1ULL << 55,
    // size follows the content, with a frame of delay. not supported when docked or full screen
    OverlayWindowFlag_AutoResize = 1ULL << 56,
    // brought to the top layer this frame. set automatically on windows that were not active last frame
    OverlayWindowFlag_BringToTop = 1ULL << 57,
    // popups are placed at the mouse when opened. this keeps the window's own position instead
    OverlayWindowFlag_PopupDoNotPlaceAtMouse = 1ULL << 58,
    OverlayWindowFlag_PopupModalNoDimmingOverlay = 1ULL << 59,
    // presses outside do not close it, and nothing below its popup depth can be interacted with. only useful when used
    // with BeginPopup()
    OverlayWindowFlag_PopupModal = 1ULL << 60,
    OverlayWindowFlag_NoCloseButton = 1ULL << 61,
    // reserves a menu bar under the header, to be filled with BeginMenuBar()
    OverlayWindowFlag_MenuBar = 1ULL << 62,
    // only the header moves the window. otherwise any spot not covered by a widget does
    OverlayWindowFlag_MoveWithHeader = 1ULL << 63,
};

struct GrabInfo
{
    DockNode *DockNode = nullptr;
    TKit::FixedArray<LayoutId, ResizeEdge_Count> Ids{NullLayoutId, NullLayoutId, NullLayoutId, NullLayoutId};
    OverlayColor InteractionColor = OverlayColor_None; // Whether hovered or pressed
    f32v2 ScreenPos;

    // when a window border is grabbed, this size represents the unbounded size of the resize. however, when a dock axis
    // is grabbed, this size represents the size of the dock node
    f32v2 Size;
    // the unbounded ratio of the dock node, if any
    f32 Ratio;
    f32 StartRatio;
    ResizeFlags Flags = 0;
    bool DockNodePull = false;
};

struct NextWindowData
{
    f32v2 ScreenPos;
    f32v2 Size;
    f32v2 RelativeOffset;
    OverlayCondition Condition;
    NextWindowFlags Flags = 0;
};

struct NativeWindow
{
    Window *Window;
    RenderView<D2> *View;
    RenderContext<D2> *Context;
    NativeWindow *Parent = nullptr;

    OverlayWindow *Owner = nullptr;

    u64 Layer = 0;

    f32v2 ScreenPos{0.f};
    // only uses when os actively resizes window, so that child overlay window can adapt if it is a promoted window (has
    // its own surface) OR auto resize is on, which means this size and the reported size of the overlay window may
    // differ
    f32v2 Size{0.f};

    f32v2 ScreenMousePos{0.f};
    f32v2 ScreenMouseDelta{0.f};

    f32v2 WorldMouse{0.f};
    f32v2 WorldMouseOnPress{0.f};
    f32v2 WorldMouseDelta{0.f};

    f32v2 WorldTopLeftBorder;
    f32v2 WorldBottomRightBorder;

    // overflow clicks means how many rapid succession clicks have happened without counting the first (aka, == 1 is
    // a double click)
    u32 OverflowPresses = 0;
    u32 OverflowReleases = 0;
    TKit::StaticBitSet<Graph::Key_Count> EventKeys{Graph::Key_Count};
    TKit::TierString TextInput{};

    TKit::Clock PressClock{};
    TKit::Clock ReleaseClock{};

    NativeWindowFlags Flags = 0;

    void UpdateBorders()
    {
        WorldTopLeftBorder = View->ScreenToWorld(f32v2{0.f});
        WorldBottomRightBorder = View->ScreenToWorld(View->GetViewport().Size);
    }

    f32v2 GetWorldCenter() const
    {
        return 0.5f * (WorldTopLeftBorder + WorldBottomRightBorder);
    }
    f32v2 GetScreenCenter() const
    {
        return ToScreen(GetWorldCenter());
    }
    f32v2 GetLocalScreenCenter() const
    {
        return ToLocalScreen(GetWorldCenter());
    }

    f32v2 ToScreen(const f32v2 &world) const
    {
        return ScreenPos + View->WorldToScreen(world);
    }
    f32v2 ToWorld(const f32v2 &screen) const
    {
        return View->ScreenToWorld(screen - ScreenPos);
    }
    f32v2 ToLocalScreen(const f32v2 &world) const
    {
        return View->WorldToScreen(world);
    }
    f32v2 ToLocalWorld(const f32v2 &screen) const
    {
        return View->ScreenToWorld(screen);
    }

    f32v2 GetWorldTopLeft() const
    {
        return WorldTopLeftBorder;
    }
    f32v2 GetWorldTopRight() const
    {
        return {WorldBottomRightBorder[0], WorldTopLeftBorder[1]};
    }
    f32v2 GetWorldBottomLeft() const
    {
        return {WorldTopLeftBorder[0], WorldBottomRightBorder[1]};
    }
    f32v2 GetWorldBottomRight() const
    {
        return WorldBottomRightBorder;
    }
    f32 GetWorldLeft() const
    {
        return WorldTopLeftBorder[0];
    }
    f32 GetWorldRight() const
    {
        return WorldBottomRightBorder[0];
    }
    f32 GetWorldTop() const
    {
        return WorldTopLeftBorder[1];
    }
    f32 GetWorldBottom() const
    {
        return WorldBottomRightBorder[1];
    }
    f32v2 GetSize() const
    {
        return {GetWorldRight() - GetWorldLeft(), GetWorldTop() - GetWorldBottom()};
    }
};

struct OverlayWindow
{
#ifdef TKIT_ENABLE_ENSURE
    TKit::TierString Title{};
#endif

    LayoutId Id = NullLayoutId;
    LayoutId HeaderId = NullLayoutId;
    LayoutId ContentAreaId = NullLayoutId;
    LayoutId MenuBarId = NullLayoutId;
    u64 Layer;

    NativeWindow *Native = nullptr;

    // the physical window is the actual window that is driving the layout and drawing the contents
    OverlayWindow *Parent = nullptr;

    DockNode *DockRoot = nullptr;
    DockNode *DockParent = nullptr;

    Layout *Layout = nullptr;
    OverlayWindowFlags Flags = 0;

    u32 SubmissionOrder = TKIT_U32_MAX;
    GrabInfo Grab{};

    f32v2 ScreenPos{120.f};
    // these two are only used in ClampToNative
    // the position the window was given (placed, dragged, loaded), before ClampToNative. ScreenPos is where it is
    // drawn
    f32v2 PreferredPos{120.f};
    // the last position ClampToNative wrote: anything else in ScreenPos was written by someone else
    f32v2 ClampedPos{TKIT_F32_MAX};

    f32v2 Size{240.f};
    // its nice when disabling auto resize to recover old size
    f32v2 SizeBeforeAutoResize{240.f};
    f32v2 MinSize;

    f32 LastHeight = 240.f;
    u32 PopupDepth = 0;
    CodePoint HeaderIcon;
    OverlayConditions AvailableConditions = OverlayCondition_OncePerRuntime | OverlayCondition_OnBirth;

    // when windows are parented/docked, the effective native window may not be the one assigned to them. this getter
    // accounts for that. it will be used intermttently and skipped when innecessary (context ensures ->Native is the
    // correct choice, such as knowing the window owns the native)
    NativeWindow *GetNative() const;
    NativeWindow *GetNativeForGrab() const;

    bool IsHovered() const;
    bool IsFocused() const;

    bool HasCondition(const OverlayCondition cond) const
    {
        return cond == 0 || (AvailableConditions & cond);
    }

    bool IsRoot() const
    {
        return !Parent;
    }
    bool IsDockHost() const
    {
        return DockRoot && DockRoot->Host == this;
    }
    bool IsDocked() const
    {
        return DockParent;
    }

    OverlayWindow *GetRoot()
    {
        if (IsDocked())
            return DockRoot->Host->GetRoot();
        if (IsRoot())
            return this;
        return Parent->GetRoot();
    }
    const OverlayWindow *GetRoot() const
    {
        if (IsDocked())
            return DockRoot->Host->GetRoot();
        if (IsRoot())
            return this;
        return Parent->GetRoot();
    }
    u64 GetLayer() const
    {
        return GetRoot()->Layer;
    }
    void SetLayer(const u64 layer)
    {
        OverlayWindow *root = GetRoot();
        if (!(root->Flags & OverlayWindowFlag_NoBringToFocus))
            root->Layer = layer;
    }
    Onyx::Layout *GetActiveLayout() const
    {
        return GetRoot()->Layout;
    }
    bool OwnsActiveLayout() const
    {
        return GetActiveLayout() == Layout;
    }

    const f32v2 &GetActivePosition() const;
    f32v2 &GetActivePosition();
    void SetActivePosition(const f32v2 &pos);

    void ClampToNative();
    void SyncNativeSize();

    bool IsFullscreenBlocked() const;
    bool CanResize() const;
    bool CanMove() const;
    bool CanCollapse() const;

    f32v2 ToScreen(const f32v2 &world) const;
    f32v2 ToWorld(const f32v2 &screen) const;

    f32v2 ToLocalScreen(const f32v2 &world) const
    {
        return GetNative()->ToLocalScreen(world);
    }
    f32v2 ToLocalWorld(const f32v2 &screen) const
    {
        return GetNative()->ToLocalWorld(screen);
    }
};

/////////////////////////////////////////////
/// END WINDOWS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// QUERY FLAGS
/////////////////////////////////////////////

// public interaction query flags -> these flags are given to the user/dev by queries
enum OverlayInteractionQueryFlagBit : OverlayInteractionQueryFlags
{
    OverlayInteractionQueryFlag_Hovered = 1U << 0,
    // held down this frame, mouse button or activation key
    OverlayInteractionQueryFlag_Pressed = 1U << 1,
    // released over the item after being pressed on it (or pressed, for _ClickedOnMousePress items)
    OverlayInteractionQueryFlag_LeftClicked = 1U << 2,
    OverlayInteractionQueryFlag_RightClicked = 1U << 3,
    OverlayInteractionQueryFlag_DoubleClicked = 1U << 4,
    // owns input (active id), like an input box being typed into
    OverlayInteractionQueryFlag_Active = 1U << 5,
    // became pressed this frame, not active last frame
    OverlayInteractionQueryFlag_Activated = 1U << 6,
    // was active last frame, not anymore
    OverlayInteractionQueryFlag_Deactivated = 1U << 7,
    OverlayInteractionQueryFlag_PopupOpen = 1U << 8,
    // being dragged past the drag threshold
    OverlayInteractionQueryFlag_DragSource = 1U << 9,
    // hovered while something else is being dragged
    OverlayInteractionQueryFlag_DragTarget = 1U << 10,
    // released while being a drag target
    OverlayInteractionQueryFlag_DragPayloadDropped = 1U << 11,
    // the query actually ran. an item that does not exist yet (first frame) reports only this
    OverlayInteractionQueryFlag_Queried = 1U << 12,
};

// internal interaction flags -> these configure how querying interaction behave
enum InteractionFlagBit : InteractionFlags
{
    // or the results into the last item instead of overwriting it. for widgets made of several queried parts (sliders),
    // so that IsItem*() queries see the whole widget
    InteractionFlag_CombineFlagsOnLastItem = 1U << 6,
    // query without touching the last item. for helper parts of a widget that should not be what IsItem*() reports
    InteractionFlag_DoNotSetLastItem = 1U << 7,
    // stays pressed while the mouse is held, even after leaving the item. for anything dragged: sliders, scroll bars,
    // color pickers
    InteractionFlag_PressedEvenWhenAwayFromHover = 1U << 8,
    // report the click on press instead of release. input boxes, so that the cursor lands right away
    InteractionFlag_ClickedOnMousePress = 1U << 9,
    // an active item is deactivated by any press. with this, pressing the item itself keeps it active
    InteractionFlag_KeepActiveOnPressed = 1U << 10,
    // an active item is deactivated on release. with this, it stays active until a press lands elsewhere (input boxes)
    InteractionFlag_KeepActiveOnRelease = 1U << 11,
    // become active on release instead of press
    InteractionFlag_SetActiveOnRelease = 1U << 12,
    // a click toggles the active state
    InteractionFlag_ToggleActiveOnRelease = 1U << 13,
    // by default a hovered, pressed or active item blocks window grabs (and an active one blocks other items). these
    // let them through. dock axes use them so that windows can still be dragged around them
    InteractionFlag_HoveredAllowsInteraction = 1U << 14,
    InteractionFlag_PressedAllowsInteraction = 1U << 15,
    InteractionFlag_ActiveAllowsInteraction = 1U << 16,
    InteractionFlag_LeftClickOpensPopup = 1U << 17,
    InteractionFlag_RightClickOpensPopup = 1U << 18,
    // menus once one of them is open. must come with _HoverRequestsPopupCollapse, otherwise hovering would keep
    // stacking popups (asserted)
    InteractionFlag_HoverOpensPopup = 1U << 19,
    // hovering collapses the popups deeper than this item's depth, so that moving between menus closes the old one
    InteractionFlag_HoverRequestsPopupCollapse = 1U << 20,
    InteractionFlag_DoNotSetHoveredId = 1U << 21,
    InteractionFlag_DoNotSetPressedId = 1U << 22,
    InteractionFlag_DoNotSetDraggedId = 1U << 23,
    InteractionFlag_DoNotSetActiveId = 1U << 24,
    // every press requests a popup collapse, and hovered items protect the popups up to their depth from it. this item
    // does not, so a press on it closes the popups it is in
    InteractionFlag_DoNotProtectPopup = 1U << 25,
    // pressed as soon as the mouse enters while held, even if the press started elsewhere
    InteractionFlag_AllowPressedOnEnter = 1U << 26,
    InteractionFlag_ReadOnly = InteractionFlag_DoNotSetHoveredId | InteractionFlag_DoNotSetPressedId |
                               InteractionFlag_DoNotSetDraggedId | InteractionFlag_DoNotSetActiveId |
                               InteractionFlag_DoNotProtectPopup | InteractionFlag_DoNotSetLastItem
};

// same as above, but public
enum OverlayInteractionFlagBit : OverlayInteractionFlags
{
    OverlayInteractionFlag_PressedEvenWhenAwayFromHover = InteractionFlag_PressedEvenWhenAwayFromHover
};

// an item is hovered when the mouse is over it and nothing blocks it. the _AllowBlockedBy flags ignore one reason:
// - window: its window is neither hovered nor focused
// - window grab: a window is being moved or resized
// - pressed/active item, drag: another item is pressed, active or being dragged
// - popup: a popup deeper than the item's depth is open
// - popup collapse: the press that just closed some popups. blocks until release, so that the press closing a popup
// does not also click whatever is under it
// - disabled: inside a BeginDisabled()/BeginReadOnly() region
enum OverlayFocusFlagBit : OverlayFocusFlags
{
    OverlayFocusFlag_AllowBlockedByWindow = 1U << 0,
    OverlayFocusFlag_AllowBlockedByWindowGrab = 1U << 1,
    OverlayFocusFlag_AllowBlockedByPressedItem = 1U << 2,
    OverlayFocusFlag_AllowBlockedByActiveItem = 1U << 3,
    OverlayFocusFlag_AllowBlockedByPopup = 1U << 4,
    OverlayFocusFlag_AllowBlockedByPopupCollapse = 1U << 5,
    OverlayFocusFlag_AllowBlockedByDisabled = 1U << 6,
    OverlayFocusFlag_AllowBlockedByDrag = 1U << 7,
    // the hover delay clock is shared, so moving from one delayed item to another shows the next tooltip right away.
    // this restarts the delay for every new item
    OverlayFocusFlag_NoSharedDelay = 1U << 8,
    // hovered only after the mouse stays over it for OverlayStyle_HoverDelayShort/Normal
    OverlayFocusFlag_ShortDelay = 1U << 9,
    OverlayFocusFlag_NormalDelay = 1U << 10,
    // the mouse must stay still (OverlayStyle_HoverStationaryThreshold), any movement restarts the delay
    OverlayFocusFlag_Stationary = 1U << 11,
};

enum OverlayFocusQueryFlagBit : OverlayFocusQueryFlags
{
    OverlayFocusQueryFlag_BlockedByWindow = OverlayFocusFlag_AllowBlockedByWindow,
    OverlayFocusQueryFlag_BlockedByWindowGrab = OverlayFocusFlag_AllowBlockedByWindowGrab,
    OverlayFocusQueryFlag_BlockedByPressedItem = OverlayFocusFlag_AllowBlockedByPressedItem,
    OverlayFocusQueryFlag_BlockedByActiveItem = OverlayFocusFlag_AllowBlockedByActiveItem,
    OverlayFocusQueryFlag_BlockedByPopup = OverlayFocusFlag_AllowBlockedByPopup,
    OverlayFocusQueryFlag_BlockedByPopupCollapse = OverlayFocusFlag_AllowBlockedByPopupCollapse,
    OverlayFocusQueryFlag_BlockedByDisabled = OverlayFocusFlag_AllowBlockedByDisabled,
    OverlayFocusQueryFlag_BlockedByDrag = OverlayFocusFlag_AllowBlockedByDrag,
    OverlayFocusQueryFlag_Queried = 1U << 14,
    // the mouse is over the item, blocked or not
    OverlayFocusQueryFlag_Hovered = 1U << 15,
};

/////////////////////////////////////////////
/// END QUERY FLAGS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// WIDGET FLAGS
/////////////////////////////////////////////

enum OverlayButtonFlagBit : OverlayButtonFlags
{
    OverlayButtonFlag_SpanFullWidth = 1U << 0,
    OverlayButtonFlag_Small = 1U << 1,
    // at least as wide as it is tall
    OverlayButtonFlag_TryKeepSquare = 1U << 2,
};

enum OverlayColorFlagBit : OverlayColorFlags
{
    OverlayColorFlag_NoAlpha = 1U << 0,
    // no drag boxes next to the color, only the preview
    OverlayColorFlag_NoInput = 1U << 1,
    // no red/green/blue/alpha marker on each drag box. always off in HSV
    OverlayColorFlag_NoColorMarkers = 1U << 2,
    // clicking the preview does not open the picker popup
    OverlayColorFlag_NoPicker = 1U << 3,
    OverlayColorFlag_NoTooltip = 1U << 4,
    OverlayColorFlag_NoPreview = 1U << 5,
    OverlayColorFlag_NoTooltipLabel = 1U << 6,
    // tooltip without the numeric values
    OverlayColorFlag_NoTooltipColorInfo = 1U << 7,
    OverlayColorFlag_NoDragDrop = 1U << 8,
    OverlayColorFlag_HSV = 1U << 9,
    OverlayColorFlag_Hex = 1U << 10,
    // values as floats in [0, 1] instead of bytes
    OverlayColorFlag_Float = 1U << 11,
};

enum OverlayDragDropFlagBit : OverlayDragDropFlags
{
    OverlayDragDropFlag_SourceNoTooltip = 1U << 0,

    // hides the source's tooltip while hovering this target
    OverlayDragDropFlag_TargetNoTooltip = 1U << 1,
    OverlayDragDropFlag_TargetNoOutline = 1U << 2,
    // no "not allowed" cursor when the payload's identifier does not match
    OverlayDragDropFlag_TargetNoNotAllowedCursor = 1U << 3,
    // AcceptDragDropPayload() returns the payload while hovering, not only on drop. for previews
    OverlayDragDropFlag_TargetAcceptOnHover = 1U << 4,

    // the payload was released on the current target, so AcceptDragDropPayload() can hand it over
    DragDropFlag_PayloadDropped = 1U << 5,
    // a target asked to hide the tooltip, so EndDragDropSource() trashes it
    DragDropFlag_MustClearTooltip = 1U << 6,
};

enum OverlayDropDownFlagBit : OverlayDropDownFlags
{
    OverlayDropDownFlag_NoArrowButton = 1U << 0,
    // no current value in the box, just the arrow
    OverlayDropDownFlag_NoPreview = 1U << 1,
    // max height of the list before it scrolls (OverlayStyle_DropDownHeightSmall/Regular). regular by default
    OverlayDropDownFlag_HeightSmall = 1U << 2,
    OverlayDropDownFlag_HeightRegular = 1U << 3,
    // no max height, the list fits every element
    OverlayDropDownFlag_HeightLargest = 1U << 4,
    // no padding or gap in the list
    OverlayDropDownFlag_Tight = 1U << 5,
};

enum OverlayInputFlagBit : OverlayInputFlags
{
    // the buffer still updates as you type, but the widget only returns true on enter
    OverlayInputFlag_EnterReturnsTrue = 1U << 0,
    // edits stay in an internal buffer and only reach yours on enter
    OverlayInputFlag_EnterCommitsBuffer = 1U << 1,
    OverlayInputFlag_EscapeClearsAll = 1U << 2,
    OverlayInputFlag_EscapeEndsEdit = 1U << 3,
    OverlayInputFlag_EnterEndsEdit = 1U << 4,
    // activating the box selects all of its text
    OverlayInputFlag_AutoSelectAll = 1U << 5,
    OverlayInputFlag_NoHorizontalScroll = 1U << 6,
    // when not editing and the text does not fit, show its end instead of its start
    OverlayInputFlag_ElideLeft = 1U << 7,
    OverlayInputFlag_StepButtons = 1U << 8,
    OverlayInputFlag_NoUndoRedo = 1U << 9,
    OverlayInputFlag_CursorBlink = 1U << 10,
    OverlayInputFlag_MultiLine = 1U << 11,
};

// flex sizing is fit and grow at once: it takes the free space, but its content also counts towards the size of a fit
// parent. so in auto resize windows, flex items push the window wider and grow items do not
enum OverlayScrollFlagBit : OverlayScrollFlags
{
    OverlayScrollFlag_Borders = 1U << 0,
    // label drawn as a title above the area
    OverlayScrollFlag_Title = 1U << 1,
    OverlayScrollFlag_NoBackground = 1U << 2,
    // no padding around the content
    OverlayScrollFlag_Tight = 1U << 3,
    OverlayScrollFlag_NoScrollBar = 1U << 4,
    OverlayScrollFlag_NoVerticalScroll = 1U << 5,
    OverlayScrollFlag_HorizontalScroll = 1U << 6,
    OverlayScrollFlag_FlexWidth = 1U << 7,
};

enum OverlayPopupFlagBit : OverlayPopupFlags
{
    OverlayPopupFlag_LeftClick = OverlayInteractionQueryFlag_LeftClicked,
    OverlayPopupFlag_RightClick = OverlayInteractionQueryFlag_RightClicked
};

enum OverlaySelectableFlagBit : OverlaySelectableFlags
{
    // as wide as its label instead of the whole row
    OverlaySelectableFlag_SpanLabelWidth = 1U << 0,
    // an unselected item needs a double click to be selected
    OverlaySelectableFlag_SelectOnDoubleClick = 1U << 1,
    // drawn as hovered even when it is not
    OverlaySelectableFlag_Highlight = 1U << 2,
    // a check box shows the selected state instead of the background
    OverlaySelectableFlag_CheckBox = 1U << 3,
    // see the flex note above OverlayScrollFlagBit. implied in auto resize windows
    OverlaySelectableFlag_FlexWidth = 1U << 4,
    // content laid out in a row instead of a column
    OverlaySelectableFlag_LeftToRight = 1U << 5,
    // ListBox() only. clicking the selected element unselects it, leaving the max value of the index type
    OverlaySelectableFlag_ListBoxUnselect = 1U << 6,
};

enum OverlaySliderFlagBit : OverlaySliderFlags
{
    // values typed in (ctrl click or double click) are clamped to the range too. otherwise only dragging is
    OverlaySliderFlag_ClampOnInput = 1U << 0,
    OverlaySliderFlag_Logarithmic = 1U << 1,
    // dragging rounds the value to the format's decimals by default
    OverlaySliderFlag_NoRoundToFormat = 1U << 2,
    // cannot be turned into an input box
    OverlaySliderFlag_NoInput = 1U << 3,
    // the box is at least as wide as its value label by default. with this it can get narrower and the label is clipped
    OverlaySliderFlag_NoValueLabelClamp = 1U << 4,
};

enum OverlayTabBarFlagBit : OverlayTabBarFlags
{
    // tabs can be dragged to swap places
    OverlayTabBarFlag_Reorderable = 1U << 0,
    OverlayTabBarFlag_NoBottomLine = 1U << 1,
    // hidden for good, with no strip to bring it back
    OverlayTabBarFlag_HideTabBar = 1U << 2,
    OverlayTabBarFlag_NoHorizontalScroll = 1U << 3,

    // the tab bar of a dock leaf. adds the node menu button, and tabs dragged off the bar undock their window
    TabBarFlag_ForDocking = 1U << 4,
    // hidden by the user clicking the strip under the bar. persists, and clicking the strip again shows it
    TabBarFlag_HideTabBar = 1U << 5,
};

enum OverlayTabFlagBit : OverlayTabFlags
{
    OverlayTabFlag_StartOpen = 1U << 0,
    // BeginTab() does not push the tab's id. docked windows use it, as their own id is already pushed
    OverlayTabFlag_NoPushId = 1U << 1,

    // submitted this frame. tabs that were not are skipped when drawing the bar, and lose the open tab to another one
    TabFlag_Enabled = 1U << 2,
    // set when BeginTab() gets an opened pointer
    TabFlag_DrawCloseButton = 1U << 3,
    // the close button is drawn after BeginTab() already ran (the bar is built in EndTabBar()), so the click is stored
    // here and the next BeginTab() writes it to the opened pointer
    TabFlag_RequestClose = 1U << 4,
    // a dragged tab that just swapped places must get back inside its own bounds before swapping again. otherwise it
    // would keep swapping back and forth every frame
    TabFlag_JustPermuted = 1U << 5,
    // the tab of a docked window
    TabFlag_ForDocking = 1U << 6,
    // releasing a dragged tab counts as a click. this eats that click so that reordering does not select the tab
    TabFlag_Unselectable = 1U << 7,
};

enum OverlayTreeFlagBit : OverlayTreeFlags
{
    OverlayTreeFlag_DrawLines = 1U << 0,
    // only the arrow toggles it, the rest of the header just reports clicks. can be combined with _OpenOnDoubleClick
    OverlayTreeFlag_ToggleOnArrow = 1U << 1,
    // opening needs a double click, closing does not
    OverlayTreeFlag_OpenOnDoubleClick = 1U << 2,
    // header as wide as its label instead of the whole row
    OverlayTreeFlag_SpanLabelWidth = 1U << 3,
    OverlayTreeFlag_Framed = 1U << 4,
    OverlayTreeFlag_NoIndent = 1U << 5,
    OverlayTreeFlag_StartOpen = 1U << 6,
};

enum OverlayTooltipFlagBit : OverlayTooltipFlags
{
    // every tooltip appends to the same window. this throws away what earlier tooltips appended this frame
    OverlayTooltipFlag_Reset = 1U << 0,
    OverlayTooltipFlag_NoPromotion = 1U << 1
};

// drags and sliders turn into an input box on ctrl click (or double click if allowed), and stay one while active
enum InputConvertFlagBit : InputConvertInfoFlags
{
    InputConvertFlag_Hovered = OverlayInteractionQueryFlag_Hovered,
    // draw the input box this frame instead of the drag/slider
    InputConvertFlag_MustConvert = 1U << 1,
    // the box was not active last frame. the converting press was eaten by the drag/slider, so the box would never see
    // its own activation. this makes it act as activated (selection, undo state) anyway
    InputConvertFlag_MustOverrideHighlight = 1U << 2,
    InputConvertFlag_AllowDoubleClick = 1U << 3,
};

// NOTE(Isma, 25/06/06): Consider exposing these through a function QueryWidgetState or something like this
// per id state that must outlive a frame
enum WidgetStateFlagBit : WidgetStateFlags
{
    // trees, menu bars, color picker popups (to save the original color once, when it opens)
    WidgetStateFlag_Opened = 1U << 0,
};

// set by SetNext*() calls and consumed by the next item
enum NextItemFlagBit : NextWindowFlags
{
    // texts have no id by default. this gives the next one an id, so it can be queried as the last item (tooltips)
    NextItemFlag_HasTextId = 1 << 0,
    // the next item can also be pressed and clicked with a key
    NextItemFlag_HasActivationKey = 1 << 1,
};

/////////////////////////////////////////////
/// END WIDGET FLAGS
/////////////////////////////////////////////

/////////////////////////////////////////////
/// WIDGET STATE
/////////////////////////////////////////////

struct LastItemData
{
    LayoutId Id = NullLayoutId;
    const LayoutElementQueryInfo *Element = nullptr;
    OverlayInteractionQueryFlags InteractionFlags = 0;
    OverlayFocusQueryFlags FocusFlags = 0;
};

struct NextItemData
{
    LayoutId TextId = NullLayoutId;
    Graph::Key ActivationKey = Graph::Key_None;
    OverlayFocusFlags ActivationFlags = 0;
    NextItemFlags Flags = 0;
};

struct ScrollBarInfo
{
    f32 BarOffset = 0.f;
    f32 ElementOffset = 0.f;
    f32 CursorOffset = 0.f;
    f32 WheelOffset = 0.f;
};

struct ScrollInfo
{
    ScrollBarInfo Vertical{};
    ScrollBarInfo Horizontal{};
    OverlayScrollFlags Flags = 0;
};

struct ScrollParameterSpecs
{
    LayoutId Id;
    LayoutDirection Direction = LayoutDirection_TopToBottom; // useful for tabs
    vec2<LayoutSizing> OuterSizing;
    vec2<LayoutSizing> ContentSizing;
    f32 ContentPadding;
    f32 ChildGap;
    f32 VerticalOffset = 0.f; // useful for tabs
    OverlayScrollFlags Flags;
};

struct PickerData
{
    Resource PickerQuadDynMesh;
    Resource HueBarDynMesh;
    Resource AlphaBarDynMesh;
    f32v2 CirclePos{0.f};
    f32v3 Hsv{0.f};
    f32v3 Rgb{0.f};
    f32 HueRodPos = 0.f;
    f32 AlphaRodPos = 0.f;
};

struct OverlayDragDropPayload
{
    TKit::StringView Identifier{};
    void *Data = nullptr;
    u32 Size = 0;

    operator bool() const
    {
        return Size != 0;
    }
};

/////////////////////////////////////////////
/// END WIDGET STATE
/////////////////////////////////////////////

/////////////////////////////////////////////
/// IMPLEMENTATION
/////////////////////////////////////////////

struct OverlaySpecs
{
    RenderContextSpecs Context{};
    RenderViewSpecs ViewSpecs{};
    LayoutSpecs Layout{.RootAlignment = {Alignment_Left, Alignment_Top}};
    OverlayStyle Style{};
    OverlayFlags Flags = 0;
};

// TODO(Isma): BUG: On windows, grabbed doesnt persist when ripping docked
// TODO(Isma): BUG: Border keeps hovered when stepping away from native window
class Overlay
{
    /////////////////////////////////////////////
    /// INITIALIZATION
    /////////////////////////////////////////////

    TKIT_NON_COPYABLE(Overlay)

  public:
    using LyPnPar = LayoutPanelParameters;
    using LyTxPar = LayoutTextParameters;
    using LyUnPar = LayoutUnicodeParameters;

    using LySz = LayoutSizing;
    using LyOf = LayoutOffset;
    using LyAlg = Alignment;

    using LySz2 = vec2<LySz>;
    using LyOf2 = vec2<LyOf>;
    using LyAlg2 = vec2<LyAlg>;

    static constexpr vec2<Alignment> TopLeft = {Alignment_Left, Alignment_Top};
    static constexpr vec2<Alignment> CenterLeft = {Alignment_Left, Alignment_Center};
    static constexpr vec2<Alignment> BottomLeft = {Alignment_Left, Alignment_Bottom};

    static constexpr vec2<Alignment> TopCenter = {Alignment_Center, Alignment_Top};
    static constexpr vec2<Alignment> Center = Alignment_Center;
    static constexpr vec2<Alignment> BottomCenter = {Alignment_Center, Alignment_Bottom};

    static constexpr vec2<Alignment> TopRight = {Alignment_Right, Alignment_Top};
    static constexpr vec2<Alignment> CenterRight = {Alignment_Right, Alignment_Center};
    static constexpr vec2<Alignment> BottomRight = {Alignment_Right, Alignment_Bottom};

    Overlay(Window *win, const OverlaySpecs &specs);
    ~Overlay();

    /////////////////////////////////////////////
    /// END INITIALIZATION
    /////////////////////////////////////////////

#ifdef TKIT_ENABLE_YAML_SERIALIZATION
    const TKit::TierPath &GetSerializationPath() const
    {
        return m_SerializationPath;
    }
    void SetSerializationPath(const TKit::TierPath &p)
    {
        if (TKit::IsDirectory(p))
            m_SerializationPath =
                (Flags & OverlayFlag_FloatingMode) ? p / "onyx-overlay-floating.yaml" : p / "onyx-overlay.yaml";
        else
            m_SerializationPath = p;
    }

    ONYX_NO_DISCARD Result<> Serialize();
    ONYX_NO_DISCARD Result<> Serialize(const TKit::TierPath &p)
    {
        SetSerializationPath(p);
        return Serialize();
    }
    ONYX_NO_DISCARD Result<> Deserialize();
    ONYX_NO_DISCARD Result<> Deserialize(const TKit::TierPath &p)
    {
        SetSerializationPath(p);
        return Deserialize();
    }
#endif

    /////////////////////////////////////////////
    /// WINDOWS/MENUS PUBLIC
    /////////////////////////////////////////////

    bool BeginWindow(OverlayLabel label, bool *opened, OverlayWindowFlags flags = 0);
    bool BeginWindow(const OverlayLabel label, const OverlayWindowFlags flags = 0)
    {
        return BeginWindow(label, nullptr, flags);
    }
    void EndWindow();

    void DeclareWindow(LayoutId id, LayoutId parentId = NullLayoutId);
    void DeclareDockSpace(LayoutId id, LayoutId parentId = NullLayoutId);

    bool BeginMenuBar();
    void EndMenuBar();

    bool BeginMainMenuBar();
    void EndMainMenuBar();

    bool BeginMenu(OverlayLabel label);
    void EndMenu();

    void SetNextWindowPosition(const f32v2 &screenPos, const OverlayCondition cond = OverlayCondition_Always,
                               const f32v2 &relOffset = f32v2{0.f})
    {
        m_NextWindow.ScreenPos = screenPos;
        m_NextWindow.Condition = cond;
        m_NextWindow.RelativeOffset = relOffset;
        m_NextWindow.Flags |= NextWindowFlag_Position;
    }
    void SetNextWindowSize(const f32v2 &size, const OverlayCondition cond = OverlayCondition_Always)
    {
        m_NextWindow.Size = size;
        m_NextWindow.Condition = cond;
        m_NextWindow.Flags |= NextWindowFlag_Size;
    }

    bool MenuItemWithHint(const OverlayLabel label, const OverlayTitle hint, const bool enabled = false)
    {
        PushStyleColor(OverlayColor_SelectableIdle, Color_Transparent);
        const bool selected =
            BeginSelectable(label.Id, enabled, OverlaySelectableFlag_CheckBox | OverlaySelectableFlag_FlexWidth);
        Layout *ly = m_Active->GetActiveLayout();
        if (hint.IsEmpty())
            titleText(ly, label.Title);
        else
        {
            ly->BeginPanel(LyPnPar{.Direction = LayoutDirection_LeftToRight,
                                   .Alignment = TopLeft,
                                   .Sizing = {flex(), fit()},
                                   .ChildGap = m_Style[OverlayStyle_ChildGap]});
            titleText(ly, label.Title);

            ly->Panel(LyPnPar{.Sizing = grow()});

            BeginDisabled();
            titleText(ly, hint);
            EndDisabled();

            ly->EndPanel();
        }

        EndSelectable();
        PopStyleColor();

        if (selected)
            CollapsePopups();

        return selected;
    }
    bool MenuItem(const OverlayLabel label, const bool enabled = false)
    {
        return MenuItemWithHint(label, {}, enabled);
    }

    bool MenuItemWithHint(const OverlayLabel label, const OverlayTitle hint, bool *enabled)
    {
        if (MenuItemWithHint(label, hint, *enabled))
        {
            *enabled = !*enabled;
            return true;
        }
        return false;
    }
    bool MenuItem(const OverlayLabel label, bool *enabled)
    {
        return MenuItemWithHint(label, {}, enabled);
    }

    const NativeWindow *GetMainNativeWindow() const
    {
        return (Flags & OverlayFlag_FloatingMode) ? nullptr : m_NativeWindows[0];
    }
    bool IsCurrentWindowPromoted() const;

    /////////////////////////////////////////////
    /// END WINDOWS/MENUS PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// DOCKING PUBLIC
    /////////////////////////////////////////////

    bool IsCurrentWindowDocked() const
    {
        return m_Active->IsDocked();
    }
    void UndockWindow(LayoutId id);
    void ApplyDockTree(LayoutId hostId, const OverlayDockNode *root);
    void SubmitDockTree(const LayoutId hostId, const OverlayDockNode *root)
    {
        TKIT_ASSERT(Flags & OverlayFlag_Docking, "[ONYX][OVERLAY] Docking must be enabled to submit dock trees");
        TKIT_ASSERT(hostId != NullLayoutId, "[ONYX][OVERLAY] Host id may not be null");
        m_DockTrees.Append(hostId, root);
    }

    // dockspaces (and implicit dockspaces created by child windows) must be submitted before any window that can be
    // docked into
    LayoutId DockSpace(LayoutId id, OverlayDockNodeFlags flags = 0, OverlayWindowFlags wflags = 0);
    // must be called before BeginMainMenuBar so that it doesnt clip into the dockspace!!
    LayoutId FullScreenDockSpace(LayoutId id, OverlayDockNodeFlags flags = 0, OverlayWindowFlags wflags = 0);
    LayoutId FullScreenDockSpace(const OverlayDockNodeFlags flags = 0, const OverlayWindowFlags wflags = 0)
    {
        return FullScreenDockSpace("__onyx_id_Main_dockspace", flags, wflags);
    }

    /////////////////////////////////////////////
    /// END DOCKING PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// WIDGETS PUBLIC
    /////////////////////////////////////////////

    // TODO(Isma): Create unicode overload
    bool Button(OverlayLabel label, OverlayButtonFlags flags = 0);
    bool RadioButton(OverlayLabel label, bool active);

    template <RadioButtonType T, std::convertible_to<T> U>
    bool RadioButton(const OverlayLabel label, T *value, const U reference)
    {
        if (RadioButton(label, *value == T(reference)))
        {
            *value = T(reference);
            return true;
        }
        return false;
    }
    bool CheckBox(OverlayLabel label, bool *enable);

    bool BeginSelectable(LayoutId id, bool enabled = false, OverlaySelectableFlags flags = 0);
    bool BeginSelectable(LayoutId id, bool *enabled, OverlaySelectableFlags flags = 0);

    void EndSelectable();

    bool Selectable(OverlayLabel label, bool enabled = false, OverlaySelectableFlags flags = 0);
    bool Selectable(OverlayLabel label, bool *enabled, OverlaySelectableFlags flags = 0);

    void ProgressBar(OverlayLabel label, TKit::StringView text, f32 pct);
    void ProgressBar(const OverlayLabel label, const f32 pct)
    {
        ProgressBar(label, {}, pct);
    }
    template <typename... Args>
    void ProgressBar(const OverlayLabel label, const f32 pct, const fmt::format_string<Args...> str, Args &&...args)
    {
        const TKit::StackString txt = TKit::StackString::Format(str, std::forward<Args>(args)...);
        ProgressBar(label, txt, pct);
    }

    void BeginTabBar(LayoutId id, OverlayTabBarFlags flags = 0);
    void EndTabBar();

    bool BeginTab(OverlayLabel label, bool *enabled, OverlayTabFlags flags = 0);
    bool BeginTab(const OverlayLabel label, OverlayTabFlags flags = 0)
    {
        return BeginTab(label, nullptr, flags);
    }
    void EndTab()
    {
        endTab(&m_TabBarData[m_TabBarStack.GetBack()]);
    }

    bool InputText(OverlayLabel label, char *buf, u32 bufSize, TKit::StringView hint = {}, OverlayInputFlags flags = 0);
    template <typename AllocState>
    bool InputText(const OverlayLabel label, TKit::String<AllocState> *str, const u32 bufSize,
                   const TKit::StringView hint = {}, const OverlayInputFlags flags = 0)
    {
        TKit::StackAllocator *stack = TKit::GetStack();
        char *buf = stack->Allocate<char>(bufSize);

        const u32 nameSize = Math::Min(str->GetSize(), bufSize - 1);
        for (u32 i = 0; i < nameSize; ++i)
            buf[i] = str->At(i);
        buf[nameSize] = 0;

        const bool wrote = InputText(label, buf, bufSize, hint, flags);
        if (wrote)
            *str = buf;

        stack->Deallocate<char>(buf, bufSize);
        return wrote;
    }

    template <TKit::Numeric T>
    bool InputNumeric(const OverlayLabel label, T *value, const char *format = nullptr,
                      const TKit::StringView hint = {}, const OverlayInputFlags flags = 0)
    {
        beginHorizontalWidget(PushId(label.Id));
        const bool updated = inputNumericBox(value, format, hint, flags);
        if (flags & OverlayInputFlag_StepButtons)
        {
            if (Button("-", OverlayButtonFlag_TryKeepSquare))
                --(*value);
            if (Button("+", OverlayButtonFlag_TryKeepSquare))
                ++(*value);
        }
        endHorizontalWidget(label.Title);
        PopId();
        return updated;
    }
    template <TKit::IntegerOrEnum T, std::convertible_to<T> U>
    bool CheckBoxFlags(OverlayLabel label, T *flags, const U flag)
    {
        bool enabled = *flags & T(flag);
        if (CheckBox(label, &enabled))
        {
            if (enabled)
                *flags |= T(flag);
            else
                *flags &= ~T(flag);
            return true;
        }
        return false;
    }

    template <TKit::Numeric T, std::convertible_to<T> U>
    bool HorizontalSlider(const OverlayLabel label, T *value, const U mn, const U mx, const char *format = nullptr,
                          const u32 count = 1, const OverlaySliderFlags flags = 0)
    {
        TKIT_ASSERT(mn < mx, "[ONYX][OVERLAY] Maximum slider value ({}), must be greater than minimum ({})", mx, mn);
        m_LastItem = {};
        beginHorizontalWidget(PushId(label.Id));
        bool changed = false;
        for (u32 i = 0; i < count; ++i)
        {
            T &val = value[i];
            PushId(&val);
            changed |= horizontalSliderBox(&val, mn, mx, format, flags);
            PopId();
        }
        endHorizontalWidget(label.Title);
        PopId();
        return changed;
    }

    template <TKit::Numeric T, u32 N, std::convertible_to<T> U>
    bool HorizontalSlider(const OverlayLabel label, vec<T, N> *value, const U mn, const U mx,
                          const char *format = nullptr, const OverlaySliderFlags flags = 0)
    {
        return HorizontalSlider(label, Math::AsPointer(*value), mn, mx, format, N, flags);
    }
    template <TKit::Numeric T, std::convertible_to<T> U>
    bool VerticalSlider(const OverlayLabel label, T *value, const U mn, const U mx, const char *format = nullptr,
                        const u32 count = 1, const OverlaySliderFlags flags = 0)
    {
        TKIT_ASSERT(mn < mx, "[ONYX][OVERLAY] Maximum slider value ({}), must be greater than minimum ({})", mx, mn);

        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = PushId(label.Id);
        ly->BeginPanel(id, LyPnPar{.Direction = LayoutDirection_TopToBottom,
                                   .Sizing = {fit(), sfix(m_Style[OverlayStyle_VerticalSliderHeight])},
                                   .ChildGap = m_Style[OverlayStyle_ChildGap]});
        bool changed = false;
        for (u32 i = 0; i < count; ++i)
        {
            T &val = value[i];
            PushId(i);
            changed |= verticalSliderBox(label.Title, &val, mn, mx, format, flags);
            PopId();
        }

        ly->EndPanel();
        PopId();
        return changed;
    }
    template <TKit::Numeric T, u32 N, std::convertible_to<T> U>
    bool VerticalSlider(const OverlayLabel label, vec<T, N> *value, const U mn, const U mx,
                        const char *format = nullptr, const OverlaySliderFlags flags = 0)
    {
        return VerticalSlider(label, Math::AsPointer(*value), mn, mx, format, N, flags);
    }

    template <TKit::Numeric T, std::convertible_to<T> U = T>
    bool HorizontalDrag(const OverlayLabel label, T *value, const f32 speed = 1.f, const U mn = T(0), const U mx = T(0),
                        const char *format = nullptr, const u32 count = 1, const OverlaySliderFlags flags = 0)
    {
        m_LastItem = {};
        beginHorizontalWidget(PushId(label.Id));
        bool changed = false;
        for (u32 i = 0; i < count; ++i)
        {
            T &val = value[i];
            PushId(i);
            changed |= horizontalDragBox(&val, speed, mn, mx, format, flags);
            PopId();
        }

        endHorizontalWidget(label.Title);
        PopId();
        return changed;
    }

    template <TKit::Numeric T, u32 N, std::convertible_to<T> U = T>
    bool HorizontalDrag(const OverlayLabel label, vec<T, N> *value, const f32 speed = 1.f, const U mn = T(0),
                        const U mx = T(0), const char *format = nullptr, const OverlaySliderFlags flags = 0)
    {
        return HorizontalDrag(label, Math::AsPointer(*value), speed, mn, mx, format, N, flags);
    }

    template <TKit::Numeric T, std::convertible_to<T> U = T>
    bool VerticalDrag(const OverlayLabel label, T *value, const f32 speed = 1.f, const U mn = T(0), const U mx = T(0),
                      const char *format = nullptr, const u32 count = 1, const OverlaySliderFlags flags = 0)
    {
        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = PushId(label.Id);

        m_LastItem = {};
        m_LastItem.Id = ly->BeginPanel(id, LyPnPar{.Direction = LayoutDirection_TopToBottom,
                                                   .Sizing = {fit(), sfix(m_Style[OverlayStyle_VerticalDragHeight])},
                                                   .ChildGap = m_Style[OverlayStyle_ChildGap]});
        bool changed = false;
        for (u32 i = 0; i < count; ++i)
        {
            T &val = value[i];
            PushId(i);
            changed |= verticalDragBox(label.Title, &val, speed, mn, mx, format, flags);
            PopId();
        }
        ly->EndPanel();
        PopId();
        return changed;
    }
    template <TKit::Numeric T, u32 N, std::convertible_to<T> U = T>
    bool VerticalDrag(const OverlayLabel label, vec<T, N> *value, const f32 speed = 1.f, const U mn = T(0),
                      const U mx = T(0), const char *format = nullptr, const OverlaySliderFlags flags = 0)
    {
        return VerticalDrag(label, Math::AsPointer(*value), speed, mn, mx, format, N, flags);
    }

    void ColorPreviewTooltip(OverlayTitle title, const Color &col, OverlayColorFlags flags = 0);
    void ColorPreview(OverlayLabel label, const Color &col, OverlayColorFlags flags = 0);

    bool ColorPicker(OverlayLabel label, OverlayColorHandle color, const Color *original, f32 pickerSize,
                     OverlayColorFlags flags = 0);
    bool ColorPicker(const OverlayLabel label, const OverlayColorHandle color, const Color *original,
                     OverlayColorFlags flags = 0)
    {
        return ColorPicker(label, color, original, -1.f, flags);
    }
    bool ColorPicker(const OverlayLabel label, const OverlayColorHandle color, const f32 size,
                     OverlayColorFlags flags = 0)
    {
        return ColorPicker(label, color, nullptr, size, flags);
    }
    bool ColorPicker(const OverlayLabel label, const OverlayColorHandle color, OverlayColorFlags flags = 0)
    {
        return ColorPicker(label, color, nullptr, -1.f, flags);
    }

    bool ColorButton(OverlayLabel label, OverlayColorHandle color, OverlayColorFlags flags = 0);
    bool ColorEditor(OverlayLabel label, OverlayColorHandle color, OverlayColorFlags flags = 0);

    template <typename Str, TKit::IntegerOrEnum T>
    bool ListBox(const OverlayLabel label, T *current, const TKit::Span<const Str> elements,
                 const OverlaySelectableFlags flags = 0)
    {
        const T val = *current;
        BeginScroll(label, m_Style[OverlayStyle_ListBoxMaxHeight],
                    OverlayScrollFlag_Tight | OverlayScrollFlag_Borders | OverlayScrollFlag_Title);

        const bool unselect = flags & OverlaySelectableFlag_ListBoxUnselect;
        for (u32 i = 0; i < elements.GetSize(); ++i)
        {
            const bool equal = val == T(i);
            if (Selectable(elements[i], equal, flags))
                *current = (equal && unselect) ? TKit::Limits<T>::Max() : T(i);
        }

        EndScroll();
        return val != *current;
    }
    template <TKit::IntegerOrEnum T>
    bool ListBox(const OverlayLabel label, T *current, const TKit::StringView elements,
                 const OverlaySelectableFlags flags = 0)
    {
        const TKit::StackString str = elements;
        return ListBox<TKit::StackString>(label, current, str.Split("#"), flags);
    }

    /////////////////////////////////////////////
    /// END WIDGETS PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// DISPLAY PUBLIC
    /////////////////////////////////////////////

    void SetNextTextId(const LayoutId id)
    {
        m_NextItem.TextId = id;
        m_NextItem.Flags |= NextItemFlag_HasTextId;
    }
    void SetNextActivationKey(const Graph::Key key, const OverlayFocusFlags flags = 0)
    {
        m_NextItem.ActivationKey = key;
        m_NextItem.ActivationFlags = flags;
        m_NextItem.Flags |= NextItemFlag_HasActivationKey;
    }

    void TextRaw(LayoutTextMode mode, TKit::StringView text);
    void TextRaw(const TKit::StringView text)
    {
        TextRaw(TextMode_Unbounded, text);
    }

    void TextIconRaw(CodePoint icon, LayoutTextMode mode, TKit::StringView text);
    void TextIconRaw(const CodePoint icon, const TKit::StringView text)
    {
        TextIconRaw(icon, TextMode_Unbounded, text);
    }

    template <typename... Args>
    void Text(const LayoutTextMode mode, const fmt::format_string<Args...> str, Args &&...args)
    {
        const TKit::StackString txt = TKit::StackString::Format(str, std::forward<Args>(args)...);
        TextRaw(mode, txt);
    }
    template <typename... Args> void Text(const fmt::format_string<Args...> str, Args &&...args)
    {
        Text(TextMode_Unbounded, str, std::forward<Args>(args)...);
    }
    template <typename... Args>
    void TextIcon(const CodePoint icon, const LayoutTextMode mode, const fmt::format_string<Args...> str,
                  Args &&...args)
    {
        const TKit::StackString txt = TKit::StackString::Format(str, std::forward<Args>(args)...);
        TextIconRaw(icon, mode, txt);
    }
    template <typename... Args>
    void TextIcon(const CodePoint icon, const fmt::format_string<Args...> str, Args &&...args)
    {
        TextIcon(icon, TextMode_Unbounded, str, std::forward<Args>(args)...);
    }

    void Image(const Resource texture, const LySz2 &size, const f32v2 &offset = f32v2{0.f},
               const f32v2 &scale = f32v2{1.f})
    {
        m_Active->GetActiveLayout()->Panel(LyPnPar{.FillColor = Color_White,
                                                   .Sizing = size,
                                                   .Shape = rect(m_Style[OverlayStyle_ImageRadius]),
                                                   .Texture = texture,
                                                   .TexOffset = offset,
                                                   .TexScale = scale});
    }
    LayoutId Image(const LayoutId id, const Resource texture, const LySz2 &size, const f32v2 &offset = f32v2{0.f},
                   const f32v2 &scale = f32v2{1.f})
    {
        m_LastItem = {};
        m_LastItem.Id = m_Active->GetActiveLayout()->Panel(id, LyPnPar{.FillColor = Color_White,
                                                                       .Sizing = size,
                                                                       .Shape = rect(m_Style[OverlayStyle_ImageRadius]),
                                                                       .Texture = texture,
                                                                       .TexOffset = offset,
                                                                       .TexScale = scale});
        return m_LastItem.Id;
    }

    void Image(const Resource texture, const f32v2 &size, const f32v2 &offset = f32v2{0.f},
               const f32v2 &scale = f32v2{1.f})
    {
        Image(texture, sfix(size), offset, scale);
    }
    LayoutId Image(const LayoutId id, const Resource texture, const f32v2 &size, const f32v2 &offset = f32v2{0.f},
                   const f32v2 &scale = f32v2{1.f})
    {
        return Image(id, texture, sfix(size), offset, scale);
    }

    bool BeginDisabled(bool enabled = true);
    void EndDisabled();

    bool BeginReadOnly(bool enabled = true);
    void EndReadOnly();

    /////////////////////////////////////////////
    /// END DISPLAY PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// POPUPS PUBLIC
    /////////////////////////////////////////////

    void OpenPopup(LayoutId id);
    void CloseCurrentPopup();
    void CloseChildPopup();
    void CollapsePopups();

    bool BeginPopup(OverlayLabel label, OverlayWindowFlags flags = 0);
    void EndPopup();

    bool BeginPopupContextItem(const OverlayLabel label, const OverlayWindowFlags wflags = 0,
                               const OverlayPopupFlags flags = OverlayPopupFlag_RightClick)
    {
        if (QueryItemInteraction() & flags)
            OpenPopup((wflags & OverlayWindowFlag_MergeIdWithStack) ? IdFromStack(label.Id) : label.Id);

        return BeginPopup(label, wflags);
    }

    bool BeginDropDown(OverlayLabel label, TKit::StringView preview, OverlayDropDownFlags flags = 0);
    void EndDropDown()
    {
        endScroll();
        PopStyleVar();
        Layout *ly = m_Active->GetActiveLayout();
        ly->EndPanel();
        ly->EndPanel();
        PopId();
        --m_CurrentPopupDepth;
    }

    template <typename Str, TKit::IntegerOrEnum T>
    bool DropDown(const OverlayLabel label, T *current, const TKit::Span<const Str> elements,
                  const OverlayDropDownFlags flags = 0, const OverlaySelectableFlags sflags = 0)
    {
        const T val = *current;
        if (BeginDropDown(label, val < elements.GetSize() ? elements[val] : "", flags | OverlayDropDownFlag_Tight))
        {
            for (u32 i = 0; i < elements.GetSize(); ++i)
                if (Selectable(elements[i], val == i, sflags | OverlaySelectableFlag_FlexWidth))
                {
                    *current = T(i);
                    CloseCurrentPopup();
                }
            EndDropDown();
        }
        return val != *current;
    }
    template <TKit::IntegerOrEnum T>
    bool DropDown(const OverlayLabel label, T *current, const TKit::StringView elements,
                  const OverlayDropDownFlags flags = 0)
    {
        const TKit::StackString str = elements;
        return DropDown<TKit::StackString>(label, current, str.Split("#"), flags);
    }

    /////////////////////////////////////////////
    /// END POPUPS PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// TOOLTIPS PUBLIC
    /////////////////////////////////////////////

    void BeginTooltip(OverlayTooltipFlags flags = 0);
    void EndTooltip();
    template <typename... Args>
    void SetTooltip(const OverlayTooltipFlags flags, const fmt::format_string<Args...> str, Args &&...args)
    {
        BeginTooltip(flags | OverlayTooltipFlag_Reset);
        Text(str, std::forward<Args>(args)...);
        EndTooltip();
    }
    template <typename... Args> void SetTooltip(const fmt::format_string<Args...> str, Args &&...args)
    {
        SetTooltip(0, str, std::forward<Args>(args)...);
    }

    bool BeginItemTooltip(OverlayFocusFlags flags = 0);

    template <typename... Args>
    bool SetItemTooltip(const OverlayFocusFlags flags, const fmt::format_string<Args...> str, Args &&...args)
    {
        if (!BeginItemTooltip(flags))
            return false;

        Text(str, std::forward<Args>(args)...);
        EndTooltip();
        return true;
    }
    template <typename... Args> bool SetItemTooltip(const fmt::format_string<Args...> str, Args &&...args)
    {
        return SetItemTooltip(0, str, std::forward<Args>(args)...);
    }

    bool SetItemTooltipRaw(const TKit::StringView text, const OverlayFocusFlags flags = 0)
    {
        if (!BeginItemTooltip(flags))
            return false;

        TextRaw(text);
        EndTooltip();
        return true;
    }

    /////////////////////////////////////////////
    /// END TOOLTIPS PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// LAYOUT PUBLIC
    /////////////////////////////////////////////

    void BeginScroll(OverlayLabel label, const f32v2 &maxSize, OverlayScrollFlags flags = 0);
    void BeginScroll(OverlayLabel label, f32 maxHeight, OverlayScrollFlags flags = 0)
    {
        BeginScroll(label, {TKIT_F32_MAX, maxHeight}, flags);
    }
    void EndScroll()
    {
        PopId();
        EndPanel();
        endScroll();
    }

    void Separator()
    {
        const LayoutElement &elm = m_Active->GetActiveLayout()->GetCurrentElement();
        if (elm.Direction == LayoutDirection_LeftToRight || elm.Direction == LayoutDirection_RightToLeft)
            VerticalLine();
        else
            HorizontalLine();
    }
    void HorizontalSeparator(TKit::StringView title);
    void HorizontalLine()
    {
        m_Active->GetActiveLayout()->Panel(LyPnPar{.FillColor = m_Style[OverlayColor_Line],
                                                   .Sizing = {grow(), sfix(m_Style[OverlayStyle_LineWidth])},
                                                   .Shape = rect(m_Style[OverlayStyle_LineRadius])});
    }
    void VerticalLine()
    {
        m_Active->GetActiveLayout()->Panel(LyPnPar{.FillColor = m_Style[OverlayColor_Line],
                                                   .Sizing = {sfix(m_Style[OverlayStyle_LineWidth]), grow()},
                                                   .Shape = rect(m_Style[OverlayStyle_LineRadius])});
    }

    LayoutId BeginPanel(const LayoutId id, const LyPnPar &params = {})
    {
        m_LastItem = {};
        m_LastItem.Id = m_Active->GetActiveLayout()->BeginPanel(id, params);
        return m_LastItem.Id;
    }
    void BeginPanel(const LyPnPar &params = {})
    {
        m_Active->GetActiveLayout()->BeginPanel(params);
    }
    void EndPanel()
    {
        m_Active->GetActiveLayout()->EndPanel();
    }

    LayoutId Panel(const LayoutId id, const LyPnPar &params = {})
    {
        m_LastItem = {};
        m_LastItem.Id = m_Active->GetActiveLayout()->Panel(id, params);
        return m_LastItem.Id;
    }
    void Panel(const LyPnPar &params = {})
    {
        m_Active->GetActiveLayout()->Panel(params);
    }

    const LayoutElementQueryInfo *QueryElement(const LayoutId id)
    {
        return m_Active->GetActiveLayout()->QueryElement(id);
    }
    const LayoutElementQueryInfo *QueryLastItem()
    {
        return m_LastItem.Element ? m_LastItem.Element : QueryElement(m_LastItem.Id);
    }

    bool PushTree(OverlayLabel label, const OverlayTreeFlags flags = 0);
    void PopTree()
    {
        Layout *ly = m_Active->GetActiveLayout();
        ly->EndPanel();
        ly->EndPanel();
        PopId();
    }

    void PushPanel(const LayoutDirection dir, const LySz2 sizing = {LayoutSizing::Grow(), LayoutSizing::Fit()})
    {
        BeginPanel(
            {.Direction = dir, .Alignment = TopLeft, .Sizing = sizing, .ChildGap = m_Style[OverlayStyle_ChildGap]});
    }
    void PushPanel(const LyAlg2 alignment, const LySz2 sizing = {LayoutSizing::Grow(), LayoutSizing::Fit()})
    {
        BeginPanel({.Direction = LayoutDirection_TopToBottom,
                    .Alignment = alignment,
                    .Sizing = sizing,
                    .ChildGap = m_Style[OverlayStyle_ChildGap]});
    }
    void PushPanel(const LayoutDirection dir, const LyAlg2 alignment,
                   const LySz2 sizing = {LayoutSizing::Grow(), LayoutSizing::Fit()})
    {
        BeginPanel(
            {.Direction = dir, .Alignment = alignment, .Sizing = sizing, .ChildGap = m_Style[OverlayStyle_ChildGap]});
    }

    void PopPanel()
    {
        EndPanel();
    }
    void PushIndent(const bool vline = false)
    {
        BeginPanel(LyPnPar{.Direction = LayoutDirection_LeftToRight, .Alignment = TopLeft, .Sizing = fit()});

        BeginPanel(LyPnPar{.Direction = LayoutDirection_TopToBottom,
                           .Alignment = Center,
                           .Sizing = {sfix(m_Style[OverlayStyle_IndentWidth]), flex()}});

        if (vline)
            VerticalLine();

        EndPanel();
        BeginPanel({.Direction = LayoutDirection_TopToBottom,
                    .Alignment = TopLeft,
                    .Sizing = fit(),
                    .ChildGap = m_Style[OverlayStyle_ChildGap]});
    }
    void PopIndent()
    {
        EndPanel();
        EndPanel();
    }

    void DisableActiveItem()
    {
        m_ActiveId = NullLayoutId;
    }
    OverlayWindow *GetActiveWindow() const
    {
        return m_Active;
    }
    NativeWindow *GetActiveNativeWindow() const
    {
        return m_Active->GetNative();
    }
    Layout *GetActiveLayout() const
    {
        return m_Active->GetActiveLayout();
    }

    const OverlayStyle &GetStyle() const
    {
        return m_Style;
    }
    OverlayStyle &GetStyle()
    {
        return m_Style;
    }
    f32 GetStyle(const OverlayStyleVariable var)
    {
        return m_Style[var];
    }
    Color GetColor(const OverlayColor col)
    {
        return m_Style[col];
    }
    const OverlayStyle &GetDefaultStyle() const
    {
        return m_DefaultStyle;
    }

    LayoutId IdFromStack(LayoutId id)
    {
        if (m_IdStack.IsEmpty())
            return id;
        id.Id = TKit::Hash(m_IdStack.GetBack(), id.Id);
        return id;
    }

    LayoutId PushId(LayoutId id)
    {
        id = IdFromStack(id);
        m_IdStack.Append(id);
        return id;
    }
    void PopId()
    {
        m_IdStack.Pop();
    }

    /////////////////////////////////////////////
    /// END LAYOUT PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// STYLE PUBLIC
    /////////////////////////////////////////////

    void PushFont(const Resource font)
    {
        m_FontStack.Append(font);
    }
    void PopFont()
    {
        m_FontStack.Pop();
    }

    void PushStyleVar(const OverlayStyleVariable var, const f32 val)
    {
        m_StyleStack.Append(m_Style[var], var);
        m_Style.Variables[var] = val;
    }

    void PopStyleVar()
    {
        const StyleBackup &b = m_StyleStack.GetBack();
        m_Style.Variables[b.Index] = b.Old;
        m_StyleStack.Pop();
    }
    void PopStyleVar(const u32 count)
    {
        for (u32 i = 0; i < count; ++i)
            PopStyleVar();
    }

    void PushStyleColor(const OverlayColor color, const Color &col)
    {
        m_ColorStack.Append(m_Style.Colors[color], color);
        m_Style.Colors[color] = col;
    }

    void PopStyleColor()
    {
        const ColorBackup &b = m_ColorStack.GetBack();
        m_Style.Colors[b.Index] = b.Old;
        m_ColorStack.Pop();
    }

    /////////////////////////////////////////////
    /// END STYLE PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// INTERACTION/INPUT PUBLIC
    /////////////////////////////////////////////

    bool BeginDragDropSource(OverlayDragDropFlags flags = 0);
    void EndDragDropSource();

    bool BeginDragDropTarget(OverlayDragDropFlags flags = 0);
    void EndDragDropTarget()
    {
        if (m_DragDropFlags & DragDropFlag_PayloadDropped)
        {
            m_DragDropPayload = {};
            m_DragDropFlags = 0;
        }
    }

    // NOTE(Isma, 08/07/26) right now identifiers' memory is owned by user. may consider copying the actual string
    // contents into payload
    void SetDragDropPayload(const TKit::StringView identifier, void *data, const u32 size)
    {
        m_DragDropPayload = {identifier, data, size};
    }
    template <typename T> void SetDragDropPayload(const TKit::StringView identifier, T *data)
    {
        SetDragDropPayload(identifier, data, sizeof(T));
    }
    OverlayDragDropPayload AcceptDragDropPayload(TKit::StringView identifier);

    OverlayFocusQueryFlags QueryItemFocusStatus() const
    {
        return (m_LastItem.FocusFlags & OverlayFocusQueryFlag_Queried)
                   ? m_LastItem.FocusFlags
                   : queryFocus(m_Active->GetActiveLayout()->QueryElement(m_LastItem.Id), f32v2{0.f});
    }
    OverlayInteractionQueryFlags QueryItemInteraction(const OverlayInteractionFlags flags = 0)
    {
        // return queryAndSetInteraction(m_Active->GetActiveLayout()->QueryElement(m_LastItem), flags |
        // InteractionFlag_ReadOnly);
        return (m_LastItem.InteractionFlags & OverlayInteractionQueryFlag_Queried)
                   ? m_LastItem.InteractionFlags
                   : queryAndSetInteraction(m_Active->GetActiveLayout()->QueryElement(m_LastItem.Id), flags);
    }
    bool IsItemHovered(const OverlayFocusFlags flags = 0)
    {
        // only the element overload implements the hover delays and the stationary requirement
        constexpr OverlayFocusFlags timing =
            OverlayFocusFlag_ShortDelay | OverlayFocusFlag_NormalDelay | OverlayFocusFlag_Stationary;
        if (flags & timing)
            return isElementHovered(m_Active->GetActiveLayout()->QueryElement(m_LastItem.Id), flags);
        return isElementHovered(QueryItemFocusStatus(), flags);
    }
    bool IsItemPressed(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_Pressed;
    }
    bool IsItemLeftClicked(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_LeftClicked;
    }
    bool IsItemRightClicked(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_RightClicked;
    }
    bool IsItemDoubleClicked(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_DoubleClicked;
    }
    bool IsItemActive(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_Active;
    }
    bool IsItemActivated(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_Activated;
    }
    bool IsItemDeactivated(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_Deactivated;
    }
    bool IsItemDragged(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_DragSource;
    }
    bool IsItemDragHovered(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_DragTarget;
    }
    bool HasItemAnOpenPopup(const OverlayInteractionFlags flags = 0)
    {
        return QueryItemInteraction(flags) & OverlayInteractionQueryFlag_PopupOpen;
    }
    bool IsItemOpened() const
    {
        const auto it = m_WidgetStates.Find(m_LastItem.Id);
        return it != m_WidgetStates.end() && (it->Value & WidgetStateFlag_Opened);
    }
    bool WantCaptureMouse() const;
    bool WantCaptureScroll() const;
    bool WantCaptureKeyboard() const;

    /////////////////////////////////////////////
    /// END INTERACTION/INPUT PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// RENDERING PUBLIC
    /////////////////////////////////////////////

    void Draw();

    // NOTE(Isma): Consider adding const getters?
    Camera<D2> &GetCamera()
    {
        return m_Camera;
    }

    /////////////////////////////////////////////
    /// END RENDERING PUBLIC
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// DEMO
    /////////////////////////////////////////////

    void ShowDemo(bool *enabled = nullptr);
    void ShowStyleEditor();
#ifdef TKIT_ENABLE_ENSURE
    void ShowTierAllocatorStatistics();
#endif

    /////////////////////////////////////////////
    /// END DEMO
    /////////////////////////////////////////////

    OverlayFlags Flags = 0;

  private:
    RenderContextSpecs m_ContextSpecs{};
    RenderViewSpecs m_ViewSpecs{};
    StateFlags m_StateFlags = 0;
#ifdef TKIT_ENABLE_YAML_SERIALIZATION
    TKit::TierPath m_SerializationPath{};
#endif
    u64 m_FrameCount = 0;

    /////////////////////////////////////////////
    /// WINDOWS/MENUS PRIVATE
    /////////////////////////////////////////////

    bool beginWindow(OverlayWindow *active, bool *opened, OverlayWindowFlags flags, const OverlayTitle &title = {},
                     bool redirectedByHostedWindow = false);

    OverlayWindow *findWindow(LayoutId id);
    OverlayWindow *createOverlayWindow(LayoutId id, OverlayWindow *parent = nullptr);
    OverlayWindow *getOrCreateOverlayWindow(LayoutId id, OverlayWindow *parent = nullptr);

    void assignNativeWindowSomehow(OverlayWindow *win, bool avoidPromotion = false);

    void addActiveWindow(OverlayWindow *win);
    void drawWindowBorders(OverlayWindow *win);
    OverlayInteractionQueryFlags iconButtonWithInteraction(LayoutId id, CodePoint code, LySz ysizing = LySz::Fit(),
                                                           OverlayColor idle = OverlayColor_None,
                                                           InteractionFlags flags = 0);
    bool iconButton(const LayoutId id, const CodePoint code, const LySz ysizing = LySz::Fit(),
                    const OverlayColor idle = OverlayColor_None, const InteractionFlags flags = 0)
    {
        return iconButtonWithInteraction(id, code, ysizing, idle, flags) & OverlayInteractionQueryFlag_LeftClicked;
    }
    void popWindowStack();
    u32 processWindows();

    f32 getWindowMinSize() const
    {
        const f32 wpadding = m_Style[OverlayStyle_WindowPadding];
        const f32 hpadding = m_Style[OverlayStyle_HeaderPadding];
        return getLineHeight() + 2.f * (wpadding + hpadding);
    }

    Layout *createLayout();
    void destroyLayout(const Layout *ly);
    void removeLayout(const Layout *ly);

    OverlayWindow *createOverlayWindow();
    void destroyOverlayWindow(const OverlayWindow *win, bool scrub = true);
    void removeOverlayWindow(const OverlayWindow *win);

    NativeWindow *createNativeWindow(Window *win);
    NativeWindow *createNativeWindow(const f32v2 &pos, const f32v2 &size, WindowFlags flags = 0);

    void cleanupWindowState();

    void destroyNativeWindow(const NativeWindow *win);
    void removeNativeWindow(const NativeWindow *win);

    NativeWindow *promoteWindow(OverlayWindow *win, const f32v2 &pos, const f32v2 &size);
    void demoteWindow(OverlayWindow *win);

    void demoteAllWindows();
    void removeAllFloatWindows();
    void manageWindowPromotions();

    template <typename F> auto iterateReverseWindows(TKit::StaticArray32<OverlayWindow *> &windows, F func)
    {
        TKIT_EACH_LIKE_DECLARE(F, OverlayWindow *);
        for (u32 i = windows.GetSize() - 1; i < windows.GetSize(); --i)
        {
            TKIT_EACH_LIKE_DECIDE(func(windows[i]));
        }
        TKIT_EACH_LIKE_END(true);
    }
    template <typename F> auto iterateReverseActiveWindows(F func)
    {
        return iterateReverseWindows(m_ActiveWindows, func);
    }
    NativeWindow *getMainNativeWindow()
    {
        return (Flags & OverlayFlag_FloatingMode) ? nullptr : m_NativeWindows[0];
    }

    u64 toTop()
    {
        return m_LayerCount++;
    }

    // NOTE(Isma, 25/06/06): Could be a hash map, but assuming the window count will be small enough that a linear
    // search is overall better
    // NOTE(Isma, 25/06/06): Applying a hard cap right now because we use direct pointer references to array elements,
    // and so we just avoid stale references on resizes. I dont really expect more than a handful of these at the same
    // time, so 32 should be plenty
    TKit::StaticArray32<OverlayWindow *> m_OverlayWindows{};
    TKit::StaticArray32<Layout *> m_Layouts{};
    TKit::StaticArray<NativeWindow *, ONYX_MAX_VIEWS> m_NativeWindows{};
    TKit::StaticHashMap<LayoutId, NativeWindow *, 4 * ONYX_MAX_VIEWS> m_FloatWindows{};

    TKit::StaticArray32<OverlayWindow *> m_ActiveWindows{};
    TKit::StaticArray32<OverlayWindow *> m_WindowStack{};

    NextWindowData m_NextWindow{};

    OverlayWindow *m_Active = nullptr;
    OverlayWindow *m_Grabbed = nullptr;

    LayoutId m_PopupToOpenFromMenuBar = NullLayoutId;
    u64 m_LayerCount = 0;
    u32 m_SubmissionOrder = 0;

    /////////////////////////////////////////////
    /// END WINDOWS/MENUS PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// DOCKING PRIVATE
    /////////////////////////////////////////////

    DockNode *createDockNode();

    void destroyDockNode(const DockNode *node);
    void removeDockNode(const DockNode *node);

    OverlayWindow *getOrCreateDockHost(LayoutId id, OverlayWindow *parent = nullptr);
    OverlayWindow *createDockHost(LayoutId id, OverlayWindow *parent = nullptr);
    OverlayWindow *createDockHost(const OverlayWindow *win, DockNode *rootNode, bool fromWindow);
    OverlayWindow *createDockHostFromWindow(const OverlayWindow *win, DockNode *rootNode)
    {
        return createDockHost(win, rootNode, true);
    }
    OverlayWindow *createDockHostFromNode(const OverlayWindow *win, DockNode *rootNode)
    {
        return createDockHost(win, rootNode, false);
    }

    template <typename F> auto iterateDockTreeWithLayoutUpdate(const OverlayWindow *win, F func);

    bool canDockingHappen(const OverlayWindow *target) const;

    void beginDockHost(OverlayWindow *host, OverlayWindowFlags flags = 0, bool redirectedByHostedWindow = false);
    void buildDockHostHierarchy(OverlayWindow *host);

    void detachNodeFromParent(DockNode *node);
    void undockWindow(OverlayWindow *win);
    void undockNode(DockNode *node);

    void undockMarked();

    DockNode *dockInsert(DockNode *targetNode, const i32v2 &loc, const f32 ratio = 0.5f,
                         OverlayWindow *source = nullptr, OverlayWindow *target = nullptr);
    void dockInsertAndDrawPreview(OverlayWindow *win, RenderContext<D2> *ctx);

    void applyDockTrees();

    TKit::StaticArray64<DockNode *> m_DockNodes{};
    TKit::StaticArray8<DockTreeDescription> m_DockTrees{};
    OverlayWindow *m_DockSource = nullptr;
    OverlayWindow *m_MainDockSpace = nullptr;
    f32 m_MainDockSpaceOffset = 0.f;

    /////////////////////////////////////////////
    /// END DOCKING PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// WIDGETS PRIVATE
    /////////////////////////////////////////////

    void beginTabBar(TabBarData *data, LayoutId id, OverlayTabBarFlags flags);
    void endTabBar(TabBarData *data, DockNode *node = nullptr);

    bool beginTab(TabBarData *data, OverlayLabel label, bool *enabled, OverlayTabFlags flags,
                  OverlayWindow *window = nullptr);
    void endTab(TabBarData *data);

    void beginHorizontalWidget(LayoutId id, const LySz2 &outerSizing, const LySz2 &innerSizing);
    void beginHorizontalWidget(LayoutId id, f32 propSize = 0.7f);
    void endHorizontalWidget(const OverlayTitle &title = {});

    bool inputTextBox(char *buf, u32 size, TKit::StringView hint, OverlayInputFlags flags,
                      InputConvertInfoFlags cflags = 0);

    bool colorHexInput(f32 *colPtr, const Color &col, OverlayColorFlags flags);
    bool colorDrag(f32 *colPtr, const Color &col, OverlayColorFlags flags);
    bool colorPicker(OverlayLabel label, f32 *colPtr, const Color &col, const Color *original, OverlayColorFlags flags,
                     f32 size);
    LayoutId drawColorPreview(const Color &col, f32 size, bool alpha);

    struct SliderBoxInfo
    {
        const char *Format;
        f32 InnerWidth;
        f32 Offset;
        OverlayColor Color;
        InteractionFlags Flags;
    };

    template <TKit::Numeric T, std::convertible_to<T> U>
    SliderBoxInfo getSliderBoxInfo(const u32 idx, const T pval, T *value, const U mn, const U mx, const char *format,
                                   const LayoutElementQueryInfo *elm, const OverlaySliderFlags flags)
    {
        const T clamped = Math::Clamp(pval, T(mn), T(mx));
        format = getFormat<T>(format);

        OverlayColor col = OverlayColor_SliderIdle;
        const OverlayInteractionQueryFlags iflags = queryAndSetInteraction(
            elm, InteractionFlag_PressedEvenWhenAwayFromHover | InteractionFlag_CombineFlagsOnLastItem);

        if (iflags & OverlayInteractionQueryFlag_Pressed)
            col = OverlayColor_SliderPressed;
        else if (iflags & OverlayInteractionQueryFlag_Hovered)
            col = OverlayColor_SliderHovered;

        const f32 length = elm ? elm->Size[idx] : 0.f;

        f32 baseWidth = 0.f;
        if constexpr (TKit::Integer<T>)
            baseWidth = length / f32(mx - mn + U(1));

        const f32 padding = m_Style[OverlayStyle_WidgetPadding];
        const f32 innerWidth = Math::Max(baseWidth, 0.5f * m_Style[OverlayStyle_WidgetSize]);
        const f32 maxOffset = 0.5f * (length - innerWidth) - padding;
        const bool log = flags & OverlaySliderFlag_Logarithmic;

        const auto map = [log](const f32 v, const f32 mn0, const f32 mx0, const f32 mn1, const f32 mx1) {
            return log ? Math::LogMap(v, mn0, mx0, mn1, mx1) : Math::LinearMap(v, mn0, mx0, mn1, mx1);
        };
        const auto imap = [log](const f32 v, const f32 mn0, const f32 mx0, const f32 mn1, const f32 mx1) {
            return log ? Math::InverseLogMap(v, mn0, mx0, mn1, mx1) : Math::LinearMap(v, mn0, mx0, mn1, mx1);
        };

        f32 offset = 0.f;
        const NativeWindow *nw = m_Active->GetNative();
        const f32 normalized = imap(f32(clamped), f32(mn), f32(mx), -1.f, 1.f);
        if ((iflags & OverlayInteractionQueryFlag_Pressed) && !nw->Window->IsKeyPressed(Graph::Key_LeftControl))
        {
            f32 relPos = nw->WorldMouse[idx] - elm->Position[idx] - 0.5f * length;
            offset = Math::Clamp(relPos, -maxOffset, maxOffset);

            const f32 mapped = map(offset, -maxOffset, maxOffset, f32(mn), f32(mx));
            if constexpr (TKit::Integer<T>)
                *value = T(Math::Round(mapped));
            else
                *value = T(mapped);

            if (!(flags & OverlaySliderFlag_NoRoundToFormat))
                *value = roundToFormat(*value, format);

            if constexpr (TKit::Integer<T>)
                offset = normalized * maxOffset;
        }
        else
            offset = normalized * maxOffset;

        return {format, innerWidth, offset, col, iflags};
    }

    template <TKit::Numeric T, std::convertible_to<T> U>
    bool horizontalSliderBox(T *value, const U mn, const U mx, const char *format, const OverlaySliderFlags flags)
    {
        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = IdFromStack("__onyx_id_Drag/Slider_hbox");
        const LayoutElementQueryInfo *elm = ly->QueryElement(id);

        const T pval = *value;
        if (!(flags & OverlaySliderFlag_NoInput))
        {
            const InputConvertInfoFlags cflags =
                mustConvertToInputBox(isElementHovered(elm) ? OverlayInteractionQueryFlag_Hovered : 0);

            if (cflags & InputConvertFlag_MustConvert)
            {
                inputNumericBox(value, nullptr, nullptr,
                                OverlayInputFlag_AutoSelectAll | OverlayInputFlag_EscapeEndsEdit, cflags);
                if (flags & OverlaySliderFlag_ClampOnInput)
                    *value = Math::Clamp(*value, T(mn), T(mx));
                return *value != pval;
            }
        }

        const SliderBoxInfo sinfo = getSliderBoxInfo(0, pval, value, mn, mx, format, elm, flags);

        // heres how this works. outer slider is the first visible bit. then, 2 children
        // come

        const f32 padding = m_Style[OverlayStyle_WidgetPadding];
        const bool noValClamp = flags & OverlaySliderFlag_NoValueLabelClamp;
        ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[sinfo.Color],
                                   .Alignment = CenterLeft,
                                   .Sizing = {noValClamp ? grow() : flex(), fit()},
                                   .Shape = rect(m_Style[OverlayStyle_SliderRadius]),
                                   .Padding = padding});

        const f32 boxWidth = elm ? (elm->Size[0] - 2.f * padding) : 0.f;

        // the next 2 children will serve as slots for the slider button and the text. this is required bc text
        // length cannot interfere with slider button positioning in layout calculation
        //
        // we actually need both containers to overlap. but bc of layout calculation, slider slot will be placed
        // correctly (just overlapping inner slider) but text slot will be "offscreen" (clipped by outer slider).
        // so, we offset text slot by 1 parent to align it correctly

        ly->BeginPanel(LyPnPar{.Alignment = Center, .Sizing = {srel(1.f), grow()}});

        ly->Panel(LyPnPar{.FillColor = m_Style[OverlayColor_SliderInner],
                          .Sizing = {sfix(sinfo.InnerWidth), grow()},
                          .SelfOffset = ofix({sinfo.Offset, 0.f}),
                          .Shape = rect(m_Style[OverlayStyle_SliderInnerRadius])});

        const LayoutId txtId = IdFromStack("__onyx_id_Text_slot");
        const LayoutElementQueryInfo *txtElm = ly->QueryElement(txtId);
        const f32 txtOffset = txtElm ? (-0.5f * (txtElm->Size[0] + boxWidth)) : 0.f;
        const bool hasAccurateFlex = elm && txtElm;

        ly->EndPanel();
        ly->BeginPanel(txtId, LyPnPar{.Alignment = Center,
                                      .Sizing = {hasAccurateFlex ? flex() : srel(1.f), fit()},
                                      .SelfOffset = hasAccurateFlex ? ofix({txtOffset, 0.f}) : oprop({-1.0f, 0.f})});

        const TKit::StackString text = TKit::StackString::Format(TKit::RuntimeFormatString(sinfo.Format), *value);
        ly->Text(text, getTextParams());

        ly->EndPanel();
        ly->EndPanel();
        return *value != pval;
    }
    template <TKit::Numeric T, std::convertible_to<T> U>
    bool verticalSliderBox(const OverlayTitle &title, T *value, const U mn, const U mx, const char *format,
                           const OverlaySliderFlags flags)
    {
        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = IdFromStack("__onyx_id_Drag/Slider_vbox");
        const LayoutElementQueryInfo *elm = ly->QueryElement(id);

        const T pval = *value;
        const SliderBoxInfo sinfo = getSliderBoxInfo(1, pval, value, mn, mx, format, elm, flags);

        const f32 padding = m_Style[OverlayStyle_WidgetPadding];
        ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[sinfo.Color],
                                   .Alignment = Center,
                                   .Sizing = {sfix(m_Style[OverlayStyle_VerticalSliderWidth]), grow()},
                                   .Shape = rect(m_Style[OverlayStyle_SliderRadius]),
                                   .Padding = padding});

        ly->Panel(LyPnPar{.FillColor = m_Style[OverlayColor_SliderInner],
                          .Sizing = {grow(), sfix(sinfo.InnerWidth)},
                          .SelfOffset = ofix({0.f, sinfo.Offset}),
                          .Shape = rect(m_Style[OverlayStyle_SliderInnerRadius])});

        ly->EndPanel();

        if (sinfo.Flags & (OverlayInteractionQueryFlag_Hovered | OverlayInteractionQueryFlag_Pressed))
        {
            BeginTooltip(OverlayTooltipFlag_Reset);
            Layout *tly = m_Active->GetActiveLayout();

            titleText(tly, title);
            const TKit::StackString text = TKit::StackString::Format(TKit::RuntimeFormatString(sinfo.Format), *value);
            tly->Text(text, getTextParams());

            EndTooltip();
        }

        return *value != pval;
    }

    struct DragBoxInfo
    {
        const char *Format;
        OverlayColor Color;
        InteractionFlags Flags;
    };

    template <TKit::Numeric T, std::convertible_to<T> U>
    DragBoxInfo getDragBoxInfo(const u32 idx, T *value, const f32 speed, const U mn, const U mx, const char *format,
                               const LayoutElementQueryInfo *elm, const OverlaySliderFlags flags)
    {
        const bool hasLimits = mn < mx;
        format = getFormat<T>(format);

        OverlayColor col = OverlayColor_DragIdle;
        const OverlayInteractionQueryFlags iflags = queryAndSetInteraction(
            elm, InteractionFlag_PressedEvenWhenAwayFromHover | InteractionFlag_CombineFlagsOnLastItem);

        if (iflags & OverlayInteractionQueryFlag_Pressed)
            col = OverlayColor_SliderPressed;
        else if (iflags & OverlayInteractionQueryFlag_Hovered)
            col = OverlayColor_SliderHovered;

        if (iflags & OverlayInteractionQueryFlag_Activated)
            m_DragValue = f64(*value);

        if (iflags & OverlayInteractionQueryFlag_Pressed)
        {
            const u32 decimals = getFormatDecimals(format);
            const bool log = flags & OverlaySliderFlag_Logarithmic;

            const NativeWindow *nw = m_Active->GetNative();
            const f32 drag = nw->WorldMouse[idx] - nw->WorldMouseOnPress[idx];
            const f32 effectiveSpeed =
                log ? (speed * Math::Max(Math::Absolute(f32(m_DragValue + drag)),
                                         decimals == 0 ? 1e-4f : Math::Power(10.f, -f32(decimals))))
                    : speed;

            f64 nval = m_DragValue + f64(effectiveSpeed * drag);
            if (hasLimits)
                nval = Math::Clamp(nval, f64(mn), f64(mx));

            *value = roundToFormat(T(nval), decimals);
        }
        return {format, col, iflags};
    }

    template <TKit::Numeric T, std::convertible_to<T> U>
    bool horizontalDragBox(T *value, const f32 speed, const U mn, const U mx, const char *format,
                           const OverlaySliderFlags flags)
    {
        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = IdFromStack("__onyx_id_Drag/Slider_hbox");

        const LayoutElementQueryInfo *elm = ly->QueryElement(id);
        const T pval = *value;
        if (!(flags & OverlaySliderFlag_NoInput))
        {
            const InputConvertInfoFlags cflags = mustConvertToInputBox(
                (isElementHovered(elm) ? OverlayInteractionQueryFlag_Hovered : 0) | InputConvertFlag_AllowDoubleClick);

            if (cflags & InputConvertFlag_MustConvert)
            {
                inputNumericBox(value, nullptr, nullptr,
                                OverlayInputFlag_AutoSelectAll | OverlayInputFlag_EscapeEndsEdit, cflags);
                if (flags & OverlaySliderFlag_ClampOnInput)
                    *value = Math::Clamp(*value, T(mn), T(mx));
                return *value != pval;
            }
        }

        const DragBoxInfo dinfo = getDragBoxInfo(0, value, speed, mn, mx, format, elm, flags);

        const bool noValClamp = flags & OverlaySliderFlag_NoValueLabelClamp;
        ly->BeginPanel(id, LyPnPar{.FillColor = m_Style[dinfo.Color],
                                   .Alignment = Center,
                                   .Sizing = {noValClamp ? grow() : flex(), fit()},
                                   .Shape = rect(m_Style[OverlayStyle_DragRadius]),
                                   .Padding = m_Style[OverlayStyle_WidgetPadding]});

        const TKit::StackString text = TKit::StackString::Format(TKit::RuntimeFormatString(dinfo.Format), *value);
        ly->Text(text, getTextParams());

        ly->EndPanel();
        return *value != pval;
    }

    template <TKit::Numeric T, std::convertible_to<T> U>
    bool verticalDragBox(const OverlayTitle &title, T *value, const f32 speed, const U mn, const U mx,
                         const char *format, const OverlaySliderFlags flags)
    {
        Layout *ly = m_Active->GetActiveLayout();
        const LayoutId id = IdFromStack("__onyx_id_Drag/Slider_vbox");

        const LayoutElementQueryInfo *elm = ly->QueryElement(id);
        const T pval = *value;

        const DragBoxInfo dinfo = getDragBoxInfo(1, value, speed, mn, mx, format, elm, flags);

        ly->Panel(id, LyPnPar{.FillColor = m_Style[dinfo.Color],
                              .Sizing = {sfix(m_Style[OverlayStyle_VerticalDragWidth]), grow()},
                              .Shape = rect(m_Style[OverlayStyle_DragRadius])});

        if (dinfo.Flags & (OverlayInteractionQueryFlag_Hovered | OverlayInteractionQueryFlag_Pressed))
        {
            BeginTooltip(OverlayTooltipFlag_Reset);
            Layout *tly = m_Active->GetActiveLayout();

            titleText(tly, title);
            const TKit::StackString text = TKit::StackString::Format(TKit::RuntimeFormatString(dinfo.Format), *value);
            tly->Text(text, getTextParams());

            EndTooltip();
        }

        return *value != pval;
    }

    template <TKit::Numeric T>
    bool inputNumericBox(T *value, const char *format, const TKit::StringView hint, const OverlayInputFlags flags,
                         const InputConvertInfoFlags cflags = 0)
    {
        constexpr u32 bsize = ONYX_INPUT_NUMERIC_BUFFER_SIZE;

        format = getFormat<T>(format);
        TKit::StaticString<bsize> str = TKit::StaticString<bsize>::Format(TKit::RuntimeFormatString(format), *value);
        char *buf = str.CString();

        if (inputTextBox(buf, bsize, hint, flags, cflags))
        {
            char *end;
            if constexpr (TKit::Float<T>)
            {
                const f64 v = std::strtod(buf, &end);
                if (end != buf)
                    *value = T(v);
            }
            else
            {
                const u64 v = u64(std::strtoll(buf, &end, 10));
                if (end != buf)
                    *value = T(v);
            }
            return true;
        }
        return false;
    }
    WidgetStateFlags getWidgetState(const LayoutId id, const WidgetStateFlags fallback = 0)
    {
        return m_WidgetStates.TryInsert(id, fallback);
    }
    bool checkWidgetState(const LayoutId id, const WidgetStateFlags flags, const WidgetStateFlags fallback = 0)
    {
        return getWidgetState(id, fallback) & flags;
    }
    void toggleWidgetState(const LayoutId id, const WidgetStateFlags bit)
    {
        const WidgetStateFlags flags = getWidgetState(id);
        if (flags & bit)
            m_WidgetStates[id] &= ~bit;
        else
            m_WidgetStates[id] |= bit;
    }

    struct CursorState
    {
        u32v2 Start{0};
        u32v2 End{0};
    };

    struct TextInputState
    {
        TKit::TierString Text;
        CursorState Cursor;
    };

    enum UndoGrouping : u8
    {
        UndoGrouping_None,
        UndoGrouping_Typing,
        UndoGrouping_Backspace,
        UndoGrouping_Delete,
        // do dynamic groups, use a u32 or smth in TextInputInfo. NO. _None group always performs the undo
        // UndoGrouping_
        // claude's bug arised!
    };

    struct TextInputInfo
    {
        TKit::TierString InputWidgetBuffer{};
        CursorState Cursor{};
        TKit::TierArray<TextInputState> UndoStack{};
        TKit::TierArray<TextInputState> RedoStack{};
        TKit::Clock CursorBlinkClock{};
        f32 InputTextScroll = 0.f;
        UndoGrouping Grouping = UndoGrouping_None;
        bool CursorVisible = true;
        bool CanGetDoubles = true;
        bool CanGetTriples = true;
    } m_TextInputInfo;

    LastItemData m_LastItem{};
    NextItemData m_NextItem{};

    f64 m_DragValue = 0.;

    TKit::TierHashMap<LayoutId, WidgetStateFlags> m_WidgetStates{};
    TKit::TierHashMap<LayoutId, PickerData> m_PickerMeshes{};
    TKit::TierHashMap<LayoutId, TabBarData> m_TabBarData{};

    Color m_PickerOriginal{};

    TKit::TierArray<LayoutId> m_TabBarStack{};

    /////////////////////////////////////////////
    /// END WIDGETS PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// POPUPS PRIVATE
    /////////////////////////////////////////////

    void openPopup(const LayoutId id)
    {
        m_PopupStack.Append(id);
    }
    void closePopup(u32 depth);
    void requestCollapsePopups();
    f32v2 computeMouseAlignedPosition(const NativeWindow *win, const f32v2 &size, bool allowPromotions) const;

    TKit::TierArray<LayoutId> m_PopupStack{};
    u32 m_CurrentPopupDepth = 0;
    u32 m_PopupCollapseDepth = 0;
    // so that modals only collapse manually
    u32 m_ModalCollapseDepth = 0;

    /////////////////////////////////////////////
    /// END POPUPS PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// TOOLTIPS PRIVATE
    /////////////////////////////////////////////

    void trashTooltip();
    void resetTooltip();

    OverlayWindow *m_Tooltip = nullptr;
    LastItemData m_LastItemTooltipBackup{};

    /////////////////////////////////////////////
    /// END TOOLTIPS PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// LAYOUT PRIVATE
    /////////////////////////////////////////////

    LayoutId beginScroll(const ScrollParameterSpecs &specs);
    void endScroll();
    bool performScroll(LayoutId contentAreaId, ScrollBarInfo &sinfo, LayoutAxis axis, f32 contentPadding, bool drawBar);

    LayoutSpecs m_LayoutSpecs{};
    TKit::TierArray<LayoutId> m_IdStack{};
    struct DisableInfo
    {
        f32 Alpha;
        u32 Depth;
    };
    TKit::TierArray<DisableInfo> m_DisabledStack{};
    TKit::TierArray<u32> m_ReadOnlyStack{};
    u32 m_DisabledDepth = 0;
    u32 m_ReadOnlyDepth = 0;

    TKit::TierHashMap<LayoutId, ScrollInfo> m_Scrollables{};
    TKit::TierArray<LayoutId> m_ScrollStack{};

    /////////////////////////////////////////////
    /// END LAYOUT PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// STYLE PRIVATE
    /////////////////////////////////////////////

    OverlayStyle m_Style;
    OverlayStyle m_DefaultStyle;

    TKit::TierArray<ColorBackup> m_ColorStack{};
    TKit::TierArray<StyleBackup> m_StyleStack{};
    TKit::TierArray<Resource> m_FontStack{};

    /////////////////////////////////////////////
    /// END STYLE PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// INTERACTION/INPUT PRIVATE
    /////////////////////////////////////////////

    OverlayFocusQueryFlags queryFocus(const LayoutElementQueryInfo *elm, const f32v2 &padding) const;
    bool isElementBlocked(const OverlayFocusQueryFlags qflags, const OverlayFocusFlags flags = 0) const
    {
        return ((qflags & ~flags) & ~(OverlayFocusQueryFlag_Hovered | OverlayFocusQueryFlag_Queried)) != 0;
    }
    bool isElementHovered(const OverlayFocusQueryFlags qflags, const OverlayFocusFlags flags = 0)
    {
        return ((qflags & ~flags) & ~OverlayFocusQueryFlag_Queried) == OverlayFocusQueryFlag_Hovered;
    }
    bool isElementHovered(const LayoutElementQueryInfo *elm, OverlayFocusFlags flags = 0,
                          const f32v2 &padding = f32v2{0.f});

    OverlayInteractionQueryFlags queryAndSetInteraction(const LayoutElementQueryInfo *elm, InteractionFlags flags = 0,
                                                        const f32v2 &padding = f32v2{0.f},
                                                        OverlayFocusFlags hoverFlags = 0);
    InputConvertInfoFlags mustConvertToInputBox(InputConvertInfoFlags flags = 0);

    LayoutId m_HoveredId = NullLayoutId;
    LayoutId m_PressedId = NullLayoutId;
    LayoutId m_DraggedId = NullLayoutId;
    LayoutId m_DragDropId = NullLayoutId;
    LayoutId m_ActiveId = NullLayoutId;
    LayoutId m_ActiveIdLastFrame = NullLayoutId;

    LayoutId m_HoveredWidgetCandidate = NullLayoutId;
    const Layout *m_HoveredLayoutCandidate = nullptr;
    TKit::Clock m_WidgetHoverClock{};

    OverlayDragDropPayload m_DragDropPayload{};
    OverlayDragDropFlags m_DragDropFlags = 0;

    /////////////////////////////////////////////
    /// END INTERACTION/INPUT PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// RENDERING PRIVATE
    /////////////////////////////////////////////

    Camera<D2> m_Camera;
    TKit::FixedArray<Resource, ONYX_OVERLAY_REGISTERED_DYNAMIC_MESHES> m_DynamicMeshes{};
    u32 m_DynamicMeshIndex = 0;

    /////////////////////////////////////////////
    /// END RENDERING PRIVATE
    /////////////////////////////////////////////

    /////////////////////////////////////////////
    /// HELPERS PRIVATE
    /////////////////////////////////////////////

    const FontInfo &getFontInfo() const
    {
        return Font_GetInfo(m_FontStack.GetBack());
    }

    CodePoint getCodePoint(const CodePoint cp, const CodePoint fallback) const
    {
        if (Font_HasGlyph(m_FontStack.GetBack(), cp))
            return cp;
        return fallback;
    }

    CodePoint getArrowDownCodePoint() const
    {
        return getCodePoint(CodePoint_ArrowDown, 0x76);
    }
    CodePoint getArrowRightCodePoint() const
    {
        return getCodePoint(CodePoint_ArrowRight, 0x3E);
    }
    CodePoint getBulletCodePoint() const
    {
        return getCodePoint(CodePoint_Bullet, 0x2A);
    }
    CodePoint getCrossCodePoint() const
    {
        return getCodePoint(CodePoint_Cross, 0x78);
    }

    f32 getLineHeight() const;

    OverlayFocusFlags standardHoverAllowance() const;
    bool isAutoResize() const;

    f32v4 getWorldEffectiveBorders() const;

    template <TKit::Numeric T> static const char *getFormat(const char *format)
    {
        if constexpr (TKit::Float<T>)
        {
            if (!format)
                format = "{:.3f}";
        }
        else
        {
            if (!format)
                format = "{}";
        }
        return format;
    }
    static u32 getFormatDecimals(const char *format);
    template <TKit::Numeric T> static T roundToFormat(const T value, const u32 decimals)
    {
        if constexpr (TKit::Integer<T>)
            return value;
        else
            return decimals == 0 ? value : Math::Round(value, decimals);
    }
    template <TKit::Numeric T> static T roundToFormat(const T value, const char *format)
    {
        return roundToFormat(value, getFormatDecimals(format));
    }

    LyTxPar getTextParams() const
    {
        return {.FillColor = m_Style[OverlayColor_Text],
                .FontSize = m_Style[OverlayStyle_FontSize],
                .Font = m_FontStack.GetBack()};
    }
    LyUnPar getUnicodeParams() const
    {
        return {.FillColor = m_Style[OverlayColor_Text],
                .FontSize = m_Style[OverlayStyle_UnicodeSize],
                .Font = m_FontStack.GetBack()};
    }
    void titleText(Layout *ly, const OverlayTitle &title) const
    {
        if (title.IsUnicode())
            ly->Unicode(title.CodePoint, getUnicodeParams());
        else if (!title.Text.IsEmpty())
            ly->Text(title.Text, getTextParams());
    }

    static constexpr LySz fit(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return LySz::Fit(min, max);
    }
    static constexpr LySz grow(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return LySz::Grow(min, max);
    }
    static constexpr LySz flex(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return LySz::Flex(min, max);
    }
    static constexpr LySz sfix(const f32 size)
    {
        return LySz::Fixed(size);
    }
    static constexpr LySz2 sfix(const f32v2 &size)
    {
        return LySz::Fixed(size);
    }
    static constexpr LySz sprop(const f32 size)
    {
        return LySz::Proportional(size);
    }
    static constexpr LySz2 sprop(const f32v2 &size)
    {
        return LySz::Proportional(size);
    }
    static constexpr LySz srel(const f32 size)
    {
        return LySz::Relative(size);
    }
    static constexpr LySz2 srel(const f32v2 &size)
    {
        return LySz::Relative(size);
    }
    static constexpr LyOf ofix(const f32 size)
    {
        return LyOf::Fixed(size);
    }
    static constexpr LyOf2 ofix(const f32v2 &size)
    {
        return LyOf::Fixed(size);
    }
    static constexpr LyOf oprop(const f32 size)
    {
        return LyOf::Proportional(size);
    }
    static constexpr LyOf2 oprop(const f32v2 &size)
    {
        return LyOf::Proportional(size);
    }
    static constexpr LyOf orel(const f32 size)
    {
        return LyOf::Relative(size);
    }
    static constexpr LyOf2 orel(const f32v2 &size)
    {
        return LyOf::Relative(size);
    }
    static constexpr LayoutShape rect(const f32 radius = 0.f)
    {
        return LayoutShape::Rectangle(radius);
    }
    static constexpr LayoutShape circle()
    {
        return LayoutShape::Circle();
    }
    static constexpr LayoutShape dynamic(const Resource handle)
    {
        return LayoutShape::Dynamic(handle);
    }

    /////////////////////////////////////////////
    /// END HELPERS PRIVATE
    /////////////////////////////////////////////
};
/////////////////////////////////////////////
/// END IMPLEMENTATION
/////////////////////////////////////////////
} // namespace Onyx
// NOLINTEND(performance-unnecessary-value-param)
