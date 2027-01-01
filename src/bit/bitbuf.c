#include "dcp/bit/bitbuf.h"

struct DCP_BitBuffer
{
    const DCP_Allocator *allocator;
    dcpU64 *segments;
    dcpSize sizeInBits;
    dcpSize segmentCount;
};

static DCP_Status dcpBitBufferAllocate(DCP_BitBuffer **out, dcpSize sizeInBits,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BitBuffer *buffer;
    dcpSize index;

    if (out == DCP_NULL || sizeInBits == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    selected = allocator == DCP_NULL ? DCP_DefaultAllocator() : allocator;
    buffer = (DCP_BitBuffer *)DCP_AllocatorAllocate(selected, sizeof(DCP_BitBuffer));
    if (buffer == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    buffer->allocator = selected;
    buffer->sizeInBits = sizeInBits;
    buffer->segmentCount = (sizeInBits + 63U) / 64U;
    buffer->segments =
        (dcpU64 *)DCP_AllocatorAllocate(selected, buffer->segmentCount * sizeof(dcpU64));
    if (buffer->segments == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, buffer);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < buffer->segmentCount; index++)
    {
        buffer->segments[index] = 0;
    }
    *out = buffer;
    return DCP_OK;
}

DCP_Status DCP_BitBufferCreate(DCP_BitBuffer **out, dcpSize sizeInBits,
                               const DCP_Allocator *allocator)
{
    return dcpBitBufferAllocate(out, sizeInBits, allocator);
}

DCP_Status DCP_BitBufferCreateFromString(DCP_BitBuffer **out, const char *bits,
                                         const DCP_Allocator *allocator)
{
    DCP_BitBuffer *buffer;
    dcpSize length;
    dcpSize index;
    DCP_Status status;

    if (bits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    length = 0;
    while (bits[length] != '\0')
    {
        length++;
    }
    status = dcpBitBufferAllocate(&buffer, length, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < length; index++)
    {
        if (bits[index] != '0' && bits[index] != '1')
        {
            DCP_BitBufferDestroy(buffer);
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        if (bits[index] == '1')
        {
            DCP_Bit bit;
            bit.value = 1;
            status = DCP_BitBufferSet(buffer, index, bit);
            if (status != DCP_OK)
            {
                DCP_BitBufferDestroy(buffer);
                return status;
            }
        }
    }
    *out = buffer;
    return DCP_OK;
}

void DCP_BitBufferDestroy(DCP_BitBuffer *buffer)
{
    const DCP_Allocator *allocator;
    if (buffer == DCP_NULL)
    {
        return;
    }
    allocator = buffer->allocator;
    DCP_AllocatorDeallocate(allocator, buffer->segments);
    DCP_AllocatorDeallocate(allocator, buffer);
}

dcpSize DCP_BitBufferSizeInBits(const DCP_BitBuffer *buffer)
{
    return buffer == DCP_NULL ? 0 : buffer->sizeInBits;
}

DCP_Status DCP_BitBufferGet(const DCP_BitBuffer *buffer, dcpSize index, DCP_Bit *out)
{
    dcpSize segmentIndex;
    dcpU32 bitIndex;
    if (buffer == DCP_NULL || out == DCP_NULL || index >= buffer->sizeInBits)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    segmentIndex = index / 64U;
    bitIndex = (dcpU32)(63U - (index % 64U));
    out->value = (dcpU8)((buffer->segments[segmentIndex] >> bitIndex) & (dcpU64)1);
    return DCP_OK;
}

DCP_Status DCP_BitBufferSet(DCP_BitBuffer *buffer, dcpSize index, DCP_Bit value)
{
    dcpSize segmentIndex;
    dcpU32 bitIndex;
    dcpU64 mask;
    if (buffer == DCP_NULL || index >= buffer->sizeInBits)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    segmentIndex = index / 64U;
    bitIndex = (dcpU32)(63U - (index % 64U));
    mask = ((dcpU64)1) << bitIndex;
    if (value.value != 0)
    {
        buffer->segments[segmentIndex] |= mask;
    }
    else
    {
        buffer->segments[segmentIndex] &= ~mask;
    }
    return DCP_OK;
}

DCP_Status DCP_BitBufferSubBuffer(const DCP_BitBuffer *buffer, dcpSize startIndex,
                                  dcpSize endIndexExclusive, DCP_BitBuffer **out,
                                  const DCP_Allocator *allocator)
{
    DCP_BitBuffer *result;
    dcpSize index;
    DCP_Bit bit;
    DCP_Status status;
    if (buffer == DCP_NULL || out == DCP_NULL || startIndex > endIndexExclusive ||
        endIndexExclusive > buffer->sizeInBits)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBitBufferAllocate(&result, endIndexExclusive - startIndex, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < result->sizeInBits; index++)
    {
        status = DCP_BitBufferGet(buffer, startIndex + index, &bit);
        if (status == DCP_OK)
        {
            status = DCP_BitBufferSet(result, index, bit);
        }
        if (status != DCP_OK)
        {
            DCP_BitBufferDestroy(result);
            return status;
        }
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BitBufferAppend(const DCP_BitBuffer *first, const DCP_BitBuffer *second,
                               DCP_BitBuffer **out, const DCP_Allocator *allocator)
{
    DCP_BitBuffer *result;
    dcpSize index;
    DCP_Bit bit;
    DCP_Status status;
    if (first == DCP_NULL || second == DCP_NULL || out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpBitBufferAllocate(&result, first->sizeInBits + second->sizeInBits, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < first->sizeInBits; index++)
    {
        DCP_BitBufferGet(first, index, &bit);
        DCP_BitBufferSet(result, index, bit);
    }
    for (index = 0; index < second->sizeInBits; index++)
    {
        DCP_BitBufferGet(second, index, &bit);
        DCP_BitBufferSet(result, first->sizeInBits + index, bit);
    }
    *out = result;
    return DCP_OK;
}

DCP_Status DCP_BitBufferToString(const DCP_BitBuffer *buffer, char *text, dcpSize capacity,
                                 dcpSize *length)
{
    dcpSize index;
    DCP_Bit bit;
    if (buffer == DCP_NULL || text == DCP_NULL || length == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (capacity < buffer->sizeInBits + 1U)
    {
        *length = buffer->sizeInBits;
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < buffer->sizeInBits; index++)
    {
        DCP_BitBufferGet(buffer, index, &bit);
        text[index] = DCP_BitCharValue(bit);
    }
    text[buffer->sizeInBits] = '\0';
    *length = buffer->sizeInBits;
    return DCP_OK;
}
