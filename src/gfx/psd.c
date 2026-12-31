#include "dcp/gfx/psd.h"

#include <float.h>

static dcpBool dcpPsdFinite(float value)
{
    return (value >= -FLT_MAX && value <= FLT_MAX) ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_PoseSpaceDeformationBlendMatrices(const float *const *matrices, const float *weights,
                                                 dcpSize count, float blended[16])
{
    float temporary[16];
    float totalWeight;
    float weight;
    float sum;
    dcpSize matrix;
    dcpSize entry;
    dcpSize axis;

    if (matrices == DCP_NULL || weights == DCP_NULL || blended == DCP_NULL || count == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    totalWeight = 0.0f;
    for (matrix = 0; matrix < count; matrix++)
    {
        if (matrices[matrix] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (!dcpPsdFinite(weights[matrix]) || weights[matrix] < 0.0f)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        totalWeight += weights[matrix];
    }
    if (totalWeight <= 0.0f)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (entry = 0; entry < 16; entry++)
    {
        sum = 0.0f;
        for (matrix = 0; matrix < count; matrix++)
        {
            weight = weights[matrix] / totalWeight;
            if (!dcpPsdFinite(matrices[matrix][entry]))
            {
                return DCP_ERROR_INVALID_ARGUMENT;
            }
            sum += matrices[matrix][entry] * weight;
        }
        temporary[entry] = sum;
    }
    for (axis = 0; axis < 16; axis++)
    {
        blended[axis] = temporary[axis];
    }
    return DCP_OK;
}

DCP_Status DCP_PoseSpaceDeformationTransformPoint(const float matrix[16], float x, float y, float z,
                                                  float transformed[3])
{
    float w;

    if (matrix == DCP_NULL || transformed == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    w = matrix[12] * x + matrix[13] * y + matrix[14] * z + matrix[15];
    if (w == 0.0f)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    transformed[0] = (matrix[0] * x + matrix[1] * y + matrix[2] * z + matrix[3]) / w;
    transformed[1] = (matrix[4] * x + matrix[5] * y + matrix[6] * z + matrix[7]) / w;
    transformed[2] = (matrix[8] * x + matrix[9] * y + matrix[10] * z + matrix[11]) / w;
    return DCP_OK;
}

DCP_Status DCP_PoseSpaceDeformationIdentity(float identity[16])
{
    dcpU32 row;
    dcpU32 column;
    dcpU32 index;

    if (identity == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    index = 0;
    for (row = 0; row < 4; row++)
    {
        for (column = 0; column < 4; column++)
        {
            identity[index] = (row == column) ? 1.0f : 0.0f;
            index++;
        }
    }
    return DCP_OK;
}
