#pragma once

#include "assets.hpp"

template <typename HandleType> struct fmt::formatter<Engine::Identity<HandleType>>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Engine::Identity<HandleType> &identity, fmt::format_context &ctx) const
    {
        return fmt::format_to(ctx.out(), "{:#018x} ({})", identity.Uuid.Value, identity.Id);
    }
};
template <typename HandleType> struct TKit::YamlCodec<Engine::Identity<HandleType>>
{
    static void Encode(YamlNode &node, const Engine::Identity<HandleType> &id)
    {
        if (Engine::t_IdentityContext.Mode == Engine::IdentityMode_Project)
            node << id.Uuid;
        else
        {
            node["Uuid"] << id.Uuid;
            node["Id"] << id.Id;
        }
    }
    static YamlReadResult Decode(const ConstYamlNode &node, Engine::Identity<HandleType> &id)
    {
        if (Engine::t_IdentityContext.Mode == Engine::IdentityMode_Project)
        {
            TKIT_RETURN_IF_FAILED(node.TryRead(id.Uuid));
            if constexpr (Engine::IsAssetHandle<HandleType>())
            {
                if (Engine::t_IdentityContext.Assets)
                    id.Id = Engine::t_IdentityContext.Assets->Load(id.Uuid).Id;
            }
            else
            {
                if (Engine::t_IdentityContext.Map)
                    id.Id = Engine::t_IdentityContext.Map->At(id.Uuid);
            }

            return YamlReadResult::Ok();
        }
        else
        {
            TKIT_RETURN_IF_FAILED(node["Uuid"].TryRead(id.Uuid));
            return node["Id"].TryRead(id.Id);
        }
    }
};

#include "tkit/serialization/yaml/codec.hpp"
#include "tkit/serialization/yaml/container.hpp"
#include "tkit/serialization/yaml/tensor.hpp"
#include "tkit/serialization/yaml/quaternion.hpp"
#include "tkit/serialization/yaml/include/onyx/transform.hpp"
#include "tkit/serialization/yaml/include/onyx/camera.hpp"
#include "tkit/serialization/yaml/include/onyx/view.hpp"
#include "tkit/serialization/yaml/include/onyx/instance.hpp"
#include "tkit/serialization/yaml/include/onyx/context.hpp"
#include "tkit/serialization/yaml/include/onyx/hook.hpp"
#include "tkit/serialization/yaml/include/onyx/gltf.hpp"
#include "tkit/serialization/yaml/assets.hpp"
#include "tkit/serialization/yaml/components.hpp"
#include "tkit/serialization/yaml/project.hpp"
#include "tkit/serialization/yaml/identity.hpp"
#include "tkit/serialization/yaml/timespan.hpp"

#define ENGINE_CHECK_HAS_CHILD(node, child)                                                                            \
    ONYX_RETURN_ERROR_IF(!node.HasChild(child), Onyx::Error_DeserializationFailed,                                     \
                         "[ONYX][ENGINE] Failed to load: '{}' is missing required key '{}'",                           \
                         TKit::YamlGeneratePath(node), child)

#define ENGINE_TRY_READ_VALUE(varname, ...) TKIT_RETURN_IF_FAILED(ReadYamlNode<true>(__VA_ARGS__, varname, #varname))
#define ENGINE_TRY_READ_VALUE_DECLARE(type, varname, ...)                                                              \
    type varname;                                                                                                      \
    ENGINE_TRY_READ_VALUE(varname, __VA_ARGS__)

#define ENGINE_TRY_READ_KEY(varname, ...) TKIT_RETURN_IF_FAILED(ReadYamlNode<false>(__VA_ARGS__, varname, #varname))
#define ENGINE_TRY_READ_KEY_DECLARE(type, varname, ...)                                                                \
    type varname;                                                                                                      \
    ENGINE_TRY_READ_KEY(varname, __VA_ARGS__)

#define ENGINE_TRY_READ_VALUE_INDICES_IDS(indName, idName, node, idType)                                               \
    ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackArray<u32>, indName, node, "Indices");                                    \
    ENGINE_TRY_READ_VALUE_DECLARE(TKit::StackArray<idType>, idName, node, "Ids");                                      \
    TKIT_RETURN_IF_FAILED(checkHiveLayout(indName, idName, node));

namespace Engine
{
template <bool ReadVal, typename T>
ONYX_NO_DISCARD static Result<> ReadYamlNode(const TKit::ConstYamlNode node, T &out, const char *what)
{
    // const auto res = readVal ? node.TryRead(out) : node.TryReadKey(out);
    const auto res = [&] {
        if constexpr (ReadVal)
            return node.TryRead(out);
        else
            return node.TryReadKey(out);
    }();

    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load: Could not read '{}' (into {}): got {} - {}",
                         TKit::YamlGeneratePath(node), what, TKit::YamlDescribeNode(node), res.GetError().Message);
    return Result<>::Ok();
}
template <bool ReadVal, typename T>
ONYX_NO_DISCARD static Result<> ReadYamlNode(const TKit::ConstYamlNode node, const char *key, T &out, const char *what)
{
    ENGINE_CHECK_HAS_CHILD(node, key);
    return ReadYamlNode<ReadVal>(node[key], out, what);
}
} // namespace Engine
