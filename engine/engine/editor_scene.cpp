#include "editor_scene.hpp"
#include "onyx/onyx.hpp"

namespace Engine
{
template <Dimension D> static void scene_Render(const EditorScene &scene)
{
    scene.Registry.Each<TransformComponent<D>, StaticMeshComponent<D>, ContextComponent<D>>(
        [&](const TransformComponent<D> &transform, const StaticMeshComponent<D> &statMesh,
            const ContextComponent<D> &context) {
            const Context rc = context.Context;
            if (rc == NullHandle)
                return;

            Onyx::RenderContext<D> *ctx = scene.GetContexts<D>()[rc].Handle;
            const Onyx::StaticMesh mesh = statMesh.Mesh;
            const Onyx::Transform<D> &t = transform.Transform;

            ctx->FillColor(statMesh.Color);
            ctx->StaticMesh(mesh, t.ComputeTransform());
        });
}

void EditorScene::Render() const
{
    scene_Render<D2>(*this);
    scene_Render<D3>(*this);
}

Entity EditorScene::CreateEntity()
{
    const Entity e = Registry.CreateEntity();
    Registry.AddComponent<NameComponent>(e, EDITOR_DEFAULT_NAME("Entity", e));
    return e;
}
bool EditorScene::DestroyEntity(const Entity e)
{
    return Registry.DestroyEntity(e);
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
    const TKit::StackArray<View> rvs2 = viewport.Views2.GetValidIds();
    for (const View rv : rvs2)
        DestroyView<D2>(viewport.Id, rv);

    const TKit::StackArray<View> rvs3 = viewport.Views3.GetValidIds();
    for (const View rv : rvs3)
        DestroyView<D3>(viewport.Id, rv);

    Onyx::DestroyRenderTexture(viewport.Target);
    Viewports.Remove(viewport.Id);
}

template <Dimension D> View EditorScene::CreateView(EditorViewport &viewport, const Camera cam)
{
    EditorCamera<D> &camera = GetCameras<D>()[cam];
    ++camera.RefCount;

    TKit::TierHive<EditorView<D>, View> &rvs = viewport.GetViews<D>();
    const View rv = rvs.Insert();

    EditorView<D> &rview = rvs[rv];
    rview.Id = rv;
    rview.Viewport = viewport.Id;
    rview.Name = EDITOR_DEFAULT_NAME("View", rv);
    rview.Handle = viewport.Target->CreateRenderView<D>(camera.Handle);
    rview.EditorCamera = cam;

    return rv;
}
template <Dimension D> void EditorScene::DestroyView(EditorView<D> &rview)
{
    EditorViewport &viewport = Viewports[rview.Viewport];
    TKit::TierHive<EditorView<D>, View> &rvs = viewport.GetViews<D>();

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
    TKit::TierHive<EditorCamera<D>, Camera> &cams = GetCameras<D>();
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
    TKit::TierHive<EditorCamera<D>, Camera> &cams = GetCameras<D>();
    tier->Destroy(cam.Handle);
    cams.Remove(cam.Id);
}

template <Dimension D> Context EditorScene::CreateContext()
{
    TKit::TierHive<EditorContext<D>, Context> &ctxs = GetContexts<D>();

    const Context ctx = ctxs.Insert();
    EditorContext<D> &ectx = ctxs[ctx];
    ectx.Id = ctx;
    ectx.Scene = Id;
    ectx.Name = EDITOR_DEFAULT_NAME("Context", ctx);
    ectx.Handle = Onyx::CreateRenderContext<D>();

    return ctx;
}

template <Dimension D> void EditorScene::DestroyContext(EditorContext<D> &ctx)
{
    TKit::TierHive<EditorContext<D>, Context> &ctxs = GetContexts<D>();

    Registry.Query<ContextComponent<D>>().Each([&](ContextComponent<D> &comp) {
        if (comp.Context == ctx.Id)
            comp.Context = NullHandle;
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

template View EditorScene::CreateView<D2>(EditorViewport &viewport, Camera cam);
template View EditorScene::CreateView<D3>(EditorViewport &viewport, Camera cam);
template void EditorScene::DestroyView<D2>(EditorView<D2> &rview);
template void EditorScene::DestroyView<D3>(EditorView<D3> &rview);

template Camera EditorScene::CreateCamera<D2>();
template Camera EditorScene::CreateCamera<D3>();
template void EditorScene::DestroyCamera<D2>(EditorCamera<D2> &cam);
template void EditorScene::DestroyCamera<D3>(EditorCamera<D3> &cam);

template Context EditorScene::CreateContext<D2>();
template Context EditorScene::CreateContext<D3>();
template void EditorScene::DestroyContext<D2>(EditorContext<D2> &ctx);
template void EditorScene::DestroyContext<D3>(EditorContext<D3> &ctx);
} // namespace Engine
