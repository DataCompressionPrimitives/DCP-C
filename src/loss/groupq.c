#include "dcp/loss/groupq.h"

#include "lossutil.h"

static const float dcpGroupNf4Levels[16] = {-1.0f,
                                            -0.6961928009986877f,
                                            -0.5250730514526367f,
                                            -0.39491748809814453f,
                                            -0.28444138169288635f,
                                            -0.18477343022823334f,
                                            -0.09105003625154495f,
                                            0.0f,
                                            0.07958029955625534f,
                                            0.16093020141124725f,
                                            0.24611230194568634f,
                                            0.33791524171829224f,
                                            0.44070982933044434f,
                                            0.5626170039176941f,
                                            0.7229568362236023f,
                                            1.0f};

struct DCP_GroupWiseQuantized
{
    dcpSize valueCount;
    dcpSize groupSize;
    DCP_GroupFormat format;
    dcpSize outlierLimit;
    dcpSize groupCount;
    float *scales;
    dcpI8 *codes;
    dcpSize *outlierCounts;
    dcpSize *outlierIndices;
    float *outlierValues;
    const DCP_Allocator *allocator;
};

static dcpSize dcpGroupNearestNf4(float value)
{
    dcpSize best;
    float bestDistance;
    dcpSize index;
    float distance;

    best = 0;
    bestDistance = 3.4028234663852886e38f;
    for (index = 0; index < 16; index++)
    {
        distance = dcpLossAbsFloat(value - dcpGroupNf4Levels[index]);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = index;
        }
    }
    return best;
}

DCP_Status DCP_GroupWiseQuantize(DCP_GroupWiseQuantized **out, const float *values, dcpSize count,
                                 dcpSize groupSize, DCP_GroupFormat format, dcpSize outlierLimit,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_GroupWiseQuantized *result;
    dcpSize groupCount;
    dcpSize maximumQuantized;
    dcpSize maxGroupLength;
    dcpU8 *isOutlier;
    dcpSize group;
    dcpSize start;
    dcpSize end;
    dcpSize length;
    dcpSize index;
    dcpSize selectedOutliers;
    dcpSize outlierPosition;
    dcpSize best;
    float bestAbs;
    float magnitude;
    float maximum;
    float scale;
    float normalized;
    dcpI64 rounded;
    dcpSize allocationSize;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((values == DCP_NULL && count != 0) || groupSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (format != DCP_GROUP_FORMAT_INT4 && format != DCP_GROUP_FORMAT_INT3 &&
        format != DCP_GROUP_FORMAT_NF4)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    groupCount = count == 0 ? 0 : ((count - 1) / groupSize) + 1;
    maximumQuantized = format == DCP_GROUP_FORMAT_INT3 ? 3 : 7;
    selected = dcpLossAllocator(allocator);
    result =
        (DCP_GroupWiseQuantized *)DCP_AllocatorAllocate(selected, sizeof(DCP_GroupWiseQuantized));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->valueCount = count;
    result->groupSize = groupSize;
    result->format = format;
    result->outlierLimit = outlierLimit;
    result->groupCount = groupCount;
    result->scales = DCP_NULL;
    result->codes = DCP_NULL;
    result->outlierCounts = DCP_NULL;
    result->outlierIndices = DCP_NULL;
    result->outlierValues = DCP_NULL;
    result->allocator = selected;
    maxGroupLength = groupSize < count ? groupSize : count;
    if ((groupCount != 0 && (!dcpLossSizeMul(groupCount, sizeof(float), &allocationSize))) ||
        (count != 0 && !dcpLossSizeMul(count, sizeof(dcpI8), &allocationSize)) ||
        (groupCount != 0 && (!dcpLossSizeMul(groupCount, sizeof(dcpSize), &allocationSize))) ||
        (count != 0 && !dcpLossSizeMul(count, sizeof(dcpSize), &allocationSize)) ||
        (count != 0 && !dcpLossSizeMul(count, sizeof(float), &allocationSize)))
    {
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OVERFLOW;
    }
    if (groupCount != 0)
    {
        result->scales = (float *)DCP_AllocatorAllocate(selected, groupCount * sizeof(float));
        result->outlierCounts =
            (dcpSize *)DCP_AllocatorAllocate(selected, groupCount * sizeof(dcpSize));
    }
    if (count != 0)
    {
        result->codes = (dcpI8 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI8));
        result->outlierIndices =
            (dcpSize *)DCP_AllocatorAllocate(selected, count * sizeof(dcpSize));
        result->outlierValues = (float *)DCP_AllocatorAllocate(selected, count * sizeof(float));
    }
    isOutlier = DCP_NULL;
    if (maxGroupLength != 0)
    {
        isOutlier = (dcpU8 *)DCP_AllocatorAllocate(selected, maxGroupLength * sizeof(dcpU8));
    }
    if ((groupCount != 0 && (result->scales == DCP_NULL || result->outlierCounts == DCP_NULL)) ||
        (count != 0 && (result->codes == DCP_NULL || result->outlierIndices == DCP_NULL ||
                        result->outlierValues == DCP_NULL)) ||
        (maxGroupLength != 0 && isOutlier == DCP_NULL))
    {
        DCP_AllocatorDeallocate(selected, result->scales);
        DCP_AllocatorDeallocate(selected, result->codes);
        DCP_AllocatorDeallocate(selected, result->outlierCounts);
        DCP_AllocatorDeallocate(selected, result->outlierIndices);
        DCP_AllocatorDeallocate(selected, result->outlierValues);
        DCP_AllocatorDeallocate(selected, isOutlier);
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        result->codes[index] = 0;
    }
    for (group = 0; group < groupCount; group++)
    {
        start = group * groupSize;
        end = start + groupSize;
        if (end > count)
        {
            end = count;
        }
        length = end - start;
        for (index = 0; index < length; index++)
        {
            isOutlier[index] = 0;
        }
        selectedOutliers = outlierLimit < length ? outlierLimit : length;
        outlierPosition = 0;
        {
            dcpSize selection;
            for (selection = 0; selection < selectedOutliers; selection++)
            {
                best = (dcpSize)-1;
                bestAbs = 0.0f;
                for (index = 0; index < length; index++)
                {
                    if (isOutlier[index] != 0)
                    {
                        continue;
                    }
                    magnitude = dcpLossAbsFloat(values[start + index]);
                    if (magnitude > bestAbs)
                    {
                        bestAbs = magnitude;
                        best = index;
                    }
                }
                if (best == (dcpSize)-1 || bestAbs == 0.0f)
                {
                    break;
                }
                isOutlier[best] = 1;
                result->outlierIndices[start + outlierPosition] = start + best;
                result->outlierValues[start + outlierPosition] = values[start + best];
                outlierPosition++;
            }
        }
        result->outlierCounts[group] = outlierPosition;
        maximum = 0.0f;
        for (index = 0; index < length; index++)
        {
            if (isOutlier[index] != 0)
            {
                continue;
            }
            magnitude = dcpLossAbsFloat(values[start + index]);
            if (magnitude > maximum)
            {
                maximum = magnitude;
            }
        }
        if (format == DCP_GROUP_FORMAT_NF4)
        {
            result->scales[group] = maximum;
            for (index = 0; index < length; index++)
            {
                if (isOutlier[index] != 0)
                {
                    continue;
                }
                normalized = maximum == 0.0f ? 0.0f : values[start + index] / maximum;
                result->codes[start + index] = (dcpI8)dcpGroupNearestNf4(normalized);
            }
        }
        else
        {
            scale = maximum == 0.0f ? 0.0f : maximum / (float)maximumQuantized;
            result->scales[group] = scale;
            for (index = 0; index < length; index++)
            {
                if (isOutlier[index] != 0)
                {
                    continue;
                }
                if (scale == 0.0f)
                {
                    result->codes[start + index] = 0;
                }
                else
                {
                    rounded = dcpLossRoundFloatI64(values[start + index] / scale);
                    if (rounded < -(dcpI64)maximumQuantized)
                    {
                        rounded = -(dcpI64)maximumQuantized;
                    }
                    if (rounded > (dcpI64)maximumQuantized)
                    {
                        rounded = (dcpI64)maximumQuantized;
                    }
                    result->codes[start + index] = (dcpI8)rounded;
                }
            }
        }
    }
    DCP_AllocatorDeallocate(selected, isOutlier);
    *out = result;
    return DCP_OK;
}

void DCP_GroupWiseQuantizedDestroy(DCP_GroupWiseQuantized *quantized)
{
    if (quantized == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(quantized->allocator, quantized->scales);
    DCP_AllocatorDeallocate(quantized->allocator, quantized->codes);
    DCP_AllocatorDeallocate(quantized->allocator, quantized->outlierCounts);
    DCP_AllocatorDeallocate(quantized->allocator, quantized->outlierIndices);
    DCP_AllocatorDeallocate(quantized->allocator, quantized->outlierValues);
    DCP_AllocatorDeallocate(quantized->allocator, quantized);
}

DCP_Status DCP_GroupWiseDequantize(const DCP_GroupWiseQuantized *quantized, float *values,
                                   dcpSize capacity)
{
    dcpSize group;
    dcpSize start;
    dcpSize end;
    dcpSize index;
    dcpSize entry;
    dcpSize flat;
    float scale;

    if (quantized == DCP_NULL || (values == DCP_NULL && quantized->valueCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (group = 0; group < quantized->groupCount; group++)
    {
        start = group * quantized->groupSize;
        end = start + quantized->groupSize;
        if (end > quantized->valueCount)
        {
            end = quantized->valueCount;
        }
        scale = quantized->scales[group];
        for (index = start; index < end; index++)
        {
            if (quantized->format == DCP_GROUP_FORMAT_NF4)
            {
                values[index] = dcpGroupNf4Levels[(dcpU32)(dcpU8)quantized->codes[index]] * scale;
            }
            else
            {
                values[index] = (float)quantized->codes[index] * scale;
            }
        }
        for (entry = 0; entry < quantized->outlierCounts[group]; entry++)
        {
            flat = start + entry;
            values[quantized->outlierIndices[flat]] = quantized->outlierValues[flat];
        }
    }
    return DCP_OK;
}

DCP_Status DCP_GroupWiseValueCount(const DCP_GroupWiseQuantized *quantized, dcpSize *count)
{
    if (quantized == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *count = quantized->valueCount;
    return DCP_OK;
}

DCP_Status DCP_GroupWiseGroupSize(const DCP_GroupWiseQuantized *quantized, dcpSize *groupSize)
{
    if (quantized == DCP_NULL || groupSize == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *groupSize = quantized->groupSize;
    return DCP_OK;
}

DCP_Status DCP_GroupWiseFormatGet(const DCP_GroupWiseQuantized *quantized, DCP_GroupFormat *format)
{
    if (quantized == DCP_NULL || format == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *format = quantized->format;
    return DCP_OK;
}

DCP_Status DCP_GroupWiseOutlierLimit(const DCP_GroupWiseQuantized *quantized, dcpSize *outlierLimit)
{
    if (quantized == DCP_NULL || outlierLimit == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outlierLimit = quantized->outlierLimit;
    return DCP_OK;
}

DCP_Status DCP_GroupWiseGroupCount(const DCP_GroupWiseQuantized *quantized, dcpSize *groupCount)
{
    if (quantized == DCP_NULL || groupCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *groupCount = quantized->groupCount;
    return DCP_OK;
}

DCP_Status DCP_GroupWiseScales(const DCP_GroupWiseQuantized *quantized, float *scales,
                               dcpSize capacity)
{
    dcpSize index;

    if (quantized == DCP_NULL || (scales == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->groupCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < quantized->groupCount; index++)
    {
        scales[index] = quantized->scales[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GroupWiseCodes(const DCP_GroupWiseQuantized *quantized, dcpI8 *codes,
                              dcpSize capacity)
{
    dcpSize index;

    if (quantized == DCP_NULL || (codes == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < quantized->valueCount; index++)
    {
        codes[index] = quantized->codes[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GroupWiseOutlierCounts(const DCP_GroupWiseQuantized *quantized,
                                      dcpSize *outlierCounts, dcpSize capacity)
{
    dcpSize index;

    if (quantized == DCP_NULL || (outlierCounts == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->groupCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < quantized->groupCount; index++)
    {
        outlierCounts[index] = quantized->outlierCounts[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GroupWiseOutlierIndices(const DCP_GroupWiseQuantized *quantized,
                                       dcpSize *outlierIndices, dcpSize capacity)
{
    dcpSize index;

    if (quantized == DCP_NULL || (outlierIndices == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < quantized->valueCount; index++)
    {
        outlierIndices[index] = quantized->outlierIndices[index];
    }
    return DCP_OK;
}

DCP_Status DCP_GroupWiseOutlierValues(const DCP_GroupWiseQuantized *quantized, float *outlierValues,
                                      dcpSize capacity)
{
    dcpSize index;

    if (quantized == DCP_NULL || (outlierValues == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (quantized->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < quantized->valueCount; index++)
    {
        outlierValues[index] = quantized->outlierValues[index];
    }
    return DCP_OK;
}
