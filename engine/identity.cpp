#include "identity.hpp"
#include <random>

namespace Engine
{
static u64 randomU64()
{
    // seeded once per thread from the OS, then fast
    thread_local std::mt19937_64 rng{std::random_device{}()};
    return rng();
}

Uuid Uuid::Random()
{
    return Uuid{randomU64()};
}
} // namespace Engine
