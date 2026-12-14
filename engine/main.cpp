#include "onyx/sanitizer_options.hpp"

namespace Engine
{
bool Initialize();
void Run();
void Terminate();
} // namespace Engine

int main()
{
    if (Engine::Initialize())
    {
        Engine::Run();
        Engine::Terminate();
    }
}
