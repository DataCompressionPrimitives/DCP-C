#include "dcp/loss/kvdelta.h"

#include "lossutil.h"

struct DCP_KvCacheResult
{
    dcpSize sequenceLength;
    dcpSize channels;
    dcpSize outlierLimit;
    dcpSize valueCount;
    dcpSize outlierSlots;
    float *channelScales;
    dcpI8 *codes;
    dcpSize *outlierCounts;
    dcpSize *outlierIndices;
    float *outlierValues;
    const DCP_Allocator *allocator;
};

DCP_Status DCP_KvCacheHintInit(DCP_KvCacheHint *hint, dcpSize channels, dcpSize outlierLimit)
{
    if (hint == DCP_NULL || channels == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hint->channels = channels;
    hint->outlierLimit = outlierLimit;
    return DCP_OK;
}

DCP_Status DCP_KvCacheEncode(DCP_KvCacheResult **out, const float *values, dcpSize count,
                             const DCP_KvCacheHint *hint, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_KvCacheResult *result;
    dcpSize channels;
    dcpSize outlierLimit;
    dcpSize sequenceLength;
    dcpSize outlierSlots;
    dcpSize token;
    dcpSize channel;
    dcpSize index;
    dcpSize selection;
    dcpSize best;
    dcpSize found;
    dcpSize slot;
    dcpSize base;
    dcpSize allocationSize;
    float previous;
    float bestAbs;
    float magnitude;
    float maximum;
    float scale;
    float ratio;
    dcpI64 rounded;
    float *deltas;
    dcpU8 *isOutlier;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if ((values == DCP_NULL && count != 0) || hint == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    channels = hint->channels;
    outlierLimit = hint->outlierLimit;
    if (channels == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (count % channels != 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    sequenceLength = count / channels;
    if (!dcpLossSizeMul(sequenceLength, outlierLimit, &outlierSlots))
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (dcpLossSizeMul(count, sizeof(float), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(channels, sizeof(float), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(count, sizeof(dcpI8), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(sequenceLength, sizeof(dcpSize), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(outlierSlots, sizeof(dcpSize), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(outlierSlots, sizeof(float), &allocationSize) != DCP_TRUE ||
        dcpLossSizeMul(count, sizeof(dcpU8), &allocationSize) != DCP_TRUE)
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = dcpLossAllocator(allocator);
    result = (DCP_KvCacheResult *)DCP_AllocatorAllocate(selected, sizeof(DCP_KvCacheResult));
    if (result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    result->sequenceLength = sequenceLength;
    result->channels = channels;
    result->outlierLimit = outlierLimit;
    result->valueCount = count;
    result->outlierSlots = outlierSlots;
    result->allocator = selected;
    result->channelScales = (float *)DCP_AllocatorAllocate(selected, channels * sizeof(float));
    result->codes = DCP_NULL;
    result->outlierCounts = DCP_NULL;
    result->outlierIndices = DCP_NULL;
    result->outlierValues = DCP_NULL;
    if (count != 0)
    {
        result->codes = (dcpI8 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI8));
    }
    if (sequenceLength != 0)
    {
        result->outlierCounts =
            (dcpSize *)DCP_AllocatorAllocate(selected, sequenceLength * sizeof(dcpSize));
    }
    if (outlierSlots != 0)
    {
        result->outlierIndices =
            (dcpSize *)DCP_AllocatorAllocate(selected, outlierSlots * sizeof(dcpSize));
        result->outlierValues =
            (float *)DCP_AllocatorAllocate(selected, outlierSlots * sizeof(float));
    }
    deltas = DCP_NULL;
    if (count != 0)
    {
        deltas = (float *)DCP_AllocatorAllocate(selected, count * sizeof(float));
    }
    isOutlier = DCP_NULL;
    if (count != 0)
    {
        isOutlier = (dcpU8 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpU8));
    }
    if (result->channelScales == DCP_NULL ||
        (count != 0 &&
         (result->codes == DCP_NULL || deltas == DCP_NULL || isOutlier == DCP_NULL)) ||
        (sequenceLength != 0 && result->outlierCounts == DCP_NULL) ||
        (outlierSlots != 0 &&
         (result->outlierIndices == DCP_NULL || result->outlierValues == DCP_NULL)))
    {
        DCP_AllocatorDeallocate(selected, result->channelScales);
        DCP_AllocatorDeallocate(selected, result->codes);
        DCP_AllocatorDeallocate(selected, result->outlierCounts);
        DCP_AllocatorDeallocate(selected, result->outlierIndices);
        DCP_AllocatorDeallocate(selected, result->outlierValues);
        DCP_AllocatorDeallocate(selected, deltas);
        DCP_AllocatorDeallocate(selected, isOutlier);
        DCP_AllocatorDeallocate(selected, result);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        result->codes[index] = 0;
        isOutlier[index] = 0;
    }
    for (token = 0; token < sequenceLength; token++)
    {
        for (channel = 0; channel < channels; channel++)
        {
            index = token * channels + channel;
            previous = token == 0 ? 0.0f : values[index - channels];
            deltas[index] = values[index] - previous;
        }
    }
    for (token = 0; token < sequenceLength; token++)
    {
        base = token * channels;
        found = 0;
        {
            dcpSize limit;
            limit = outlierLimit < channels ? outlierLimit : channels;
            for (selection = 0; selection < limit; selection++)
            {
                best = (dcpSize)-1;
                bestAbs = 0.0f;
                for (channel = 0; channel < channels; channel++)
                {
                    index = base + channel;
                    if (isOutlier[index] != 0)
                    {
                        continue;
                    }
                    magnitude = dcpLossAbsFloat(deltas[index]);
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
                slot = token * outlierLimit + found;
                result->outlierIndices[slot] = best;
                result->outlierValues[slot] = values[best];
                found++;
            }
        }
        result->outlierCounts[token] = found;
    }
    for (channel = 0; channel < channels; channel++)
    {
        maximum = 0.0f;
        for (token = 0; token < sequenceLength; token++)
        {
            index = token * channels + channel;
            if (isOutlier[index] == 0)
            {
                magnitude = dcpLossAbsFloat(deltas[index]);
                if (magnitude > maximum)
                {
                    maximum = magnitude;
                }
            }
        }
        result->channelScales[channel] = maximum / 7.0f;
    }
    for (token = 0; token < sequenceLength; token++)
    {
        for (channel = 0; channel < channels; channel++)
        {
            index = token * channels + channel;
            if (isOutlier[index] != 0)
            {
                continue;
            }
            scale = result->channelScales[channel];
            if (scale == 0.0f)
            {
                continue;
            }
            ratio = deltas[index] / scale;
            rounded = dcpLossRoundFloatI64(ratio);
            if (rounded < -7)
            {
                rounded = -7;
            }
            if (rounded > 7)
            {
                rounded = 7;
            }
            result->codes[index] = (dcpI8)rounded;
        }
    }
    DCP_AllocatorDeallocate(selected, deltas);
    DCP_AllocatorDeallocate(selected, isOutlier);
    *out = result;
    return DCP_OK;
}

void DCP_KvCacheResultDestroy(DCP_KvCacheResult *result)
{
    if (result == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(result->allocator, result->channelScales);
    DCP_AllocatorDeallocate(result->allocator, result->codes);
    DCP_AllocatorDeallocate(result->allocator, result->outlierCounts);
    DCP_AllocatorDeallocate(result->allocator, result->outlierIndices);
    DCP_AllocatorDeallocate(result->allocator, result->outlierValues);
    DCP_AllocatorDeallocate(result->allocator, result);
}

DCP_Status DCP_KvCacheDecode(const DCP_KvCacheResult *result, float *values, dcpSize capacity)
{
    dcpSize token;
    dcpSize channel;
    dcpSize index;
    dcpSize entry;
    dcpSize slot;
    float delta;
    float previous;

    if (result == DCP_NULL || (values == DCP_NULL && result->valueCount != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (token = 0; token < result->sequenceLength; token++)
    {
        for (channel = 0; channel < result->channels; channel++)
        {
            index = token * result->channels + channel;
            delta = (float)result->codes[index] * result->channelScales[channel];
            previous = token == 0 ? 0.0f : values[index - result->channels];
            values[index] = previous + delta;
        }
        for (entry = 0; entry < result->outlierCounts[token]; entry++)
        {
            slot = token * result->outlierLimit + entry;
            index = result->outlierIndices[slot];
            values[index] = result->outlierValues[slot];
        }
    }
    return DCP_OK;
}

DCP_Status DCP_KvCacheSequenceLength(const DCP_KvCacheResult *result, dcpSize *sequenceLength)
{
    if (result == DCP_NULL || sequenceLength == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *sequenceLength = result->sequenceLength;
    return DCP_OK;
}

DCP_Status DCP_KvCacheChannels(const DCP_KvCacheResult *result, dcpSize *channels)
{
    if (result == DCP_NULL || channels == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *channels = result->channels;
    return DCP_OK;
}

DCP_Status DCP_KvCacheOutlierLimit(const DCP_KvCacheResult *result, dcpSize *outlierLimit)
{
    if (result == DCP_NULL || outlierLimit == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outlierLimit = result->outlierLimit;
    return DCP_OK;
}

DCP_Status DCP_KvCacheChannelScales(const DCP_KvCacheResult *result, float *scales,
                                    dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (scales == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->channels > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->channels; index++)
    {
        scales[index] = result->channelScales[index];
    }
    return DCP_OK;
}

DCP_Status DCP_KvCacheCodes(const DCP_KvCacheResult *result, dcpI8 *codes, dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (codes == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->valueCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->valueCount; index++)
    {
        codes[index] = result->codes[index];
    }
    return DCP_OK;
}

DCP_Status DCP_KvCacheOutlierCounts(const DCP_KvCacheResult *result, dcpSize *counts,
                                    dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (counts == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->sequenceLength > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->sequenceLength; index++)
    {
        counts[index] = result->outlierCounts[index];
    }
    return DCP_OK;
}

DCP_Status DCP_KvCacheOutlierIndices(const DCP_KvCacheResult *result, dcpSize *indices,
                                     dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (indices == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->outlierSlots > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->outlierSlots; index++)
    {
        indices[index] = result->outlierIndices[index];
    }
    return DCP_OK;
}

DCP_Status DCP_KvCacheOutlierValues(const DCP_KvCacheResult *result, float *values,
                                    dcpSize capacity)
{
    dcpSize index;

    if (result == DCP_NULL || (values == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (result->outlierSlots > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < result->outlierSlots; index++)
    {
        values[index] = result->outlierValues[index];
    }
    return DCP_OK;
}
