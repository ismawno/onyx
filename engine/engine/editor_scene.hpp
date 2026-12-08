#pragma once

#include "alias.hpp"
#include "components.hpp"
#include "onyx/render_texture.hpp"
#include "onyx/gui.hpp"
#include "tkit/container/ecs.hpp"

#define EDITOR_DIMENSION_GETTER(type, varname)                                                                         \
    template <Dimension D> const TKit::TierHive<type> &Get##varname() const                                            \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }                                                                                                                  \
    template <Dimension D> TKit::TierHive<type> &Get##varname()                                                        \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }

#define EDITOR_DEFAULT_NAME(prefix, idx) TKit::TierString::Format(prefix " {}", idx)

namespace Engine
{
using Camera = Handle;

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
    RenderView Id;
    Viewport Viewport;

    TKit::TierString Name{};
    Onyx::RenderView<D> *Handle;
    // Note(Isma): Need to store here as well what entity's camera will take over the view when play is hit
    Camera EditorCamera;
};

template <Dimension D> struct EditorContext
{
    RenderContext Id;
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

    TKit::TierHive<EditorView<D2>> Views2{};
    TKit::TierHive<EditorView<D3>> Views3{};

    f32v2 Position{0.f};
    f32v2 Size{0.f};
    u32v2 Resolution{0};
    f32 Aspect = 0.f;
    bool Visible = true;

    EDITOR_DIMENSION_GETTER(EditorView<D>, Views)
};

struct EditorScene
{
    Scene Id;
    TKit::TierString Name{};
    TKit::Registry Registry{};

    Entity SelectedEntity = TKit::NullEntity;

    // TODO(Isma): If viewports are created/destroyed on play, we need to be able to restore that!
    TKit::TierHive<EditorViewport> Viewports{};

    TKit::TierHive<EditorCamera<D2>> Cameras2{};
    TKit::TierHive<EditorCamera<D3>> Cameras3{};

    TKit::TierHive<EditorContext<D2>> Contexts2{};
    TKit::TierHive<EditorContext<D3>> Contexts3{};

    u32 Dim = D2;

    Entity CreateEntity();
    void DestroyEntity(const Entity e);

    Viewport CreateViewport(const u32v2 &resolution);
    void DestroyViewport(EditorViewport &viewport);

    template <Dimension D> RenderView CreateRenderView(EditorViewport &viewport, Camera cam);
    template <Dimension D> void DestroyRenderView(EditorView<D> &rview);

    template <Dimension D> Camera CreateCamera();
    template <Dimension D> void DestroyCamera(EditorCamera<D> &cam);

    template <Dimension D> RenderContext CreateRenderContext();
    template <Dimension D> void DestroyRenderContext(EditorContext<D> &ctx);

    void Destroy();

    YamlTree SerializeEntity(Entity e) const;
    ONYX_NO_DISCARD Result<Entity> DeserializeEntity(const YamlTree &tree);

    YamlTree SerializeViewport(const EditorViewport &vp) const;
    ONYX_NO_DISCARD Result<Viewport> DeserializeViewport(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeRenderView(const EditorView<D> &rview) const;
    template <Dimension D> ONYX_NO_DISCARD Result<RenderView> DeserializeRenderView(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeCamera(const EditorCamera<D> &cam) const;
    template <Dimension D> ONYX_NO_DISCARD Result<EditorCamera<D> *> DeserializeCamera(const YamlTree &tree);

    template <Dimension D> YamlTree SerializeRenderContext(const EditorContext<D> &ctx) const;
    template <Dimension D> ONYX_NO_DISCARD Result<RenderContext> DeserializeRenderContext(const YamlTree &tree);

    YamlTree Serialize() const;
    ONYX_NO_DISCARD static Result<EditorScene> Deserialize(const YamlTree &tree);

    ONYX_NO_DISCARD Result<> Serialize(const TKit::TierPath &path) const;
    ONYX_NO_DISCARD static Result<EditorScene> Deserialize(const TKit::TierPath &path);

    template <Dimension D> void FlushContexts()
    {
        for (const EditorContext<D> &ctx : GetContexts<D>())
            ctx.Handle->Flush();
    }
    void FlushContexts()
    {
        FlushContexts<D2>();
        FlushContexts<D3>();
    }

    template <Dimension D> u32 FindContextInsertionIndex(const Onyx::RenderContext<D> *ctx) const
    {
        const TKit::TierHive<EditorContext<D>> &ctxs = GetContexts<D>();
        u32 idx = 0;
        const bool found = !ctxs.IterateByInsertionOrder([&](const EditorContext<D> &rc) {
            if (rc.Handle == ctx)
                return false;
            ++idx;
            return true;
        });
        return found ? idx : TKIT_U32_MAX;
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

    EDITOR_DIMENSION_GETTER(EditorCamera<D>, Cameras)
    EDITOR_DIMENSION_GETTER(EditorContext<D>, Contexts)
};
} // namespace Engine
