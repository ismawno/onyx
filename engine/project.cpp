#include "project.hpp"

namespace Engine
{
void Project::LoadNewScene(const TKit::TierString &name)
{
    CurrentScene.Destroy();
    CurrentScene.Name = name;
    CurrentScene.Id = Uuid::Random();
    CurrentScene.Registry.RegisterComponents(AllComponents{});
}
Result<> Project::LoadScene(const Uuid id)
{
    CurrentScene.Destroy();
    const TKit::TierPath scenePath = GetScenesPath();
    auto itRes = TKit::IterateDirectory(scenePath);
    ONYX_RETURN_ERROR_IF(!itRes, Error_DeserializationFailed,
                         "[ONYX][RUNTIME] Failed to load scene: Could not iterate scene folder at '{}' with error: {}",
                         scenePath, TKit::ToString(itRes.GetError()));

    for (const auto &scene : *itRes)
        if (!scene.IsDirectory())
        {
            const auto path = scene.GetPath();
            const TKit::TierString name = path.GetFilename().GetString();
            const TKit::TierArray<TKit::TierString> parts = name.Split("-");
            if (name.Contains(".yaml") && parts.GetSize() == 2)
            {
                const TKit::TierString &str = parts[1];
                Uuid candidate;
                const auto res = std::from_chars(str.begin(), str.end(), candidate.Value);
                if (res.ec == std::errc{} && candidate == id)
                {
                    const auto res = SceneData::Deserialize(path, Assets);
                    TKIT_RETURN_ON_ERROR(res);
                    CurrentScene = *res;
                    return Result<>::Ok();
                }
            }
        }
    return ONYX_EMIT_ERROR(Error_DeserializationFailed,
                           "[ONYX][RUNTIME] Failed to load scene: The scene with UUID {} was not found", id);
}

#ifdef ONYX_IS_EDITOR
template <Dimension D> void Project::LoadDefaultScene(const TKit::TierString &name)
{
    LoadNewScene(name);
    const Identity<Viewport> vp = CurrentScene.CreateViewport(EDITOR_DEFAULT_RESOLUTION);
    ViewportData &viewport = CurrentScene.Viewports[vp.Id];
    const Identity<Camera> cam = CurrentScene.CreateCamera<D>();

    // TODO(Isma): Create a camera entity!
    const Identity<View> rv = CurrentScene.CreateView<D>(viewport, NullEntity, cam);
    const Identity<Context> rc = CurrentScene.CreateContext<D>();

    const ViewData<D> &view = viewport.GetViews<D>()[rv.Id];
    view.Handle->ClearColor = Onyx::Color_Sky;
    CurrentScene.GetContexts<D>()[rc.Id].Handle->AddTarget(view.Handle);
}

template void Project::LoadDefaultScene<D2>(const TKit::TierString &name);
template void Project::LoadDefaultScene<D3>(const TKit::TierString &name);
#endif

} // namespace Engine

#include "serialization.hpp"
#include "tkit/utils/defer.hpp"

namespace Engine
{
Result<> Project::Serialize()
{
    TKIT_LOG_INFO("[ONYX][ENGINE] Serializing project at '{}'", Path);

    const TKit::TierPath scenePath = GetScenesPath();
    const TKit::TierPath dataPath = GetDataPath();
    const TKit::TierPath settingsPath = GetSettingsPath();

    const bool projectExisted = TKit::PathExists(Path);
    TKit::TierPath temp;
    if (projectExisted)
    {
        const auto tempRes = TKit::GetTempDirectoryPath();
        ONYX_RETURN_ERROR_IF(!tempRes, Error_SerializationFailed,
                             "[ONYX][ENGINE] Failed to save project: Could not query a temp directory");

        temp = *tempRes / "onyx-temp-project";
        ONYX_CHECK_FILESYSTEM_ERROR(TKit::Copy(Path, temp, TKit::CopyOptionFlag_OverwriteExisting),
                                    "[ONYX][ENGINE] Failed to save project: Could not create temporary backup copy of "
                                    "project at '{}' with error: {}",
                                    temp, TKit::ToString(res.GetError()));
        ONYX_CHECK_FILESYSTEM_ERROR(
            TKit::RemoveAll(Path),
            "[ONYX][ENGINE] Failed to save project: Could not remove current project folder at '{}' with error: {}",
            scenePath, TKit::ToString(res.GetError()));
    }

    TKIT_ERROR_DEFER_SCOPE();
    TKIT_ERROR_DEFER({
        if (projectExisted)
        {
            [[maybe_unused]] const auto res = TKit::Copy(temp, Path, TKit::CopyOptionFlag_OverwriteExisting);
            TKIT_LOG_ERROR_IF(!res,
                              "[ONYX][ENGINE] Failed to recover old project save on a failed save at '{}'! This is "
                              "very bad, project save is likely corrupted. You may try to recover your project from "
                              "the temporary directory at '{}'. The error is {}",
                              Path, temp, TKit::ToString(res.GetError()));
        }
    });

    ONYX_CHECK_FILESYSTEM_ERROR(
        TKit::CreateDirectories(scenePath),
        "[ONYX][ENGINE] Failed to save scene: Could not to create directories at '{}' with error: {}", scenePath,
        TKit::ToString(res.GetError()));
    ONYX_CHECK_FILESYSTEM_ERROR(
        TKit::CreateDirectories(dataPath),
        "[ONYX][ENGINE] Failed to save scene: Could not to create directories at '{}' with error: {}", dataPath,
        TKit::ToString(res.GetError()));

    YamlTree tree{};
    YamlNode root = tree.GetRoot();
    root["Settings"] << Settings;
    root["Current scene"] << CurrentScene.Id;

    ONYX_CHECK_FILESYSTEM_ERROR(
        tree.ToFile(settingsPath),
        "[ONYX][ENGINE] Failed to save scene: Could not export the serialized settings to '{}' with error: {}",
        settingsPath, TKit::ToString(res.GetError()));

    TKIT_RETURN_IF_FAILED(CurrentScene.Serialize(scenePath));
    TKIT_ERROR_DEFER_COMMIT();
    return Result<>::Ok();
}

Result<Project> Project::Deserialize(const TKit::TierPath &ppath)
{
    ONYX_GENERATE_ERROR_DIRECTORY_NOT_FOUND(
        ppath, "[ONYX][ENGINE] Failed to load project: The project directory '{}' does not exist",
        "[ONYX][ENGINE] Failed to load project: Expected a project directory at '{}', but found a file");

    Project project{};
    project.Path = ppath;
    project.Assets.RegisterBuiltins();

    const TKit::TierPath scenePath = project.GetScenesPath();
    const TKit::TierPath settingsPath = project.GetSettingsPath();

    ONYX_RETURN_ERROR_IF(
        !TKit::PathExists(scenePath) || !TKit::IsDirectory(scenePath), Error_DeserializationFailed,
        "[ONYX][ENGINE] Failed to load project: '{}' does not look like an Onyx project. Missing directory at '{}{}'",
        ppath, ppath, scenePath);

    ONYX_RETURN_ERROR_IF(
        !TKit::PathExists(settingsPath) || TKit::IsDirectory(settingsPath), Error_DeserializationFailed,
        "[ONYX][ENGINE] Failed to load project: '{}' does not look like an Onyx project. Missing file at '{}{}'", ppath,
        ppath, settingsPath);

    TKIT_ERROR_DEFER_SCOPE();
    TKIT_ERROR_DEFER(project.Destroy());

    TKIT_LOG_INFO("[ONYX][ENGINE] Deserializing project at {}", ppath);

    const auto res = YamlTree::FromFile(settingsPath);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][ENGINE] Failed to load project: Could not deserialize settings at '{}' with error: {}",
                         settingsPath, res.GetError());

    const YamlTree &tree = *res;
    const ConstYamlNode root = tree.GetRoot();

    ENGINE_TRY_READ_DECLARE(Uuid, currentScene, root, "Current scene");
    ENGINE_TRY_READ(project.Settings, root, "Settings");
    TKIT_RETURN_IF_FAILED(project.LoadScene(currentScene));
    TKIT_ERROR_DEFER_COMMIT();
    return project;
}
} // namespace Engine
