#pragma once

#include "alias.hpp"
#include "tkit/serialization/yaml/codec.hpp"
#include "tkit/serialization/yaml/container.hpp"
#include "tkit/serialization/yaml/tensor.hpp"
#include "tkit/serialization/yaml/quaternion.hpp"
#include "tkit/serialization/yaml/include/onyx/transform.hpp"
#include "tkit/serialization/yaml/include/onyx/camera.hpp"
#include "tkit/serialization/yaml/include/onyx/view.hpp"
#include "tkit/serialization/yaml/components.hpp"
#include "tkit/serialization/yaml/project.hpp"
#include "tkit/serialization/yaml/identity.hpp"

#define ENGINE_CHECK_HAS_CHILD(node, child)                                                                            \
    ONYX_RETURN_ERROR_IF(!node.HasChild(child), Onyx::Error_DeserializationFailed,                                     \
                         "[ONYX][ENGINE] Failed to load scene: '{}' is missing required key '{}'",                     \
                         TKit::YamlGeneratePath(node), child)

// #define ENGINE_TRY_READ(varname, node, child, errtype) node[child].Read(varname)
#define ENGINE_TRY_READ(varname, ...) TKIT_RETURN_IF_FAILED(ReadYamlChild(__VA_ARGS__, varname, #varname))

#define ENGINE_TRY_READ_DECLARE(type, varname, ...)                                                                    \
    type varname;                                                                                                      \
    ENGINE_TRY_READ(varname, __VA_ARGS__)

#define ENGINE_TRY_READ_INDICES_IDS(indName, idName, node, idType)                                                     \
    ENGINE_TRY_READ_DECLARE(TKit::StackArray<u32>, indName, node, "Indices");                                          \
    ENGINE_TRY_READ_DECLARE(TKit::StackArray<idType>, idName, node, "Ids");                                            \
    TKIT_RETURN_IF_FAILED(checkHiveLayout(indName, idName, node));

namespace Engine
{
template <typename T>
ONYX_NO_DISCARD static Result<> ReadYamlChild(const TKit::ConstYamlNode node, T &out, const char *what)
{
    const auto res = node.TryRead(out);
    ONYX_RETURN_ERROR_IF(!res, Error_DeserializationFailed,
                         "[ONYX][EDITOR] Failed to load scene: Could not read '{}' (into {}): got {} - {}",
                         TKit::YamlGeneratePath(node), what, TKit::YamlDescribeNode(node), res.GetError().Message);
    return Result<>::Ok();
}
template <typename T>
ONYX_NO_DISCARD static Result<> ReadYamlChild(const TKit::ConstYamlNode node, const char *key, T &out, const char *what)
{
    ENGINE_CHECK_HAS_CHILD(node, key);
    return ReadYamlChild(node[key], out, what);
}
} // namespace Engine
