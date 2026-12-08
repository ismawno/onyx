#include "editor_scene.hpp"
#include "onyx/onyx.hpp"

namespace Engine
{
Entity EditorScene::CreateEntity()
{
    const Entity e = Registry.CreateEntity();
    Registry.AddComponent<NameComponent>(e, EDITOR_DEFAULT_NAME("Entity", e));
    return e;
}
void EditorScene::DestroyEntity(const Entity e)
{
    Registry.DestroyEntity(e);
}

Viewport EditorScene::CreateViewport(const u32v2 &resolution)
{
    const Viewport vp = Viewports.Insert();
    EditorViewport &viewport = Viewports[vp];

    viewport.Id = vp;
    viewport.Scene = Id;
    viewport.Target = Onyx::CreateRenderTexture(resolution);
    viewport.Name = EDITOR_DEFAULT_NAME("Viewport", vp);
    viewport.Position = 0.f;
    viewport.Size = 1.f;
    viewport.Resolution = resolution;
    viewport.Aspect = f32(resolution[0]) / f32(resolution[1]);

    return vp;
}

void EditorScene::DestroyViewport(EditorViewport &viewport)
{
    // we do it "manually" cause we want to remove the refcounts of the cameras
    const TKit::StackArray<RenderView> rvs2 = viewport.Views2.GetValidIds();
    for (const RenderView rv : rvs2)
        DestroyRenderView(viewport.Views2[rv]);

    const TKit::StackArray<RenderView> rvs3 = viewport.Views3.GetValidIds();
    for (const RenderView rv : rvs3)
        DestroyRenderView(viewport.Views3[rv]);

    Onyx::DestroyRenderTexture(viewport.Target);
    Viewports.Remove(viewport.Id);
}

template <Dimension D> RenderView EditorScene::CreateRenderView(EditorViewport &viewport, const Camera cam)
{
    EditorCamera<D> &camera = GetCameras<D>()[cam];
    ++camera.RefCount;

    TKit::TierHive<EditorView<D>> &rvs = viewport.GetViews<D>();
    const RenderView rv = rvs.Insert();

    EditorView<D> &rview = rvs[rv];
    rview.Id = rv;
    rview.Viewport = viewport.Id;
    rview.Name = EDITOR_DEFAULT_NAME("View", rv);
    rview.Handle = viewport.Target->CreateRenderView<D>(camera.Handle);
    rview.EditorCamera = cam;

    return rv;
}
template <Dimension D> void EditorScene::DestroyRenderView(EditorView<D> &rview)
{
    EditorViewport &viewport = Viewports[rview.Viewport];
    TKit::TierHive<EditorView<D>> &rvs = viewport.GetViews<D>();

    TKIT_ASSERT(rview.Viewport == viewport.Id);

    EditorCamera<D> &cam = GetCameras<D>()[rview.EditorCamera];

    TKIT_ASSERT(cam.Handle == rview.Handle->GetCamera(), "[ONYX][EDITOR] When destroying a render view, the camera "
                                                         "belonging to the camera index must be attached to the view");
    --cam.RefCount;
    viewport.Target->DestroyRenderView(rview.Handle);
    rvs.Remove(rview.Id);
}

template <Dimension D> Camera EditorScene::CreateCamera()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    TKit::TierHive<EditorCamera<D>> &cams = GetCameras<D>();
    const Camera cam = cams.Insert();

    EditorCamera<D> &camera = cams[cam];
    camera.Id = cam;
    camera.Scene = Id;
    camera.Name = EDITOR_DEFAULT_NAME("Camera", cam);
    camera.Handle = tier->Create<Onyx::Camera<D>>();
    camera.RefCount = 0;
    return cam;
}
template <Dimension D> void EditorScene::DestroyCamera(EditorCamera<D> &cam)
{
    TKit::TierAllocator *tier = TKit::GetTier();
    TKit::TierHive<EditorCamera<D>> &cams = GetCameras<D>();
    tier->Destroy(cam.Handle);
    cams.Remove(cam.Id);
}

template <Dimension D> RenderContext EditorScene::CreateRenderContext()
{
    TKit::TierHive<EditorContext<D>> &ctxs = GetContexts<D>();

    const RenderContext ctx = ctxs.Insert();
    EditorContext<D> &ectx = ctxs[ctx];
    ectx.Id = ctx;
    ectx.Scene = Id;
    ectx.Name = EDITOR_DEFAULT_NAME("Context", ctx);
    ectx.Handle = Onyx::CreateRenderContext<D>();

    return ctx;
}

template <Dimension D> void EditorScene::DestroyRenderContext(EditorContext<D> &ctx)
{
    TKit::TierHive<EditorContext<D>> &ctxs = GetContexts<D>();

    Registry.Query<RenderContextComponent<D>>().Each([&](RenderContextComponent<D> &comp) {
        if (comp.Context == ctx.Handle)
            comp.Context = nullptr;
    });

    Onyx::DestroyRenderContext(ctx.Handle);
    ctxs.Remove(ctx.Id);
}

void EditorScene::Destroy()
{
    const TKit::StackArray<Viewport> vps = Viewports.GetValidIds();

    for (const Viewport vp : vps)
        DestroyViewport(Viewports[vp]);

    TKit::TierAllocator *tier = TKit::GetTier();
    for (const EditorCamera<D2> &cam : Cameras2)
        tier->Destroy(cam.Handle);
    for (const EditorCamera<D3> &cam : Cameras3)
        tier->Destroy(cam.Handle);

    Cameras2.Clear();
    Cameras3.Clear();

    for (const EditorContext<D2> &ctx : Contexts2)
        Onyx::DestroyRenderContext(ctx.Handle);
    for (const EditorContext<D3> &ctx : Contexts3)
        Onyx::DestroyRenderContext(ctx.Handle);

    Contexts2.Clear();
    Contexts3.Clear();
    Registry.Clear();
}

template RenderView EditorScene::CreateRenderView<D2>(EditorViewport &viewport, u32 camIdx);
template RenderView EditorScene::CreateRenderView<D3>(EditorViewport &viewport, u32 camIdx);
template void EditorScene::DestroyRenderView<D2>(EditorView<D2> &rview);
template void EditorScene::DestroyRenderView<D3>(EditorView<D3> &rview);

template Camera EditorScene::CreateCamera<D2>();
template Camera EditorScene::CreateCamera<D3>();
template void EditorScene::DestroyCamera<D2>(EditorCamera<D2> &cam);
template void EditorScene::DestroyCamera<D3>(EditorCamera<D3> &cam);

template RenderContext EditorScene::CreateRenderContext<D2>();
template RenderContext EditorScene::CreateRenderContext<D3>();
template void EditorScene::DestroyRenderContext<D2>(EditorContext<D2> &ctx);
template void EditorScene::DestroyRenderContext<D3>(EditorContext<D3> &ctx);
} // namespace Engine
