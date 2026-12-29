#pragma once

#include "onyx/core.hpp"
#include "onyx/window.hpp"
#include "state.hpp"
#include "graph/core.hpp"

namespace Onyx
{
Window *CreateWindow(const WindowSpecs &specs = {});
void DestroyWindow(const Window *window);
void DestroyWindows();

template <Dimension D> Graph::DescriptorSetLayout GetDescriptorLayout(RenderPass pass);
Graph::DescriptorSetLayout GetDescriptorLayout(StandalonePass pass);

Graph::CommandPool FindAvailableCommandPool();

void MarkCommandPoolInUse(Graph::CommandPool pool, u64 inFlightValue);

Graph::CommandPool GetTransientGraphicsCommandPool();

bool IsMultiSampled();
#ifdef GRAPH_HAS_SHADER_COMPILATION_BACKEND
const char *GetNativeShadersPath();
inline bool CanCompileNativeShaders()
{
    return GetNativeShadersPath();
}
#endif

}; // namespace Onyx
