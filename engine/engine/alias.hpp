#pragma once

#include "onyx/core.hpp"
#include "tkit/utils/alias.hpp"
#include "tkit/utils/handle.hpp"
#include "tkit/utils/literals.hpp"
#include "tkit/utils/dimension.hpp"
#include "tkit/math/math.hpp"

namespace Engine
{
// Basically inherit all aliases from Toolkit
namespace Math = TKit::Math;
using namespace TKit::Alias;
using namespace TKit::Literals;
using TKit::D2;
using TKit::D3;
using TKit::D_Count;
using TKit::Dimension;
using YamlTree = TKit::YamlTree;
using ConstYamlNode = TKit::ConstYamlNode;
using YamlNode = TKit::YamlNode;

// every id type is its own type, so that passing one where another is expected does not compile. all of them convert
// to and from the untyped `Handle`, which compares against `NullHandle`
using Handle = TKit::BaseHandle<u32>;
template <typename Tag> using TypedHandle = TKit::Handle<Tag, u32>;

using Scene = TypedHandle<struct SceneTag>;
using Viewport = TypedHandle<struct ViewportTag>;
using View = TypedHandle<struct ViewTag>;
using Context = TypedHandle<struct ContextTag>;

template <typename T = void> using Result = Onyx::Result<T>;
using enum Onyx::ErrorCode;
} // namespace Engine
