#pragma once

#include "core.hpp"
#include "tkit/container/hash_map.hpp"

namespace Engine
{
enum BuiltinResource : u8
{
    BuiltinResource_None,
    BuiltinResource_Triangle2,
    BuiltinResource_Quad2,
    BuiltinResource_Triangle3,
    BuiltinResource_Quad3,
    BuiltinResource_Box,
    BuiltinResource_Sphere,
    BuiltinResource_Cylinder,
    BuiltinResource_DefaultSampler,
    BuiltinResource_DefaultFont,
};

struct Uuid
{
    TKIT_YAML_SERIALIZE_IGNORE_BEGIN()
    static constexpr u64 BuiltinReserved = 1024;
    TKIT_YAML_SERIALIZE_IGNORE_END()

    TKIT_YAML_SERIALIZE_DECLARE(Uuid)
    constexpr Uuid() = default;
    constexpr explicit Uuid(const u64 id) : Value(id)
    {
        TKIT_ASSERT(id != 0, "[ONYX][ENGINE] UUIDs cannot be zero!");
    }

    // constexpr BuiltinResource GetBuiltin() const
    // {
    //     if (Value < BuiltinReserved)
    //         return BuiltinResource(Value);
    //     return BuiltinResource_None;
    // }

    static Uuid Random();
    static constexpr Uuid Builtin(const BuiltinResource br)
    {
        return Uuid{u64(br)};
    }

    friend constexpr bool operator==(const Uuid &l, const Uuid &r)
    {
        return l.Value == r.Value;
    }

    u64 Value = TKit::Limits<u64>::Max();
};

} // namespace Engine

template <> struct std::hash<Engine::Uuid>
{
    std::size_t operator()(const Engine::Uuid uuid) const noexcept
    {
        return std::size_t{uuid.Value};
    }
};
template <> struct fmt::formatter<Engine::Uuid> : fmt::formatter<TKit::u64>
{
    auto format(const Engine::Uuid uuid, fmt::format_context &ctx) const
    {
        return fmt::formatter<TKit::u64>::format(uuid.Value, ctx);
    }
};

namespace Engine
{
constexpr Uuid NullUuid = Uuid{TKit::Limits<u64>::Max()};
using UuidMap = TKit::TierHashMap<Uuid, Handle>;
struct AssetRegistry;

enum IdentityMode : u8
{
    IdentityMode_Undo,
    IdentityMode_Project
};

struct IdentityContext
{
    IdentityMode Mode = IdentityMode_Undo;
    const UuidMap *Map = nullptr;
    AssetRegistry *Assets = nullptr;
};

inline thread_local IdentityContext t_IdentityContext{};

class IdentityScope
{
    TKIT_NON_COPYABLE(IdentityScope)
  public:
    IdentityScope(const IdentityContext ctx) : m_Previous(t_IdentityContext)
    {
        t_IdentityContext = ctx;
    }
    ~IdentityScope()
    {
        t_IdentityContext = m_Previous;
    }

  private:
    IdentityContext m_Previous;
};

// TODO(Isma): This is a trap for generic handle types!! as Handle and Onyx::Resource are an alias. handle this somehow?
template <typename HandleType> constexpr bool IsAssetHandle()
{
    return std::is_same_v<HandleType, Onyx::Resource> || std::is_same_v<HandleType, Onyx::StaticMesh> ||
           std::is_same_v<HandleType, Onyx::Font> || std::is_same_v<HandleType, Onyx::Audio> ||
           std::is_same_v<HandleType, Onyx::Hook>;
}

template <typename HandleType = Handle> struct Identity
{
    using BaseHandleType = TKit::BaseHandle<decltype(HandleType::Value)>;

    constexpr Identity() = default;
    explicit Identity(const HandleType id) : Uuid(Uuid::Random()), Id(id)
    {
    }
    constexpr Identity(const HandleType id, const Engine::Uuid uuid) : Uuid(uuid), Id(id)
    {
    }

    template <typename Other>
        requires(std::same_as<Other, BaseHandleType> && !std::same_as<HandleType, BaseHandleType>)
    constexpr Identity(const Identity<Other> &other) : Uuid(other.Uuid), Id(other.Id)
    {
    }

    Engine::Uuid Uuid = NullUuid;
    HandleType Id{};

    friend constexpr bool operator==(const Identity &l, const Identity &r)
    {
        return l.Id == r.Id && l.Uuid == r.Uuid;
    }
};

constexpr Identity NullIdentity{NullHandle, NullUuid};
} // namespace Engine
