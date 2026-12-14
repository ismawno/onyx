#include "identity.hpp"
#include <random>

namespace Engine
{
static u64 randomU64()
{
    thread_local std::mt19937_64 rng{std::random_device{}()};
    u64 val;
    do
    {
        val = rng();
    } while (val <= Uuid::BuiltinReserved || val == TKit::Limits<u64>::Max());
    return val;
}

Uuid Uuid::Random()
{
    return Uuid{randomU64()};
}
} // namespace Engine
