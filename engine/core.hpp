#pragma once

#include "onyx/core.hpp"
#include "tkit/utils/alias.hpp"
#include "tkit/utils/handle.hpp"
#include "tkit/utils/literals.hpp"
#include "tkit/utils/dimension.hpp"
#include "tkit/math/math.hpp"

#define ENGINE_DIMENSION_GETTER(varname)                                                                               \
    template <Dimension D> const auto &Get##varname() const                                                            \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }                                                                                                                  \
    template <Dimension D> auto &Get##varname()                                                                        \
    {                                                                                                                  \
        if constexpr (D == D2)                                                                                         \
            return varname##2;                                                                                         \
        else                                                                                                           \
            return varname##3;                                                                                         \
    }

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

using Handle = TKit::BaseHandle<u32>;
template <typename Tag> using TypedHandle = TKit::Handle<Tag, u32>;

constexpr Handle NullHandle = TKit::NullHandle<u32>;

using Viewport = TypedHandle<struct ViewportTag>;
using View = TypedHandle<struct ViewTag>;
using Context = TypedHandle<struct ContextTag>;
#ifdef ONYX_IS_EDITOR
using Camera = TypedHandle<struct CameraTag>;
#endif

template <typename T = void> using Result = Onyx::Result<T>;
using enum Onyx::ErrorCode;
} // namespace Engine
