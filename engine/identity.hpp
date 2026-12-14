#pragma once

#include "alias.hpp"
#include "tkit/container/hash_map.hpp"

namespace Engine
{
struct Uuid
{
    TKIT_YAML_SERIALIZE_DECLARE(Uuid)
    constexpr Uuid() = default;
    constexpr explicit Uuid(const u64 id) : Value(id)
    {
    }

    static Uuid Random();
    friend constexpr bool operator==(const Uuid &l, const Uuid &r)
    {
        return l.Value == r.Value;
    }

    u64 Value;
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

enum IdentityMode : u8
{
    IdentityMode_Undo,
    IdentityMode_Project
};

struct IdentityContext
{
    IdentityMode Mode = IdentityMode_Undo;
    const UuidMap *Map = nullptr;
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
            if (Engine::t_IdentityContext.Map)
                id.Id = Engine::t_IdentityContext.Map->At(id.Uuid);

            return YamlReadResult::Ok();
        }
        else
        {
            TKIT_RETURN_IF_FAILED(node["Uuid"].TryRead(id.Uuid));
            return node["Id"].TryRead(id.Id);
        }
    }
};
