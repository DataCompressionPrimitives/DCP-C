#include "dcp/media/facrvq.h"

#include "internal/dcpmath.h"

#include "mathutil.h"

static dcpBool dcpFactorizedRvqCodebooksValid(const DCP_FactorizedRvqCodebook *codebooks,
                                              dcpSize stageCount, dcpSize dimension)
{
    dcpSize stage;
    dcpSize entry;
    dcpSize axis;
    const DCP_FactorizedRvqCodebook *codebook;
    const float *candidate;

    if (codebooks == DCP_NULL || stageCount == 0 || dimension == 0)
    {
        return DCP_FALSE;
    }
    for (stage = 0; stage < stageCount; stage++)
    {
        codebook = &codebooks[stage];
        if (codebook->values == DCP_NULL || codebook->entryCount == 0 ||
            codebook->dimension != dimension)
        {
            return DCP_FALSE;
        }
        if (codebook->entryCount > ((dcpSize)-1) / dimension)
        {
            return DCP_FALSE;
        }
        for (entry = 0; entry < codebook->entryCount; entry++)
        {
            candidate = codebook->values + entry * dimension;
            for (axis = 0; axis < dimension; axis++)
            {
                if (!dcpMediaFloatFinite(candidate[axis]))
                {
                    return DCP_FALSE;
                }
            }
        }
    }
    return DCP_TRUE;
}

DCP_Status DCP_FactorizedRvqNormalize(const float *vector, dcpSize dimension, float *normalized)
{
    double norm;
    double length;
    dcpSize index;
    float value;

    if (vector == DCP_NULL || normalized == DCP_NULL || dimension == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    norm = 0.0;
    for (index = 0; index < dimension; index++)
    {
        value = vector[index];
        if (!dcpMediaFloatFinite(value))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        norm += (double)value * (double)value;
    }
    if (norm == 0.0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = dcpMathSqrt(norm);
    for (index = 0; index < dimension; index++)
    {
        normalized[index] = (float)((double)vector[index] / length);
    }
    return DCP_OK;
}

DCP_Status DCP_FactorizedRvqQuantize(const float *vector, dcpSize dimension,
                                     const DCP_FactorizedRvqCodebook *codebooks, dcpSize stageCount,
                                     dcpI32 *indices, float *reconstruction,
                                     const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    float *residual;
    dcpSize index;
    dcpSize stage;
    dcpSize entry;
    dcpSize axis;
    const DCP_FactorizedRvqCodebook *codebook;
    const float *candidate;
    const float *bestCandidate;
    double residualSquared;
    double bestDistance;
    double distance;
    double difference;
    float vectorValue;
    dcpI32 best;

    if (vector == DCP_NULL || indices == DCP_NULL || reconstruction == DCP_NULL || dimension == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < dimension; index++)
    {
        if (!dcpMediaFloatFinite(vector[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (!dcpFactorizedRvqCodebooksValid(codebooks, stageCount, dimension))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dimension > ((dcpSize)-1) / sizeof(float))
    {
        return DCP_ERROR_OVERFLOW;
    }
    residual = (float *)DCP_AllocatorAllocate(selected, dimension * sizeof(float));
    if (residual == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (axis = 0; axis < dimension; axis++)
    {
        residual[axis] = vector[axis];
        reconstruction[axis] = 0.0f;
    }
    for (stage = 0; stage < stageCount; stage++)
    {
        codebook = &codebooks[stage];
        residualSquared = 0.0;
        for (axis = 0; axis < dimension; axis++)
        {
            residualSquared += (double)residual[axis] * (double)residual[axis];
        }
        best = -1;
        bestDistance = 1.7976931348623157e308;
        bestCandidate = DCP_NULL;
        for (entry = 0; entry < codebook->entryCount; entry++)
        {
            candidate = codebook->values + entry * dimension;
            distance = 0.0;
            for (axis = 0; axis < dimension; axis++)
            {
                difference = (double)residual[axis] - (double)candidate[axis];
                distance += difference * difference;
            }
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = (dcpI32)entry;
                bestCandidate = candidate;
            }
        }
        if (best < 0 || bestDistance >= residualSquared)
        {
            indices[stage] = DCP_FACTORIZED_RVQ_SKIP;
            continue;
        }
        indices[stage] = best;
        for (axis = 0; axis < dimension; axis++)
        {
            vectorValue = bestCandidate[axis];
            residual[axis] -= vectorValue;
            reconstruction[axis] += vectorValue;
        }
    }
    DCP_AllocatorDeallocate(selected, residual);
    return DCP_OK;
}

DCP_Status DCP_FactorizedRvqReconstruct(const dcpI32 *indices, dcpSize indexCount,
                                        const DCP_FactorizedRvqCodebook *codebooks,
                                        dcpSize stageCount, float *reconstruction,
                                        dcpSize reconstructionCapacity)
{
    dcpSize dimension;
    dcpSize stage;
    dcpSize axis;
    dcpI32 token;
    const DCP_FactorizedRvqCodebook *codebook;
    const float *entry;

    if (indices == DCP_NULL || codebooks == DCP_NULL || reconstruction == DCP_NULL ||
        indexCount == 0 || indexCount != stageCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    codebook = &codebooks[0];
    if (codebook->values == DCP_NULL || codebook->entryCount == 0 || codebook->dimension == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    dimension = codebook->dimension;
    if (reconstructionCapacity < dimension)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (axis = 0; axis < dimension; axis++)
    {
        reconstruction[axis] = 0.0f;
    }
    for (stage = 0; stage < stageCount; stage++)
    {
        codebook = &codebooks[stage];
        if (codebook->values == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        token = indices[stage];
        if (token == DCP_FACTORIZED_RVQ_SKIP)
        {
            continue;
        }
        if (token < 0 || (dcpSize)token >= codebook->entryCount || codebook->dimension != dimension)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        entry = codebook->values + (dcpSize)token * dimension;
        for (axis = 0; axis < dimension; axis++)
        {
            reconstruction[axis] += entry[axis];
        }
    }
    return DCP_OK;
}
