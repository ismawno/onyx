#pragma once

#include "scene.hpp"
#include "assets.hpp"

#define EDITOR_DEFAULT_RESOLUTION u32v2{1920, 1080}

namespace Engine
{
struct ProjectSettings
{
    TKIT_YAML_SERIALIZE_DECLARE(ProjectSettings)
    Onyx::GuiFlags GuiFlags = Onyx::GuiFlag_Docking;
    Onyx::PresentMode PresentMode = Onyx::PresentMode_VSync;
    TKit::Timespan DeltaTarget = TKit::Timespan::FromSeconds(1.f / 60.f);
    bool UnlimitedFps = true;
};

struct Project
{
    TKit::TierPath Path{};
    ProjectSettings Settings{};

    SceneData CurrentScene{};
    AssetBrowser Assets{};

    void LoadNewScene(const TKit::TierString &name);
    ONYX_NO_DISCARD Result<> LoadScene(Uuid id);
#ifdef ONYX_IS_EDITOR
    template <Dimension D> void LoadDefaultScene(const TKit::TierString &name);
    ONYX_NO_DISCARD Result<> Serialize();
#endif

    void Destroy()
    {
        CurrentScene.Destroy();
    }
    ONYX_NO_DISCARD static Result<Project> Deserialize(const TKit::TierPath &path);

    TKit::TierString GetName() const
    {
        return Path.GetFilename().GetString();
    }
    TKit::TierPath GetScenesPath() const
    {
        return Path / "scenes";
    }
    TKit::TierPath GetDataPath() const
    {
        return Path / "data";
    }
    TKit::TierPath GetAssetsPath() const
    {
        return Path / "assets";
    }
    TKit::TierPath GetSettingsPath() const
    {
        return GetDataPath() / "settings.yaml";
    }
    TKit::TierPath GetGuiLayoutPath() const
    {
        return GetDataPath() / "gui-layout.yaml";
    }
};
} // namespace Engine
