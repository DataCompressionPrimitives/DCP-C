#include "dcp/gfx/stquat.h"

#include <float.h>

#include "../internal/dcpmath.h"

#define DCP_STQ_COMPONENT_MASK 1023U
#define DCP_STQ_COMPONENT_MAX ((float)0.70710678118654752440)

static dcpBool dcpStqFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

static float dcpStqAbs(float value)
{
    return value < 0.0f ? -value : value;
}

static dcpU32 dcpStqQuantize(float value)
{
    float clamped;
    float normalized;
    float scaled;

    clamped = value;
    if (clamped < -DCP_STQ_COMPONENT_MAX)
    {
        clamped = -DCP_STQ_COMPONENT_MAX;
    }
    if (clamped > DCP_STQ_COMPONENT_MAX)
    {
        clamped = DCP_STQ_COMPONENT_MAX;
    }
    normalized = (clamped + DCP_STQ_COMPONENT_MAX) / (2.0f * DCP_STQ_COMPONENT_MAX);
    scaled = normalized * (float)DCP_STQ_COMPONENT_MASK;
    if (!(scaled > 0.0f))
    {
        return 0;
    }
    scaled = scaled + 0.5f;
    if (scaled >= (float)DCP_STQ_COMPONENT_MASK)
    {
        return DCP_STQ_COMPONENT_MASK;
    }
    return (dcpU32)scaled;
}

static float dcpStqDequantize(dcpU32 value)
{
    float normalized;

    normalized = (float)value / (float)DCP_STQ_COMPONENT_MASK;
    return normalized * (2.0f * DCP_STQ_COMPONENT_MAX) - DCP_STQ_COMPONENT_MAX;
}

DCP_Status DCP_SmallestThreeQuaternionPack(float x, float y, float z, float w, dcpU32 *packed)
{
    double norm;
    float components[4];
    dcpU32 largest;
    dcpU32 index;
    dcpU32 shift;
    dcpU32 result;
    dcpU32 quantized;

    if (packed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!dcpStqFinite(x) || !dcpStqFinite(y) || !dcpStqFinite(z) || !dcpStqFinite(w))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    norm = dcpMathSqrt((double)x * (double)x + (double)y * (double)y + (double)z * (double)z +
                       (double)w * (double)w);
    if (norm == 0.0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    components[0] = (float)((double)x / norm);
    components[1] = (float)((double)y / norm);
    components[2] = (float)((double)z / norm);
    components[3] = (float)((double)w / norm);
    largest = 0;
    for (index = 1; index < 4; index++)
    {
        if (dcpStqAbs(components[index]) > dcpStqAbs(components[largest]))
        {
            largest = index;
        }
    }
    if (components[largest] < 0.0f)
    {
        for (index = 0; index < 4; index++)
        {
            components[index] = -components[index];
        }
    }
    result = largest & 3U;
    shift = 2;
    for (index = 0; index < 4; index++)
    {
        if (index == largest)
        {
            continue;
        }
        quantized = dcpStqQuantize(components[index]);
        result |= quantized << shift;
        shift += DCP_SMALLEST_THREE_COMPONENT_BITS;
    }
    *packed = result;
    return DCP_OK;
}

DCP_Status DCP_SmallestThreeQuaternionUnpack(dcpU32 packed, float quaternion[4])
{
    dcpU32 largest;
    dcpU32 index;
    dcpU32 shift;
    dcpU32 quantized;
    double sumSquares;
    double remainder;
    float value;

    if (quaternion == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    largest = packed & 3U;
    quaternion[0] = 0.0f;
    quaternion[1] = 0.0f;
    quaternion[2] = 0.0f;
    quaternion[3] = 0.0f;
    sumSquares = 0.0;
    shift = 2;
    for (index = 0; index < 4; index++)
    {
        if (index == largest)
        {
            continue;
        }
        quantized = (packed >> shift) & DCP_STQ_COMPONENT_MASK;
        value = dcpStqDequantize(quantized);
        quaternion[index] = value;
        sumSquares += (double)value * (double)value;
        shift += DCP_SMALLEST_THREE_COMPONENT_BITS;
    }
    remainder = 1.0 - sumSquares;
    if (remainder < 0.0)
    {
        remainder = 0.0;
    }
    quaternion[largest] = (float)dcpMathSqrt(remainder);
    return DCP_OK;
}
