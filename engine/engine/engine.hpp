#pragma once

#include "alias.hpp"
#include "onyx/gui.hpp"
#include "tkit/container/ecs.hpp"

namespace Engine
{
bool Initialize();
void Terminate();
void Run();

constexpr Handle NullHandle = TKit::Limits<Handle>::Max();

struct ProjectSettings
{
    TKIT_YAML_SERIALIZE_DECLARE(ProjectSettings)
    Onyx::GuiFlags GuiFlags = Onyx::GuiFlag_Docking;
    Onyx::PresentMode PresentMode = Onyx::PresentMode_Immediate;
    f32 DeltaTargetMillis = 0.f;
    TKit::Timespan GetDeltaTarget() const
    {
        return TKit::Timespan::FromMilliseconds(DeltaTargetMillis);
    }
};
} // namespace Engine
