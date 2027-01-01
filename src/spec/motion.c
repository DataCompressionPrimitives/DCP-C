#include "dcp/spec/motion.h"

#include <stdlib.h>

static DCP_Status dcpMotionValidate(const dcpU8 *frame, dcpI32 width, dcpI32 height)
{
    if (frame == DCP_NULL || width <= 0 || height <= 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_OK;
}

DCP_Status DCP_MotionFindBest(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 searchRadius, dcpI32 *bestDx, dcpI32 *bestDy,
                              dcpI64 *bestSad)
{
    dcpI32 dy;
    dcpI32 dx;
    dcpI32 y;
    dcpI32 x;
    dcpI32 sourceX;
    dcpI32 sourceY;
    dcpI32 compared;
    dcpI64 sad;
    dcpI64 best;

    if (bestDx == DCP_NULL || bestDy == DCP_NULL || bestSad == DCP_NULL ||
        dcpMotionValidate(previous, width, height) != DCP_OK ||
        dcpMotionValidate(current, width, height) != DCP_OK)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (searchRadius < 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *bestDx = 0;
    *bestDy = 0;
    best = DCP_I64_MAX;
    for (dy = -searchRadius; dy <= searchRadius; dy++)
    {
        for (dx = -searchRadius; dx <= searchRadius; dx++)
        {
            sad = 0;
            compared = 0;
            for (y = 0; y < height; y++)
            {
                sourceY = y - dy;
                if (sourceY < 0 || sourceY >= height)
                {
                    continue;
                }
                for (x = 0; x < width; x++)
                {
                    sourceX = x - dx;
                    if (sourceX < 0 || sourceX >= width)
                    {
                        continue;
                    }
                    sad += (dcpI64)abs(
                        (int)current[(dcpSize)y * (dcpSize)width + (dcpSize)x] -
                        (int)previous[(dcpSize)sourceY * (dcpSize)width + (dcpSize)sourceX]);
                    compared++;
                }
            }
            if (compared > 0 && sad < best)
            {
                best = sad;
                *bestDx = dx;
                *bestDy = dy;
            }
        }
    }
    *bestSad = best;
    return DCP_OK;
}

DCP_Status DCP_MotionPredict(const dcpU8 *previous, dcpI32 width, dcpI32 height, dcpI32 dx,
                             dcpI32 dy, dcpU8 *prediction)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 sourceX;
    dcpI32 sourceY;

    if (prediction == DCP_NULL || dcpMotionValidate(previous, width, height) != DCP_OK)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (y = 0; y < height; y++)
    {
        sourceY = y - dy;
        for (x = 0; x < width; x++)
        {
            sourceX = x - dx;
            if (sourceX >= 0 && sourceX < width && sourceY >= 0 && sourceY < height)
            {
                prediction[(dcpSize)y * (dcpSize)width + (dcpSize)x] =
                    previous[(dcpSize)sourceY * (dcpSize)width + (dcpSize)sourceX];
            }
            else
            {
                prediction[(dcpSize)y * (dcpSize)width + (dcpSize)x] = 0;
            }
        }
    }
    return DCP_OK;
}

DCP_Status DCP_MotionResidual(const dcpU8 *previous, const dcpU8 *current, dcpI32 width,
                              dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *residual)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 sourceX;
    dcpI32 sourceY;
    dcpU8 predicted;

    if (residual == DCP_NULL || dcpMotionValidate(previous, width, height) != DCP_OK ||
        dcpMotionValidate(current, width, height) != DCP_OK)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (y = 0; y < height; y++)
    {
        sourceY = y - dy;
        for (x = 0; x < width; x++)
        {
            sourceX = x - dx;
            predicted = 0;
            if (sourceX >= 0 && sourceX < width && sourceY >= 0 && sourceY < height)
            {
                predicted = previous[(dcpSize)sourceY * (dcpSize)width + (dcpSize)sourceX];
            }
            residual[(dcpSize)y * (dcpSize)width + (dcpSize)x] =
                (dcpU8)(current[(dcpSize)y * (dcpSize)width + (dcpSize)x] - predicted);
        }
    }
    return DCP_OK;
}

DCP_Status DCP_MotionReconstruct(const dcpU8 *previous, const dcpU8 *residual, dcpI32 width,
                                 dcpI32 height, dcpI32 dx, dcpI32 dy, dcpU8 *reconstructed)
{
    dcpI32 x;
    dcpI32 y;
    dcpI32 sourceX;
    dcpI32 sourceY;
    dcpU8 predicted;

    if (reconstructed == DCP_NULL || dcpMotionValidate(previous, width, height) != DCP_OK ||
        dcpMotionValidate(residual, width, height) != DCP_OK)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (y = 0; y < height; y++)
    {
        sourceY = y - dy;
        for (x = 0; x < width; x++)
        {
            sourceX = x - dx;
            predicted = 0;
            if (sourceX >= 0 && sourceX < width && sourceY >= 0 && sourceY < height)
            {
                predicted = previous[(dcpSize)sourceY * (dcpSize)width + (dcpSize)sourceX];
            }
            reconstructed[(dcpSize)y * (dcpSize)width + (dcpSize)x] =
                (dcpU8)(predicted + residual[(dcpSize)y * (dcpSize)width + (dcpSize)x]);
        }
    }
    return DCP_OK;
}
