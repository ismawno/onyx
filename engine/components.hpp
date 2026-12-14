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

enum StaticMeshType : u8
{
    StaticMesh_Triangle,
    StaticMesh_Quad,
    StaticMesh_Box,
    StaticMesh_Sphere,
    StaticMesh_Cylinder,
    StaticMesh_Custom,
    StaticMesh_None,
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
    StaticMeshType Type = StaticMesh_None;
};
template <Dimension D> struct ContextComponent
{
    TKIT_YAML_SERIALIZE_DECLARE(ContextComponent)
    Identity<Context> Context = NullIdentity;
};

template <Dimension D>
using ComponentsWithDimension = TKit::ComponentSet<TransformComponent<D>, StaticMeshComponent<D>, ContextComponent<D>>;
using ComponentsWithoutDimension = TKit::ComponentSet<NameComponent>;

template <Dimension D>
using AllComponentsWithDimension =
    TKit::ComponentSet<NameComponent, TransformComponent<D>, StaticMeshComponent<D>, ContextComponent<D>>;

using AllComponents =
    TKit::MergeComponentSets<ComponentsWithoutDimension, ComponentsWithDimension<D2>, ComponentsWithDimension<D3>>;

} // namespace Engine
