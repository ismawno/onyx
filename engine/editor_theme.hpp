#pragma once

#include "onyx/gui.hpp"

namespace Engine
{
// dark graphite editor theme with a single blue accent. layers go from darkest (inputs, dock space) to lightest
// (widgets), so depth reads without borders. the accent is only used where something is selected, active or filled
inline Onyx::GuiStyle CreateEditorStyle()
{
    using namespace Onyx;
    const auto hex = [](const TKit::StringView h) { return Color::FromHexadecimal(h); };

    // backgrounds
    const Color deep = hex("17181A");    // inputs, dock space, slider/progress tracks
    const Color base = hex("1E1F22");    // window bodies
    const Color raised = hex("2B2D30");  // headers, menu bar, framed trees
    const Color overlay = hex("26282B"); // popups, menus, tooltips
    const Color border = hex("393B40");  // separators, scroll area borders
    const Color edge = hex("4B4E56");    // window outlines. lighter than border, as they sit against other windows

    // widgets
    const Color idle = hex("2E3035");
    const Color hovered = hex("383B41");
    const Color pressed = hex("43474E");

    // text and accent
    const Color text = hex("DFE1E5");
    const Color accent = hex("3D8BFD");
    const Color accentHovered = hex("5A9DFF");
    const Color accentPressed = hex("2F6FD6");

    GuiStyle style{};
    GuiColors &c = style.Colors;

    c[GuiColor_None] = Color_Transparent;
    c[GuiColor_Text] = text;
    c[GuiColor_Header] = text;
    c[GuiColor_Line] = border;

    c[GuiColor_DockPreview] = Color{accent, 0.30f};
    c[GuiColor_DockSpaceBackground] = deep;
    c[GuiColor_DragOutline] = accent;

    c[GuiColor_InputCursor] = accentHovered;
    c[GuiColor_InputHighlight] = Color{accent, 0.40f};
    c[GuiColor_InputBackgroundIdle] = deep;
    c[GuiColor_InputBackgroundHovered] = hex("1B1C1F");
    c[GuiColor_InputBackgroundActive] = hex("121315");

    c[GuiColor_WindowBorderIdle] = edge;
    c[GuiColor_WindowBorderHovered] = Color{accent, 0.65f};
    c[GuiColor_WindowBorderPressed] = accent;

    c[GuiColor_ButtonIdle] = idle;
    c[GuiColor_ButtonHovered] = hovered;
    c[GuiColor_ButtonPressed] = pressed;

    c[GuiColor_CheckBoxIdle] = idle;
    c[GuiColor_CheckBoxHovered] = hovered;
    c[GuiColor_CheckBoxPressed] = pressed;
    c[GuiColor_CheckBoxInner] = accent;

    c[GuiColor_SliderIdle] = idle;
    c[GuiColor_SliderHovered] = hovered;
    c[GuiColor_SliderPressed] = pressed;
    c[GuiColor_SliderInner] = accent;

    c[GuiColor_DragIdle] = idle;
    c[GuiColor_DragHovered] = hovered;
    c[GuiColor_DragPressed] = pressed;

    c[GuiColor_TreeIdle] = raised;
    c[GuiColor_TreeHovered] = hex("34363A");
    c[GuiColor_TreePressed] = hex("3C3F44");

    c[GuiColor_DropDownIdle] = idle;
    c[GuiColor_DropDownHovered] = hovered;
    c[GuiColor_DropDownPressed] = pressed;
    c[GuiColor_DropDownButton] = pressed;

    // unselected rows and tabs blend into their background. selected ones get a tint of the accent
    c[GuiColor_SelectableIdle] = Color_Transparent;
    c[GuiColor_SelectableHovered] = hovered;
    c[GuiColor_SelectablePressed] = Color{accent, 0.35f};

    // menu bar headers use the idle color, so it stays transparent to blend into the bar
    c[GuiColor_MenuItemIdle] = Color_Transparent;
    c[GuiColor_MenuItemHovered] = accent;
    c[GuiColor_MenuItemPressed] = accentPressed;
    c[GuiColor_MenuBoxBackground] = overlay;

    c[GuiColor_ScrollBarIdle] = hex("3A3D42");
    c[GuiColor_ScrollBarHovered] = hex("4A4E55");
    c[GuiColor_ScrollBarPressed] = accent;
    c[GuiColor_ScrollAreaBorders] = border;

    c[GuiColor_ProgressBarBackground] = deep;
    c[GuiColor_ProgressBarInner] = accent;

    c[GuiColor_PopupBackground] = overlay;

    c[GuiColor_WindowBackgroundExpanded] = base;
    c[GuiColor_WindowBackgroundCollapsed] = base;
    c[GuiColor_HeaderBackgroundExpanded] = raised;
    c[GuiColor_HeaderBackgroundCollapsed] = raised;
    c[GuiColor_MenuBarBackground] = raised;

    GuiStyleVariables &v = style.Variables;

    // spacing: a bit tighter between widgets, a bit more air around window contents
    v[GuiStyle_ChildGap] = 6.f;
    v[GuiStyle_WindowPadding] = 10.f;
    v[GuiStyle_WidgetPadding] = 5.f;
    v[GuiStyle_MenuPadding] = 6.f;
    v[GuiStyle_TooltipPadding] = 6.f;
    v[GuiStyle_TabPadding] = 4.f;

    // thin lines and borders. resizing still grabs from GuiStyle_BorderHoverPadding, so a thin border is fine
    v[GuiStyle_WindowBorderWidth] = 1.f;
    v[GuiStyle_LineWidth] = 1.f;
    v[GuiStyle_TreeLineWidth] = 1.f;
    v[GuiStyle_ScrollBarWidth] = 6.f;

    // rounding: small on widgets, a bit larger on floating surfaces. window headers and the menu bar stay square
    v[GuiStyle_ButtonRadius] = 4.f;
    v[GuiStyle_InputBoxRadius] = 4.f;
    v[GuiStyle_CheckBoxRadius] = 3.f;
    v[GuiStyle_SliderRadius] = 4.f;
    v[GuiStyle_SliderInnerRadius] = 3.f;
    v[GuiStyle_DropDownRadius] = 4.f;
    v[GuiStyle_SelectableRadius] = 4.f;
    v[GuiStyle_SelectableCheckBoxRadius] = 3.f;
    v[GuiStyle_TreeRadius] = 4.f;
    v[GuiStyle_TabRadius] = 4.f;
    // v[GuiStyle_ImageRadius] = 4.f;
    v[GuiStyle_ScrollAreaBorderRadius] = 4.f;
    v[GuiStyle_DropDownPopupRadius] = 6.f;
    v[GuiStyle_TooltipRadius] = 6.f;
    // color swatches (editor, button, picker preview), checkerboard included
    v[GuiStyle_ColorPreviewRadius] = 4.f;
    // floating and child windows. docked and native windows stay square. keep it at or below GuiStyle_WindowPadding, so
    // headers and menu bars stay clear of the corners
    v[GuiStyle_WindowRadius] = 8.f;
    // the tab line under the tabs rounds at the bottom only. at most half of GuiStyle_TabBarWidth (6 by default)
    v[GuiStyle_TabBarRadius] = 3.f;

    return style;
}

inline Onyx::GuiSpecs CreateGuiSpecs(const Onyx::GuiFlags flags = 0)
{
    return {.Style = CreateEditorStyle(), .Flags = flags};
}
} // namespace Engine
