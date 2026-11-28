// Vertex hook for the control center. Varyings: Height (float, smooth). Works in 2D and 3D.
//
// Moves every vertex up and down with a wave that travels along x, and hands the offset to the fragment hook as the
// Height varying. Pair it with height.frag, declared with the same varying. In 3D it also bends the tangent frame, so
// lighting follows the wave. A hook that leaves output.TBN alone keeps Onyx's frame.

#ifdef ONYX_DIMENSION_3D
// the tangent frame after lifting every point by a height h(x, z) of slope (dhdx, dhdz): the tangents are carried along
// the bent surface, the normal by the inverse transpose of the same deformation
float3x3 LiftFrame(const float3x3 tbn, const float dhdx, const float dhdz)
{
    const float3 t = tbn[0] + float3(0.0, dhdx * tbn[0].x + dhdz * tbn[0].z, 0.0);
    const float3 b = tbn[1] + float3(0.0, dhdx * tbn[1].x + dhdz * tbn[1].z, 0.0);
    const float3 n = tbn[2] - tbn[2].y * float3(dhdx, 0.0, dhdz);
    return float3x3(normalize(t), normalize(b), normalize(n));
}
#endif

export VertexHookOutput VertexHook(const VertexHookInput input)
{
    const float time = input.Globals.LoadF32(0);
    const float phase = 2.0 * time + 1.5 * input.WorldPosition.x;
    const float height = 0.3 * sin(phase);

    VertexHookOutput output;
    output.WorldPosition = input.WorldPosition;
    output.WorldPosition.y += height;
#ifdef ONYX_DIMENSION_3D
    output.TBN = LiftFrame(input.TBN, 0.45 * cos(phase), 0.0); // d(height)/dx
#endif
    output.Varyings.Height = height;
    return output;
}
