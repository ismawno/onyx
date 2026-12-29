#pragma once

#include "common.slang"

typedef StructuredBuffer<ParametricInstanceData2D, Std430DataLayout> ParametricInstances2D;
typedef StructuredBuffer<ParametricInstanceData3D, Std430DataLayout> ParametricInstances3D;

[UnscopedEnum]
enum ParametricShape : u32
{
    ParametricShape_Stadium,
    ParametricShape_RoundedRect,
    ParametricShape_Capsule,
    ParametricShape_RoundedBox,
    ParametricShape_Torus,
    ParametricShape_Ring,
};

typedef u32 ParametricFlags;
[UnscopedEnum]
enum ParametricFlagBit : ParametricFlags
{
    StadiumFlag_NoTopCap = 1U << 0,
    StadiumFlag_NoBottomCap = 1U << 1,

    RoundedRectFlag_NoTopLeftCap = 1U << 2,
    RoundedRectFlag_NoTopRightCap = 1U << 3,
    RoundedRectFlag_NoBottomLeftCap = 1U << 4,
    RoundedRectFlag_NoBottomRightCap = 1U << 5,
};

typedef u32 ParametricRegionFlags;

[UnscopedEnum]
enum StadiumRegion : ParametricRegionFlags
{
    StadiumRegion_Edge = 1U << 0,
    StadiumRegion_Moon = 1U << 1,
};

[UnscopedEnum]
enum RoundedRectRegion : ParametricRegionFlags
{
    RoundedRectRegion_HorizontalEdge = 1U << 0,
    RoundedRectRegion_VerticalEdge = 1U << 1,
    RoundedRectRegion_Moon = 1U << 2,
};

[UnscopedEnum]
enum CapsuleRegion : ParametricRegionFlags
{
    CapsuleRegion_Body = 1U << 0,
};

struct InstanceParameters
{
    f32 Payload[4];
    ParametricFlags Flags;
    ParametricShape Shape;
}

struct ParametricInstanceData2D
{
    InstanceData2D Data;
    u32 Alignment;
    u32 BoundsId;
    InstanceParameters Parameters;
}
struct ParametricInstanceData3D
{
    InstanceData3D Data;
    u32 Alignment;
    u32 BoundsId;
    InstanceParameters Parameters;
}

f32v2 GetParametricPosition(f32v2 pos, const InstanceParameters params, const ParametricRegionFlags region, const f32v2 alignment)
{
    if (params.Shape == ParametricShape_Stadium)
    {
        const f32 height = params.Payload[0];
        const f32 radius = params.Payload[1];

        const f32v2 dims = f32v2(2.f * radius, height);
        const f32v2 s = sign(pos);

        pos += 0.5f * (dims - 1.f) * s;
        if (bool(region & StadiumRegion_Edge))
            pos[1] += (radius - 0.5f) * s[1];
        pos -= f32v2(dims[0], 0.5f * height + radius) * alignment;
    }
    else if (params.Shape == ParametricShape_RoundedRect)
    {
        const f32 width = params.Payload[0];
        const f32 height = params.Payload[1];
        const f32 radius = params.Payload[2];

        const f32v2 dims = f32v2(width, height);
        const f32v2 s = sign(pos);

        pos += 0.5f * (dims - 1.f) * s;
        if (bool(region & RoundedRectRegion_HorizontalEdge))
            pos[0] += (radius - 0.5f) * s[0];
        if (bool(region & RoundedRectRegion_VerticalEdge))
            pos[1] += (radius - 0.5f) * s[1];

        pos -= (0.5f * dims + radius) * alignment;
    }
    return pos;
}

f32v3 GetParametricPosition(f32v3 pos, const f32v3 normal, const InstanceParameters params, const ParametricRegionFlags region, const f32v3 alignment)
{
    if (params.Shape == ParametricShape_Stadium)
    {
        const f32 height = params.Payload[0];
        const f32 radius = params.Payload[1];

        const f32v2 dims = f32v2(2.f * radius, height);
        const f32v2 s = sign(pos.xy);

        pos.xy += 0.5f * (dims - 1.f) * s;
        if (bool(region & StadiumRegion_Edge))
            pos[1] += (params.Payload[1] - 0.5f) * s[1];

        pos.xy -= f32v2(dims[0], 0.5f * height + radius) * alignment.xy;
    }
    else if (params.Shape == ParametricShape_RoundedRect)
    {
        const f32 width = params.Payload[0];
        const f32 height = params.Payload[1];
        const f32 radius = params.Payload[2];

        const f32v2 dims = f32v2(width, height);
        const f32v2 s = sign(pos.xy);
        pos.xy += 0.5f * (dims - 1.f) * s;
        if (bool(region & RoundedRectRegion_HorizontalEdge))
            pos[0] += (radius - 0.5f) * s[0];
        if (bool(region & RoundedRectRegion_VerticalEdge))
            pos[1] += (radius - 0.5f) * s[1];

        pos.xy -= (0.5f * dims + radius) * alignment.xy;
    }
    else if (params.Shape == ParametricShape_Capsule)
    {
        const f32 height = params.Payload[0];
        const f32 radius = params.Payload[1];
        const f32 diam = 2.f * radius;

        const f32v3 dims = f32v3(diam, height, diam);
        if (bool(region & CapsuleRegion_Body))
            pos *= dims;
        else
        {
            f32v3 dir = pos;
            const f32 s = sign(dir.y);
            dir.y -= 0.5f * s;
            pos += (radius - 0.5f) * normalize(dir);
            pos[1] += 0.5f * (dims[1] - 1.f) * s;
        }
        pos -= f32v3(diam, 0.5f * height + radius, diam) * alignment;
    }
    else if (params.Shape == ParametricShape_RoundedBox)
    {
        const f32 width = params.Payload[0];
        const f32 height = params.Payload[1];
        const f32 depth = params.Payload[2];
        const f32 radius = params.Payload[3];

        const f32v3 dims = f32v3(width, height, depth);
        pos += 0.5f * (dims - 1.f) * sign(pos);
        pos += (radius - 0.5f) * normal;
        pos -= (0.5f * dims + radius) * alignment;
    }
    else if (params.Shape == ParametricShape_Torus)
    {
        const f32 iradius = params.Payload[0];
        const f32 oradius = params.Payload[1];

        const f32 shiftedRadius = iradius - 0.5f;
        const f32 oradius2 = 2.f * oradius;
        const f32 iradius2 = 2.f * shiftedRadius;

        const f32v2 dir = pos.xz;
        pos.xz += (oradius - 0.5f) * normalize(dir);
        pos += shiftedRadius * normal;
        pos -= f32v3(oradius2 + iradius2, 2.f * (iradius + iradius2), oradius2 + iradius2) * alignment;
    }
    return pos;
}

bool CheckParametricFragment(f32v2 pos, const u32v2 shapeInfo, const ParametricFlags flags)
{
    const u32 shape = shapeInfo[0];
    const u32 region = shapeInfo[1];
    if (shape == ParametricShape_Stadium && bool(region & StadiumRegion_Moon))
    {
        const f32 sy = sign(pos.y);
        if (sy < 0.f && bool(flags & StadiumFlag_NoBottomCap))
            return true;
        if (sy > 0.f && bool(flags & StadiumFlag_NoTopCap))
            return true;

        pos.y -= 0.5f * sy;
        const f32 len = 4.f * dot(pos, pos);
        if (len > 1.f)
            return false;
    }
    else if (shape == ParametricShape_RoundedRect && bool(region & RoundedRectRegion_Moon))
    {
        const f32v2 sg = sign(pos);
        if (sg[0] < 0.f && sg[1] < 0.f && bool(flags & RoundedRectFlag_NoBottomLeftCap))
            return true;
        if (sg[0] < 0.f && sg[1] > 0.f && bool(flags & RoundedRectFlag_NoTopLeftCap))
            return true;
        if (sg[0] > 0.f && sg[1] < 0.f && bool(flags & RoundedRectFlag_NoBottomRightCap))
            return true;
        if (sg[0] > 0.f && sg[1] > 0.f && bool(flags & RoundedRectFlag_NoTopRightCap))
            return true;

        pos -= 0.5f * sg;
        const f32 len = 4.f * dot(pos, pos);
        if (len > 1.f)
            return false;
    }

    return true;
}

bool CheckParametricFragment(f32v3 pos, const u32v2 shapeInfo, const ParametricFlags flags)
{
    const u32 shape = shapeInfo[0];
    const u32 region = shapeInfo[1];
    if (shape == ParametricShape_Stadium && bool(region & StadiumRegion_Moon))
    {
        f32v2 p = pos.xy;

        const f32 sy = sign(p.y);
        if (sy < 0.f && bool(flags & StadiumFlag_NoBottomCap))
            return true;
        if (sy > 0.f && bool(flags & StadiumFlag_NoTopCap))
            return true;

        p.y -= 0.5f * sy;
        const f32 len = 4.f * dot(p, p);
        if (len > 1.f)
            return false;
    }
    else if (shape == ParametricShape_RoundedRect && bool(region & RoundedRectRegion_Moon))
    {
        f32v2 p = pos.xy;
        const f32v2 sg = sign(p);
        if (sg[0] < 0.f && sg[1] < 0.f && bool(flags & RoundedRectFlag_NoBottomLeftCap))
            return true;
        if (sg[0] < 0.f && sg[1] > 0.f && bool(flags & RoundedRectFlag_NoTopLeftCap))
            return true;
        if (sg[0] > 0.f && sg[1] < 0.f && bool(flags & RoundedRectFlag_NoBottomRightCap))
            return true;
        if (sg[0] > 0.f && sg[1] > 0.f && bool(flags & RoundedRectFlag_NoTopRightCap))
            return true;

        p -= 0.5f * sg;
        const f32 len = 4.f * dot(p, p);
        if (len > 1.f)
            return false;
    }
    return true;
}
