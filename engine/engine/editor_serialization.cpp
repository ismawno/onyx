#include "editor_scene.hpp"
#include "editor_project.hpp"
#include "onyx/onyx.hpp"
#include "tkit/preprocessor/utils.hpp"
#include "tkit/utils/defer.hpp"
#include "tkit/serialization/yaml/codec.hpp"
#include "tkit/serialization/yaml/container.hpp"
#include "tkit/serialization/yaml/tensor.hpp"
#include "tkit/serialization/yaml/quaternion.hpp"
#include "tkit/serialization/yaml/include/onyx/transform.hpp"
#include "tkit/serialization/yaml/include/onyx/camera.hpp"
#include "tkit/serialization/yaml/include/onyx/view.hpp"
#include "tkit/serialization/yaml/engine/components.hpp"
#include "tkit/serialization/yaml/engine/engine.hpp"

#define EDITOR_CHECK_HAS_CHILD(node, child)                                                                            \
    ONYX_RETURN_ERROR_IF(!node.HasChild(child), Onyx::Error_DeserializationFailed,                                     \
                         "[ONYX][EDITOR] Failed to load scene: '{}' is missing required key '{}'",                     \
                         TKit::YamlGeneratePath(node), child)

// #define EDITOR_TRY_READ(varname, node, child, errtype) node[child].Read(varname)
#define EDITOR_TRY_READ(varname, ...) TKIT_RETURN_IF_FAILED(readYamlChild(__VA_ARGS__, varname, #varname))

#define EDITOR_TRY_READ_DECLARE(type, varname, ...)                                                                    \
    type varname;                                                                                                      \
    EDITOR_TRY_READ(varname, __VA_ARGS__)

#define EDITOR_TRY_READ_INDICES_IDS(indName, idName, node)                                                             \
    EDITOR_TRY_READ_DECLARE(TKit::StackArray<u32>, indName, node, "Indices");                                          \
    EDITOR_TRY_READ_DECLARE(TKit::StackArray<u32>, idName, node, "Ids");                                               \
    TKIT_RETURN_IF_FAILED(checkHiveLayout(indName, idName, node));

namespace Engine
{
template <typename T>
ONYX_NO_DISCARD static Result<> readYamlChild(const TKit::ConstYamlNode node, T &out, const char *what)
{
    const auto res = node.TryRead(out);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load scene: Could not read '{}' (into {}): got {} - {}",
                         TKit::YamlGeneratePath(node), what, TKit::YamlDescribeNode(node), res.GetError().Message);
    return Result<>::Ok();
}
template <typename T>
ONYX_NO_DISCARD static Result<> readYamlChild(const TKit::ConstYamlNode node, const char *key, T &out, const char *what)
{
    EDITOR_CHECK_HAS_CHILD(node, key);
    return readYamlChild(node[key], out, what);
}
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

template <Dimension D> static void serializeCamera(const EditorCamera<D> &cam, YamlNode node)
{
    node["Id"] << cam.Id;
    node["Name"] << cam.Name;
    node["Scene"] << cam.Scene;
    node["RefCount"] << cam.RefCount;
    node["Camera"] << *cam.Handle;
    node["Scene"] << cam.Scene;
}

template <Dimension D> static void serializeCameras(const EditorScene &scene, const char *name, YamlNode root)
{
    YamlNode cameras = root[name];
    const TKit::TierHive<EditorCamera<D>> &cams = scene.GetCameras<D>();
    cameras["Indices"] << cams.GetIndices();
    cameras["Ids"] << cams.GetIds();
    for (const EditorCamera<D> &cam : cams)
        serializeCamera(cam, cameras["Cameras"].Append());
}

template <Dimension D>
static void serializeContext(const EditorContext<D> &rc, const EditorScene &scene, YamlNode node,
                             const bool includeTargetEntities = false)
{
    node["Id"] << rc.Id;
    node["Name"] << rc.Name;
    node["Scene"] << rc.Scene;
    node["Draw axes"] << rc.DrawAxes;
    node["Scene"] << rc.Scene;

    for (const Viewport vp : scene.Viewports.GetValidIds())
        for (const RenderView rv : scene.Viewports[vp].GetViews<D>().GetValidIds())
            if (rc.Handle->HasTarget(scene.Viewports[vp].GetViews<D>()[rv].Handle))
            {
                YamlNode target = node["Targets"].Append();
                target["Viewport"] << vp;
                target["View"] << rv;
            }
    if (includeTargetEntities)
    {
        YamlNode entities = node["Target entities"];
        scene.Registry.Each<RenderContextComponent<D>>([&](const Entity e, const RenderContextComponent<D> &ctx) {
            if (ctx.Context == rc.Handle)
                entities.Append(e);
        });
    }
}

template <Dimension D> static void serializeContexts(const EditorScene &scene, const char *name, YamlNode root)
{
    YamlNode contexts = root[name];
    const TKit::TierHive<EditorContext<D>> &rcs = scene.GetContexts<D>();
    contexts["Indices"] << rcs.GetIndices();
    contexts["Ids"] << rcs.GetIds();
    for (const EditorContext<D> &rc : rcs)
        serializeContext(rc, scene, contexts["Contexts"].Append());
}

// scene is only needed in case we want to save the targets of such view. this is not needed when serializing whole
// scenes, as contexts already save who they are targeting, and when retrieved, they already restore that info. but if
// serializing and deserializing only a view (for example, with undo/redo) we want to recover the targets, and so we
// save them within the view
template <Dimension D> static void serializeView(const EditorView<D> &rv, YamlNode node, const EditorScene *scene)
{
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
        YamlNode targetOf = node["Target Of"];
        const TKit::TierHive<EditorContext<D>> &ctxs = scene->GetContexts<D>();
        for (const EditorContext<D> &ctx : ctxs)
            if (ctx.Handle->HasTarget(rv.Handle))
                targetOf.Append(ctx.Id);
    }
}

template <Dimension D>
static void serializeViews(const EditorViewport &viewport, const char *name, YamlNode root, const EditorScene *scene)
{
    YamlNode views = root[name];
    const TKit::TierHive<EditorView<D>> &rviews = viewport.GetViews<D>();
    views["Indices"] << rviews.GetIndices();
    views["Ids"] << rviews.GetIds();
    for (const EditorView<D> &rv : rviews)
        serializeView(rv, views["Views"].Append(), scene);
}

static void serializeViewport(const EditorViewport &vp, YamlNode node, const EditorScene *scene = nullptr)
{
    node["Id"] << vp.Id;
    node["Scene"] << vp.Scene;
    node["Name"] << vp.Name;
    node["Resolution"] << vp.Resolution;
    node["Aspect"] << vp.Aspect;
    node["Visible"] << vp.Visible;

    serializeViews<D2>(vp, "2D Views", node, scene);
    serializeViews<D3>(vp, "3D Views", node, scene);
}

static void serializeViewports(const EditorScene &scene, YamlNode root)
{
    YamlNode viewports = root["Viewports"];
    viewports["Indices"] << scene.Viewports.GetIndices();
    viewports["Ids"] << scene.Viewports.GetIds();
    for (const EditorViewport &vp : scene.Viewports)
        serializeViewport(vp, viewports["Viewports"].Append());
}

template <typename C>
static void serializeComponent(const TKit::Registry &r, const Entity e, const char *name, YamlNode root)
{
    const C *comp = r.GetComponent<C>(e);
    if (comp)
        root[name] << *comp;
}
template <Dimension D>
static void serializeRenderContextComponent(const EditorScene &scene, const Entity e, const char *name, YamlNode root)
{
    const RenderContextComponent<D> *comp = scene.Registry.GetComponent<RenderContextComponent<D>>(e);
    if (comp)
        root[name] << scene.FindContextInsertionIndex(comp->Context);
}

static void serializeEntity(const Entity e, const EditorScene &scene, YamlNode node)
{
    const TKit::Registry &r = scene.Registry;
    serializeComponent<NameComponent>(r, e, "NameComponent", node);

    serializeComponent<TransformComponent<D2>>(r, e, "TransformComponent2D", node);
    serializeComponent<TransformComponent<D3>>(r, e, "TransformComponent3D", node);

    serializeComponent<StaticMeshComponent<D2>>(r, e, "StaticMeshComponent2D", node);
    serializeComponent<StaticMeshComponent<D3>>(r, e, "StaticMeshComponent3D", node);

    serializeRenderContextComponent<D2>(scene, e, "RenderContextComponent2D", node);
    serializeRenderContextComponent<D3>(scene, e, "RenderContextComponent3D", node);
}

static void serializeEntities(const EditorScene &scene, YamlNode root)
{
    const TKit::Registry &r = scene.Registry;
    YamlNode entities = root["Entities"];
    entities["Indices"] << r.GetEntityIndices();
    entities["Ids"] << r.GetEntityIds();

    for (const Entity e : r.GetEntities())
        serializeEntity(e, scene, entities["Entities"].Append());
}

YamlTree EditorScene::SerializeEntity(const Entity e) const
{
    YamlTree tree{};
    serializeEntity(e, *this, tree.GetRoot());
    return tree;
}

YamlTree EditorScene::SerializeViewport(const EditorViewport &vp) const
{
    YamlTree tree{};
    serializeViewport(vp, tree.GetRoot(), this);
    return tree;
}

template <Dimension D> YamlTree EditorScene::SerializeRenderView(const EditorView<D> &rview) const
{
    YamlTree tree{};
    serializeView(rview, tree.GetRoot(), this);
    return tree;
}

template <Dimension D> YamlTree EditorScene::SerializeCamera(const EditorCamera<D> &cam) const
{
    YamlTree tree{};
    serializeCamera(cam, tree.GetRoot());
    return tree;
}

template <Dimension D> YamlTree EditorScene::SerializeRenderContext(const EditorContext<D> &ctx) const
{
    YamlTree tree{};
    serializeContext(ctx, *this, tree.GetRoot(), true);
    return tree;
}

YamlTree EditorScene::Serialize() const
{
    YamlTree tree{};
    YamlNode root = tree.GetRoot();
    root["Name"] << Name;

    serializeCameras<D2>(*this, "2D Cameras", root);
    serializeCameras<D3>(*this, "3D Cameras", root);

    serializeContexts<D2>(*this, "2D Contexts", root);
    serializeContexts<D3>(*this, "3D Contexts", root);

    serializeViewports(*this, root);
    serializeEntities(*this, root);
    return tree;
}
Result<> EditorScene::Serialize(const TKit::TierPath &path) const
{
    const YamlTree tree = Serialize();
    ONYX_CHECK_FILESYSTEM_ERROR(
        tree.ToFile(path),
        "[ONYX][EDITOR] Failed to save scene: Could not export the serialized scene to '{}' with error: {}", path,
        TKit::ToString(res.GetError()));
    return Result<>::Ok();
}

template <Dimension D>
ONYX_NO_DISCARD static Result<Camera> deserializeCamera(EditorScene &scene, const ConstYamlNode node)
{
    // we create it first so if this fails, scene doesnt attempt to destroy a null cam
    TKit::TierHive<EditorCamera<D>> &cams = scene.GetCameras<D>();
    TKit::TierAllocator *tier = TKit::GetTier();

    const Camera cam = cams.Insert();
    EditorCamera<D> &camera = cams[cam];

    camera.Handle = tier->Create<Onyx::Camera<D>>();
    EDITOR_TRY_READ(camera.Name, node, "Name");
    EDITOR_TRY_READ(camera.Scene, node, "Scene");
    EDITOR_TRY_READ(camera.RefCount, node, "RefCount");
    EDITOR_TRY_READ(*camera.Handle, node, "Camera");
    EDITOR_TRY_READ(camera.Scene, node, "Scene");

    TKIT_ASSERT(cam == camera.Id,
                "[ONYX][EDITOR] Camera recorded id ({}) differs from the one assigned at creation ({})", camera.Id,
                cam);
    TKIT_ASSERT(scene.Id == camera.Scene,
                "[ONYX][EDITOR] Camera recorded parent scene ({}) differs from the actual parent scene ({})", camera.Id,
                scene.Id);
    return cam;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeCameras(EditorScene &scene, const char *name, const ConstYamlNode root)
{
    if (!root.HasChild(name) || !root[name].HasChild("Indices"))
        return Result<>::Ok();

    const ConstYamlNode cameras = root[name];

    EDITOR_TRY_READ_INDICES_IDS(indices, ids, cameras);
    scene.GetCameras<D>() = TKit::TierHive<EditorCamera<D>>{indices, ids};
    for (const ConstYamlNode node : cameras["Cameras"])
    {
        TKIT_RETURN_IF_FAILED(deserializeCamera<D>(scene, node));
    }

    return Result<>::Ok();
}

template <Dimension D>
ONYX_NO_DISCARD static Result<RenderView> deserializeView(EditorScene &scene, const ConstYamlNode node)
{
    EDITOR_TRY_READ_DECLARE(Camera, cam, node, "Editor camera");
    EDITOR_TRY_READ_DECLARE(RenderView, rvId, node, "Id");
    EDITOR_TRY_READ_DECLARE(Viewport, vpId, node, "Viewport");
    EDITOR_TRY_READ_DECLARE(Onyx::RenderViewFlags, flags, node, "Flags");
    EDITOR_TRY_READ_DECLARE(Onyx::Viewport, vp, node, "Viewport data");
    EDITOR_TRY_READ_DECLARE(Onyx::SizingPolicy, vpPol, node, "Viewport sizing");
    EDITOR_TRY_READ_DECLARE(Onyx::Scissor, sc, node, "Scissor data");
    EDITOR_TRY_READ_DECLARE(Onyx::SizingPolicy, scPol, node, "Scissor sizing");
    EDITOR_TRY_READ_DECLARE(TKit::TierString, rname, node, "Name");

    ONYX_RETURN_ERROR_IF(cam >= scene.GetCameras<D>().GetSize(), Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load scene: View '{}' at '{}' uses {}D camera "
                         "index {}, but the scene only has {} {}D cameras",
                         rname, TKit::YamlGeneratePath(node), u32(D), cam, scene.GetCameras<D>().GetSize(), u32(D));

    EditorViewport &viewport = scene.Viewports[vpId];
    TKit::TierHive<EditorView<D>> &rviews = viewport.GetViews<D>();
    const RenderView rv = rviews.Insert();
    TKIT_ASSERT(rv == rvId,
                "[ONYX][EDITOR] Render view recorded id ({}) differs from the one assigned at creation ({})", rvId, rv);
    TKIT_ASSERT(viewport.Id == vpId,
                "[ONYX][EDITOR] Render view recorded parent viewport ({}) differs from its actual parent id ({})", vpId,
                viewport.Id);
    EditorView<D> &rview = rviews[rv];

    rview.Viewport = vpId;
    rview.Handle = viewport.Target->CreateRenderView<D>(scene.GetCameras<D>()[cam].Handle, {.Flags = flags});
    rview.Handle->SetViewport(vp, Onyx::SizingPolicy_Fixed);
    rview.Handle->SetScissor(sc, Onyx::SizingPolicy_Fixed);
    rview.Handle->SetViewportSizing(vpPol);
    rview.Handle->SetScissorSizing(scPol);
    rview.Name = rname;
    rview.EditorCamera = cam;

    EDITOR_TRY_READ(rview.Handle->ClearColor, node, "Clear color");
    if (node.HasChild("Target Of"))
    {
        const ConstYamlNode targetOf = node["Target Of"];
        const TKit::TierHive<EditorContext<D>> &ctxs = scene.GetContexts<D>();
        for (const ConstYamlNode of : targetOf)
        {
            EDITOR_TRY_READ_DECLARE(RenderContext, rc, of);
            if (ctxs.Contains(rc))
                ctxs[rc].Handle->AddTarget(rview.Handle);
        }
    }

    return rv;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeViews(EditorScene &scene, EditorViewport &viewport, const char *name,
                                                 const ConstYamlNode root)
{
    if (!root.HasChild(name) || !root[name].HasChild("Indices"))
        return Result<>::Ok();

    const ConstYamlNode views = root[name];
    EDITOR_TRY_READ_INDICES_IDS(indices, ids, views);

    TKit::TierHive<EditorView<D>> &rviews = viewport.GetViews<D>();
    rviews = TKit::TierHive<EditorView<D>>{indices, ids};

    if (views.HasChild("Views"))
        for (const ConstYamlNode node : views["Views"])
        {
            TKIT_RETURN_IF_FAILED(deserializeView<D>(scene, node));
        }
    return Result<>::Ok();
}

ONYX_NO_DISCARD static Result<Viewport> deserializeViewport(EditorScene &scene, const ConstYamlNode node)
{
    EDITOR_TRY_READ_DECLARE(u32v2, resolution, node, "Resolution");
    EDITOR_TRY_READ_DECLARE(Viewport, vpId, node, "Id");
    EDITOR_TRY_READ_DECLARE(Scene, scId, node, "Scene");

    const Viewport vp = scene.Viewports.Insert();
    EditorViewport &viewport = scene.Viewports[vp];

    TKIT_ASSERT(vp == vpId, "[ONYX][EDITOR] Viewport recorded id ({}) differs from the one assigned at creation ({})",
                vpId, vp);
    TKIT_ASSERT(scene.Id == scId,
                "[ONYX][EDITOR] Viewport recorded parent scene ({}) differs from its actual parent ({})", scId,
                scene.Id);

    viewport.Scene = scId;
    viewport.Target = Onyx::CreateRenderTexture(resolution);
    viewport.Resolution = resolution;

    EDITOR_TRY_READ(viewport.Name, node, "Name");
    EDITOR_TRY_READ(viewport.Aspect, node, "Aspect");
    EDITOR_TRY_READ(viewport.Visible, node, "Visible");

    TKIT_RETURN_IF_FAILED(deserializeViews<D2>(scene, viewport, "2D Views", node));
    TKIT_RETURN_IF_FAILED(deserializeViews<D3>(scene, viewport, "3D Views", node));
    return vp;
}

ONYX_NO_DISCARD static Result<> deserializeViewports(EditorScene &scene, const ConstYamlNode root)
{
    if (!root.HasChild("Viewports") || !root["Viewports"].HasChild("Indices"))
        return Result<>::Ok();

    const ConstYamlNode viewports = root["Viewports"];
    EDITOR_TRY_READ_INDICES_IDS(indices, ids, viewports);

    scene.Viewports = TKit::TierHive<EditorViewport>{indices, ids};
    if (viewports.HasChild("Viewports"))
        for (const ConstYamlNode node : viewports["Viewports"])
        {
            TKIT_RETURN_IF_FAILED(deserializeViewport(scene, node));
        }
    return Result<>::Ok();
}

template <Dimension D>
ONYX_NO_DISCARD static Result<RenderContext> deserializeContext(EditorScene &scene, const ConstYamlNode node)
{
    TKit::TierHive<EditorContext<D>> &ctxs = scene.GetContexts<D>();
    const RenderContext rc = ctxs.Insert();
    EditorContext<D> &ctx = ctxs[rc];

    EDITOR_TRY_READ(ctx.Name, node, "Name");
    EDITOR_TRY_READ(ctx.Id, node, "Id");
    EDITOR_TRY_READ(ctx.Scene, node, "Scene");
    EDITOR_TRY_READ(ctx.DrawAxes, node, "Draw axes");
    EDITOR_TRY_READ(ctx.Scene, node, "Scene");

    TKIT_ASSERT(rc == ctx.Id,
                "[ONYX][EDITOR] Render context recorded id ({}) differs from the one assigned at creation ({})", ctx.Id,
                rc);
    TKIT_ASSERT(scene.Id == ctx.Scene,
                "[ONYX][EDITOR] Render context recorded parent scene ({}) differs from the actual parent scene ({})",
                ctx.Id, scene.Id);

    ctx.Handle = Onyx::CreateRenderContext<D>();
    TKIT_ERROR_DEFER_SCOPE();

    TKIT_ERROR_DEFER(Onyx::DestroyRenderContext(ctx.Handle));
    if (node.HasChild("Targets"))
        for (const ConstYamlNode target : node["Targets"])
        {
            EDITOR_TRY_READ_DECLARE(Viewport, vp, target, "Viewport");
            EDITOR_TRY_READ_DECLARE(RenderView, rv, target, "View");

            const EditorViewport *viewport = scene.Viewports.Get(vp);
            ONYX_RETURN_ERROR_IF(!viewport, Error_DeserializationFailed,
                                 "[ONYX][EDITOR] Failed to load scene: '{}' targets viewport id "
                                 "{}, which does not exist in this scene",
                                 TKit::YamlGeneratePath(target), vp);

            const EditorView<D> *view = viewport->GetViews<D>().Get(rv);
            ONYX_RETURN_ERROR_IF(!view, Error_DeserializationFailed,
                                 "[ONYX][EDITOR] Failed to load scene: '{}' targets {}D view id {} "
                                 "in viewport '{}', but that viewport has no such view",
                                 TKit::YamlGeneratePath(target), u32(D), rv, viewport->Name);

            ctx.Handle->AddTarget(view->Handle);
        }
    if (node.HasChild("Target entities"))
        for (const ConstYamlNode eNode : node["Target entities"])
        {
            EDITOR_TRY_READ_DECLARE(Entity, e, eNode);
            RenderContextComponent<D> *ctxComp = scene.Registry.GetComponent<RenderContextComponent<D>>(e);
            if (ctxComp)
                ctxComp->Context = ctx.Handle;
        }
    TKIT_ERROR_DEFER_COMMIT();
    return rc;
}

template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeContexts(EditorScene &scene, const char *name, const ConstYamlNode root)
{
    if (!root.HasChild(name) || !root[name].HasChild("Indices"))
        return Result<>::Ok();

    const ConstYamlNode contexts = root[name];
    EDITOR_TRY_READ_INDICES_IDS(indices, ids, contexts);

    scene.GetContexts<D>() = TKit::TierHive<EditorContext<D>>{indices, ids};
    if (contexts.HasChild("Contexts"))
        for (const ConstYamlNode node : contexts["Contexts"])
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
        EDITOR_TRY_READ_DECLARE(C, comp, node, name);
        r.AddComponent<C>(e, comp);
    }
    return Result<>::Ok();
}
template <Dimension D>
ONYX_NO_DISCARD static Result<> deserializeRenderContextComponent(const char *name, const ConstYamlNode node,
                                                                  const Entity e, EditorScene &scene)
{
    if (node.HasChild(name))
    {
        EDITOR_TRY_READ_DECLARE(u32, idx, node, name);
        scene.Registry.AddComponent<RenderContextComponent<D>>(
            e, idx != TKIT_U32_MAX ? scene.GetContexts<D>().AtByIndex(idx).Handle : nullptr);
    }
    return Result<>::Ok();
}

ONYX_NO_DISCARD static Result<Entity> deserializeEntity(EditorScene &scene, const ConstYamlNode node)
{
    const Entity e = scene.Registry.CreateEntity();
    TKit::Registry &r = scene.Registry;
    TKIT_RETURN_IF_FAILED(deserializeComponent<NameComponent>("NameComponent", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeComponent<TransformComponent<D2>>("TransformComponent2D", node, e, r));
    TKIT_RETURN_IF_FAILED(deserializeComponent<TransformComponent<D3>>("TransformComponent3D", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeComponent<StaticMeshComponent<D2>>("StaticMeshComponent2D", node, e, r));
    TKIT_RETURN_IF_FAILED(deserializeComponent<StaticMeshComponent<D3>>("StaticMeshComponent3D", node, e, r));

    TKIT_RETURN_IF_FAILED(deserializeRenderContextComponent<D2>("RenderContextComponent2D", node, e, scene));
    TKIT_RETURN_IF_FAILED(deserializeRenderContextComponent<D3>("RenderContextComponent3D", node, e, scene));

    return e;
}

ONYX_NO_DISCARD static Result<> deserializeEntities(EditorScene &scene, const ConstYamlNode root)
{
    if (!root.HasChild("Entities") || !root["Entities"].HasChild("Indices"))
        return Result<>::Ok();

    TKit::Registry &r = scene.Registry;
    const ConstYamlNode entities = root["Entities"];

    EDITOR_TRY_READ_INDICES_IDS(entIdxs, entIds, entities);

    r.EstablishEntityIndicesAndIds(entIdxs, entIds);
    for (const ConstYamlNode entity : entities["Entities"])
    {
        TKIT_RETURN_IF_FAILED(deserializeEntity(scene, entity));
    }
    return Result<>::Ok();
}

Result<Entity> EditorScene::DeserializeEntity(const YamlTree &tree)
{
    return deserializeEntity(*this, tree.GetRoot());
}
Result<Viewport> EditorScene::DeserializeViewport(const YamlTree &tree)
{
    return deserializeViewport(*this, tree.GetRoot());
}
template <Dimension D> Result<RenderView> EditorScene::DeserializeRenderView(const YamlTree &tree)
{
    return deserializeView<D>(*this, tree.GetRoot());
}
template <Dimension D> Result<EditorCamera<D> *> EditorScene::DeserializeCamera(const YamlTree &tree)
{
    return deserializeCamera<D>(*this, tree.GetRoot());
}
template <Dimension D> Result<RenderContext> EditorScene::DeserializeRenderContext(const YamlTree &tree)
{
    return deserializeContext<D>(*this, tree.GetRoot());
}

Result<EditorScene> EditorScene::Deserialize(const TKit::TierPath &path)
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(path, "[ONYX][EDITOR] Scene file '{}' does not exist",
                                       "[ONYX][EDITOR] Expected a scene file at '{}', but found a directory");

    const auto res = YamlTree::FromFile(path);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load scene: Could not deserialize scene at '{}' with error: {}",
                         path, res.GetError());

    return Deserialize(*res);
}

Result<EditorScene> EditorScene::Deserialize(const YamlTree &tree)
{
    const ConstYamlNode root = tree.GetRoot();

    EditorScene scene{};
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

    EDITOR_TRY_READ(scene.Name, root, "Name");
    TKIT_ERROR_DEFER_COMMIT();
    return scene;
}

Result<> EditorProject::Serialize(const TKit::TierPath &ppath)
{
    TKIT_LOG_INFO("[ONYX][EDITOR] Serializing project at '{}'", ppath);

    const TKit::TierPath scenePath = GetScenesPath();
    const TKit::TierPath dataPath = GetDataPath();
    const TKit::TierPath settingsPath = GetSettingsPath();

    const bool projectExisted = TKit::PathExists(ppath);
    TKit::TierPath temp;
    if (projectExisted)
    {
        const auto tempRes = TKit::GetTempDirectoryPath();
        ONYX_RETURN_ERROR_IF(!tempRes, Error_SerializationFailed,
                             "[ONYX][EDITOR] Failed to save project: Could not query a temp directory");

        temp = *tempRes / "onyx-temp-project";
        ONYX_CHECK_FILESYSTEM_ERROR(TKit::Copy(ppath, temp, TKit::CopyOptionFlag_OverwriteExisting),
                                    "[ONYX][EDITOR] Failed to save project: Could not create temporary backup copy of "
                                    "project at '{}' with error: {}",
                                    temp, TKit::ToString(res.GetError()));
        ONYX_CHECK_FILESYSTEM_ERROR(
            TKit::RemoveAll(ppath),
            "[ONYX][EDITOR] Failed to save project: Could not remove current project folder at '{}' with error: {}",
            scenePath, TKit::ToString(res.GetError()));
    }

    TKIT_ERROR_DEFER_SCOPE();
    TKIT_ERROR_DEFER({
        if (projectExisted)
        {
            [[maybe_unused]] const auto res = TKit::Copy(temp, ppath, TKit::CopyOptionFlag_OverwriteExisting);
            TKIT_LOG_ERROR_IF(!res,
                              "[ONYX][EDITOR] Failed to recover old project save on a failed save at '{}'! This is "
                              "very bad, project save is likely corrupted. You may try to recover your project from "
                              "the temporary directory at '{}'. The error is {}",
                              ppath, temp, TKit::ToString(res.GetError()));
        }
    });

    ONYX_CHECK_FILESYSTEM_ERROR(
        TKit::CreateDirectories(scenePath),
        "[ONYX][EDITOR] Failed to save scene: Could not to create directories at '{}' with error: {}", scenePath,
        TKit::ToString(res.GetError()));
    ONYX_CHECK_FILESYSTEM_ERROR(
        TKit::CreateDirectories(dataPath),
        "[ONYX][EDITOR] Failed to save scene: Could not to create directories at '{}' with error: {}", dataPath,
        TKit::ToString(res.GetError()));

    YamlTree tree{};
    YamlNode root = tree.GetRoot();

    YamlNode scenes = root["Scenes"];
    scenes["Indices"] << Scenes.GetIndices();
    scenes["Ids"] << Scenes.GetIds();
    scenes["Active"] << ActiveScene;

    root["Settings"] << Settings;

    ONYX_CHECK_FILESYSTEM_ERROR(
        tree.ToFile(settingsPath),
        "[ONYX][EDITOR] Failed to save scene: Could not export the serialized settings to '{}' with error: {}",
        settingsPath, TKit::ToString(res.GetError()));

    for (const EditorScene &scene : Scenes)
    {
        TKIT_RETURN_IF_FAILED(
            scene.Serialize(scenePath / TKit::StackString::Format("{}-{}.yaml", scene.Name, scene.Id)));
    }

    TKIT_ERROR_DEFER_COMMIT();
    return Result<>::Ok();
}

Result<EditorProject> EditorProject::Deserialize(const TKit::TierPath &ppath)
{
    ONYX_GENERATE_ERROR_DIRECTORY_NOT_FOUND(
        ppath, "[ONYX][EDITOR] Failed to load project: The project directory '{}' does not exist",
        "[ONYX][EDITOR] Failed to load project: Expected a project directory at '{}', but found a file");

    EditorProject project{};
    project.Name = ppath.GetFilename().GetString();
    project.Path = ppath;

    const TKit::TierPath scenePath = project.GetScenesPath();
    const TKit::TierPath settingsPath = project.GetSettingsPath();

    ONYX_RETURN_ERROR_IF(
        !TKit::PathExists(scenePath) || !TKit::IsDirectory(scenePath), Error_DeserializationFailed,
        "[ONYX][EDITOR] Failed to load project: '{}' does not look like an Onyx project. Missing directory at '{}{}'",
        ppath, ppath, scenePath);

    ONYX_RETURN_ERROR_IF(
        !TKit::PathExists(settingsPath) || TKit::IsDirectory(settingsPath), Error_DeserializationFailed,
        "[ONYX][EDITOR] Failed to load project: '{}' does not look like an Onyx project. Missing file at '{}{}'", ppath,
        ppath, settingsPath);

    TKIT_ERROR_DEFER_SCOPE();
    TKIT_ERROR_DEFER(project.Destroy());

    TKIT_LOG_INFO("[ONYX][EDITOR] Deserializing project at {}", ppath);

    const auto res = YamlTree::FromFile(settingsPath);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load project: Could not deserialize settings at '{}' with error: {}",
                         settingsPath, res.GetError());

    const YamlTree &tree = *res;
    const ConstYamlNode root = tree.GetRoot();

    EDITOR_CHECK_HAS_CHILD(root, "Scenes");

    const ConstYamlNode scenes = root["Scenes"];

    EDITOR_TRY_READ_INDICES_IDS(indices, ids, scenes);

    project.Scenes = TKit::TierHive<EditorScene>{indices, ids};

    EDITOR_TRY_READ(project.ActiveScene, scenes, "Active");
    EDITOR_TRY_READ(project.Settings, root, "Settings");

    auto itRes = TKit::IterateDirectory(scenePath);
    ONYX_RETURN_ERROR_IF(!itRes, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load project: Could not iterate scene folder at '{}' with error: {}",
                         scenePath, TKit::ToString(itRes.GetError()));

    for (const auto &scene : *itRes)
        if (!scene.IsDirectory())
        {
            const auto path = scene.GetPath();
            if (path.GetView().Contains(".yaml"))
            {
                const auto scRes = EditorScene::Deserialize(path);
                TKIT_RETURN_ON_ERROR(scRes);
                project.CreateScene(*scRes);
            }
        }

    TKIT_ERROR_DEFER_COMMIT();
    return project;
}

template YamlTree EditorScene::SerializeRenderView(const EditorView<D2> &rview) const;
template YamlTree EditorScene::SerializeRenderView(const EditorView<D3> &rview) const;

template Result<RenderView> EditorScene::DeserializeRenderView<D2>(const YamlTree &tree);
template Result<RenderView> EditorScene::DeserializeRenderView<D3>(const YamlTree &tree);

template YamlTree EditorScene::SerializeCamera(const EditorCamera<D2> &cam) const;
template YamlTree EditorScene::SerializeCamera(const EditorCamera<D3> &cam) const;

template Result<EditorCamera<D2> *> EditorScene::DeserializeCamera<D2>(const YamlTree &tree);
template Result<EditorCamera<D3> *> EditorScene::DeserializeCamera<D3>(const YamlTree &tree);

template YamlTree EditorScene::SerializeRenderContext(const EditorContext<D2> &ctx) const;
template YamlTree EditorScene::SerializeRenderContext(const EditorContext<D3> &ctx) const;

template Result<RenderContext> EditorScene::DeserializeRenderContext<D2>(const YamlTree &tree);
template Result<RenderContext> EditorScene::DeserializeRenderContext<D3>(const YamlTree &tree);

} // namespace Engine
