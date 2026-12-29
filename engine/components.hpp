#pragma once

#include "identity.hpp"
#include "onyx/transform.hpp"
#include "onyx/context.hpp"
#include "tkit/container/ecs.hpp"

namespace Engine
{
using TKit::ComponentId;
using TKit::Entity;
using TKit::NullEntity;

TKIT_YAML_SERIALIZE_DECLARE_ENUM(MeshKind)
enum MeshKind : u8
{
    MeshKind_Static,
    MeshKind_Parametric,
};

TKIT_YAML_SERIALIZE_DECLARE_ENUM(ParametricMeshType)
enum ParametricMeshType : u8
{
    ParametricMesh_Stadium,
    ParametricMesh_RoundedRect,
    ParametricMesh_Capsule,
    ParametricMesh_RoundedBox,
    ParametricMesh_Torus,
};

template <Dimension D> struct MeshParameters
{
    TKIT_YAML_SERIALIZE_DECLARE(MeshParameters)
    Onyx::StadiumParameters Stadium{1.f, 0.5f};
    Onyx::RoundedRectParameters RoundedRect{1.f, 1.f, 0.5f};
    Onyx::ParametricFlags Flags = 0;
};
template <> struct MeshParameters<D3>
{
    TKIT_YAML_SERIALIZE_DECLARE(MeshParameters)
    Onyx::StadiumParameters Stadium{1.f, 0.5f};
    Onyx::RoundedRectParameters RoundedRect{1.f, 1.f, 0.5f};
    Onyx::CapsuleParameters Capsule{1.f, 0.5f};
    Onyx::RoundedBoxParameters RoundedBox{1.f, 1.f, 1.f, 0.5f};
    Onyx::TorusParameters Torus{0.5f, 0.5f};
    Onyx::ParametricFlags Flags = 0;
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
template <Dimension D> struct MeshComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(MeshComponent)
    Identity<Onyx::StaticMesh> StatMesh = NullIdentity;
    Onyx::ParametricMesh ParamMesh = Onyx::NullHandle;
    Onyx::Color Color = Onyx::Color_White;

    MeshParameters<D> Parameters{};
    MeshKind Kind = MeshKind_Static;
    ParametricMeshType ParamType = ParametricMesh_Stadium;

    template <typename F> void VisitParam(F func)
    {
        if (ParamType == ParametricMesh_Stadium)
            func(Parameters.Stadium);
        else if (ParamType == ParametricMesh_RoundedRect)
            func(Parameters.RoundedRect);
        if constexpr (D == D3)
        {
            if (ParamType == ParametricMesh_Capsule)
                func(Parameters.Capsule);
            else if (ParamType == ParametricMesh_RoundedBox)
                func(Parameters.RoundedBox);
            else if (ParamType == ParametricMesh_Torus)
                func(Parameters.Torus);
        }
    }
};
template <Dimension D> struct DirLightComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(DirLightComponent)
    Onyx::DirectionalLightParameters<D> Parameters{};
};
template <> struct DirLightComponent<D3>
{
    TKIT_YAML_SERIALIZE_DECLARE(DirLightComponent)
    Onyx::DirectionalLightParameters<D3> Parameters{};
    Identity<View> CascadeView = NullIdentity;
};

template <Dimension D> struct PointLightComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(PointLightComponent)
    Onyx::PointLightParameters<D> Parameters{};
};

struct SpotLightComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(SpotLightComponent)
    Onyx::SpotLightParameters Parameters{};
};

template <Dimension D> struct ContextComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(ContextComponent)
    Identity<Context> Context = NullIdentity;
};

template <Dimension D>
using ComponentsWithDimension =
    TKit::MergeComponentSets<TKit::ComponentSet<TransformComponent<D>, MeshComponent<D>, DirLightComponent<D>,
                                                PointLightComponent<D>, ContextComponent<D>>,
                             std::conditional_t<D == D3, SpotLightComponent, TKit::ComponentSet<>>>;

using ComponentsWithoutDimension = TKit::ComponentSet<NameComponent>;

template <Dimension D>
using AllComponentsWithDimension = TKit::MergeComponentSets<ComponentsWithoutDimension, ComponentsWithDimension<D>>;
using AllComponents =
    TKit::MergeComponentSets<ComponentsWithoutDimension, ComponentsWithDimension<D2>, ComponentsWithDimension<D3>>;

} // namespace Engine
