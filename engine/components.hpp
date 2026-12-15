#pragma once

#include "identity.hpp"
#include "onyx/transform.hpp"
#include "onyx/color.hpp"
#include "tkit/container/ecs.hpp"

namespace Engine
{
using TKit::ComponentId;
using TKit::Entity;
using TKit::NullEntity;

TKIT_YAML_SERIALIZE_DECLARE_ENUM(ParametricMeshType)
enum ParametricMeshType : u8
{
    ParametricMesh_Stadium,
    ParametricMesh_RoundedRect,
    ParametricMesh_Capsule,
    ParametricMesh_RoundedBox,
    ParametricMesh_Torus,
};

template <Dimension D> struct MeshParameters;
template <> struct MeshParameters<D2>
{
    TKIT_YAML_SERIALIZE_DECLARE(MeshParameters)
    Onyx::StadiumParameters Stadium{1.f, 0.5f};
    Onyx::RoundedRectParameters RoundedRect{1.f, 1.f, 0.5f};
};
template <> struct MeshParameters<D3>
{
    TKIT_YAML_SERIALIZE_DECLARE(MeshParameters)
    Onyx::StadiumParameters Stadium{1.f, 0.5f};
    Onyx::RoundedRectParameters RoundedRect{1.f, 1.f, 0.5f};
    Onyx::CapsuleParameters Capsule{1.f, 0.5f};
    Onyx::RoundedBoxParameters RoundedBox{1.f, 1.f, 1.f, 0.5f};
    Onyx::TorusParameters Torus{0.5f, 0.5f};
};

struct NameComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(NameComponent)
    TKit::TierString Name;
};
template <Dimension D> struct TransformComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(TransformComponent)
    Onyx::Transform<D> Transform;
};
// with handles serialized (especially meshes, hive handles are not that problematic) we may run into issues at some
// point
template <Dimension D> struct StaticMeshComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(StaticMeshComponent)
    Identity<Onyx::StaticMesh> Mesh = NullIdentity;
    Onyx::Color Color = Onyx::Color_White;
};
template <Dimension D> struct ParametricMeshComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(ParametricMeshComponent)
    Onyx::ParametricMesh Mesh = Onyx::NullHandle;
    Onyx::Color Color = Onyx::Color_White;
    ParametricMeshType Type = ParametricMesh_Stadium;
    MeshParameters<D> Parameters{};

    template <typename F> void VisitParam(F func)
    {
        if (Type == ParametricMesh_Stadium)
            func(Parameters.Stadium);
        else if (Type == ParametricMesh_RoundedRect)
            func(Parameters.RoundedRect);
        if constexpr (D == D3)
        {
            if (Type == ParametricMesh_Capsule)
                func(Parameters.Capsule);
            else if (Type == ParametricMesh_RoundedBox)
                func(Parameters.RoundedBox);
            else if (Type == ParametricMesh_Torus)
                func(Parameters.Torus);
        }
    }
};
template <Dimension D> struct ContextComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(ContextComponent)
    Identity<Context> Context = NullIdentity;
};

template <Dimension D>
using ComponentsWithDimension =
    TKit::ComponentSet<TransformComponent<D>, StaticMeshComponent<D>, ParametricMeshComponent<D>, ContextComponent<D>>;
using ComponentsWithoutDimension = TKit::ComponentSet<NameComponent>;

template <Dimension D>
using AllComponentsWithDimension = TKit::MergeComponentSets<ComponentsWithoutDimension, ComponentsWithDimension<D>>;
using AllComponents =
    TKit::MergeComponentSets<ComponentsWithoutDimension, ComponentsWithDimension<D2>, ComponentsWithDimension<D3>>;

} // namespace Engine
