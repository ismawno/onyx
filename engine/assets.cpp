#include "assets.hpp"
#include "serialization.hpp"
#include "onyx/resources.hpp"

namespace Engine
{
static AssetType getAssetType(const TKit::StringView ext) // lowercased
{
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
        return AssetType_Texture;
    // TODO(Isma): Support gltf
    //  if (ext == ".obj" || ext == ".gltf" || ext == ".glb")
    if (ext == ".obj")
        return AssetType_StaticMesh;
    if (ext == ".ttf" || ext == ".otf")
        return AssetType_Font;
    if (ext == ".wav" || ext == ".mp3")
        return AssetType_Audio;
    if (ext == ".slang" || ext == ".vert" || ext == ".frag")
        return AssetType_Hook;
    if (ext == ".samp")
        return AssetType_Sampler;
    if (ext == ".mat")
        return AssetType_Material;
    return AssetType_Count; // not an asset, skip it
}

ONYX_NO_DISCARD static Result<> load(AssetEntry &entry)
{
    // TODO(Isma): Better error strings here would be nice
    const TKit::StackString ext = entry.Path.GetExtension().GetString();
    const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();

#define LOAD_MESH(dim)                                                                                                 \
    const auto res = Onyx::Mesh_LoadDataFromObjFile<dim>(entry.Path);                                                  \
    TKIT_RETURN_ON_ERROR(res);                                                                                         \
    entry.Handle = Onyx::ResourcePool_RegisterMesh(defRes.GetResources<dim>().StaticPool, *res);

#define LOAD_MATERIAL(dim)                                                                                             \
    ENGINE_TRY_READ_VALUE_DECLARE(MaterialAsset<dim>, data, root, "Data");                                             \
    entry.Handle = Onyx::Material_Register(data.ToData())

#define LOAD_HOOK(dim)                                                                                                 \
    const auto hookRes = Onyx::Hook_FromFile<dim>(stage, entry.Path, specs);                                           \
    TKIT_RETURN_ON_ERROR(hookRes);                                                                                     \
    entry.Handle = *hookRes

    const auto loadAsYaml = [&](const TKit::TierPath &path) -> Result<YamlTree> {
        const auto res = YamlTree::FromFile(path);
        ONYX_RETURN_ERROR_IF(!res, Error_LoadFailed,
                             "[ONYX][ENGINE] Failed to load asset: Could not load asset file with error: {}",
                             res.GetError());

        return *res;
    };

    switch (entry.Type)
    {
    case AssetType_StaticMesh:
        if (entry.Dim == D2)
        {
            LOAD_MESH(D2);
        }
        else
        {
            LOAD_MESH(D3);
        }
        break;
    case AssetType_Material: {
        const auto res = loadAsYaml(entry.Path);
        TKIT_RETURN_ON_ERROR(res);
        const YamlTree &tree = *res;
        const ConstYamlNode root = tree.GetRoot();
        if (entry.Dim == D2)
        {
            LOAD_MATERIAL(D2);
        }
        else
        {
            LOAD_MATERIAL(D2);
        }
        Onyx::Resources_Sync(Onyx::SyncFlag_Materials);
        break;
    }
    case AssetType_Sampler: {
        const auto res = loadAsYaml(entry.Path);
        TKIT_RETURN_ON_ERROR(res);
        const YamlTree &tree = *res;
        const ConstYamlNode root = tree.GetRoot();
        ENGINE_TRY_READ_VALUE_DECLARE(Onyx::SamplerData, data, root, "Data");
        entry.Handle = Onyx::Sampler_Create(data);
        break;
    }
    case AssetType_Texture: {
        const auto res = Onyx::Image_LoadDataFromFile(entry.Path);
        TKIT_RETURN_ON_ERROR(res);
        const Onyx::Image img = Onyx::Image_Create(*res);
        entry.Handle = Onyx::Texture_Create(img);
        break;
    }
    case AssetType_Font: {
        const auto res = Onyx::Font_LoadDataFromFile(entry.Path);
        TKIT_RETURN_ON_ERROR(res);
        entry.Handle = Onyx::FontPool_RegisterFont(defRes.FontPool, *res);
        break;
    }
    case AssetType_Audio: {
        const auto res = Onyx::Audio_LoadData(entry.Path);
        TKIT_RETURN_ON_ERROR(res);
        const auto aRes = Onyx::Audio_Create(*res);
        TKIT_RETURN_ON_ERROR(aRes);
        entry.Handle = *aRes;
        break;
    }
    case AssetType_Hook: {
        const TKit::TierPath meta = entry.Path + ".meta";
        const auto res = loadAsYaml(meta);
        TKIT_RETURN_ON_ERROR(res);

        const YamlTree &tree = *res;
        const ConstYamlNode root = tree.GetRoot();
        // better errors here for instance
        ENGINE_CHECK_HAS_CHILD(root, "Assets");
        const ConstYamlNode assets = root["Assets"];
        ENGINE_CHECK_HAS_CHILD(assets, entry.Uuid.Value);
        const ConstYamlNode asset = assets.ByKey(entry.Uuid.Value);

        ENGINE_TRY_READ_VALUE_DECLARE(Onyx::HookStage, stage, asset, "Stage");
        ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackString, cacheDir, asset, "CacheDir");
        ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackString, searchPath, asset, "SearchPath");
        ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackArray<Onyx::HookVarying>, varyings, asset, "Varyings");
        //

        Onyx::HookSpecs specs{};
        specs.Varyings = varyings;
        specs.SearchPath = searchPath;
        specs.CacheDirectory = TKit::TierPath{cacheDir};
        if (entry.Dim == D2)
        {
            LOAD_HOOK(D2);
        }
        else
        {
            LOAD_HOOK(D3);
        }
        break;
    }
    default:
        break;
    }

    return Result<>::Ok();
#undef LOAD_MESH
#undef LOAD_MATERIAL
#undef LOAD_HOOK
}

static void unload(AssetEntry &entry)
{
    TKIT_ASSERT(entry.Type != AssetType_StaticMesh && entry.Type != AssetType_Font,
                "[ONYX][ENGINE] Static meshes and fonts cannot be unloaded individually");

#define UNLOAD(func)                                                                                                   \
    if (entry.Dim == D2)                                                                                               \
        func<D2>(entry.Handle);                                                                                        \
    else                                                                                                               \
        func<D3>(entry.Handle)

    switch (entry.Type)
    {
    case AssetType_Material:
        UNLOAD(Onyx::Material_Destroy);
        break;
    case AssetType_Sampler:
        Onyx::Sampler_Destroy(entry.Handle);
        break;
    case AssetType_Texture:
        Onyx::Texture_Destroy(entry.Handle);
        break;
    case AssetType_Audio:
        Onyx::Audio_Destroy(entry.Handle);
    case AssetType_Hook:
        UNLOAD(Onyx::Hook_Destroy);
    default:
        break;
    }

    entry.Handle = Onyx::NullHandle;
#undef UNLOAD
}

template <bool Recursive> ONYX_NO_DISCARD static Result<> scanDirectory(AssetRegistry &r, const TKit::TierPath &dir)
{
    ONYX_GENERATE_ERROR_DIRECTORY_NOT_FOUND(dir, "[ONYX][ENGINE] Failed to scan directory: '{}' does not exist",
                                            "[ONYX][ENGINE] Failed to scan directory: '{}' is a file");

    auto itRes = [&] {
        if constexpr (Recursive)
            return TKit::IterateDirectoryRecursive(dir);
        else
            return TKit::IterateDirectory(dir);
    }();
    ONYX_RETURN_ERROR_IF(!itRes, Error_LoadFailed,
                         "[ONYX][RUNTIME] Failed to scan directory: Could not iterate directory at '{}' with error: {}",
                         dir, TKit::ToString(itRes.GetError()));

    for (const auto &asset : *itRes)
        if (!asset.IsDirectory())
        {
            ONYX_LOG_EXPRESSION_ERROR(r.Register(asset.GetPath()));
        }

    return Result<>::Ok();
}

Result<> AssetRegistry::ScanDirectory(const TKit::TierPath &dir)
{
    return scanDirectory<false>(*this, dir);
}
Result<> AssetRegistry::ScanDirectoryRecursive(const TKit::TierPath &dir)
{
    return scanDirectory<true>(*this, dir);
}

Result<> AssetRegistry::Register(const TKit::TierPath &path)
{
    ONYX_GENERATE_ERROR_FILE_NOT_FOUND(
        path, "[ONYX][ENGINE] Failed to register asset: The asset file '{}' does not exist",
        "[ONYX][ENGINE] Failed to register asset: Expected an asset file at '{}', but found a directory");

    const AssetType type = getAssetType(path.GetExtension());
    if (type == AssetType_Count)
        return Result<>::Ok();

    const auto timeRes = TKit::GetLastWriteTime(path);
    ONYX_RETURN_ERROR_IF(!timeRes, Error_LoadFailed,
                         "[ONYX][ENGINE] Failed to register asset: Could not get the last write time of path '{}'",
                         TKit::ToString(timeRes.GetError()));

    const TKit::FileTime lastWrite = *timeRes;

    struct MetaData
    {
        Uuid Id;
        Dimension Dim;
    };
    TKit::StackArray<MetaData> metadata{};

    const auto extractUuid = [&](const TKit::TierPath &path) -> Result<YamlTree> {
        const auto res = YamlTree::FromFile(path);
        ONYX_RETURN_ERROR_IF(!res, Error_LoadFailed,
                             "[ONYX][ENGINE] Failed to register asset: Could not load asset file with error: {}",
                             res.GetError());

        const YamlTree &tree = *res;
        const ConstYamlNode root = tree.GetRoot();
        if (type == AssetType_Material || type == AssetType_Sampler)
        {
            metadata.Resize(1);
            ENGINE_TRY_READ_VALUE(metadata[0].Id, root, "Uuid");
            if (type == AssetType_Material)
            {
                ENGINE_TRY_READ_VALUE(metadata[0].Dim, root, "Dim");
            }
            else
                metadata[0].Dim = Dimension_None;
        }
        else
        {
            const ConstYamlNode assets = root["Assets"];
            metadata.Reserve(assets.GetChildCount());
            for (const ConstYamlNode node : assets)
            {
                MetaData &md = metadata.Append();
                ENGINE_TRY_READ_KEY(md.Id.Value, node);
                ENGINE_TRY_READ_VALUE(md.Dim, node, "Dim");
            }
        }
        return tree;
    };

    if (type == AssetType_Material || type == AssetType_Sampler)
    {
        TKIT_RETURN_IF_FAILED(extractUuid(path));
    }
    else
    {
        const TKit::TierPath meta = path + ".meta";
        if (TKit::PathExists(meta))
        {
            TKIT_RETURN_IF_FAILED(extractUuid(meta));
        }
        else if (type == AssetType_Hook)
        {
#ifdef ONYX_IS_EDITOR
#    define CHECK TKIT_LOG_WARNING
#else
#    define CHECK TKIT_FATAL
#endif
            CHECK("[ONYX][ENGINE] Could not register hook asset at '{}' because it is missing its meta "
                  "file. Configure this asset from the asset browser",
                  path);
#undef CHECK
            return Result<>::Ok();
        }

        YamlTree tree{};
        YamlNode root = tree.GetRoot();

        YamlNode assets = root["Assets"];
        if (type == AssetType_StaticMesh)
        {
            metadata.Append(Uuid::Random(), D2);
            metadata.Append(Uuid::Random(), D3);
        }
        else
            metadata.Append(Uuid::Random(), Dimension_None);
        for (const MetaData &md : metadata)
        {
            YamlNode asset = assets.ByKey(md.Id.Value);
            asset["Dim"] << md.Dim;
        }
        ONYX_CHECK_FILESYSTEM_ERROR(
            tree.ToFile(meta),
            "[ONYX][ENGINE] Failed to register asset at '{}': Could not to create meta file at '{}' with error: {}",
            path, meta, TKit::ToString(res.GetError()));
    }

    for (const MetaData &md : metadata)
    {
        bool inserted;
        AssetEntry &entry = Entries.TryInsert(&inserted, md.Id);
        if (!inserted && lastWrite != entry.LastWrite)
            unload(entry);

        entry.Uuid = md.Id;
        entry.LastWrite = lastWrite;
        entry.Type = type;
        entry.Name = path.GetFilename().GetString();
        entry.Path = path;
        entry.Dim = md.Dim;
    }
    // return &entry;
    return Result<>::Ok();
}

void AssetRegistry::RegisterBuiltins()
{
    const auto reg = [&](const AssetType atype, const BuiltinResource br, const Dimension dim,
                         const Onyx::Resource handle, const char *name) {
        const Uuid id = Uuid::Builtin(br);
        return Entries.Insert(id, id, handle, name, TKit::TierPath{}, TKit::FileTime{}, atype, dim);
    };
    const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();
    reg(AssetType_Font, BuiltinResource_DefaultFont, Dimension_None, defRes.Font, "Default font");
    reg(AssetType_Sampler, BuiltinResource_DefaultSampler, Dimension_None, defRes.Sampler, "Default sampler");

    reg(AssetType_StaticMesh, BuiltinResource_Triangle2, D2, defRes.Resources2.Triangle, "Triangle");
    reg(AssetType_StaticMesh, BuiltinResource_Quad2, D2, defRes.Resources2.Quad, "Quad");

    reg(AssetType_StaticMesh, BuiltinResource_Triangle3, D3, defRes.Resources3.Triangle, "Triangle");
    reg(AssetType_StaticMesh, BuiltinResource_Quad3, D3, defRes.Resources3.Quad, "Quad");
    reg(AssetType_StaticMesh, BuiltinResource_Box, D3, defRes.Resources3.Box, "Box");
    reg(AssetType_StaticMesh, BuiltinResource_Sphere, D3, defRes.Resources3.Sphere, "Sphere");
    reg(AssetType_StaticMesh, BuiltinResource_Cylinder, D3, defRes.Resources3.Cylinder, "Cylinder");
}

Identity<Onyx::Resource> AssetRegistry::Load(const Uuid id)
{
    const auto it = Entries.Find(id);
    if (it == Entries.end())
        return NullIdentity;

    AssetEntry &e = it->Value;
    // uncommment and
    if (e.Loaded())
        return Identity{e.Handle, id};

    ONYX_LOG_EXPRESSION_ERROR(load(e));
    return Identity{e.Handle, id};
}

void AssetRegistry::Unload(const Identity<Onyx::Resource> res)
{
    const auto it = Entries.Find(res.Uuid);
    if (it == Entries.end() || it->Value.Handle == Onyx::NullHandle)
        return;

    AssetEntry &entry = it->Value;
    TKIT_ASSERT(entry.Type != AssetType_StaticMesh && entry.Type != AssetType_Font,
                "[ONYX][ENGINE] Static meshes and fonts cannot be unloaded individually");
    unload(entry);
}

#ifdef ONYX_IS_EDITOR
void AssetBrowser::ChangeDir(const TKit::TierPath &dir)
{
    const auto res = TKit::CreateDirectories(dir);
    if (!res)
    {
        TKIT_LOG_ERROR("[ONYX][ENGINE] Failed to create directory at '{}' with error: {}", dir,
                       TKit::ToString(res.GetError()));
        return;
    }

    CurrentDir = dir;
    ONYX_LOG_EXPRESSION_ERROR(Registry.ScanDirectory(dir));
}
#endif
} // namespace Engine
