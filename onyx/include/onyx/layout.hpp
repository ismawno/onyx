// NOLINTBEGIN(performance-unnecessary-value-param)
#pragma once

#include "onyx/handle.hpp"
#include "onyx/color.hpp"
#include "onyx/instance.hpp"
#include "onyx/state.hpp"
#include "onyx/font.hpp"
#include "tkit/container/tier_array.hpp"
#include "tkit/container/hash_map.hpp"
#include "tkit/utils/hash.hpp"

namespace Onyx
{
enum LayoutDirection : u8
{
    LayoutDirection_LeftToRight,
    LayoutDirection_RightToLeft,
    LayoutDirection_BottomToTop,
    LayoutDirection_TopToBottom,
};

enum LayoutAxis : u8
{
    LayoutAxis_Horizontal,
    LayoutAxis_Vertical
};

enum LayoutSizingType : u8
{
    LayoutSizing_Fixed,
    LayoutSizing_Proportional,
    LayoutSizing_Relative,
    LayoutSizing_Fit,
    LayoutSizing_Grow,
    LayoutSizing_Flex,
};
struct LayoutSizing
{
    f32 Size;
    f32 Min;
    f32 Max;
    LayoutSizingType Type;

    static constexpr LayoutSizing Fixed(const f32 size)
    {
        return {size, size, size, LayoutSizing_Fixed};
    }
    static constexpr LayoutSizing Proportional(const f32 size)
    {
        return {size, size, size, LayoutSizing_Proportional};
    }
    static constexpr LayoutSizing Relative(const f32 size)
    {
        return {size, size, size, LayoutSizing_Relative};
    }
    static constexpr LayoutSizing Fit(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return {0.f, min, max, LayoutSizing_Fit};
    }
    static constexpr LayoutSizing Grow(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return {0.f, min, max, LayoutSizing_Grow};
    }
    static constexpr LayoutSizing Flex(const f32 min = 0.f, const f32 max = TKIT_F32_MAX)
    {
        return {0.f, min, max, LayoutSizing_Flex};
    }

    static constexpr vec2<LayoutSizing> Fixed(const f32v2 &size)
    {
        return {Fixed(size[0]), Fixed(size[1])};
    }
    static constexpr vec2<LayoutSizing> Proportional(const f32v2 &size)
    {
        return {Proportional(size[0]), Proportional(size[1])};
    }
    static constexpr vec2<LayoutSizing> Relative(const f32v2 &size)
    {
        return {Relative(size[0]), Relative(size[1])};
    }
    static constexpr vec2<LayoutSizing> Fit(const f32v2 &mn, const f32v2 &mx = f32v2{TKIT_F32_MAX})
    {
        return {Fit(mn[0], mx[0]), Fit(mn[1], mx[1])};
    }
    static constexpr vec2<LayoutSizing> Grow(const f32v2 &mn, const f32v2 &mx = f32v2{TKIT_F32_MAX})
    {
        return {Grow(mn[0], mx[0]), Grow(mn[1], mx[1])};
    }
};

enum LayoutOffsetType : u8
{
    LayoutOffset_Fixed,
    LayoutOffset_Proportional,
    LayoutOffset_Relative
};

struct LayoutOffset
{
    f32 Offset;
    LayoutOffsetType Type;

    static constexpr LayoutOffset Fixed(const f32 offset)
    {
        return {offset, LayoutOffset_Fixed};
    }
    static constexpr LayoutOffset Proportional(const f32 offset)
    {
        return {offset, LayoutOffset_Proportional};
    }
    static constexpr LayoutOffset Relative(const f32 offset)
    {
        return {offset, LayoutOffset_Relative};
    }
    static constexpr vec2<LayoutOffset> Fixed(const f32v2 &offset)
    {
        return {Fixed(offset[0]), Fixed(offset[1])};
    }
    static constexpr vec2<LayoutOffset> Proportional(const f32v2 &offset)
    {
        return {Proportional(offset[0]), Proportional(offset[1])};
    }
    static constexpr vec2<LayoutOffset> Relative(const f32v2 &offset)
    {
        return {Relative(offset[0]), Relative(offset[1])};
    }
};

enum LayoutShapeType : u8
{
    LayoutShape_Circle,
    LayoutShape_Rectangle,
    // NOTE(Isma): Could support stadiums as well for scrollbars instead of relying on "degenerate" rounded rect state
    // where width or height is zero
    LayoutShape_RoundedRectangle,
    LayoutShape_Glyph,
    LayoutShape_Text,
    LayoutShape_Unicode,
    LayoutShape_Static,
    LayoutShape_Dynamic,
};

struct LayoutShape
{
    Resource Handle;
    f32 Radius;
    LayoutShapeType Type;
    ParametricFlags ParamFlags;
    CircleParameters CircParams{};

    static constexpr LayoutShape Circle(const CircleParameters &params = {})
    {
        return {NullHandle, 0.f, LayoutShape_Circle, 0, params};
    }
    static constexpr LayoutShape Rectangle(const Resource handle = NullHandle)
    {
        return {handle, 0.f, LayoutShape_Rectangle, 0};
    }
    static constexpr LayoutShape Rectangle(const f32 radius, const ParametricFlags flags = 0,
                                           const Resource handle = NullHandle)
    {
        return {handle, radius, Math::ApproachesZero(radius) ? LayoutShape_Rectangle : LayoutShape_RoundedRectangle,
                flags};
    }
    static constexpr LayoutShape Glyph(const GlyphMesh handle)
    {
        return {handle, 0.f, LayoutShape_Glyph, 0};
    }
    static constexpr LayoutShape Static(const StaticMesh handle)
    {
        return {handle, 0.f, LayoutShape_Static, 0};
    }
    static constexpr LayoutShape Dynamic(const DynamicMesh handle)
    {
        return {handle, 0.f, LayoutShape_Dynamic, 0};
    }
};

enum LayoutElementType : u8
{
    LayoutElement_Panel,
    LayoutElement_Floating,
    LayoutElement_Text,
    LayoutElement_Unicode,
};

enum LayoutTextMode : u8
{
    TextMode_Unbounded,
    TextMode_Wrapped
};

enum LayoutOverflowMode : u8
{
    LayoutOverflow_None,
    LayoutOverflow_Spill,
    LayoutOverflow_Clip,
};

using LayoutElementFlags = u8;
enum LayoutElementFlagBit : LayoutElementFlags
{
    LayoutElementFlag_FloatEnable = 1U << 0,
    LayoutElementFlag_FloatDrawOnTop = 1U << 1,
    LayoutElementFlag_FloatClip = 1U << 2,
    LayoutElementFlag_ForceBlend = 1U << 3,
    LayoutElementFlag_Drawable = 1U << 4,
};

struct LayoutFloatingParameters
{
    // NOTE(Isma): Should maybe use flags here? 3 bools already
    bool Enable = false;
    bool DrawOnTop = true;
    bool Clip = false;
    vec2<Alignment> Attachment{Alignment_Canonical};
    vec2<Alignment> Alignment{Alignment_Canonical};
};

// TODO(Isma): Have a tkit macro for this ::Max()
constexpr usz NullLayoutId = TKit::Limits<usz>::Max();

struct LayoutId
{
    LayoutId() = default;
    LayoutId(const usz id) : Id(id)
    {
    }
    LayoutId(const TKit::StringView id) : Id(TKit::Hash(id))
    {
#ifdef TKIT_ENABLE_ENSURE
        onyx_DebugName = {id.GetData(), id.GetSize()};
#endif
    }
    LayoutId(const char *id) : LayoutId(TKit::StringView{id})
    {
    }
    template <typename AllocState> LayoutId(const TKit::String<AllocState> &str) : LayoutId(TKit::StringView(str))
    {
    }

    LayoutId(const CodePoint code) : Id(TKit::Hash(code))
    {
    }
    template <typename T>
        requires(!std::same_as<T, char>)
    LayoutId(const T *id) : Id(TKit::Hash(id))
    {
    }

    operator usz() const
    {
        return Id;
    }

    usz Id;
#ifdef TKIT_ENABLE_ENSURE
    TKit::TierString onyx_DebugName{};
#endif
};

inline bool operator==(const LayoutId &lhs, const LayoutId &rhs)
{
    return lhs.Id == rhs.Id;
}
inline bool operator==(const LayoutId &lhs, const usz &rhs)
{
    return lhs.Id == rhs;
}

// TODO(Isma): Add here helpers such as ShouldParticipateInFit etc, for when we add custom rendering to layouts
struct LayoutElement
{
    LayoutId Id;
    LayoutShape Shape;
    f32v2 Position{0.f};
    f32v2 Size;
    f32v2 MinSize;
    f32v2 MaxSize;
    f32v2 ClipMin;
    f32v2 ClipMax;
    f32v2 ChildOffset;
    f32v2 SelfOffset;
    f32v2 ChildrenSize;

    vec2<LayoutSizingType> Sizing;
    vec2<LayoutOffsetType> ChildOffsetType;
    vec2<LayoutOffsetType> SelfOffsetType;
    vec2<Alignment> FloatAttachment;
    vec2<Alignment> FloatAlignment;

    f32v4 Padding; // left right bottom top

    Font Font;
    Texture Texture;
    Material Material;
    f32v2 TexOffset;
    f32v2 TexScale;
    f32 CornerRadius;
    f32 ChildGap;
    f32 FontSize;
    f32 OutlineWidth;
    u32 Unicode;
    u32 NonFloatChildCount = 0;

    TKit::TierString Text;
    TKit::TierArray<u16> Children{};

    Color FillColor;
    Color OutlineColor;
    vec2<Alignment> Alignment{Alignment_Canonical};
    LayoutDirection Direction;
    LayoutElementType Type;
    LayoutTextMode TextMode;
    LayoutOverflowMode ChildOverflow;
    LayoutOverflowMode SelfOverflow;
    LayoutElementFlags Flags = 0;
};

struct LayoutElementQueryInfo
{
    LayoutId Id;

    f32v2 Position;
    f32v2 Size;

    f32v2 ClipMin;
    f32v2 ClipMax;

    f32v2 ChildrenSize;

    bool IsHovered(const f32v2 &pos, const f32v2 &padding = f32v2{0.f}, bool applyPaddingToClip = true) const;
};

struct LayoutDrawInfo
{
    LayoutId Id;
    TKit::TierString Text;
    f32v2 Position;
    f32v2 Size;
    f32v2 ClipMin;
    f32v2 ClipMax;
    Color FillColor;
    Color OutlineColor;
    u32 DepthCounter;
    f32 Radius;
    f32 OutlineWidth;
    u32 Unicode;
    Resource Handle;
    Texture Texture;
    Material Material;
    CircleParameters CircParams;
    f32v2 TexOffset;
    f32v2 TexScale;
    u32 Depth;
    LayoutShapeType ShapeType;
    RenderState RenderState;
    LayoutElementFlags Flags;
    ParametricFlags ParamFlags;
};

struct LayoutPanelParameters
{
    Color FillColor = Color_Transparent;
    Color OutlineColor = Color_White;
    LayoutDirection Direction = LayoutDirection_LeftToRight;

    vec2<Alignment> Alignment{Alignment_Canonical};
    vec2<LayoutSizing> Sizing{LayoutSizing::Fit()};
    vec2<LayoutOffset> ChildOffset{LayoutOffset::Fixed(0.f)};
    vec2<LayoutOffset> SelfOffset{LayoutOffset::Fixed(0.f)};

    LayoutShape Shape = LayoutShape::Rectangle();
    LayoutFloatingParameters Floating{};
    Texture Texture = NullHandle;
    Material Material = NullHandle;

    f32v2 TexOffset{0.f};
    f32v2 TexScale{1.f};
    LayoutOverflowMode ChildOverflow = LayoutOverflow_Clip;
    LayoutOverflowMode SelfOverflow = LayoutOverflow_None;
    f32v4 Padding{0.f};
    f32 ChildGap = 0.f;
    f32 OutlineWidth = 0.f;
    bool ForceBlend = false;
};

struct LayoutTextParameters
{
    Color FillColor = Color_White;
    Color OutlineColor = Color_Transparent;
    LayoutTextMode Mode = TextMode_Unbounded;
    f32 FontSize = 1.f;
    f32 OutlineWidth = 0.f;
    f32v2 MinSize{0.f};
    vec2<LayoutOffset> Offset{LayoutOffset::Fixed(0.f)};
    Font Font = NullHandle;
    Texture Texture = NullHandle;
    Material Material = NullHandle;

    f32v2 TexOffset{0.f};
    f32v2 TexScale{1.f};
    LayoutOverflowMode Overflow = LayoutOverflow_None;
    bool ForceBlend = false;
};

using LayoutUnicodeParameters = LayoutTextParameters;

struct LayoutSpecs
{
    vec2<Alignment> RootAlignment{Alignment_Canonical};
    StaticMesh RectangleMesh = NullHandle;
    ParametricMesh RoundedRectangleMesh = NullHandle;
    Font Font = NullHandle;
};

class Layout
{
  public:
    Layout(const LayoutSpecs &specs = {});

    void BeginPanel(LayoutId id, const LayoutPanelParameters &params = {});

    // here id is not guaranteed to be persisted accross frames, so no point in returning it
    void BeginPanel(const LayoutPanelParameters &params = {})
    {
        BeginPanel(NullLayoutId, params);
    }

    void Panel(const LayoutId id, const LayoutPanelParameters &params = {})
    {
        BeginPanel(id, params);
        EndPanel();
    }
    void Panel(const LayoutPanelParameters &params = {})
    {
        Panel(NullLayoutId, params);
    }

    void EndPanel();

    LayoutId OpenPanel(LayoutId id);

    LayoutId Text(LayoutId id, TKit::StringView text, const LayoutTextParameters &params = {});
    LayoutId Text(const TKit::StringView text, const LayoutTextParameters &params = {})
    {
        return Text(NullLayoutId, text, params);
    }

    LayoutId Unicode(LayoutId id, CodePoint code, const LayoutUnicodeParameters &params = {});
    LayoutId Unicode(const LayoutId id, const TKit::StringView code, const LayoutUnicodeParameters &params = {})
    {
        return Unicode(id, DecodeUTF8(code.GetData()), params);
    }
    LayoutId Unicode(const CodePoint code, const LayoutUnicodeParameters &params = {})
    {
        return Unicode(NullLayoutId, code, params);
    }
    LayoutId Unicode(const TKit::StringView code, const LayoutUnicodeParameters &params = {})
    {
        return Unicode(DecodeUTF8(code.GetData()), params);
    }

    const LayoutElement &GetCurrentElement() const
    {
        return m_Elements[m_ElementStack.GetBack()];
    }

    const LayoutElementQueryInfo *QueryElement(LayoutId id) const;

    // modification of fields that actively participate on layout compilation is not supported
    LayoutElement *ModifyElement(LayoutId id);

    bool IsHovered(const LayoutId id, const f32v2 &point, const f32v2 &padding = {0.f},
                   const bool applyPaddingToClip = true) const
    {
        const LayoutElementQueryInfo *elm = QueryElement(id);
        return elm ? elm->IsHovered(point, padding, applyPaddingToClip) : false;
    }

    void Reset();
    void Compile(u32 *depthCounter = nullptr, u32 *floatDepthCounter = nullptr);

    const TKit::TierArray<LayoutDrawInfo> &GetDrawInfo() const
    {
        return m_DrawInfo;
    }
    const TKit::TierArray<LayoutElement> &GetElements() const
    {
        return m_Elements;
    }

    const LayoutSpecs &GetSpecs() const
    {
        return m_Specs;
    }
    void SetSpecs(const LayoutSpecs &specs)
    {
        m_Specs = specs;
        applySpecDefaults();
    }

    bool HasCustomDepthCounter() const
    {
        return m_CustomDepth;
    }

  private:
    void insertId(LayoutId id, u16 idx);
    void fitPass(const TKit::StackArray<u16> &fits, LayoutAxis axis);
    void growShrinkPass(const TKit::StackArray<u16> &breadth, LayoutAxis axis);
    void wrapText(const TKit::StackArray<u16> &textElms);
    void positionPass(const TKit::StackArray<u16> &breadth);
    void generateDrawInfo(u32 *depthCounter, u32 *floatDepthCounter);

    void applySpecDefaults();

    template <typename T> LayoutElement &insertElement(const LayoutId id, const T &params);

    TKit::TierArray<LayoutElement> m_Elements{};
    TKit::TierHashMap<LayoutId, u32> m_InsertedElements{};

    TKit::TierArray<LayoutElementQueryInfo> m_Queries{};
    TKit::TierHashMap<LayoutId, u32> m_QueryMap{};

    TKit::TierArray<u16> m_ElementStack{};
    TKit::TierArray<LayoutDrawInfo> m_DrawInfo{};

    u16 m_ElementWithIdCount = 0;

    LayoutSpecs m_Specs{};
    bool m_CustomDepth = false;
};
} // namespace Onyx

template <> struct std::hash<Onyx::LayoutId>
{
    std::size_t operator()(const Onyx::LayoutId &id) const noexcept
    {
        return id.Id;
    }
};

// NOLINTEND(performance-unnecessary-value-param)
