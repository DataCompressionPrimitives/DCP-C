#include "dcp/loss/bloomq.h"

#include "lossutil.h"

struct DCP_BloomFilter
{
    dcpSize bitCount;
    dcpSize hashCount;
    dcpSize byteCount;
    dcpU8 *bits;
    const DCP_Allocator *allocator;
};

static dcpSize dcpBloomPosition(const DCP_BloomFilter *filter, dcpI64 value, dcpSize hashIter)
{
    dcpU64 mixed;
    dcpU64 increment;

    increment = ((((dcpU64)0x9E3779B9U) << 32) | (dcpU64)0x7F4A7C15U);
    mixed = (dcpU64)value + (dcpU64)(hashIter + 1) * increment;
    mixed ^= mixed >> 33;
    mixed *= ((((dcpU64)0xFF51AFD7U) << 32) | (dcpU64)0xED558CCDU);
    mixed ^= mixed >> 33;
    return (dcpSize)(mixed % (dcpU64)filter->bitCount);
}

DCP_Status DCP_BloomFilterCreate(DCP_BloomFilter **out, dcpSize bitCount, dcpSize hashCount,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_BloomFilter *filter;
    dcpSize byteCount;
    dcpSize index;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (bitCount < 1 || bitCount > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (hashCount < 1 || hashCount > (dcpSize)0x7FFFFFFFU)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    byteCount = (bitCount + 7) / 8;
    selected = dcpLossAllocator(allocator);
    filter = (DCP_BloomFilter *)DCP_AllocatorAllocate(selected, sizeof(DCP_BloomFilter));
    if (filter == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    filter->bits = (dcpU8 *)DCP_AllocatorAllocate(selected, byteCount);
    if (filter->bits == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, filter);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < byteCount; index++)
    {
        filter->bits[index] = 0;
    }
    filter->bitCount = bitCount;
    filter->hashCount = hashCount;
    filter->byteCount = byteCount;
    filter->allocator = selected;
    *out = filter;
    return DCP_OK;
}

void DCP_BloomFilterDestroy(DCP_BloomFilter *filter)
{
    if (filter == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(filter->allocator, filter->bits);
    DCP_AllocatorDeallocate(filter->allocator, filter);
}

DCP_Status DCP_BloomFilterAdd(DCP_BloomFilter *filter, dcpI64 value)
{
    dcpSize iteration;
    dcpSize position;

    if (filter == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (iteration = 0; iteration < filter->hashCount; iteration++)
    {
        position = dcpBloomPosition(filter, value, iteration);
        filter->bits[position >> 3] |= (dcpU8)(1U << (position & 7));
    }
    return DCP_OK;
}

DCP_Status DCP_BloomFilterMightContain(const DCP_BloomFilter *filter, dcpI64 value, dcpBool *result)
{
    dcpSize iteration;
    dcpSize position;

    if (filter == DCP_NULL || result == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (iteration = 0; iteration < filter->hashCount; iteration++)
    {
        position = dcpBloomPosition(filter, value, iteration);
        if ((filter->bits[position >> 3] & (dcpU8)(1U << (position & 7))) == 0)
        {
            *result = DCP_FALSE;
            return DCP_OK;
        }
    }
    *result = DCP_TRUE;
    return DCP_OK;
}

DCP_Status DCP_BloomFilterWrite(const DCP_BloomFilter *filter, DCP_BitOutput *output)
{
    dcpSize bitIndex;
    dcpU8 bit;
    DCP_Status status;

    if (filter == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpLossWriteUnsigned(output, 32U, (dcpU64)filter->bitCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossWriteUnsigned(output, 32U, (dcpU64)filter->hashCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (bitIndex = 0; bitIndex < filter->bitCount; bitIndex++)
    {
        bit = (dcpU8)((filter->bits[bitIndex >> 3] >> (bitIndex & 7)) & 1U);
        status = DCP_BitOutputWriteBit(output, bit);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BloomFilterRead(DCP_BloomFilter **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator)
{
    dcpU64 bitCount;
    dcpU64 hashCount;
    DCP_BloomFilter *filter;
    dcpSize bitIndex;
    dcpU8 bit;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpLossReadUnsigned(input, 32U, &bitCount);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLossReadUnsigned(input, 32U, &hashCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (bitCount < 1 || bitCount > (dcpU64)0x7FFFFFFFU || hashCount < 1 ||
        hashCount > (dcpU64)0x7FFFFFFFU)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BloomFilterCreate(&filter, (dcpSize)bitCount, (dcpSize)hashCount, allocator);
    if (status != DCP_OK)
    {
        return status;
    }
    for (bitIndex = 0; bitIndex < (dcpSize)bitCount; bitIndex++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            DCP_BloomFilterDestroy(filter);
            return status;
        }
        if (bit != 0)
        {
            filter->bits[bitIndex >> 3] |= (dcpU8)(1U << (bitIndex & 7));
        }
    }
    *out = filter;
    return DCP_OK;
}

DCP_Status DCP_BloomFilterBitCount(const DCP_BloomFilter *filter, dcpSize *bitCount)
{
    if (filter == DCP_NULL || bitCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *bitCount = filter->bitCount;
    return DCP_OK;
}

DCP_Status DCP_BloomFilterHashCount(const DCP_BloomFilter *filter, dcpSize *hashCount)
{
    if (filter == DCP_NULL || hashCount == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *hashCount = filter->hashCount;
    return DCP_OK;
}

DCP_Status DCP_BloomFilterBits(const DCP_BloomFilter *filter, dcpU8 *bits, dcpSize capacity,
                               dcpSize *byteCount)
{
    dcpSize index;

    if (filter == DCP_NULL || byteCount == DCP_NULL || (bits == DCP_NULL && capacity != 0))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (filter->byteCount > capacity)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (index = 0; index < filter->byteCount; index++)
    {
        bits[index] = filter->bits[index];
    }
    *byteCount = filter->byteCount;
    return DCP_OK;
}
