#pragma once

#include "alias.hpp"
#include "components.hpp"
#include "onyx/render_texture.hpp"
#include "onyx/gui.hpp"
#include "tkit/container/ecs.hpp"

#define EDITOR_DIMENSION_GETTER(type, id, varname)                                                                     \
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
using Camera = TypedHandle<struct CameraTag>;

template <Dimension D> struct EditorCamera
{
    TKIT_YAML_SERIALIZE_DECLARE(EditorCamera)
    Camera Id;
    Scene Scene;
    TKit::TierString Name{};
    Onyx::Camera<D> *Handle;
    // lol
    u32 RefCount = 0;
};

template <Dimension D> struct EditorView
{
    View Id;
    Viewport Viewport;

    TKit::TierString Name{};
    Onyx::RenderView<D> *Handle;
    // Note(Isma): Need to store here as well what entity's camera will take over the view when play is hit
    Camera EditorCamera;
};

template <Dimension D> struct EditorContext
{
    Context Id;
    Scene Scene;
    TKit::TierString Name{};
    Onyx::RenderContext<D> *Handle;
    bool DrawAxes = false;
};

struct EditorViewport
{
    Viewport Id;
    Scene Scene;
    TKit::TierString Name{};
    const Onyx::GuiWindow *Window = nullptr;
    Onyx::RenderTexture *Target = nullptr;

    TKit::TierHive<EditorView<D2>, View> Views2{};
    TKit::TierHive<EditorView<D3>, View> Views3{};

    f32v2 Position{0.f};
    f32v2 Size{0.f};
    u32v2 Resolution{0};
    f32 Aspect = 0.f;
    bool Visible = true;

    EDITOR_DIMENSION_GETTER(EditorView<D>, View, Views)
};

struct EditorScene
{
    Scene Id;
    TKit::TierString Name{};
    TKit::Registry Registry{};

    Entity SelectedEntity = TKit::NullEntity;

    // TODO(Isma): If viewports are created/destroyed on play, we need to be able to restore that!
    TKit::TierHive<EditorViewport, Viewport> Viewports{};

    TKit::TierHive<EditorCamera<D2>, Camera> Cameras2{};
    TKit::TierHive<EditorCamera<D3>, Camera> Cameras3{};

    TKit::TierHive<EditorContext<D2>, Context> Contexts2{};
    TKit::TierHive<EditorContext<D3>, Context> Contexts3{};

    u32 Dim = D2;

    void Render() const;

    Entity CreateEntity();
    bool DestroyEntity(const Entity e);

    Viewport CreateViewport(const u32v2 &resolution);
    void DestroyViewport(EditorViewport &viewport);
    void DestroyViewport(const Viewport vp)
    {
        if (Viewports.Contains(vp))
            DestroyViewport(Viewports[vp]);
    }

    template <Dimension D> View CreateView(EditorViewport &viewport, Camera cam);
    template <Dimension D> void DestroyView(EditorView<D> &rview);
    template <Dimension D> void DestroyView(const Viewport vp, const View rv)
    {
        if (Viewports.Contains(vp) && Viewports[vp].GetViews<D>().Contains(rv))
            DestroyView<D>(Viewports[vp].GetViews<D>()[rv]);
    }

    template <Dimension D> Camera CreateCamera();
    template <Dimension D> void DestroyCamera(EditorCamera<D> &cam);
    template <Dimension D> void DestroyCamera(const Camera cam)
    {
        if (GetCameras<D>().Contains(cam))
            DestroyCamera<D>(GetCameras<D>()[cam]);
    }

    template <Dimension D> Context CreateContext();
    template <Dimension D> void DestroyContext(EditorContext<D> &ctx);
    template <Dimension D> void DestroyContext(const Context rc)
    {
        if (GetContexts<D>().Contains(rc))
            DestroyContext(GetContexts<D>()[rc]);
    }

    void Destroy();

    YamlTree SerializeEntity(Entity e) const;
    ONYX_NO_DISCARD Result<Entity> DeserializeEntity(const YamlTree &tree);

    YamlTree SerializeViewport(const EditorViewport &vp) const;
    ONYX_NO_DISCARD Result<Viewport> DeserializeViewport(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeView(const EditorView<D> &rview) const;
    template <Dimension D> ONYX_NO_DISCARD Result<View> DeserializeView(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeCamera(const EditorCamera<D> &cam) const;
    template <Dimension D> ONYX_NO_DISCARD Result<Camera> DeserializeCamera(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeContext(const EditorContext<D> &ctx) const;
    template <Dimension D> ONYX_NO_DISCARD Result<Context> DeserializeContext(const YamlTree &tree);

    YamlTree Serialize() const;
    ONYX_NO_DISCARD static Result<EditorScene> Deserialize(const YamlTree &tree);

    ONYX_NO_DISCARD Result<> Serialize(const TKit::TierPath &path) const;
    ONYX_NO_DISCARD static Result<EditorScene> Deserialize(const TKit::TierPath &path);

    template <Dimension D> void FlushContexts() const
    {
        for (const EditorContext<D> &ctx : GetContexts<D>())
            ctx.Handle->Flush();
    }
    void FlushContexts() const
    {
        FlushContexts<D2>();
        FlushContexts<D3>();
    }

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

    EDITOR_DIMENSION_GETTER(EditorCamera<D>, Camera, Cameras)
    EDITOR_DIMENSION_GETTER(EditorContext<D>, Context, Contexts)
};
} // namespace Engine
