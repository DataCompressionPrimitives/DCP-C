#include "dcp/gfx/octnorm.h"

#include <float.h>

#include "../internal/dcpmath.h"

static dcpBool dcpOctFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

static float dcpOctAbs(float value)
{
    return value < 0.0f ? -value : value;
}

static float dcpOctSign(float value)
{
    return value >= 0.0f ? 1.0f : -1.0f;
}

static dcpU32 dcpOctRoundScale(float coordinate, dcpU32 mask)
{
    float scaled;
    dcpU32 rounded;

    scaled = (coordinate + 1.0f) * 0.5f * (float)mask;
    if (!(scaled > 0.0f))
    {
        return 0;
    }
    scaled = scaled + 0.5f;
    if (scaled >= (float)mask)
    {
        rounded = mask;
    }
    else
    {
        rounded = (dcpU32)scaled;
    }
    return rounded;
}

static dcpU32 dcpOctPackCoordinates(float octX, float octY, dcpU32 mask, dcpU32 bits)
{
    dcpU32 qx;
    dcpU32 qy;

    qx = dcpOctRoundScale(octX, mask);
    qy = dcpOctRoundScale(octY, mask);
    return qx | (qy << bits);
}

DCP_Status DCP_OctahedralNormalPack(float x, float y, float z, dcpU32 bits, dcpU32 *packed)
{
    dcpU32 mask;
    float length;
    float octX;
    float octY;
    float oldX;

    if (packed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bits < DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS || bits > DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpOctFinite(x) || !dcpOctFinite(y) || !dcpOctFinite(z))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    mask = (1U << bits) - 1U;
    length = dcpOctAbs(x) + dcpOctAbs(y) + dcpOctAbs(z);
    if (length == 0.0f)
    {
        *packed = dcpOctPackCoordinates(0.0f, 0.0f, mask, bits);
        return DCP_OK;
    }
    octX = x / length;
    octY = y / length;
    if (z < 0.0f)
    {
        oldX = octX;
        octX = (1.0f - dcpOctAbs(octY)) * dcpOctSign(oldX);
        octY = (1.0f - dcpOctAbs(oldX)) * dcpOctSign(octY);
    }
    *packed = dcpOctPackCoordinates(octX, octY, mask, bits);
    return DCP_OK;
}

DCP_Status DCP_OctahedralNormalUnpack(dcpU32 packed, dcpU32 bits, float normal[3])
{
    dcpU32 mask;
    dcpU32 qx;
    dcpU32 qy;
    float x;
    float y;
    float z;
    float oldX;
    float length;

    if (normal == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bits < DCP_OCTAHEDRAL_NORMAL_MINIMUM_BITS || bits > DCP_OCTAHEDRAL_NORMAL_MAXIMUM_BITS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    mask = (1U << bits) - 1U;
    qx = packed & mask;
    qy = (packed >> bits) & mask;
    x = ((float)qx / (float)mask) * 2.0f - 1.0f;
    y = ((float)qy / (float)mask) * 2.0f - 1.0f;
    z = 1.0f - dcpOctAbs(x) - dcpOctAbs(y);
    if (z < 0.0f)
    {
        oldX = x;
        x = (1.0f - dcpOctAbs(y)) * dcpOctSign(oldX);
        y = (1.0f - dcpOctAbs(oldX)) * dcpOctSign(y);
    }
    length =
        (float)dcpMathSqrt((double)x * (double)x + (double)y * (double)y + (double)z * (double)z);
    if (length == 0.0f)
    {
        normal[0] = 0.0f;
        normal[1] = 0.0f;
        normal[2] = 1.0f;
        return DCP_OK;
    }
    normal[0] = x / length;
    normal[1] = y / length;
    normal[2] = z / length;
    return DCP_OK;
}
