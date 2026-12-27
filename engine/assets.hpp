#pragma once

#include "identity.hpp"
#include "onyx/material.hpp"

namespace Engine
{
TKIT_YAML_SERIALIZE_DECLARE_ENUM(AssetType)
enum AssetType : u8
{
    AssetType_StaticMesh,
    AssetType_Material,
    AssetType_Sampler,
    AssetType_Texture,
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
    TKit::FileTime LastWrite{};
    AssetType Type;
    Dimension Dim;

    bool Loaded() const
    {
        return !Onyx::Handle_IsResourceNull(Handle);
    }
};

template <Dimension D> struct MaterialAsset;
template <> struct MaterialAsset<D2>
{
    TKIT_YAML_SERIALIZE_DECLARE(MaterialAsset)
    Onyx::Color ColorFactor = Onyx::Color_White;
    f32v2 TexOffset{0.f};
    f32v2 TexScale{1.f};
    Identity<Onyx::Sampler> Sampler = NullIdentity;
    Identity<Onyx::Texture> Texture = NullIdentity;
    bool Occluder = false;

    constexpr Onyx::MaterialData<D2> ToData() const
    {
        return {.ColorFactor = ColorFactor,
                .TexOffset = TexOffset,
                .TexScale = TexScale,
                .Sampler = Sampler.Id,
                .Texture = Texture.Id,
                .Occluder = Occluder};
    }
};
template <> struct MaterialAsset<D3>
{
    TKIT_YAML_SERIALIZE_DECLARE(MaterialAsset)
    Onyx::Color EmissiveFactor{0.f};
    f32v2 TexOffset{0.f};
    f32v2 TexScale{1.f};
    Onyx::Color AlbedoFactor = Onyx::Color_White;
    f32 MetallicFactor = 0.f;
    f32 RoughnessFactor = 0.5f;
    f32 OcclusionStrength = 1.f;
    f32 NormalScale = 1.f;

    TKit::FixedArray<Identity<Onyx::Sampler>, Onyx::TextureSlot_Count> Samplers{};
    TKit::FixedArray<Identity<Onyx::Texture>, Onyx::TextureSlot_Count> Textures{};

    constexpr Onyx::MaterialData<D3> ToData() const
    {
        Onyx::MaterialData<D3> data{.EmissiveFactor = EmissiveFactor,
                                    .TexOffset = TexOffset,
                                    .TexScale = TexScale,
                                    .AlbedoFactor = AlbedoFactor,
                                    .MetallicFactor = MetallicFactor,
                                    .RoughnessFactor = RoughnessFactor,
                                    .OcclusionStrength = OcclusionStrength,
                                    .NormalScale = NormalScale};

        for (u32 i = 0; i < Onyx::TextureSlot_Count; ++i)
        {
            data.Samplers[i] = Samplers[i].Id;
            data.Textures[i] = Textures[i].Id;
        }
        return data;
    }
};

// TODO(Isma): Make pools explicit
struct AssetRegistry
{
    TKit::TierHashMap<Uuid, AssetEntry> Entries{};
    ONYX_NO_DISCARD Result<> ScanDirectory(const TKit::TierPath &dir);
    ONYX_NO_DISCARD Result<> ScanDirectoryRecursive(const TKit::TierPath &dir);
    ONYX_NO_DISCARD Result<> Register(const TKit::TierPath &path);
    void RegisterBuiltins();

    Identity<Onyx::Resource> Load(Uuid id);
    Identity<Onyx::Resource> Load(const BuiltinResource br)
    {
        return Load(Uuid::Builtin(br));
    }
    void Unload(const Identity<Onyx::Resource> res);
};

#ifdef ONYX_IS_EDITOR
struct AssetBrowser
{
    AssetRegistry Registry{};
    TKit::TierPath CurrentDir{};
    TKit::TierPath SelectedEntry{};

    void ChangeDir(const TKit::TierPath &dir);
    template <typename F> ONYX_NO_DISCARD Result<> ForEachDir(F func) const
    {
        auto itRes = TKit::IterateDirectory(CurrentDir);
        ONYX_RETURN_ERROR_IF(
            !itRes, Error_LoadFailed,
            "[ONYX][RUNTIME] Failed to scan directory: Could not iterate directory at '{}' with error: {}", CurrentDir,
            TKit::ToString(itRes.GetError()));

        for (const auto &entry : *itRes)
            func(entry.GetPath());

        return Result<>::Ok();
    }
};
#endif
} // namespace Engine
