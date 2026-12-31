#include "dcp/spec/percwgt.h"

#include <float.h>

struct DCP_PerceptualWeights
{
    const DCP_Allocator *allocator;
    dcpSize count;
    double *weights;
};

static DCP_Status dcpPerceptualSelectAllocator(const DCP_Allocator *requested,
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

static dcpBool dcpPerceptualIsPositiveFinite(double value)
{
    return value > 0.0 && value <= DBL_MAX ? DCP_TRUE : DCP_FALSE;
}

static DCP_Status dcpPerceptualBuild(DCP_PerceptualWeights **out, const double *weights,
                                     dcpSize count, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_PerceptualWeights *result;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (weights == DCP_NULL || count == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        if (!dcpPerceptualIsPositiveFinite(weights[index]))
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    status = dcpPerceptualSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (count > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    result =
        (DCP_PerceptualWeights *)DCP_AllocatorAllocate(selected, sizeof(DCP_PerceptualWeights));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->weights = (double *)DCP_AllocatorAllocate(selected, count * sizeof(double));
    if (result->weights == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->allocator = selected;
    result->count = count;
    for (index = 0; index < count; index++)
    {
        result->weights[index] = weights[index];
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_PerceptualWeightsCreate(DCP_PerceptualWeights **out, const double *weights,
                                       dcpSize count, const DCP_Allocator *allocator)
{
    return dcpPerceptualBuild(out, weights, count, allocator);
}

DCP_Status DCP_PerceptualWeightsCreateLinear(DCP_PerceptualWeights **out, dcpSize binCount,
                                             double lowFrequencyWeight, double highFrequencyWeight,
                                             const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_PerceptualWeights *result;
    double *values;
    dcpSize bin;
    double fraction;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (binCount == 0 || !dcpPerceptualIsPositiveFinite(lowFrequencyWeight) ||
        !dcpPerceptualIsPositiveFinite(highFrequencyWeight))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpPerceptualSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    if (binCount > ((dcpSize)-1) / sizeof(double))
    {
        return DCP_ERROR_OVERFLOW;
    }
    values = (double *)DCP_AllocatorAllocate(selected, binCount * sizeof(double));
    if (values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (bin = 0; bin < binCount; bin++)
    {
        if (binCount == 1)
        {
            fraction = 0.0;
        }
        else
        {
            fraction = (double)bin / (double)(binCount - 1);
        }
        values[bin] = lowFrequencyWeight + fraction * (highFrequencyWeight - lowFrequencyWeight);
    }
    status = DCP_PerceptualWeightsCreate(&result, values, binCount, selected);
    DCP_AllocatorDeallocate(selected, values);
    if (status != DCP_OK)
    {
        return status;
    }
    *out = result;
    return DCP_OK;
}

void DCP_PerceptualWeightsDestroy(DCP_PerceptualWeights *weights)
{
    if (weights == DCP_NULL)
    {
        return;
    }
    if (weights->weights != DCP_NULL)
    {
        DCP_AllocatorDeallocate(weights->allocator, weights->weights);
    }
    DCP_AllocatorDeallocate(weights->allocator, weights);
}

DCP_Status DCP_PerceptualWeightsSize(const DCP_PerceptualWeights *weights, dcpSize *size)
{
    if (weights == DCP_NULL || size == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *size = weights->count;
    return DCP_OK;
}

DCP_Status DCP_PerceptualWeightsWeight(const DCP_PerceptualWeights *weights, dcpSize bin,
                                       double *weight)
{
    if (weights == DCP_NULL || weight == DCP_NULL || bin >= weights->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *weight = weights->weights[bin];
    return DCP_OK;
}

DCP_Status DCP_PerceptualWeightsMaskingThreshold(const DCP_PerceptualWeights *weights, dcpSize bin,
                                                 double baseThreshold, double *threshold)
{
    double weight;

    if (threshold == DCP_NULL || weights == DCP_NULL || bin >= weights->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    weight = weights->weights[bin];
    *threshold = baseThreshold / weight;
    return DCP_OK;
}

DCP_Status DCP_PerceptualWeightsApply(const DCP_PerceptualWeights *weights,
                                      const double *coefficients, dcpSize count, double *result)
{
    dcpSize index;

    if (weights == DCP_NULL || (coefficients == DCP_NULL && count != 0) ||
        (result == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count != weights->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        result[index] = coefficients[index] * weights->weights[index];
    }
    return DCP_OK;
}

DCP_Status DCP_PerceptualWeightsInverse(const DCP_PerceptualWeights *weights,
                                        const double *coefficients, dcpSize count, double *result)
{
    dcpSize index;

    if (weights == DCP_NULL || (coefficients == DCP_NULL && count != 0) ||
        (result == DCP_NULL && count != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count != weights->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        result[index] = coefficients[index] / weights->weights[index];
    }
    return DCP_OK;
}
