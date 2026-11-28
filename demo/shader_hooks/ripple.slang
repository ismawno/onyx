// Vertex and fragment hook in one file, for the control center. Varyings: Ripple (float, smooth). Works in 2D and 3D.
//
// Load this same file as both the vertex and the fragment hook of a dimension, with the varying declared on both. Each
// compile only links the function of its own stage, but the whole file must compile for both, so both need to see the
// varying.
//
// Rings travel out from the world origin: the vertex hook pushes vertices in and out along them, and the fragment hook
// shades by the same wave, which reaches it as the Ripple varying. In 3D the vertex hook also bends the tangent frame,
// so lighting follows the rings.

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
#ifdef ONYX_DIMENSION_3D
    // rings on the floor plane, so they read the same from any height
    const float dist = length(input.WorldPosition.xz);
#else
    const float dist = length(input.WorldPosition);
#endif
    const float ripple = sin(3.0 * dist - 3.0 * time);

    VertexHookOutput output;
    output.WorldPosition = input.WorldPosition;
#ifdef ONYX_DIMENSION_3D
    output.WorldPosition.y += 0.15 * ripple;
    // the slope of 0.15 * sin(3 r - 3 t) along x and z, with r the distance to the origin on the floor plane
    const float slope = 0.45 * cos(3.0 * dist - 3.0 * time) / max(dist, 1e-4);
    output.TBN = LiftFrame(input.TBN, slope * input.WorldPosition.x, slope * input.WorldPosition.z);
#else
    output.WorldPosition *= 1.0 + 0.04 * ripple;
#endif
    output.Varyings.Ripple = ripple;
    return output;
}

export FragmentHookOutput FragmentHook(const FragmentHookInput input)
{
    const float t = 0.5 + 0.5 * input.Varyings.Ripple;

    FragmentHookOutput output;
    output.Color = float4(input.Color.rgb * lerp(0.4, 1.2, t), input.Color.a);
    output.Outputs.Mask = float4(t, t, t, 1.0);
    return output;
}
