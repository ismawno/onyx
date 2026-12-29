#pragma once

#include "onyx/dimension.hpp"
#include "onyx/instance.hpp"
#include "onyx/resources.hpp"
#include "onyx/font.hpp"
#include "onyx/view.hpp"
#include "onyx/layout.hpp"
#ifdef ONYX_ENABLE_HOOKS
#    include "onyx/hook.hpp"
#endif

namespace Onyx
{
template <Dimension D> struct PointLightData;
template <Dimension D> struct DirectionalLightData;
struct SpotLightData;

template <Dimension D> struct PointLightParameters;
template <> struct PointLightParameters<D3>
{
    TKIT_REFLECT_DECLARE(PointLightParameters)
    TKIT_YAML_SERIALIZE_DECLARE(PointLightParameters)
    using InstanceData = PointLightData<D3>;
    f32v3 Position = f32v3{0.f};
    Color Tint = Color_White;
    // light size for soft shadows
    f32 LightSize = 0.01f;
    // the light radius: how much does it reach
    f32 LightRadius = 1.f;
    // how far shadows are casted
    f32 ShadowRadius = 12.f;
    f32 Intensity = 0.8f;
    f32 DepthBias = 0.001f;
    LightFlags Flags = 0;
};

template <> struct PointLightParameters<D2>
{
    TKIT_REFLECT_DECLARE(PointLightParameters)
    TKIT_YAML_SERIALIZE_DECLARE(PointLightParameters)
    using InstanceData = PointLightData<D2>;
    f32v2 Position = f32v2{0.f};
    Color Tint = Color_White;
    // light size for soft shadows
    f32 LightSize = 0.01f;
    // the light radius: how much does it reach
    f32 LightRadius = 1.f;
    // how far shadows are casted
    f32 ShadowRadius = 4.f;
    f32 Angle = 0.f;  // from -pi to pi, otherwise shadows wont work
    f32 Decay = 0.f;  // must be between 0 and 1
    f32 Extent = 1.f; // must be between 0 and 1
    f32 Intensity = 0.8f;
    f32 DepthBias = 0.001f;
    LightFlags Flags = 0;
};

constexpr TKit::FixedArray<f32, ONYX_3D_MAX_CASCADES> CreateDepthBias(const f32 minBias, const f32 maxBias)
{
    const f32 dbias =
        (maxBias - minBias) / (ONYX_3D_MAX_CASCADES > 1 ? (ONYX_3D_MAX_CASCADES - 1) : ONYX_3D_MAX_CASCADES);
    TKit::FixedArray<f32, ONYX_3D_MAX_CASCADES> bias;
    for (u32 i = 0; i < ONYX_3D_MAX_CASCADES; ++i)
        bias[i] = minBias + dbias * i;
    return bias;
}

struct ShadowCascadeParameters
{
    TKIT_REFLECT_DECLARE(ShadowCascadeParameters)
    TKIT_YAML_SERIALIZE_DECLARE(ShadowCascadeParameters)

    TKIT_REFLECT_IGNORE_BEGIN()
    TKIT_YAML_SERIALIZE_IGNORE_BEGIN()
    const RenderView<D3> *View = nullptr;
    TKIT_YAML_SERIALIZE_IGNORE_END()
    TKIT_REFLECT_IGNORE_END()

    TKit::FixedArray<f32, ONYX_3D_MAX_CASCADES> DepthBias = CreateDepthBias(0.001f, 0.007f);
    f32 ZMul = 3.f;
    f32 Overlap = 0.f;
    f32 Lambda = 0.8f;
    u32 Count = ONYX_3D_MAX_CASCADES;
};

template <Dimension D> struct DirectionalLightParameters;

template <> struct DirectionalLightParameters<D2>
{
    TKIT_REFLECT_DECLARE(DirectionalLightParameters)
    TKIT_YAML_SERIALIZE_DECLARE(DirectionalLightParameters)
    using InstanceData = DirectionalLightData<D2>;
    Color Tint = Color_White;
    f32 Offset = 0.f;        // offsets the ray along the normal direction
    f32 Extent = 10.f;       // extends the light along the normal direction
    f32 ShadowOffset = 0.f;  // offsets the shadow along the light's direction
    f32 ShadowExtent = 10.f; // extends the shadow range along the light's direction
    f32 Decay = 0.f;
    f32 Angle = 0.f;
    f32 AngleSize = 0.f;
    f32 DepthBias = 0.001f;
    f32 Intensity = 0.8f;
    LightFlags Flags = 0;
};

template <> struct DirectionalLightParameters<D3>
{
    TKIT_REFLECT_DECLARE(DirectionalLightParameters)
    TKIT_YAML_SERIALIZE_DECLARE(DirectionalLightParameters)
    using InstanceData = DirectionalLightData<D3>;
    f32v3 Direction = f32v3{-1.f};
    f32v2 Offset = f32v2{0.f};
    f32v2 Extent = f32v2{100.f};
    Color Tint = Color_White;
    ShadowCascadeParameters Cascades{};
    f32 Decay = 0.f;
    f32 AngleSize = 0.f;
    f32 Intensity = 0.8f;
    LightFlags Flags = 0;
};

struct SpotLightParameters
{
    TKIT_REFLECT_DECLARE(SpotLightParameters)
    TKIT_YAML_SERIALIZE_DECLARE(SpotLightParameters)
    using InstanceData = SpotLightData;
    f32v3 Position{0.f};
    f32v3 Direction{-1.f, 0.f, 0.f};
    Color Tint = Color_White;
    f32 LightSize = 0.04f;
    f32 DepthBias = 0.001f;
    f32 FieldOfView = Math::Radians(75.f);
    f32 LightRange = 5.f;
    f32 ShadowRange = 20.f;
    f32 Decay = 0.f;
    f32 Intensity = 0.8f;
    LightFlags Flags = 0;
};

struct ContextTextParameters
{
    f32 Kerning = 0.f;
    f32 LineSpacing = 0.f;
    f32 MaxWidth = TKIT_F32_MAX;
};
struct AxesParameters
{
    f32 Thickness = 0.1f;
    f32 Size = 50.f;
};
struct CircleParameters
{
    f32 InnerFade = 0.f;
    f32 OuterFade = 0.f;
    f32 Hollowness = 0.f;
    f32 LowerAngle = 0.f;
    f32 UpperAngle = 2.f * Math::Pi();
};

template <Dimension D> struct ClipRect
{
    f32v<D> Min;
    f32v<D> Max;

    void Union(const ClipRect<D> &other)
    {
        Min = Math::Max(Min, other.Min);
        Max = Math::Min(Max, other.Max);
    }
};

template <Dimension D> struct RectPair
{
    ClipRect<D> Clip;
    WorldRect<D> World;
};

template <Dimension D> struct ContextState
{
    f32m<D> Transform = f32m<D>::Identity();
    Color FillColor = Color_White;
    Color OutlineColor = Color_White;
    WorldRect<D> Rect{};

#ifdef ONYX_ENABLE_HOOKS
    const void *HookInstanceData = nullptr;
    u32 HookInstanceSize = 0;
#endif

    f32 OutlineWidth = 0.1f;

    f32v2 TexOffset{0.f};
    f32v2 TexScale{1.f};

    Onyx::Material Material = NullHandle;
    Onyx::Sampler Sampler = NullHandle;
    Onyx::Texture Texture = NullHandle;
    Onyx::Font Font = NullHandle;
    vec<Alignment, D> Alignment{Alignment_None};
    RenderState RenderState = FillMode_Flat;
};

struct RenderContextSpecs
{
    // parameter specifying how many dynamic mesh slots to preallocate. by default zero. if users
    // exceed (or the value was zero) when calling dynamic mesh, trigger an assert warning them. this is only a concern
    // for the most immediate API that lets the user to just provide some vertices/indices, because it requires a fresh
    // new dynamic mesh handle. precisely these "fresh" ones are the ones the context allocated beforehand. it cant
    // allocate more bc contexts must remain independent, and that operation is not thread safe. if users provide their
    // own handles, that is just fine and wont interfere with anything. for the immediate approach, store a counter that
    // increases that picks a different dynamic mesh
    u32 ImmediateDynamicMeshCapacity = 0;
};

// contexts must always be created by the same thread
template <Dimension D> class alignas(TKIT_CACHE_LINE_SIZE) IRenderContext
{
    TKIT_NON_COPYABLE(IRenderContext)

  public:
    IRenderContext(const RenderContextSpecs &specs);
    ~IRenderContext();

    // Must always be called from the same thread
    void Flush();

    void Align(const vec<Alignment, D> &alg)
    {
        m_State.Alignment = alg;
    }
    void Align(const Alignment alg)
    {
        m_State.Alignment = vec<Alignment, D>{alg};
    }
    void AlignX(const Alignment alg)
    {
        m_State.Alignment[0] = alg;
    }
    void AlignY(const Alignment alg)
    {
        m_State.Alignment[1] = alg;
    }

    void ResetTransform()
    {
        m_State.Transform = f32m<D>::Identity();
    }

    void Transform(const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        m_State.Transform =
            mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform);
    }

    void Transform(const f32v<D> &translation, const f32v<D> &scale, const rot<D> &rotation,
                   const TransformMode mode = Transform_Extrinsic)
    {
        this->Transform(Onyx::Transform<D>::ComputeTransform(translation, scale, rotation), mode);
    }
    void Transform(const f32v<D> &translation, const f32 scale, const rot<D> &rotation,
                   const TransformMode mode = Transform_Extrinsic)
    {
        this->Transform(Onyx::Transform<D>::ComputeTransform(translation, f32v<D>{scale}, rotation), mode);
    }

    void Translate(const f32v<D> &translation, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::TranslateExtrinsic(m_State.Transform, translation);
        else
            Onyx::Transform<D>::TranslateIntrinsic(m_State.Transform, translation);
    }

    void SetTranslation(const f32v<D> &translation)
    {
        m_State.Transform[D][0] = translation[0];
        m_State.Transform[D][1] = translation[1];
        if constexpr (D == D3)
            m_State.Transform[D][2] = translation[2];
    }

    void Scale(const f32v<D> &scale, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::ScaleExtrinsic(m_State.Transform, scale);
        else
            Onyx::Transform<D>::ScaleIntrinsic(m_State.Transform, scale);
    }
    void Scale(const f32 scale, const TransformMode mode = Transform_Extrinsic)
    {
        Scale(f32v<D>{scale}, mode);
    }

    void TranslateX(const f32 x, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::TranslateExtrinsic(m_State.Transform, 0, x);
        else
            Onyx::Transform<D>::TranslateIntrinsic(m_State.Transform, 0, x);
    }

    void TranslateY(const f32 y, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::TranslateExtrinsic(m_State.Transform, 1, y);
        else
            Onyx::Transform<D>::TranslateIntrinsic(m_State.Transform, 1, y);
    }

    void SetTranslationX(const f32 x)
    {
        m_State.Transform[D][0] = x;
    }

    void SetTranslationY(const f32 y)
    {
        m_State.Transform[D][1] = y;
    }

    void ScaleX(const f32 x, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::ScaleExtrinsic(m_State.Transform, 0, x);
        else
            Onyx::Transform<D>::ScaleIntrinsic(m_State.Transform, 0, x);
    }

    void ScaleY(const f32 y, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D>::ScaleExtrinsic(m_State.Transform, 1, y);
        else
            Onyx::Transform<D>::ScaleIntrinsic(m_State.Transform, 1, y);
    }

    void Material(const Onyx::Material material)
    {
        m_State.Material = material;
    }

    void Font(const Onyx::Font font)
    {
        m_State.Font = font;
    }
    void Sampler(const Onyx::Sampler sampler)
    {
        m_State.Sampler = sampler;
    }

    void Texture(const Onyx::Texture tex)
    {
        m_State.Texture = tex;
    }
    void Texture(const Onyx::Texture tex, const f32v2 &offset, const f32v2 &scale = f32v2{1.f})
    {
        m_State.Texture = tex;
        TextureCoordinates(offset, scale);
    }
    void TextureCoordinates(const f32v2 &offset, const f32v2 &scale = f32v2{1.f})
    {
        m_State.TexOffset = offset;
        m_State.TexScale = scale;
    }

    void Image(const Onyx::Texture tex)
    {
        const Onyx::Texture oldTex = m_State.Texture;
        Texture(tex);
        Quad();
        Texture(oldTex);
    }
    void Image(const Onyx::Texture tex, const f32v2 &offset, const f32v2 &scale = f32v2{1.f})
    {
        const Onyx::Texture oldTex = m_State.Texture;
        const f32v2 oldOffset = m_State.TexOffset;
        const f32v2 oldScale = m_State.TexScale;
        Texture(tex, offset, scale);
        Quad();
        Texture(oldTex, oldOffset, oldScale);
    }
    void Image(const Onyx::Texture tex, const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        const Onyx::Texture oldTex = m_State.Texture;
        Texture(tex);
        Quad(transform, mode);
        Texture(oldTex);
    }
    void Image(const Onyx::Texture tex, const f32m<D> &transform, const f32v2 &offset, const f32v2 &scale = f32v2{1.f},
               const TransformMode mode = Transform_Extrinsic)
    {
        const Onyx::Texture oldTex = m_State.Texture;
        const f32v2 oldOffset = m_State.TexOffset;
        const f32v2 oldScale = m_State.TexScale;
        Texture(tex, offset, scale);
        Quad(transform, mode);
        Texture(oldTex, oldOffset, oldScale);
    }

    void StaticMesh(const Onyx::StaticMesh mesh)
    {
        addStaticData(mesh, m_State.Transform);
    }
    void StaticMesh(const Onyx::StaticMesh mesh, const f32m<D> &transform,
                    const TransformMode mode = Transform_Extrinsic)
    {
        addStaticData(mesh,
                      mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform));
    }

    void DynamicMesh(const Onyx::DynamicMesh mesh)
    {
        addDynamicData(mesh, m_State.Transform);
    }
    void DynamicMesh(const Onyx::DynamicMesh mesh, const f32m<D> &transform,
                     const TransformMode mode = Transform_Extrinsic)
    {
        addDynamicData(mesh,
                       mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform));
    }
    void DynamicMesh(const DynamicMeshData<D> &data)
    {
        DynamicMesh(getDynamicMeshHandle(data));
    }
    void DynamicMesh(const DynamicMeshData<D> &data, const f32m<D> &transform,
                     const TransformMode mode = Transform_Extrinsic)
    {
        DynamicMesh(getDynamicMeshHandle(data), transform, mode);
    }

    template <typename... DynMeshArgs> void DynamicMesh(DynMeshArgs &&...args)
    {
        DynamicMesh(getDynamicMeshHandle(std::forward<DynMeshArgs>(args)...));
    }
    template <typename... DynMeshArgs>
    void DynamicMesh(DynMeshArgs &&...args, const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        DynamicMesh(getDynamicMeshHandle(std::forward<DynMeshArgs>(args)...), transform, mode);
    }

    void Triangle()
    {
        StaticMesh(m_DefaultResources.GetResources<D>().Triangle);
    }
    void Triangle(const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        StaticMesh(m_DefaultResources.GetResources<D>().Triangle, transform, mode);
    }

    void Quad()
    {
        StaticMesh(m_DefaultResources.GetResources<D>().Quad);
    }
    void Quad(const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        StaticMesh(m_DefaultResources.GetResources<D>().Quad, transform, mode);
    }

    void ParametricMesh(const Onyx::ParametricMesh mesh, const InstanceParameters &params)
    {
        addParametricData(mesh, m_State.Transform, params);
    }
    void ParametricMesh(const Onyx::ParametricMesh mesh, const InstanceParameters &params, const f32m<D> &transform,
                        const TransformMode mode = Transform_Extrinsic)
    {
        addParametricData(
            mesh, mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform),
            params);
    }

    template <typename T>
    void ParametricMesh(const Onyx::ParametricMesh mesh, const T &params, const ParametricFlags flags = 0)
    {
        if constexpr (std::is_same_v<T, StadiumParameters>)
            ParametricMesh(mesh, InstanceParameters{.Stadium = params, .Flags = flags});
        else if constexpr (std::is_same_v<T, RoundedRectParameters>)
            ParametricMesh(mesh, InstanceParameters{.RoundedRect = params, .Flags = flags});
        else if constexpr (D == D3 && std::is_same_v<T, CapsuleParameters>)
            ParametricMesh(mesh, InstanceParameters{.Capsule = params, .Flags = flags});
        else if constexpr (D == D3 && std::is_same_v<T, RoundedBoxParameters>)
            ParametricMesh(mesh, InstanceParameters{.RoundedBox = params, .Flags = flags});
        else if constexpr (D == D3 && std::is_same_v<T, TorusParameters>)
            ParametricMesh(mesh, InstanceParameters{.Torus = params, .Flags = flags});
        else
            static_assert(false, "[ONYX][CONTEXT] Type T is not a valid instance parameters type");
    }
    template <typename T>
    void ParametricMesh(const Onyx::ParametricMesh mesh, const T &params, const f32m<D> &transform,
                        const ParametricFlags flags = 0, const TransformMode mode = Transform_Extrinsic)
    {
        if constexpr (std::is_same_v<T, StadiumParameters>)
            ParametricMesh(mesh, InstanceParameters{.Stadium = params, .Flags = flags}, transform, mode);
        else if constexpr (std::is_same_v<T, RoundedRectParameters>)
            ParametricMesh(mesh, InstanceParameters{.RoundedRect = params, .Flags = flags}, transform, mode);
        else if constexpr (D == D3 && std::is_same_v<T, CapsuleParameters>)
            ParametricMesh(mesh, InstanceParameters{.Capsule = params, .Flags = flags}, transform, mode);
        else if constexpr (D == D3 && std::is_same_v<T, RoundedBoxParameters>)
            ParametricMesh(mesh, InstanceParameters{.RoundedBox = params, .Flags = flags}, transform, mode);
        else if constexpr (D == D3 && std::is_same_v<T, TorusParameters>)
            ParametricMesh(mesh, InstanceParameters{.Torus = params, .Flags = flags}, transform, mode);
        else
            static_assert(false, "[ONYX][CONTEXT] Type T is not a valid instance parameters type");
    }

    void Stadium(const StadiumParameters &params = {1.f, 0.5f})
    {
        ParametricMesh(m_DefaultResources.GetResources<D>().Stadium, params);
    }
    void Stadium(const StadiumParameters &params, const f32m<D> &transform,
                 const TransformMode mode = Transform_Extrinsic)
    {
        ParametricMesh(m_DefaultResources.GetResources<D>().Stadium, params, transform, mode);
    }

    void RoundedRect(const RoundedRectParameters &params = {1.f, 1.f, 0.5f})
    {
        ParametricMesh(m_DefaultResources.GetResources<D>().RoundedRect, params);
    }
    void RoundedRect(const RoundedRectParameters &params, const f32m<D> &transform,
                     const TransformMode mode = Transform_Extrinsic)
    {
        ParametricMesh(m_DefaultResources.GetResources<D>().RoundedRect, params, transform, mode);
    }

    void Circle(const CircleParameters &params = {})
    {
        addCircleData(m_State.Transform, params);
    }
    void Circle(const f32m<D> &transform, const CircleParameters &params = {},
                const TransformMode mode = Transform_Extrinsic)
    {
        addCircleData(mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform),
                      params);
    }

    void Glyph(const Onyx::GlyphMesh glyph)
    {
        addGlyphData(glyph, m_State.Transform);
    }
    void Glyph(const Onyx::GlyphMesh glyph, const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        addGlyphData(glyph,
                     mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform));
    }
    void Unicode(const CodePoint code)
    {
        Glyph(Font_GetGlyph(m_State.Font, code));
    }
    void Unicode(const CodePoint code, const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        Glyph(Font_GetGlyph(m_State.Font, code), transform, mode);
    }
    void Unicode(const TKit::StringView code)
    {
        Unicode(DecodeUTF8(code.GetData()));
    }
    void Unicode(const TKit::StringView code, const f32m<D> &transform, const TransformMode mode = Transform_Extrinsic)
    {
        Unicode(DecodeUTF8(code.GetData()), transform, mode);
    }

    void Text(const TKit::StringView text, const ContextTextParameters &params = {})
    {
        addGlyphData(text, m_State.Transform, params);
    }
    void Text(const TKit::StringView text, const f32m<D> &transform, const ContextTextParameters &params = {},
              const TransformMode mode = Transform_Extrinsic)
    {
        addGlyphData(text,
                     mode == Transform_Extrinsic ? (transform * m_State.Transform) : (m_State.Transform * transform),
                     params);
    }

    void Layout(const Onyx::Layout &layout);

    void BeginLayoutElements()
    {
        Push();
        AlignX(Alignment_Left);
        AlignY(Alignment_Bottom);
    }
    void LayoutElement(const LayoutDrawInfo &element, u32 *depthCounter3D = nullptr,
                       bool useElementDepthCounter = false);
    void EndLayoutElements()
    {
        Pop();
    }

    void Line(Resource mesh, const f32v<D> &start, const f32v<D> &end, f32 thickness = 0.1f);
    void Axes(Resource mesh, const AxesParameters &params = {});

    void Line(const f32v<D> &start, const f32v<D> &end, f32 thickness = 0.1f)
    {
        if constexpr (D == D2)
            Line(m_DefaultResources.Resources2.Quad, start, end, thickness);
        else
            Line(m_DefaultResources.Resources3.Box, start, end, thickness);
    }
    void RoundedLine(const f32v<D> &start, const f32v<D> &end, f32 thickness = 0.1f)
    {
        if constexpr (D == D2)
            Line(m_DefaultResources.Resources2.Stadium, start, end, thickness);
        else
            Line(m_DefaultResources.Resources3.Capsule, start, end, thickness);
    }

    void Axes(const AxesParameters &params = {})
    {
        if constexpr (D == D2)
            Axes(m_DefaultResources.Resources2.Quad, params);
        else
            Axes(m_DefaultResources.Resources3.Cylinder, params);
    }

    void Push(const ContextState<D> &state)
    {
        m_StateStack.Append(m_State);
        m_State = state;
    }
    void Push()
    {
        Push(m_State);
    }
    void PushClear()
    {
        Push(ContextState<D>{});
    }

    void Clip(const ClipRect<D> &rect)
    {
        m_State.Rect = computeWorldRect(rect);
    }
    void Clip(const f32v<D> &position, const f32v<D> &dimensions)
    {
        Clip(computeClipRect(position, dimensions));
    }
    void Clip(const f32v<D> &dimensions)
    {
        Clip(computeClipRect(f32v<D>{0.f}, dimensions));
    }
    void NoClip()
    {
        ClipRect<D> crect{f32v<D>{TKIT_F32_MIN}, f32v<D>{TKIT_F32_MAX}};
        m_State.Rect = computeWorldRect(crect);
    }

    f32v<D> WorldToLocal(const f32v<D> &world)
    {
        return f32v<D>{Math::Inverse(m_State.Transform) * f32v<D + 1>{world, 1.f}};
    }
    f32v<D> LocalToWorld(const f32v<D> &local)
    {
        return f32v<D>{m_State.Transform * f32v<D + 1>{local, 1.f}};
    }

    void Pop()
    {
        m_State = m_StateStack.GetBack();
        m_StateStack.Pop();
    }

#ifdef ONYX_ENABLE_HOOKS
    void VertexHook(const Onyx::Hook hook)
    {
        m_State.RenderState &= ~VertexHook_Mask;
        if (hook != Graph::NullHandle)
        {
            ONYX_CHECK_RESOURCE_HANDLE(hook, Resource_VertexHook);
            TKIT_ASSERT(Hook_GetStage<D>(hook) == HookStage_Vertex,
                        "[ONYX][CONTEXT] The hook handle {:#010x} does not point to a vertex hook", hook);
            m_State.RenderState |= (Handle_GetResourceId(hook).Value + 1) << VertexHook_Offset;
        }
    }
    void FragmentHook(const Onyx::Hook hook)
    {
        m_State.RenderState &= ~FragmentHook_Mask;
        if (hook != Graph::NullHandle)
        {
            ONYX_CHECK_RESOURCE_HANDLE(hook, Resource_FragmentHook);
            TKIT_ASSERT(Hook_GetStage<D>(hook) == HookStage_Fragment,
                        "[ONYX][CONTEXT] The hook handle {:#010x} does not point to a fragment hook", hook);
            m_State.RenderState |= (Handle_GetResourceId(hook).Value + 1) << FragmentHook_Offset;
        }
    }
    void HookInstanceData(const void *data, const u32 size)
    {
        TKIT_ASSERT(size <= m_HookInstanceSize,
                    "[ONYX][CONTEXT] Hook instance data has a size of {} but the maximum amount of per-instance hook "
                    "data .Specs{}.HookInstanceSize is {}. Raise it in the specs given to Onyx::Initialize",
                    size, u8(D), m_HookInstanceSize);
        m_State.HookInstanceData = data;
        m_State.HookInstanceSize = size;
    }
    template <typename T>
        requires(!std::same_as<std::remove_cvref_t<T>, void>)
    void HookInstanceData(const T *data)
    {
        HookInstanceData(data, sizeof(T));
    }
#endif

    void SetRenderState(const RenderState state)
    {
        m_State.RenderState = state;
    }
    void AddRenderState(const RenderState state)
    {
        m_State.RenderState |= state;
    }
    void RemoveRenderState(const RenderState state)
    {
        m_State.RenderState &= ~state;
    }
    void FillColor(const Color &color)
    {
        m_State.FillColor = color;
    }
    void Alpha(const f32 alpha)
    {
        m_State.FillColor.rgba[3] = alpha;
    }
    // there is no support for alpha channel in outlines
    void OutlineColor(const Color &color)
    {
        m_State.OutlineColor = color;
    }
    void OutlineWidth(const f32 width)
    {
        m_State.OutlineWidth = width;
    }

    void SetAmbientLight(const Color &colorAndIntensity)
    {
        m_AmbientLight = colorAndIntensity;
    }
    void SetAmbientIntensity(const f32 intensity)
    {
        m_AmbientLight.rgba[3] = intensity;
    }

    const Color &GetAmbientLight() const
    {
        return m_AmbientLight;
    }
    void PointLight(const PointLightParameters<D> &params = {})
    {
        if constexpr (D == D2)
        {
            TKIT_ASSERT(params.Decay >= 0.f && params.Decay <= 1.f,
                        "[ONYX][CONTEXT] Point light decay must be between 0 and 1, but is {}", params.Decay);
            TKIT_ASSERT(params.Extent >= 0.f && params.Extent <= 1.f,
                        "[ONYX][CONTEXT] Point light extent must be between 0 and 1, but is {}", params.Extent);
            // TKIT_ASSERT(params.Angle >= -Math::Pi() && params.Angle <= Math::Pi(),
            //             "[ONYX][CONTEXT] Point light angle must be between -pi and pi, but is {}", params.Angle);
        }
        m_PointLightData.Append(params);
    }
    void DirectionalLight(const DirectionalLightParameters<D> &params = {})
    {
        m_DirectionalLightData.Append(params);
    }

    const ContextState<D> &GetState() const
    {
        return m_State;
    }
    void SetState(const ContextState<D> &state)
    {
        m_State = state;
    }

    const ContextInstanceData<D> &GetInstanceData() const
    {
        return *m_InstanceData;
    }

    const TKit::TierArray<PointLightParameters<D>> &GetPointLightParams() const
    {
        return m_PointLightData;
    }
    const TKit::TierArray<DirectionalLightParameters<D>> &GetDirectionalLightParams() const
    {
        return m_DirectionalLightData;
    }

    void AddTarget(const ViewMask viewMask)
    {
        ViewMask |= viewMask;
    }
    void RemoveTarget(const ViewMask viewMask)
    {
        ViewMask &= ~viewMask;
    }

    void AddTarget(const RenderView<D> *view)
    {
        AddTarget(view->GetViewBit());
    }
    void RemoveTarget(const RenderView<D> *view)
    {
        RemoveTarget(view->GetViewBit());
    }

    bool HasAllTargets(const ViewMask viewMask) const
    {
        return (ViewMask & viewMask) == viewMask;
    }
    bool HasAnyTarget(const ViewMask viewMask) const
    {
        return ViewMask & viewMask;
    }
    bool HasTarget(const RenderView<D> *view)
    {
        return HasAllTargets(view->GetViewBit());
    }

    ViewMask ViewMask = 0;
    u32 DepthCounter = 0;

  protected:
    ContextState<D> m_State{};
    DefaultResources m_DefaultResources{};

  private:
    WorldRect<D> computeWorldRect(const ClipRect<D> &clip);
    ClipRect<D> computeClipRect(const f32v<D> &position, const f32v<D> &dimensions);

    template <typename T> void addInstanceData(InstanceHostBuffer &buffer, const T &data);
    void addCircleData(const f32m<D> &transform, const CircleParameters &params);
    void addStaticData(Onyx::StaticMesh mesh, const f32m<D> &transform);
    void addParametricData(Onyx::ParametricMesh mesh, const f32m<D> &transform, const InstanceParameters &params);

    void addGlyphData(TKit::StringView text, const f32m<D> &transform, const ContextTextParameters &params);
    void addGlyphData(TKit::StringView text, const f32m<D> &transform);
    void addGlyphData(Onyx::GlyphMesh glyph, f32 unitRange, const f32m<D> &transform);
    void addGlyphData(Onyx::GlyphMesh glyph, const f32m<D> &transform);

    void addDynamicData(Onyx::DynamicMesh mesh, const f32m<D> &transform);
#ifdef TKIT_ENABLE_ENSURE
    void checkMaterial(Onyx::Material material);
#endif

    void translateLayoutElement(const LayoutDrawInfo &info, u32 *depth);
    void scaleLayoutElement(const LayoutDrawInfo &info);

    Onyx::DynamicMesh getDynamicMeshHandle(const DynamicMeshData<D> &data)
    {
        TKIT_ASSERT(!m_ImmediateDynamicMeshes.IsEmpty(),
                    "[ONYX][CONTEXT] Trying to draw an immediate dynamic mesh but initial capacity for immediate "
                    "dynamic meshes was zero. Consider setting the immediateDynamicMeshCapacity to a non-zero value at "
                    "context creation");
        TKIT_ASSERT(m_DynamicMeshCounter < m_ImmediateDynamicMeshes.GetSize(),
                    "[ONYX][CONTEXT] The maximum amount of {} immediate dynamic meshes has been exceeded! Consider "
                    "increasing the parameter immediateDynamicMeshCapacity at context creation",
                    m_ImmediateDynamicMeshes.GetSize());
        const Onyx::DynamicMesh handle = m_ImmediateDynamicMeshes[m_DynamicMeshCounter++];
        DynamicMesh_GetData<D>(handle) = data;
        return handle;
    }

    template <typename... Args> Onyx::DynamicMesh getDynamicMeshHandle(Args &&...args)
    {
        const DynamicMeshData<D> data = DynamicMesh_CreateData<D>(std::forward<Args>(args)...);
        return getDynamicMeshHandle(data);
    }

    TKit::StaticArray16<ContextState<D>> m_StateStack{};
    // this guy is so big, it needs its own heap-allocated block
    ContextInstanceData<D> *m_InstanceData = nullptr;

#ifdef ONYX_ENABLE_HOOKS
    u32 m_HookInstanceSize;
#endif

    // NOTE(Isma): This is not good for multithreading, as, unless its context is dutifully pinned to a thread, this
    // tier array may try to race against another thread that is using the underlying tier allocator, because these
    // arrays grow as lights are submitted. honestly, for the majority of cases, it should be fine. problems would arise
    // if you call ctx->Add*Light() from a thread that the context did not allocate these array's memory in and happens
    // to want to grow its capacity, accessing the allocator and tentatively racing with the allocator's owner thread.
    // if something is gonna be done about this DONT FORGET THE SPOT LIGHTS AT THE END OF THIS FILE
    TKit::TierArray<PointLightParameters<D>> m_PointLightData{};
    TKit::TierArray<DirectionalLightParameters<D>> m_DirectionalLightData{};
    TKit::TierArray<Onyx::DynamicMesh> m_ImmediateDynamicMeshes{};

    Color m_AmbientLight = Color{Color_White, 0.4f};
    u32 m_DynamicMeshCounter = 0;
};

template <Dimension D> class RenderContext;

template <> class alignas(TKIT_CACHE_LINE_SIZE) RenderContext<D2> final : public IRenderContext<D2>
{
  public:
    using IRenderContext<D2>::IRenderContext;
    void Rotate(const f32 angle, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D2>::RotateExtrinsic(m_State.Transform, angle);
        else
            Onyx::Transform<D2>::RotateIntrinsic(m_State.Transform, angle);
    }
};

template <> class alignas(TKIT_CACHE_LINE_SIZE) RenderContext<D3> final : public IRenderContext<D3>
{
  public:
    using IRenderContext<D3>::IRenderContext;
    using IRenderContext<D3>::Transform;

    void Flush()
    {
        IRenderContext<D3>::Flush();
        m_SpotLightData.Clear();
    }

    void AlignZ(const Alignment alg)
    {
        m_State.Alignment[2] = alg;
    }

    void Transform(const f32v3 &translation, const f32v3 &scale, const f32v3 &rotation,
                   const TransformMode mode = Transform_Extrinsic)
    {
        this->Transform(Onyx::Transform<D3>::ComputeTransform(translation, scale, f32q{rotation}), mode);
    }

    void Transform(const f32v3 &translation, f32 scale, const f32v3 &rotation,
                   const TransformMode mode = Transform_Extrinsic)
    {
        this->Transform(Onyx::Transform<D3>::ComputeTransform(translation, f32v3{scale}, f32q{rotation}), mode);
    }

    void TranslateZ(const f32 z, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::TranslateExtrinsic(m_State.Transform, 2, z);
        else
            Onyx::Transform<D3>::TranslateIntrinsic(m_State.Transform, 2, z);
    }

    void SetTranslationZ(const f32 z)
    {
        m_State.Transform[D3][2] = z;
    }

    void ScaleZ(const f32 z, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::ScaleExtrinsic(m_State.Transform, 2, z);
        else
            Onyx::Transform<D3>::ScaleIntrinsic(m_State.Transform, 2, z);
    }

    void Rotate(const f32q &quaternion, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::RotateExtrinsic(m_State.Transform, quaternion);
        else
            Onyx::Transform<D3>::RotateIntrinsic(m_State.Transform, quaternion);
    }

    void Rotate(const f32v3 &angles, const TransformMode mode = Transform_Extrinsic)
    {
        Rotate(f32q(angles), mode);
    }

    void Rotate(const f32 angle, const f32v3 &axis, const TransformMode mode = Transform_Extrinsic)
    {
        Rotate(f32q::FromAngleAxis(angle, axis), mode);
    }

    void RotateX(const f32 angle, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::RotateXExtrinsic(m_State.Transform, angle);
        else
            Onyx::Transform<D3>::RotateXIntrinsic(m_State.Transform, angle);
    }
    void RotateY(const f32 angle, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::RotateYExtrinsic(m_State.Transform, angle);
        else
            Onyx::Transform<D3>::RotateYIntrinsic(m_State.Transform, angle);
    }
    void RotateZ(const f32 angle, const TransformMode mode = Transform_Extrinsic)
    {
        if (mode == Transform_Extrinsic)
            Onyx::Transform<D3>::RotateZExtrinsic(m_State.Transform, angle);
        else
            Onyx::Transform<D3>::RotateZIntrinsic(m_State.Transform, angle);
    }

    void Box()
    {
        StaticMesh(m_DefaultResources.Resources3.Box);
    }
    void Box(const f32m4 &transform, const TransformMode mode = Transform_Extrinsic)
    {
        StaticMesh(m_DefaultResources.Resources3.Box, transform, mode);
    }

    void Sphere()
    {
        StaticMesh(m_DefaultResources.Resources3.Sphere);
    }
    void Sphere(const f32m4 &transform, const TransformMode mode = Transform_Extrinsic)
    {
        StaticMesh(m_DefaultResources.Resources3.Sphere, transform, mode);
    }

    void Cylinder()
    {
        StaticMesh(m_DefaultResources.Resources3.Cylinder);
    }
    void Cylinder(const f32m4 &transform, const TransformMode mode = Transform_Extrinsic)
    {
        StaticMesh(m_DefaultResources.Resources3.Cylinder, transform, mode);
    }

    void Capsule(const CapsuleParameters &params = {1.f, 0.5f})
    {
        ParametricMesh(m_DefaultResources.Resources3.Capsule, params);
    }
    void Capsule(const CapsuleParameters &params, const f32m4 &transform,
                 const TransformMode mode = Transform_Extrinsic)
    {
        ParametricMesh(m_DefaultResources.Resources3.Capsule, params, transform, mode);
    }

    void RoundedBox(const RoundedBoxParameters &params = {1.f, 1.f, 1.f, 0.5f})
    {
        ParametricMesh(m_DefaultResources.Resources3.RoundedBox, params);
    }
    void RoundedBox(const RoundedBoxParameters &params, const f32m4 &transform,
                    const TransformMode mode = Transform_Extrinsic)
    {
        ParametricMesh(m_DefaultResources.Resources3.RoundedBox, params, transform, mode);
    }

    void Torus(const TorusParameters &params = {0.5f, 0.5f})
    {
        ParametricMesh(m_DefaultResources.Resources3.Torus, params);
    }
    void Torus(const TorusParameters &params, const f32m4 &transform, const TransformMode mode = Transform_Extrinsic)
    {
        ParametricMesh(m_DefaultResources.Resources3.Torus, params, transform, mode);
    }

    void SpotLight(const SpotLightParameters &params = {})
    {
        m_SpotLightData.Append(params);
    }

    const TKit::TierArray<SpotLightParameters> &GetSpotLightParams() const
    {
        return m_SpotLightData;
    }

  private:
    TKit::TierArray<SpotLightParameters> m_SpotLightData{};
};
} // namespace Onyx
