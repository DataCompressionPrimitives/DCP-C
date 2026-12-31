#include "dcp/spec/keydec.h"

#include "internal/dcpmath.h"

#include <float.h>

static DCP_Status dcpKeyframeSelectAllocator(const DCP_Allocator *requested,
                                             const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

static DCP_Status dcpKeyframeValidate(const double *times, const double *values,
                                      dcpSize sampleCount, double maxError)
{
    dcpSize index;

    if (times == DCP_NULL || values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (!(maxError >= 0.0) || !(maxError <= DBL_MAX))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 1; index < sampleCount; index++)
    {
        if (!(times[index] > times[index - 1]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    return DCP_OK;
}

static dcpBool dcpKeyframeWithinError(const double *times, const double *values,
                                      dcpSize dimensionCount, dcpSize left, dcpSize right,
                                      double maxError)
{
    double duration;
    double alpha;
    double interpolated;
    double error;
    double squared;
    dcpSize sample;
    dcpSize dimension;
    dcpSize leftBase;
    dcpSize rightBase;
    dcpSize sampleBase;

    duration = times[right] - times[left];
    for (sample = left + 1; sample < right; sample++)
    {
        alpha = (times[sample] - times[left]) / duration;
        leftBase = left * dimensionCount;
        rightBase = right * dimensionCount;
        sampleBase = sample * dimensionCount;
        squared = 0.0;
        for (dimension = 0; dimension < dimensionCount; dimension++)
        {
            interpolated = values[leftBase + dimension] +
                           alpha * (values[rightBase + dimension] - values[leftBase + dimension]);
            error = values[sampleBase + dimension] - interpolated;
            squared += error * error;
        }
        if (dcpMathSqrt(squared) > maxError)
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

DCP_Status DCP_KeyframeDecimatorSelect(const double *times, const double *values,
                                       dcpSize sampleCount, dcpSize dimensionCount, double maxError,
                                       const DCP_Allocator *allocator, dcpSize **keyframesOut,
                                       dcpSize *keyframeCountOut)
{
    const DCP_Allocator *selected;
    dcpSize *kept;
    dcpSize keptCount;
    dcpSize anchor;
    dcpSize farthest;
    dcpSize candidate;
    DCP_Status status;

    if (keyframesOut == DCP_NULL || keyframeCountOut == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *keyframesOut = DCP_NULL;
    *keyframeCountOut = 0;
    status = dcpKeyframeValidate(times, values, sampleCount, maxError);
    if (status != DCP_OK)
    {
        return status;
    }
    if (sampleCount == 0)
    {
        return DCP_OK;
    }
    status = dcpKeyframeSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (sampleCount > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    kept = (dcpSize *)DCP_AllocatorAllocate(selected, sampleCount * sizeof(dcpSize));
    if (kept == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    keptCount = 0;
    kept[keptCount] = 0;
    keptCount++;
    anchor = 0;
    while (anchor + 1 < sampleCount)
    {
        farthest = anchor + 1;
        for (candidate = anchor + 2; candidate < sampleCount; candidate++)
        {
            if (dcpKeyframeWithinError(times, values, dimensionCount, anchor, candidate, maxError))
            {
                farthest = candidate;
            }
            else
            {
                break;
            }
        }
        kept[keptCount] = farthest;
        keptCount++;
        anchor = farthest;
    }
    *keyframesOut = kept;
    *keyframeCountOut = keptCount;
    return DCP_OK;
}

DCP_Status DCP_KeyframeDecimatorReconstruct(const double *times, const double *values,
                                            dcpSize sampleCount, dcpSize dimensionCount,
                                            const dcpSize *keyframes, dcpSize keyframeCount,
                                            double *result)
{
    dcpSize segment;
    dcpSize sample;
    dcpSize dimension;
    dcpSize left;
    dcpSize right;
    dcpSize leftBase;
    dcpSize rightBase;
    dcpSize sampleBase;
    double alpha;
    DCP_Status status;

    if (keyframes == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpKeyframeValidate(times, values, sampleCount, 0.0);
    if (status != DCP_OK)
    {
        return status;
    }
    if (sampleCount != 0 && result == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (keyframeCount == 0)
    {
        if (sampleCount != 0)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        return DCP_OK;
    }
    for (segment = 0; segment < keyframeCount; segment++)
    {
        if (keyframes[segment] >= sampleCount)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (segment > 0 && keyframes[segment] <= keyframes[segment - 1])
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    segment = 0;
    for (sample = 0; sample < sampleCount; sample++)
    {
        while (segment + 2 < keyframeCount && keyframes[segment + 1] < sample)
        {
            segment++;
        }
        left = keyframes[segment];
        if (segment + 1 < keyframeCount)
        {
            right = keyframes[segment + 1];
        }
        else
        {
            right = keyframes[keyframeCount - 1];
        }
        leftBase = left * dimensionCount;
        rightBase = right * dimensionCount;
        sampleBase = sample * dimensionCount;
        if (left == right || sample == left)
        {
            for (dimension = 0; dimension < dimensionCount; dimension++)
            {
                result[sampleBase + dimension] = values[leftBase + dimension];
            }
        }
        else if (sample == right)
        {
            for (dimension = 0; dimension < dimensionCount; dimension++)
            {
                result[sampleBase + dimension] = values[rightBase + dimension];
            }
        }
        else
        {
            alpha = (times[sample] - times[left]) / (times[right] - times[left]);
            for (dimension = 0; dimension < dimensionCount; dimension++)
            {
                result[sampleBase + dimension] =
                    values[leftBase + dimension] +
                    alpha * (values[rightBase + dimension] - values[leftBase + dimension]);
            }
        }
    }
    return DCP_OK;
}
