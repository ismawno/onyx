#pragma once

#include "alias.hpp"
#include "components.hpp"
#include "onyx/onyx.hpp"
#include "onyx/gui.hpp"
#include "tkit/container/ecs.hpp"

#define ENGINE_DIMENSION_GETTER(type, id, varname)                                                                     \
    template <Dimension D> const TKit::TierHive<type, id> &Get##varname() const                                        \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }                                                                                                                  \
    template <Dimension D> TKit::TierHive<type, id> &Get##varname()                                                    \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }

#define EDITOR_DEFAULT_NAME(prefix, idx) TKit::TierString::Format(prefix " {}", idx)

namespace Engine
{
#ifdef ONYX_IS_EDITOR
template <Dimension D> struct EditorCamera
{
    TKIT_YAML_SERIALIZE_DECLARE(EditorCamera)
    Identity<Camera> Id;
    TKit::TierString Name{};
    Onyx::Camera<D> *Handle;
    // lol
    u32 RefCount = 0;
};
#endif

template <Dimension D> struct ViewData
{
    Identity<View> Id;
    Identity<Viewport> Viewport;
    Identity<Entity> EntityCamera;
    Onyx::RenderView<D> *Handle;

#ifdef ONYX_IS_EDITOR
    TKit::TierString Name{};
    Identity<Camera> EditorCamera;
#endif
};

template <Dimension D> struct ContextData
{
    Identity<Context> Id;
    Onyx::RenderContext<D> *Handle;

#ifdef ONYX_IS_EDITOR
    TKit::TierString Name{};
    bool DrawAxes = false;
#endif
};

struct ViewportData
{
    Identity<Viewport> Id;
    const Onyx::GuiWindow *Window = nullptr;
#ifdef ONYX_IS_EDITOR
    Onyx::RenderTexture *Target = nullptr;
#else
    Onyx::Window *Target = nullptr;
#endif

    TKit::TierHive<ViewData<D2>, View> Views2{};
    TKit::TierHive<ViewData<D3>, View> Views3{};

#ifdef ONYX_IS_EDITOR
    TKit::TierString Name{};

    f32v2 Position{0.f};
    f32v2 Size{0.f};
    u32v2 Resolution{0};
    f32 Aspect = 0.f;
    bool Visible = true;
#endif

    ENGINE_DIMENSION_GETTER(ViewData<D>, View, Views)
};

struct SceneData
{
    Uuid Id;
    TKit::TierString Name{};
    TKit::Registry Registry{};

    // TODO(Isma): If viewports are created/destroyed on play, we need to be able to restore that!
    TKit::TierHive<ViewportData, Viewport> Viewports{};

    TKit::TierHive<EditorCamera<D2>, Camera> Cameras2{};
    TKit::TierHive<EditorCamera<D3>, Camera> Cameras3{};

    TKit::TierHive<ContextData<D2>, Context> Contexts2{};
    TKit::TierHive<ContextData<D3>, Context> Contexts3{};

#ifdef ONYX_IS_EDITOR
    u32 Dim = D2;
    Entity SelectedEntity = TKit::NullEntity;
#endif

    void Render() const;

    Entity CreateEntity();
    bool DestroyEntity(const Entity e)
    {
        return Registry.DestroyEntity(e);
    }

#ifdef ONYX_IS_EDITOR
    Identity<Viewport> CreateViewport(const u32v2 &resolution);
#else
    Identity<Viewport> CreateViewport(const Onyx::OpenWindowSpecs &specs = {});
#endif
    bool DestroyViewport(Viewport vp);
    bool DestroyViewport(ViewportData &viewport)
    {
        return DestroyViewport(viewport.Id.Id);
    }

#ifdef ONYX_IS_EDITOR
    template <Dimension D> Identity<View> CreateView(ViewportData &viewport, Entity e, Identity<Camera> cam);
#else
    template <Dimension D> Identity<View> CreateView(ViewportData &viewport, Entity e);
#endif
    template <Dimension D> bool DestroyView(ViewData<D> &rview)
    {
        return DestroyView<D>(rview.Viewport.Id.Id, rview.Id.Id);
    }
    template <Dimension D> bool DestroyView(Viewport vp, View rv);

    template <Dimension D> Identity<Context> CreateContext();
    template <Dimension D> bool DestroyContext(ContextData<D> &ctx)
    {
        return DestroyContext<D>(ctx.Id.Id);
    }
    template <Dimension D> bool DestroyContext(Context rc);

#ifdef ONYX_IS_EDITOR
    template <Dimension D> Identity<Camera> CreateCamera();
    template <Dimension D> bool DestroyCamera(EditorCamera<D> &cam)
    {
        return DestroyCamera<D>(cam.Id.Id);
    }
    template <Dimension D> bool DestroyCamera(Camera cam);

    YamlTree SerializeEntity(Entity e) const;
    YamlTree SerializeViewport(const ViewportData &vp) const;
    template <Dimension D> YamlTree SerializeView(const ViewData<D> &rview) const;
    template <Dimension D> YamlTree SerializeCamera(const EditorCamera<D> &cam) const;
    template <Dimension D> YamlTree SerializeContext(const ContextData<D> &ctx) const;

    YamlTree Serialize() const;
    ONYX_NO_DISCARD Result<> Serialize(const TKit::TierPath &dir) const;
    template <Dimension D> bool HasDimension() const
    {
        return Dim == 0 || Dim == D;
    }
    template <Dimension D> bool IsDimension() const
    {
        return Dim == D;
    }
    bool HasBothDimensions() const
    {
        return Dim == 0;
    }
#endif

    void Destroy();

    ONYX_NO_DISCARD Result<Entity> DeserializeEntity(const YamlTree &tree);
    ONYX_NO_DISCARD Result<Identity<Viewport>> DeserializeViewport(const YamlTree &tree);
    template <Dimension D> ONYX_NO_DISCARD Result<Identity<View>> DeserializeView(const YamlTree &tree);
    template <Dimension D> ONYX_NO_DISCARD Result<Identity<Camera>> DeserializeCamera(const YamlTree &tree);
    template <Dimension D> ONYX_NO_DISCARD Result<Identity<Context>> DeserializeContext(const YamlTree &tree);
    ONYX_NO_DISCARD static Result<SceneData> Deserialize(const YamlTree &tree);
    ONYX_NO_DISCARD static Result<SceneData> Deserialize(const TKit::TierPath &path);

    template <Dimension D> void FlushContexts() const
    {
        for (const ContextData<D> &ctx : GetContexts<D>())
            ctx.Handle->Flush();
    }
    void FlushContexts() const
    {
        FlushContexts<D2>();
        FlushContexts<D3>();
    }

    ENGINE_DIMENSION_GETTER(EditorCamera<D>, Camera, Cameras)
    ENGINE_DIMENSION_GETTER(ContextData<D>, Context, Contexts)
};
} // namespace Engine
