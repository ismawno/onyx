#pragma once

#include "identity.hpp"

namespace Engine
{
enum AssetType : u8
{
    AssetType_StaticMesh,
    AssetType_Material,
    AssetType_Image,
    AssetType_Font,
    AssetType_Audio,
    AssetType_Hook,
    AssetType_Count,
};
struct AssetEntry
{
    Uuid Uuid{};
    Onyx::Resource Handle = Onyx::NullHandle;
    TKit::TierString Name{};
    TKit::TierPath Path{};
    AssetType Type;
    Dimension Dim;

    bool Loaded() const
    {
        return Onyx::Handle_IsResourceNull(Handle);
    }
};

struct AssetRegistry
{
    // TKit::TierPath Path{};
    TKit::TierHashMap<Uuid, AssetEntry> Entries{};
    // TKit::TierArray<Onyx::ResourcePool> Pools{};

    void RegisterBuiltins();
    Identity<Onyx::Resource> Load(Uuid id);
    Identity<Onyx::Resource> Load(const BuiltinResource br)
    {
        return Load(Uuid::Builtin(br));
    }
};
} // namespace Engine
