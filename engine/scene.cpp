#include "scene.hpp"
#include "onyx/onyx.hpp"

namespace Engine
{
template <Dimension D> static void render(const SceneData &scene)
{
    scene.Registry.Each<DirLightComponent<D>, ContextComponent<D>>(
        [&](const DirLightComponent<D> &dlc, const ContextComponent<D> &context) {
            const Context rc = context.Context.Id;
            if (rc == NullHandle)
                return;

            Onyx::RenderContext<D> *ctx = scene.GetContexts<D>()[rc].Handle;
            ctx->DirectionalLight(dlc.Parameters);
        });
    scene.Registry.Each<PointLightComponent<D>, ContextComponent<D>>(
        [&](const PointLightComponent<D> &plc, const ContextComponent<D> &context) {
            const Context rc = context.Context.Id;
            if (rc == NullHandle)
                return;

            Onyx::RenderContext<D> *ctx = scene.GetContexts<D>()[rc].Handle;
            ctx->PointLight(plc.Parameters);
        });
    if constexpr (D == D3)
        scene.Registry.Each<SpotLightComponent, ContextComponent<D3>>(
            [&](const SpotLightComponent &slc, const ContextComponent<D3> &context) {
                const Context rc = context.Context.Id;
                if (rc == NullHandle)
                    return;

                Onyx::RenderContext<D3> *ctx = scene.GetContexts<D3>()[rc].Handle;
                ctx->SpotLight(slc.Parameters);
            });
    scene.Registry.Each<TransformComponent<D>, MeshComponent<D>, ContextComponent<D>>(
        [&](const TransformComponent<D> &transform, MeshComponent<D> &mesh, const ContextComponent<D> &context) {
            const Context rc = context.Context.Id;
            if (rc == NullHandle)
                return;

            Onyx::RenderContext<D> *ctx = scene.GetContexts<D>()[rc].Handle;
            ctx->FillColor(mesh.Color);
            const Onyx::Transform<D> &t = transform.Transform;

            if (mesh.Kind == MeshKind_Static)
                ctx->StaticMesh(mesh.StatMesh.Id, t.ComputeTransform());
            else
                mesh.VisitParam([&](const auto &params) {
                    ctx->ParametricMesh(mesh.ParamMesh, params, t.ComputeTransform(), mesh.Parameters.Flags);
                });
        });
}

void SceneData::Render() const
{
    render<D2>(*this);
    render<D3>(*this);
}

Entity SceneData::CreateEntity()
{
    const Entity e = Registry.CreateEntity();
#ifdef ONYX_IS_EDITOR
    Registry.AddComponent<NameComponent>(e, EDITOR_DEFAULT_NAME("Entity", e));
#endif
    return e;
}

#ifdef ONYX_IS_EDITOR
Identity<Viewport> SceneData::CreateViewport(const u32v2 &resolution)
#else
Identity<Viewport> SceneData::CreateViewport(const Onyx::OpenWindowSpecs &specs = {})
#endif
{
    const Viewport vp = Viewports.Insert();
    ViewportData &viewport = Viewports[vp];

    viewport.Id = Identity{vp};
#ifdef ONYX_IS_EDITOR
    viewport.Target = Onyx::CreateRenderTexture(resolution);
    viewport.Name = EDITOR_DEFAULT_NAME("Viewport", vp);
    viewport.Position = 0.f;
    viewport.Size = 1.f;
    viewport.Resolution = resolution;
    viewport.Aspect = f32(resolution[0]) / f32(resolution[1]);
#else
    viewport.Target = Onyx::OpenWindow(specs);
#endif

    return viewport.Id;
}

bool SceneData::DestroyViewport(const Viewport vp)
{
    if (!Viewports.Contains(vp))
        return false;
    ViewportData &viewport = Viewports[vp];
    // we do it "manually" cause we want to remove the refcounts of the cameras
    const TKit::StackArray<View> rvs2 = viewport.Views2.GetValidIds();
    for (const View rv : rvs2)
        DestroyView<D2>(viewport.Id.Id, rv);

    const TKit::StackArray<View> rvs3 = viewport.Views3.GetValidIds();
    for (const View rv : rvs3)
        DestroyView<D3>(viewport.Id.Id, rv);

    Onyx::DestroyRenderTexture(viewport.Target);
    Viewports.Remove(vp);
    return true;
}

#ifdef ONYX_IS_EDITOR
template <Dimension D>
Identity<View> SceneData::CreateView(ViewportData &viewport, const Entity e, const Identity<Camera> cam)
#else
template <Dimension D> Identity<View> SceneData::CreateView(ViewportData &viewport, const Entity e)
#endif
{

    TKit::TierHive<ViewData<D>, View> &rvs = viewport.GetViews<D>();
    const View rv = rvs.Insert();

    ViewData<D> &rview = rvs[rv];
    rview.Id = Identity{rv};
    rview.Viewport = viewport.Id;
    rview.EditorCamera = cam;
    // TODO(Isma): here, supply the uuid by grabbing the Identity component
    rview.EntityCamera = e;
#ifdef ONYX_IS_EDITOR
    EditorCamera<D> &camera = GetCameras<D>()[cam.Id];
    ++camera.RefCount;
    rview.Handle = viewport.Target->CreateRenderView<D>(camera.Handle);
    rview.Name = EDITOR_DEFAULT_NAME("View", rv);
#else
    // TODO(Isma): WONT COMPILE. put here the entity camera
    rview.Handle = viewport.Target->CreateRenderView<D>(camera.Handle);
#endif

    return rview.Id;
}
template <Dimension D> bool SceneData::DestroyView(const Viewport vp, const View rv)
{
    if (!Viewports.Contains(vp) || !Viewports[vp].GetViews<D>().Contains(rv))
        return false;
    ViewportData &viewport = Viewports[vp];
    ViewData<D> &rview = viewport.GetViews<D>()[rv];
    TKit::TierHive<ViewData<D>, View> &rvs = viewport.GetViews<D>();

    TKIT_ASSERT(rview.Viewport == viewport.Id);

#ifdef ONYX_IS_EDITOR
    EditorCamera<D> &cam = GetCameras<D>()[rview.EditorCamera.Id];
    // TODO(Isma): this is actually a condition when we play the scene
    TKIT_ASSERT(cam.Handle == rview.Handle->GetCamera(), "[ONYX][ENGINE] When destroying a render view, the camera "
                                                         "belonging to the camera index must be attached to the view");
    --cam.RefCount;
#endif
    viewport.Target->DestroyRenderView(rview.Handle);
    rvs.Remove(rv);
    return true;
}

#ifdef ONYX_IS_EDITOR
template <Dimension D> Identity<Camera> SceneData::CreateCamera()
{
    TKit::TierAllocator *tier = TKit::GetTier();
    TKit::TierHive<EditorCamera<D>, Camera> &cams = GetCameras<D>();
    const Camera cam = cams.Insert();

    EditorCamera<D> &camera = cams[cam];
    camera.Name = EDITOR_DEFAULT_NAME("Camera", cam);
    camera.Id = Identity{cam};
    camera.Handle = tier->Create<Onyx::Camera<D>>();
    camera.RefCount = 0;
    return camera.Id;
}
template <Dimension D> bool SceneData::DestroyCamera(const Camera cam)
{
    TKit::TierHive<EditorCamera<D>, Camera> &cams = GetCameras<D>();
    if (!cams.Contains(cam))
        return false;

    EditorCamera<D> &camera = cams[cam];
    TKit::TierAllocator *tier = TKit::GetTier();
    tier->Destroy(camera.Handle);
    cams.Remove(cam);
    return true;
}
#endif

template <Dimension D> Identity<Context> SceneData::CreateContext()
{
    TKit::TierHive<ContextData<D>, Context> &ctxs = GetContexts<D>();

    const Context ctx = ctxs.Insert();
    ContextData<D> &ectx = ctxs[ctx];
    ectx.Id = Identity{ctx};
    ectx.Handle = Onyx::CreateRenderContext<D>();
#ifdef ONYX_IS_EDITOR
    ectx.Name = EDITOR_DEFAULT_NAME("Context", ctx);
#endif

    return ectx.Id;
}

template <Dimension D> bool SceneData::DestroyContext(const Context rc)
{
    TKit::TierHive<ContextData<D>, Context> &ctxs = GetContexts<D>();
    if (!ctxs.Contains(rc))
        return false;
    ContextData<D> &ctx = ctxs[rc];

    Registry.Query<ContextComponent<D>>().Each([&](ContextComponent<D> &comp) {
        if (comp.Context == ctx.Id)
            comp.Context = NullIdentity;
    });

    Onyx::DestroyRenderContext(ctx.Handle);
    ctxs.Remove(rc);
    return true;
}

void SceneData::Destroy()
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

    for (const ContextData<D2> &ctx : Contexts2)
        Onyx::DestroyRenderContext(ctx.Handle);
    for (const ContextData<D3> &ctx : Contexts3)
        Onyx::DestroyRenderContext(ctx.Handle);

    Contexts2.Clear();
    Contexts3.Clear();
    Registry.Clear();
}

#ifdef ONYX_IS_EDITOR
template Identity<View> SceneData::CreateView<D2>(ViewportData &viewport, Entity e, Identity<Camera> cam);
template Identity<View> SceneData::CreateView<D3>(ViewportData &viewport, Entity e, Identity<Camera> cam);
#else
template Identity<View> SceneData::CreateView<D2>(ViewportData &viewport, Entity e);
template Identity<View> SceneData::CreateView<D3>(ViewportData &viewport, Entity e);
#endif
template bool SceneData::DestroyView<D2>(Viewport vp, View rv);
template bool SceneData::DestroyView<D3>(Viewport vp, View rv);

template Identity<Camera> SceneData::CreateCamera<D2>();
template Identity<Camera> SceneData::CreateCamera<D3>();

template bool SceneData::DestroyCamera<D2>(Camera cam);
template bool SceneData::DestroyCamera<D3>(Camera cam);

template Identity<Context> SceneData::CreateContext<D2>();
template Identity<Context> SceneData::CreateContext<D3>();

template bool SceneData::DestroyContext<D2>(Context ctx);
template bool SceneData::DestroyContext<D3>(Context ctx);

} // namespace Engine

#include "serialization.hpp"
#include "tkit/utils/defer.hpp"

namespace Engine
{
static bool forUndo()
{
    return t_IdentityContext.Mode == IdentityMode_Undo;
}

#ifdef ONYX_IS_EDITOR
template <Dimension D> static void serializeCamera(const EditorCamera<D> &cam, YamlNode node)
{
    node["Id"] << cam.Id;
    node["Name"] << cam.Name;
    node["RefCount"] << cam.RefCount;
    node["Camera"] << *cam.Handle;
}

template <Dimension D> static void serializeCameras(const SceneData &scene, const char *name, YamlNode root)
{
    const TKit::TierHive<EditorCamera<D>, Camera> &cams = scene.GetCameras<D>();
    YamlNode cameras;
    if (forUndo())
    {
        YamlNode camRoot = root[name];
        camRoot["Indices"] << cams.GetIndices();
        camRoot["Ids"] << cams.GetIds();
        cameras = camRoot["Cameras"];
    }
    else
        cameras = root[name];
    for (const EditorCamera<D> &cam : cams)
        serializeCamera(cam, cameras.Append());
}

template <Dimension D> static void serializeContext(const ContextData<D> &rc, const SceneData &scene, YamlNode node)
{
    node["Id"] << rc.Id;
    node["Name"] << rc.Name;
    node["Draw axes"] << rc.DrawAxes;

    for (const ViewportData &vp : scene.Viewports)
        for (const ViewData<D> &rv : vp.GetViews<D>())
            if (rc.Handle->HasTarget(rv.Handle))
            {
                YamlNode target = node["Targets"].Append();
                target["Viewport"] << vp.Id;
                target["View"] << rv.Id;
            }
    if (forUndo())
    {
        YamlNode entities = node["Target entities"];
        scene.Registry.Each<ContextComponent<D>>([&](const Entity e, const ContextComponent<D> &ctx) {
            if (ctx.Context == rc.Id)
                entities.Append(e);
        });
    }
}

template <Dimension D> static void serializeContexts(const SceneData &scene, const char *name, YamlNode root)
{
    const TKit::TierHive<ContextData<D>, Context> &rcs = scene.GetContexts<D>();
    YamlNode contexts;
    if (forUndo())
    {
        YamlNode ctxRoot = root[name];
        ctxRoot["Indices"] << rcs.GetIndices();
        ctxRoot["Ids"] << rcs.GetIds();
        contexts = ctxRoot["Contexts"];
    }
    else
        contexts = root[name];

    for (const ContextData<D> &rc : rcs)
        serializeContext(rc, scene, contexts.Append());
}

// scene is only needed in case we want to save the targets of such view. this is not needed when serializing whole
// scenes, as contexts already save who they are targeting, and when retrieved, they already restore that info. but if
// serializing and deserializing only a view (for example, with undo/redo) we want to recover the targets, and so we
// save them within the view. essentially, scene is provided when we are dealing with undo/redo operations, and serves
// as our forUndo bool
template <Dimension D> static void serializeView(const ViewData<D> &rv, YamlNode node, const SceneData *scene = nullptr)
{
    TKIT_ASSERT(bool(scene) == forUndo());
    node["Id"] << rv.Id;
    node["Name"] << rv.Name;
    node["Viewport"] << rv.Viewport;
    node["Viewport data"] << rv.Handle->GetViewport();
    node["Viewport sizing"] << rv.Handle->GetViewportSizing();
    node["Scissor data"] << rv.Handle->GetScissor();
    node["Scissor sizing"] << rv.Handle->GetScissorSizing();
    node["Editor camera"] << rv.EditorCamera;
    node["Clear color"] << rv.Handle->ClearColor;
    node["Flags"] << rv.Handle->GetFlags();
    if (scene)
    {
        YamlNode targetOf = node["Target of"];
        const TKit::TierHive<ContextData<D>, Context> &ctxs = scene->GetContexts<D>();
        for (const ContextData<D> &ctx : ctxs)
            if (ctx.Handle->HasTarget(rv.Handle))
                targetOf.Append(ctx.Id.Id);
    }
}

template <Dimension D>
static void serializeViews(const ViewportData &viewport, const char *name, YamlNode root,
                           const SceneData *scene = nullptr)
{
    TKIT_ASSERT(bool(scene) == forUndo());
    const TKit::TierHive<ViewData<D>, View> &rviews = viewport.GetViews<D>();
    YamlNode views;
    if (scene)
    {
        YamlNode viewsRoot = root[name];
        viewsRoot["Indices"] << rviews.GetIndices();
        viewsRoot["Ids"] << rviews.GetIds();
        views = viewsRoot["Views"];
    }
    else
        views = root[name];

    for (const ViewData<D> &rv : rviews)
        serializeView(rv, views.Append(), scene);
}

static void serializeViewport(const ViewportData &vp, YamlNode node, const SceneData *scene = nullptr)
{
    TKIT_ASSERT(bool(scene) == forUndo());
    node["Id"] << vp.Id;
    node["Name"] << vp.Name;
    node["Resolution"] << vp.Resolution;
    node["Aspect"] << vp.Aspect;
    node["Visible"] << vp.Visible;

    serializeViews<D2>(vp, "2D Views", node, scene);
    serializeViews<D3>(vp, "3D Views", node, scene);
}

static void serializeViewports(const SceneData &scene, YamlNode root)
{
    YamlNode viewports;
    if (forUndo())
    {
        YamlNode vpRoot = root["Viewports"];
        vpRoot["Indices"] << scene.Viewports.GetIndices();
        vpRoot["Ids"] << scene.Viewports.GetIds();
        viewports = vpRoot["Viewports"];
    }
    else
        viewports = root["Viewports"];
    for (const ViewportData &vp : scene.Viewports)
        serializeViewport(vp, viewports.Append(), forUndo() ? &scene : nullptr);
}

template <typename C>
static void serializeComponent(const TKit::Registry &r, const Entity e, const char *name, YamlNode root)
{
    const C *comp = r.GetComponent<C>(e);
    if (comp)
        root[name] << *comp;
}

static void serializeEntity(const Entity e, const TKit::Registry &r, YamlNode node)
{
    serializeComponent<NameComponent>(r, e, "NameComponent", node);

    serializeComponent<TransformComponent<D2>>(r, e, "TransformComponent2D", node);
    serializeComponent<TransformComponent<D3>>(r, e, "TransformComponent3D", node);

    serializeComponent<MeshComponent<D2>>(r, e, "MeshComponent2D", node);
    serializeComponent<MeshComponent<D3>>(r, e, "MeshComponent3D", node);

    serializeComponent<ContextComponent<D2>>(r, e, "ContextComponent2D", node);
    serializeComponent<ContextComponent<D3>>(r, e, "ContextComponent3D", node);
}

static void serializeEntities(const TKit::Registry &r, YamlNode root)
{
    YamlNode entities;
    if (forUndo())
    {
        YamlNode enttRoot = root["Entities"];
        enttRoot["Indices"] << r.GetEntityIndices();
        enttRoot["Ids"] << r.GetEntityIds();
        entities = enttRoot["Entities"];
    }
    else
        entities = root["Entities"];

    for (const Entity e : r.GetEntities())
        serializeEntity(e, r, entities.Append());
}

YamlTree SceneData::SerializeEntity(const Entity e) const
{
    YamlTree tree{};
    serializeEntity(e, Registry, tree.GetRoot());
    return tree;
}

YamlTree SceneData::SerializeViewport(const ViewportData &vp) const
{
    YamlTree tree{};
    serializeViewport(vp, tree.GetRoot(), this);
    return tree;
}

template <Dimension D> YamlTree SceneData::SerializeView(const ViewData<D> &rview) const
{
    YamlTree tree{};
    serializeView(rview, tree.GetRoot(), this);
    return tree;
}

template <Dimension D> YamlTree SceneData::SerializeCamera(const EditorCamera<D> &cam) const
{
    YamlTree tree{};
    serializeCamera(cam, tree.GetRoot());
    return tree;
}

template <Dimension D> YamlTree SceneData::SerializeContext(const ContextData<D> &ctx) const
{
    YamlTree tree{};
    serializeContext(ctx, *this, tree.GetRoot());
    return tree;
}

YamlTree SceneData::Serialize() const
{
    YamlTree tree{};
    YamlNode root = tree.GetRoot();
    root["Name"] << Name;

    serializeCameras<D2>(*this, "2D Cameras", root);
    serializeCameras<D3>(*this, "3D Cameras", root);

    serializeContexts<D2>(*this, "2D Contexts", root);
    serializeContexts<D3>(*this, "3D Contexts", root);

    serializeViewports(*this, root);
    serializeEntities(Registry, root);
    return tree;
}
Result<> SceneData::Serialize(const TKit::TierPath &dir) const
{
    IdentityScope idScope{{IdentityMode_Project}};
    const YamlTree tree = Serialize();
    const TKit::TierPath path = dir / TKit::StackString::Format("{}-{}.yaml", Name, Id);
    ONYX_CHECK_FILESYSTEM_ERROR(
        tree.ToFile(path),
        "[ONYX][ENGINE] Failed to save scene: Could not export the serialized scene to '{}' with error: {}", path,
        TKit::ToString(res.GetError()));
    return Result<>::Ok();
}
template YamlTree SceneData::SerializeView(const ViewData<D2> &rview) const;
template YamlTree SceneData::SerializeView(const ViewData<D3> &rview) const;

template YamlTree SceneData::SerializeCamera(const EditorCamera<D2> &cam) const;
template YamlTree SceneData::SerializeCamera(const EditorCamera<D3> &cam) const;

template YamlTree SceneData::SerializeContext(const ContextData<D2> &ctx) const;
template YamlTree SceneData::SerializeContext(const ContextData<D3> &ctx) const;
#endif

static bool isEmpty(const ConstYamlNode node, const char *cname)
{
    return !node.HasChild(cname) || (forUndo() && !node[cname].HasChild("Indices"));
}

#define ENGINE_TRY_READ_VALUE_INDICES_IDS(indName, idName, node, idType)                                               \
    ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackArray<u32>, indName, node, "Indices");                                    \
    ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackArray<idType>, idName, node, "Ids");                                      \
    TKIT_RETURN_IF_FAILED(checkHiveLayout(indName, idName, node));

template <typename Id>
ONYX_NO_DISCARD static Result<> checkHiveLayout(const TKit::StackArray<u32> &indices, const TKit::StackArray<Id> &ids,
                                                const ConstYamlNode node)
{
    ONYX_RETURN_ERROR_IF(indices.GetSize() != ids.GetSize(), Error_DeserializationFailed,
                         "'{}': 'Indices' has {} entries but 'Ids' has {}", TKit::YamlGeneratePath(node),
                         indices.GetSize(), ids.GetSize());
    for (u32 id = 0; id < indices.GetSize(); ++id)
    {
        ONYX_RETURN_ERROR_IF(indices[id] >= ids.GetSize() || u32(ids[indices[id]]) != id, Error_DeserializationFailed,
                             "'{}': 'Indices' and 'Ids' are inconsistent at id {} (file corrupted or "
                             "hand-edited?)",
                             TKit::YamlGeneratePath(node), id);
    }
    return Result<>::Ok();
}

#ifdef ONYX_IS_EDITOR
template <Dimension D>
ONYX_NO_DISCARD static Result<Identity<Camera>> deserializeCamera(SceneData &scene, const ConstYamlNode node)
{
    // we create it first so if this fails, scene doesnt attempt to destroy a null cam
    TKit::TierHive<EditorCamera<D>, Camera> &cams = scene.GetCameras<D>();
    TKit::TierAllocator *tier = TKit::GetTier();

    const Camera cam = cams.Insert();
    EditorCamera<D> &camera = cams[cam];

    camera.Handle = tier->Create<Onyx::Camera<D>>();
    ENGINE_TRY_READ_VALUE(camera.Id, node, "Id");
    ENGINE_TRY_READ_VALUE(camera.Name, node, "Name");
    ENGINE_TRY_READ_VALUE(camera.RefCount, node, "RefCount");
    ENGINE_TRY_READ_VALUE(*camera.Handle, node, "Camera");

    TKIT_ASSERT(cam == camera.Id.Id,
                "[ONYX][ENGINE] Camera recorded id ({}) differs from the one assigned at creation ({})", camera.Id,
                cam);
    return camera.Id;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeCameras(SceneData &scene, const char *name, const ConstYamlNode root)
{
    if (isEmpty(root, name))
        return Result<>::Ok();

    const ConstYamlNode camRoot = root[name];
    ConstYamlNode cameras;
    if (forUndo())
    {
        ENGINE_TRY_READ_VALUE_INDICES_IDS(indices, ids, camRoot, Camera);
        scene.GetCameras<D>() = TKit::TierHive<EditorCamera<D>, Camera>{indices, ids};

        if (!camRoot.HasChild("Cameras"))
            return Result<>::Ok();
        cameras = camRoot["Cameras"];
    }
    else
        cameras = camRoot;

    for (const ConstYamlNode node : cameras)
    {
        TKIT_RETURN_IF_FAILED(deserializeCamera<D>(scene, node));
    }

    return Result<>::Ok();
}
#endif

template <Dimension D>
ONYX_NO_DISCARD static Result<Identity<View>> deserializeView(SceneData &scene, const ConstYamlNode node)
{
    ENGINE_TRY_READ_VALUE_DECLARE(Identity<View>, rvId, node, "Id");
    ENGINE_TRY_READ_VALUE_DECLARE(Identity<Viewport>, vpId, node, "Viewport");
    ENGINE_TRY_READ_VALUE_DECLARE(Onyx::RenderViewFlags, flags, node, "Flags");
    ENGINE_TRY_READ_VALUE_DECLARE(Onyx::Viewport, vp, node, "Viewport data");
    ENGINE_TRY_READ_VALUE_DECLARE(Onyx::SizingPolicy, vpPol, node, "Viewport sizing");
    ENGINE_TRY_READ_VALUE_DECLARE(Onyx::Scissor, sc, node, "Scissor data");
    ENGINE_TRY_READ_VALUE_DECLARE(Onyx::SizingPolicy, scPol, node, "Scissor sizing");

#ifdef ONYX_IS_EDITOR
    ENGINE_TRY_READ_VALUE_DECLARE(Identity<Camera>, cam, node, "Editor camera");
    ENGINE_TRY_READ_VALUE_DECLARE(TKit::TierString, rname, node, "Name");
    ONYX_RETURN_ERROR_IF(!scene.GetCameras<D>().Contains(cam.Id), Error_DeserializationFailed,
                         "[ONYX][ENGINE] Failed to load scene: View '{}' at '{}' references {}D camera {}, which does "
                         "not exist in this scene",
                         rname, TKit::YamlGeneratePath(node), u32(D), cam);
#endif

    ViewportData &viewport = scene.Viewports[vpId.Id];
    TKit::TierHive<ViewData<D>, View> &rviews = viewport.GetViews<D>();
    const View rv = rviews.Insert();

    TKIT_ASSERT(rv == rvId.Id,
                "[ONYX][ENGINE] Render view recorded id ({}) differs from the one assigned at creation ({})", rvId, rv);

    TKIT_ASSERT(viewport.Id == vpId,
                "[ONYX][ENGINE] Render view recorded parent viewport ({}) differs from its actual parent id ({})", vpId,
                viewport.Id);

    ViewData<D> &rview = rviews[rv];
    rview.Id = rvId;
    rview.Viewport = vpId;
    // TODO(Isma): WONT COMPILE ON RUNTIME. put here the entity camera
    rview.Handle = viewport.Target->CreateRenderView<D>(scene.GetCameras<D>()[cam.Id].Handle, {.Flags = flags});
    //
    rview.Handle->SetViewport(vp, Onyx::SizingPolicy_Fixed);
    rview.Handle->SetScissor(sc, Onyx::SizingPolicy_Fixed);
    rview.Handle->SetViewportSizing(vpPol);
    rview.Handle->SetScissorSizing(scPol);
    rview.Name = rname;
    rview.EditorCamera = cam;

    ENGINE_TRY_READ_VALUE(rview.Handle->ClearColor, node, "Clear color");
    if (node.HasChild("Target of"))
    {
        const ConstYamlNode targetOf = node["Target of"];
        const TKit::TierHive<ContextData<D>, Context> &ctxs = scene.GetContexts<D>();
        for (const ConstYamlNode of : targetOf)
        {
            ENGINE_TRY_READ_VALUE_DECLARE(Context, rc, of);
            if (ctxs.Contains(rc))
                ctxs[rc].Handle->AddTarget(rview.Handle);
        }
    }

    return rview.Id;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeViews(SceneData &scene, ViewportData &viewport, const char *name,
                                                 const ConstYamlNode root)
{
    if (isEmpty(root, name))
        return Result<>::Ok();

    TKit::TierHive<ViewData<D>, View> &rviews = viewport.GetViews<D>();
    const ConstYamlNode viewsRoot = root[name];
    ConstYamlNode views;
    if (forUndo())
    {
        ENGINE_TRY_READ_VALUE_INDICES_IDS(indices, ids, viewsRoot, View);
        rviews = TKit::TierHive<ViewData<D>, View>{indices, ids};

        if (!viewsRoot.HasChild("Views"))
            return Result<>::Ok();
        views = viewsRoot["Views"];
    }
    else
        views = viewsRoot;

    for (const ConstYamlNode node : views)
    {
        TKIT_RETURN_IF_FAILED(deserializeView<D>(scene, node));
    }
    return Result<>::Ok();
}

ONYX_NO_DISCARD static Result<Identity<Viewport>> deserializeViewport(SceneData &scene, const ConstYamlNode node)
{
    ENGINE_TRY_READ_VALUE_DECLARE(u32v2, resolution, node, "Resolution");
    ENGINE_TRY_READ_VALUE_DECLARE(Identity<Viewport>, vpId, node, "Id");

    const Viewport vp = scene.Viewports.Insert();
    ViewportData &viewport = scene.Viewports[vp];

    TKIT_ASSERT(vp == vpId.Id,
                "[ONYX][ENGINE] Viewport recorded id ({}) differs from the one assigned at creation ({})", vpId, vp);

    viewport.Id = vpId;
#ifdef ONYX_IS_EDITOR
    viewport.Target = Onyx::CreateRenderTexture(resolution);
#else
    viewport.Target = Onyx::OpenWindow({.Window = {.ScreenSize = resolution}});
#endif
    viewport.Resolution = resolution;

#ifdef ONYX_IS_EDITOR
    ENGINE_TRY_READ_VALUE(viewport.Name, node, "Name");
    ENGINE_TRY_READ_VALUE(viewport.Aspect, node, "Aspect");
    ENGINE_TRY_READ_VALUE(viewport.Visible, node, "Visible");
#endif

    TKIT_RETURN_IF_FAILED(deserializeViews<D2>(scene, viewport, "2D Views", node));
    TKIT_RETURN_IF_FAILED(deserializeViews<D3>(scene, viewport, "3D Views", node));
    return viewport.Id;
}

ONYX_NO_DISCARD static Result<> deserializeViewports(SceneData &scene, const ConstYamlNode root)
{
    if (isEmpty(root, "Viewports"))
        return Result<>::Ok();

    const ConstYamlNode vpRoot = root["Viewports"];
    ConstYamlNode viewports;
    if (forUndo())
    {
        ENGINE_TRY_READ_VALUE_INDICES_IDS(indices, ids, vpRoot, Viewport);
        scene.Viewports = TKit::TierHive<ViewportData, Viewport>{indices, ids};
        if (!vpRoot.HasChild("Viewports"))
            return Result<>::Ok();
        viewports = vpRoot["Viewports"];
    }
    else
        viewports = vpRoot;

    for (const ConstYamlNode node : viewports)
    {
        TKIT_RETURN_IF_FAILED(deserializeViewport(scene, node));
    }
    return Result<>::Ok();
}

template <Dimension D>
ONYX_NO_DISCARD static Result<Identity<Context>> deserializeContext(SceneData &scene, const ConstYamlNode node)
{
    TKit::TierHive<ContextData<D>, Context> &ctxs = scene.GetContexts<D>();
    const Context rc = ctxs.Insert();
    ContextData<D> &ctx = ctxs[rc];

    ENGINE_TRY_READ_VALUE(ctx.Name, node, "Name");
    ENGINE_TRY_READ_VALUE(ctx.Id, node, "Id");
    ENGINE_TRY_READ_VALUE(ctx.DrawAxes, node, "Draw axes");

    TKIT_ASSERT(rc == ctx.Id.Id,
                "[ONYX][ENGINE] Render context recorded id ({}) differs from the one assigned at creation ({})", ctx.Id,
                rc);

    ctx.Handle = Onyx::CreateRenderContext<D>();
    TKIT_ERROR_DEFER_SCOPE();

    TKIT_ERROR_DEFER(Onyx::DestroyRenderContext(ctx.Handle));

    if (node.HasChild("Targets"))
        for (const ConstYamlNode target : node["Targets"])
        {
            ENGINE_TRY_READ_VALUE_DECLARE(Identity<Viewport>, vp, target, "Viewport");
            ENGINE_TRY_READ_VALUE_DECLARE(Identity<View>, rv, target, "View");

            const ViewportData *viewport = scene.Viewports.Get(vp.Id);
            ONYX_RETURN_ERROR_IF(!viewport, Error_DeserializationFailed,
                                 "[ONYX][ENGINE] Failed to load scene: '{}' targets viewport id "
                                 "{}, which does not exist in this scene",
                                 TKit::YamlGeneratePath(target), vp);

            const ViewData<D> *view = viewport->GetViews<D>().Get(rv.Id);
            ONYX_RETURN_ERROR_IF(!view, Error_DeserializationFailed,
                                 "[ONYX][ENGINE] Failed to load scene: '{}' targets {}D view id {} "
                                 "in viewport '{}', but that viewport has no such view",
                                 TKit::YamlGeneratePath(target), u32(D), rv, viewport->Name);

            ctx.Handle->AddTarget(view->Handle);
        }

    // TKIT_ASSERT(forUndo() == bool(node.HasChild("Target entities")));
    if (node.HasChild("Target entities"))
        for (const ConstYamlNode eNode : node["Target entities"])
        {
            ENGINE_TRY_READ_VALUE_DECLARE(Entity, e, eNode);
            ContextComponent<D> *ctxComp = scene.Registry.GetComponent<ContextComponent<D>>(e);
            if (ctxComp)
                ctxComp->Context = ctx.Id;
        }
    TKIT_ERROR_DEFER_COMMIT();
    return ctx.Id;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeContexts(SceneData &scene, const char *name, const ConstYamlNode root)
{
    if (isEmpty(root, name))
        return Result<>::Ok();

    const ConstYamlNode ctxRoot = root[name];
    ConstYamlNode contexts;
    if (forUndo())
    {
        ENGINE_TRY_READ_VALUE_INDICES_IDS(indices, ids, ctxRoot, Context);
        scene.GetContexts<D>() = TKit::TierHive<ContextData<D>, Context>{indices, ids};
        if (!ctxRoot.HasChild("Contexts"))
            return Result<>::Ok();
        contexts = ctxRoot["Contexts"];
    }
    else
        contexts = ctxRoot;

    for (const ConstYamlNode node : contexts)
    {
        TKIT_RETURN_IF_FAILED(deserializeContext<D>(scene, node));
    }
    return Result<>::Ok();
}

template <typename C>
ONYX_NO_DISCARD static Result<> deserializeComponent(const char *name, const ConstYamlNode node, const Entity e,
                                                     TKit::Registry &r)
{
    if (node.HasChild(name))
    {
        ENGINE_TRY_READ_VALUE_DECLARE(C, comp, node, name);
        r.AddComponent<C>(e, comp);
    }
    return Result<>::Ok();
}

ONYX_NO_DISCARD static Result<Entity> deserializeEntity(TKit::Registry &r, const ConstYamlNode node)
{
    const Entity e = r.CreateEntity();
    TKIT_RETURN_IF_FAILED(deserializeComponent<NameComponent>("NameComponent", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeComponent<TransformComponent<D2>>("TransformComponent2D", node, e, r));
    TKIT_RETURN_IF_FAILED(deserializeComponent<TransformComponent<D3>>("TransformComponent3D", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeComponent<MeshComponent<D2>>("MeshComponent2D", node, e, r));
    TKIT_RETURN_IF_FAILED(deserializeComponent<MeshComponent<D3>>("MeshComponent3D", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeComponent<ContextComponent<D2>>("ContextComponent2D", node, e, r));
    TKIT_RETURN_IF_FAILED(deserializeComponent<ContextComponent<D3>>("ContextComponent3D", node, e, r));

    return e;
}

ONYX_NO_DISCARD static Result<> deserializeEntities(SceneData &scene, const ConstYamlNode root)
{
    if (isEmpty(root, "Entities"))
        return Result<>::Ok();

    TKit::Registry &r = scene.Registry;
    const ConstYamlNode enttRoot = root["Entities"];
    ConstYamlNode entities;

    if (forUndo())
    {
        ENGINE_TRY_READ_VALUE_INDICES_IDS(entIdxs, entIds, enttRoot, Entity);
        r.EstablishEntityIndicesAndIds(entIdxs, entIds);
        if (!enttRoot.HasChild("Entities"))
            return Result<>::Ok();
        entities = enttRoot["Entities"];
    }
    else
        entities = enttRoot;

    for (const ConstYamlNode entity : entities)
    {
        TKIT_RETURN_IF_FAILED(deserializeEntity(r, entity));
    }
    return Result<>::Ok();
}

Result<Entity> SceneData::DeserializeEntity(const YamlTree &tree)
{
    return deserializeEntity(Registry, tree.GetRoot());
}
Result<Identity<Viewport>> SceneData::DeserializeViewport(const YamlTree &tree)
{
    return deserializeViewport(*this, tree.GetRoot());
}
template <Dimension D> Result<Identity<View>> SceneData::DeserializeView(const YamlTree &tree)
{
    return deserializeView<D>(*this, tree.GetRoot());
}
template <Dimension D> Result<Identity<Camera>> SceneData::DeserializeCamera(const YamlTree &tree)
{
    return deserializeCamera<D>(*this, tree.GetRoot());
}
template <Dimension D> Result<Identity<Context>> SceneData::DeserializeContext(const YamlTree &tree)
{
    return deserializeContext<D>(*this, tree.GetRoot());
}

Result<SceneData> SceneData::Deserialize(const YamlTree &tree)
{
    const ConstYamlNode root = tree.GetRoot();

    SceneData scene{};
    TKit::Registry &r = scene.Registry;
    r.RegisterComponents(AllComponents{});

    TKIT_ERROR_DEFER_SCOPE();
    TKIT_ERROR_DEFER(scene.Destroy());

    TKIT_RETURN_IF_FAILED(deserializeCameras<D2>(scene, "2D Cameras", root));
    TKIT_RETURN_IF_FAILED(deserializeCameras<D3>(scene, "3D Cameras", root));

    TKIT_RETURN_IF_FAILED(deserializeViewports(scene, root));

    TKIT_RETURN_IF_FAILED(deserializeContexts<D2>(scene, "2D Contexts", root));
    TKIT_RETURN_IF_FAILED(deserializeContexts<D3>(scene, "3D Contexts", root));

    TKIT_RETURN_IF_FAILED(deserializeEntities(scene, root));

    ENGINE_TRY_READ_VALUE(scene.Name, root, "Name");
    TKIT_ERROR_DEFER_COMMIT();
    return scene;
}

ONYX_NO_DISCARD static Result<> resolveId(const ConstYamlNode node, UuidMap &umap, Handle &hnd)
{
    ENGINE_TRY_READ_VALUE_DECLARE(Uuid, id, node, "Id");
    umap.Insert(id, hnd);
    hnd.Value++;
    return Result<>::Ok();
}

ONYX_NO_DISCARD static Result<> resolveIds(const ConstYamlNode root, const char *name, UuidMap &umap)
{
    if (!root.HasChild(name))
        return Result<>::Ok();

    const ConstYamlNode node = root[name];
    Handle hnd{};
    hnd.Value = 0;
    for (const ConstYamlNode cnode : node)
        if (cnode.HasChild("Id"))
        {
            TKIT_RETURN_IF_FAILED(resolveId(cnode, umap, hnd));
        }
    return Result<>::Ok();
}

Result<SceneData> SceneData::Deserialize(const TKit::TierPath &path, AssetRegistry &assets)
{
    UuidMap umap{};
    IdentityScope idScope{{IdentityMode_Project, &umap, &assets}};

    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(path, "[ONYX][ENGINE] Scene file '{}' does not exist",
                                       "[ONYX][ENGINE] Expected a scene file at '{}', but found a directory");

    const auto res = YamlTree::FromFile(path);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][ENGINE] Failed to load scene: Could not deserialize scene at '{}' with error: {}",
                         path, res.GetError());

    const YamlTree &tree = *res;
    const ConstYamlNode root = tree.GetRoot();

#ifdef ONYX_IS_EDITOR
    TKIT_RETURN_IF_FAILED(resolveIds(root, "2D Cameras", umap));
    TKIT_RETURN_IF_FAILED(resolveIds(root, "3D Cameras", umap));
#endif

    TKIT_RETURN_IF_FAILED(resolveIds(root, "Viewports", umap));

    TKIT_RETURN_IF_FAILED(resolveIds(root, "2D Contexts", umap));
    TKIT_RETURN_IF_FAILED(resolveIds(root, "3D Contexts", umap));

    if (root.HasChild("Viewports"))
        for (const ConstYamlNode vp : root["Viewports"])
        {
            TKIT_RETURN_IF_FAILED(resolveIds(vp, "2D Views", umap));
            TKIT_RETURN_IF_FAILED(resolveIds(vp, "3D Views", umap));
        }

    // missing entities

    return Deserialize(tree);
}

template Result<Identity<View>> SceneData::DeserializeView<D2>(const YamlTree &tree);
template Result<Identity<View>> SceneData::DeserializeView<D3>(const YamlTree &tree);

template Result<Identity<Camera>> SceneData::DeserializeCamera<D2>(const YamlTree &tree);
template Result<Identity<Camera>> SceneData::DeserializeCamera<D3>(const YamlTree &tree);

template Result<Identity<Context>> SceneData::DeserializeContext<D2>(const YamlTree &tree);
template Result<Identity<Context>> SceneData::DeserializeContext<D3>(const YamlTree &tree);
} // namespace Engine
