#include "assets.hpp"
#include "onyx/resources.hpp"

namespace Engine
{
void AssetRegistry::RegisterBuiltins()
{
    const auto reg = [&](const AssetType atype, const BuiltinResource br, const Dimension dim,
                         const Onyx::Resource handle, const char *name) {
        const Uuid id = Uuid::Builtin(br);
        return Entries.Insert(id, id, handle, name, TKit::TierPath{}, atype, dim);
    };
    const Onyx::DefaultResources &defRes = Onyx::Resources_GetDefault();
    reg(AssetType_Font, BuiltinResource_DefaultFont, D2, defRes.Font, "Default font");
    reg(AssetType_StaticMesh, BuiltinResource_Triangle2, D2, defRes.Resources2.Triangle, "Triangle");
    reg(AssetType_StaticMesh, BuiltinResource_Quad2, D2, defRes.Resources2.Quad, "Quad");
    reg(AssetType_StaticMesh, BuiltinResource_Triangle3, D3, defRes.Resources3.Triangle, "Triangle");
    reg(AssetType_StaticMesh, BuiltinResource_Quad3, D3, defRes.Resources3.Quad, "Quad");
    reg(AssetType_StaticMesh, BuiltinResource_Box, D3, defRes.Resources3.Quad, "Quad");
    reg(AssetType_StaticMesh, BuiltinResource_Cylinder, D3, defRes.Resources3.Quad, "Quad");
}

Identity<Onyx::Resource> AssetRegistry::Load(const Uuid id)
{
    const auto it = Entries.Find(id);
    if (it == Entries.end())
        return NullIdentity;

    AssetEntry &e = it->Value;
    // uncommment and
    //  if (e.Loaded())
    //      return e.Handle;

    // TODO(Isma): Load the thing!!
    return Identity{e.Handle, id};
}
} // namespace Engine
