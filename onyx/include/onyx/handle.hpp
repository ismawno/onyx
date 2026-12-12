#pragma once

#include "onyx/alias.hpp"
#include "onyx/definitions.hpp"
#include "tkit/utils/handle.hpp"
#include "tkit/utils/debug.hpp"

// TODO(Isma): Hide these checks
#ifdef TKIT_ENABLE_ENSURE
#    define ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_TYPE(hndl)                                                            \
        TKIT_ASSERT(                                                                                                   \
            Onyx::Handle_GetResourceTypeAsInteger(hndl) < Onyx::Resource_Count,                                        \
            "[ONYX][RESOURCES] The handle {:#010x} does not match any known resource types ({}), which likely "        \
            "means it is a "                                                                                           \
            "broken handle",                                                                                           \
            hndl, Onyx::Handle_GetResourceTypeAsInteger(hndl))

#    define ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(hndl)                                                       \
        ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_TYPE(hndl);                                                               \
        TKIT_ASSERT(Onyx::Resource_HasPool(Onyx::Handle_GetResourceType(hndl)),                                        \
                    "[ONYX][RESOURCES] The handle {:#010x} (with id {}) is a '{}' handle, which does not have any "    \
                    "resource pool "                                                                                   \
                    "associated",                                                                                      \
                    hndl, Onyx::Handle_GetResourceId(hndl), Onyx::ToString(Onyx::Handle_GetResourceType(hndl)))

#    define __ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype)                                                         \
        TKIT_ASSERT(                                                                                                   \
            Onyx::Handle_GetResourceType(hndl) == rtype,                                                               \
            "[ONYX][RESOURCES] The handle {:#010x} (with id {}) is not a '{}' handle, but rather a '{}' handle", hndl, \
            Onyx::Handle_GetResourceId(hndl), Onyx::ToString(rtype),                                                   \
            Onyx::ToString(Onyx::Handle_GetResourceType(hndl)))

#    define ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype)                                                           \
        ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_TYPE(hndl);                                                               \
        __ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype)

#    define ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(hndl, rtype)                                                      \
        ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(hndl);                                                          \
        __ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype)

#    define ONYX_CHECK_RESOURCE_IS_NOT_NULL(hndl)                                                                      \
        TKIT_ASSERT(!Onyx::Handle_IsResourceNull(hndl),                                                                \
                    "[ONYX][RESOURCES] The handle {:#010x} has a null resource id", hndl)

#    define ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(hndl)                                                                 \
        TKIT_ASSERT(!Onyx::Handle_IsResourcePoolNull(hndl),                                                            \
                    "[ONYX][RESOURCES] The handle {:#010x} has a null resource pool id", hndl)

#    define ONYX_CHECK_RESOURCE_POOL_ID_IS_NOT_NULL(hndl)                                                              \
        TKIT_ASSERT(!Onyx::Handle_IsResourcePoolIdNull(hndl),                                                          \
                    "[ONYX][RESOURCES] The handle {:#010x} has a null resource pool id", hndl)

#    define ONYX_CHECK_RESOURCE_IS_VALID(hndl, rtype)                                                                  \
        ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype);                                                              \
        TKIT_ASSERT(Onyx::IsResourceValid(hndl, rtype),                                                                \
                    "[ONYX][RESOURCES] The handle {:#010x} (with id {}) is not a valid '{}' handle", hndl,             \
                    Onyx::Handle_GetResourceId(hndl), ToString(rtype))

#    define ONYX_CHECK_RESOURCE_IS_VALID_WITH_DIM(hndl, rtype, dim)                                                    \
        ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(hndl, rtype);                                                              \
        TKIT_ASSERT(Onyx::IsResourceValid<dim>(hndl, rtype),                                                           \
                    "[ONYX][RESOURCES] The handle {:#010x} (with id {}) is not a valid '{}' handle", hndl,             \
                    Onyx::Handle_GetResourceId(hndl), ToString(rtype))

#    define ONYX_CHECK_RESOURCE_POOL_IS_VALID(hndl, ptype)                                                             \
        ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(hndl, ptype);                                                         \
        TKIT_ASSERT(Onyx::IsResourcePoolValid(hndl, ptype),                                                            \
                    "[ONYX][RESOURCES] The handle {:#010x} (with id {}) does not contain a valid '{}' pool handle",    \
                    hndl, Onyx::Handle_GetResourcePoolId(hndl), ToString(ptype))

#    define ONYX_CHECK_RESOURCE_POOL_IS_VALID_WITH_DIM(hndl, ptype, dim)                                               \
        ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(hndl, ptype);                                                         \
        TKIT_ASSERT(Onyx::IsResourcePoolValid<dim>(hndl, ptype),                                                       \
                    "[ONYX][RESOURCES] The handle {:#010x} (with id {}) does not contain a valid '{}' pool handle",    \
                    hndl, Onyx::Handle_GetResourcePoolId(hndl), ToString(ptype))

#    define ONYX_CHECK_RESOURCE_HANDLE(handle, rtype)                                                                  \
        ONYX_CHECK_RESOURCE_IS_NOT_NULL(handle);                                                                       \
        ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(handle, rtype);                                                            \
        ONYX_CHECK_RESOURCE_IS_VALID(handle, rtype);

#else
#    define ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_TYPE(...)
#    define ONYX_CHECK_HANDLE_HAS_VALID_RESOURCE_POOL_TYPE(...)
#    define ONYX_CHECK_HANDLE_HAS_RESOURCE_TYPE(...)
#    define ONYX_CHECK_HANDLE_HAS_RESOURCE_POOL_TYPE(...)
#    define ONYX_CHECK_RESOURCE_IS_NOT_NULL(...)
#    define ONYX_CHECK_RESOURCE_POOL_IS_NOT_NULL(...)
#    define ONYX_CHECK_RESOURCE_POOL_ID_IS_NOT_NULL(...)
#    define ONYX_CHECK_RESOURCE_IS_VALID(...)
#    define ONYX_CHECK_RESOURCE_IS_VALID_WITH_DIM(...)
#    define ONYX_CHECK_RESOURCE_POOL_IS_VALID(...)
#    define ONYX_CHECK_RESOURCE_POOL_IS_VALID_WITH_DIM(...)
#    define ONYX_CHECK_RESOURCE_HANDLE(...)
#endif

namespace Onyx
{
// handle contains the whole object identification, and is unambiguous per-program. no two valid handles that are equal
// can coexist. it contains the type in the upper bits and the actual hive id in the lower ones. a resource handle may
// also contain a pool id in the middle leftover bits
//
// ids are stored within the lower bits of the handle, and are used to index into the hive that holds the actual
// resources. they are usually ambiguous outside of its hive/array
//
// the same goes for pools (there can be pool handles or pool ids). a resource handle stores a combination of handle
// type, pool id and resource id. pool id is always null for some resources

// every handle type is its own type, so that passing one where another is expected does not compile. all of them
// convert to and from the untyped `Handle`, which compares against `NullHandle`. `Resource` and `ResourcePool` are that
// same untyped handle, and are reserved for the few places that deal with any kind of resource or pool (broad checks,
// mostly)
using Handle = TKit::BaseHandle<u<ONYX_RESOURCE_WIDTH>>;
using Resource = Handle;
using ResourcePool = Handle;
constexpr Handle NullHandle = TKit::NullHandle<u<ONYX_RESOURCE_WIDTH>>;

template <typename Tag> using TypedHandle = TKit::Handle<Tag, u<ONYX_RESOURCE_WIDTH>>;

using StaticMesh = TypedHandle<struct StaticMeshTag>;
using ParametricMesh = TypedHandle<struct ParametricMeshTag>;
using GlyphMesh = TypedHandle<struct GlyphMeshTag>;
using DynamicMesh = TypedHandle<struct DynamicMeshTag>;
using Font = TypedHandle<struct FontTag>;
using Material = TypedHandle<struct MaterialTag>;
using Bounds = TypedHandle<struct BoundsTag>;
using Sampler = TypedHandle<struct SamplerTag>;
using Image = TypedHandle<struct ImageTag>;
using Texture = TypedHandle<struct TextureTag>;
#ifdef ONYX_ENABLE_AUDIO
using Audio = TypedHandle<struct AudioTag>;
#endif
#ifdef ONYX_ENABLE_HOOKS
// both vertex and fragment hooks
using Hook = TypedHandle<struct HookTag>;
#endif

using StaticMeshPool = TypedHandle<struct StaticMeshPoolTag>;
using ParametricMeshPool = TypedHandle<struct ParametricMeshPoolTag>;
using FontPool = TypedHandle<struct FontPoolTag>;

// the ids every resource and resource pool hive is indexed with
using ResourceId = TypedHandle<struct ResourceIdTag>;
using ResourcePoolId = TypedHandle<struct ResourcePoolIdTag>;

constexpr Handle NullResource{ONYX_NULL_RESOURCE};
constexpr Handle NullResourcePool{ONYX_NULL_RESOURCE_POOL};

constexpr ResourceId NullResourceId{ONYX_NULL_RESOURCE_ID};
constexpr ResourcePoolId NullResourcePoolId{ONYX_NULL_RESOURCE_POOL_ID};

enum ResourceType : u8
{
    Resource_StaticMesh,
    Resource_ParametricMesh,
    Resource_GlyphMesh,
    Resource_DynamicMesh,
    Resource_Font,
    Resource_Material,
    Resource_Bounds,
    Resource_Sampler,
    Resource_Image,
    Resource_Texture,
#ifdef ONYX_ENABLE_AUDIO
    Resource_Audio,
#endif
#ifdef ONYX_ENABLE_HOOKS
    Resource_VertexHook,
    Resource_FragmentHook,
#endif
    Resource_Count,
    Resource_None = Resource_Count
};

static_assert(Resource_Count <= ONYX_POSSIBLE_RESOURCE_TYPES,
              "[ONYX][RESOURCES] The resource type count exceeds maximum resource types");

const char *ToString(ResourceType rtype);
constexpr bool Resource_HasPool(const ResourceType rtype)
{
    switch (rtype)
    {
    case Resource_StaticMesh:
    case Resource_ParametricMesh:
    case Resource_GlyphMesh:
    case Resource_DynamicMesh:
    case Resource_Font:
        return true;
    default:
        return false;
    }
}

// handles are re-used, so at some point generation tracking will be needed

constexpr u32 Handle_GetResourceTypeAsInteger(const Handle handle)
{
    return (handle.Value & ONYX_RESOURCE_TYPE_MASK) >> ONYX_RESOURCE_TYPE_SHIFT;
}

constexpr ResourceType Handle_GetResourceType(const Handle handle)
{
    return ResourceType(Handle_GetResourceTypeAsInteger(handle));
}

constexpr bool Handle_IsResourceNull(const Handle handle)
{
    return (handle.Value & ONYX_RESOURCE_ID_MASK) == NullResource.Value;
}
constexpr bool Handle_IsResourcePoolNull(const Handle handle)
{
    return (handle.Value & ONYX_RESOURCE_POOL_ID_MASK) == NullResourcePool.Value;
}

// this one is a bit niche
constexpr bool Handle_IsResourcePoolIdNull(const ResourcePoolId poolId)
{
    return ((poolId.Value << ONYX_RESOURCE_POOL_SHIFT) & ONYX_RESOURCE_POOL_ID_MASK) == NullResourcePool.Value;
}

constexpr ResourceId Handle_GetResourceId(const Handle handle)
{
    return ResourceId{handle.Value & ONYX_RESOURCE_ID_MASK};
}
constexpr ResourcePoolId Handle_GetResourcePoolId(const Handle handle)
{
    return ResourcePoolId{(handle.Value & ONYX_RESOURCE_POOL_ID_MASK) >> ONYX_RESOURCE_POOL_SHIFT};
}

constexpr ResourcePool Handle_GetResourcePool(const Handle handle)
{
    return Handle{(handle.Value & ONYX_RESOURCE_POOL_MASK) | NullResource.Value};
}

constexpr Resource Handle_CreateForResource(const ResourceType rtype, const ResourceId resourceId,
                                            const ResourcePoolId poolId = ResourcePoolId{ONYX_POSSIBLE_RESOURCE_POOLS})
{
    TKIT_ASSERT(rtype < Resource_Count,
                "[ONYX][RESOURCES] Cannot create a resource handle with an invalid resource type");
    TKIT_ASSERT(resourceId.Value <= ONYX_POSSIBLE_RESOURCE_IDS,
                "[ONYX][RESOURCES] Cannot create a resource handle with a resource id ({}) "
                "that exceeds the maximum bits allocated "
                "for it, as it would break the handle. Resource type: {}",
                resourceId, ToString(rtype));
    TKIT_ASSERT(poolId.Value <= ONYX_POSSIBLE_RESOURCE_POOLS,
                "[ONYX][RESOURCES] Cannot create a resource handle with a pool id ({}) that exceeds the maximum bits "
                "allocated "
                "for it, as it would break the handle. Resource type: {}",
                poolId, ToString(rtype));
    return Handle{(u32(rtype) << ONYX_RESOURCE_TYPE_SHIFT) | (poolId.Value << ONYX_RESOURCE_POOL_SHIFT) |
                  resourceId.Value};
}

constexpr ResourcePool Handle_CreateForResourcePool(const ResourceType rtype, const ResourcePoolId poolId)
{
    TKIT_ASSERT(Resource_HasPool(rtype),
                "[ONYX][RESOURCES] Cannot create a resource handle with an invalid resource type");
    TKIT_ASSERT(poolId.Value <= ONYX_POSSIBLE_RESOURCE_POOLS,
                "[ONYX][RESOURCES] Cannot create a resource handle with a pool id ({}) that exceeds the maximum bits "
                "allocated "
                "for it, as it would break the handle. Resource type: {}",
                poolId, ToString(rtype));
    return Handle{(u32(rtype) << ONYX_RESOURCE_TYPE_SHIFT) | (poolId.Value << ONYX_RESOURCE_POOL_SHIFT) |
                  NullResource.Value};
}
// namespace Resources

} // namespace Onyx
