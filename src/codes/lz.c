#include "dcp/codes/lz.h"

#include "dcp/alloc.h"

#define DCP_LZ_MAX_LENGTH ((dcpU64)2147483647)
#define DCP_LZ_WINDOW_BITS 12u
#define DCP_LZ_WINDOW_SIZE 4096u
#define DCP_LZ_MAX_DISTANCE 4095u
#define DCP_LZ_MIN_MATCH 3u
#define DCP_LZ_MAX_MATCH 258u
#define DCP_LZ_CHAIN_LIMIT 64u
#define DCP_LZ_HASH_BITS 16u
#define DCP_LZ_HASH_SIZE 65536u
#define DCP_LZ_HASH_MULTIPLIER ((dcpU32)506832829UL)

typedef struct DCP_LzFinder
{
    const dcpU8 *input;
    dcpI32 length;
    dcpI32 *head;
    dcpI32 *previous;
} DCP_LzFinder;

static DCP_Status dcpLzAlloc(const DCP_Allocator *allocator, dcpSize count, dcpSize size,
                             void **result)
{
    if (count != 0 && size > ((dcpSize)-1) / count)
    {
        return DCP_ERROR_OVERFLOW;
    }
    *result = DCP_AllocatorAllocate(allocator, count * size);
    if (*result == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    return DCP_OK;
}

static dcpU32 dcpLzHash(const DCP_LzFinder *finder, dcpU32 position)
{
    dcpU32 value;

    value = ((dcpU32)finder->input[position] << 16) | ((dcpU32)finder->input[position + 1] << 8) |
            (dcpU32)finder->input[position + 2];
    return (value * DCP_LZ_HASH_MULTIPLIER) >> (32u - DCP_LZ_HASH_BITS);
}

static void dcpLzInsert(DCP_LzFinder *finder, dcpU32 position)
{
    dcpU32 slot;

    if ((dcpU32)position + 3u > (dcpU32)finder->length)
    {
        return;
    }
    slot = dcpLzHash(finder, position);
    finder->previous[position] = finder->head[slot];
    finder->head[slot] = (dcpI32)position;
}

static dcpBool dcpLzFindLongest(DCP_LzFinder *finder, dcpU32 position, dcpU32 *matchLength,
                                dcpU32 *matchDistance)
{
    dcpI32 candidate;
    dcpU32 chain;
    dcpU32 maximumLength;
    dcpU32 bestLength;
    dcpU32 bestDistance;
    dcpU32 length;
    dcpU32 slot;

    if (position + 3u > (dcpU32)finder->length)
    {
        return DCP_FALSE;
    }
    maximumLength = (dcpU32)finder->length - position;
    if (maximumLength > DCP_LZ_MAX_MATCH)
    {
        maximumLength = DCP_LZ_MAX_MATCH;
    }
    bestLength = 0;
    bestDistance = 0;
    slot = dcpLzHash(finder, position);
    candidate = finder->head[slot];
    chain = 0;
    while (candidate >= 0 && chain < DCP_LZ_CHAIN_LIMIT)
    {
        if ((dcpU32)candidate < position && position - (dcpU32)candidate <= DCP_LZ_MAX_DISTANCE)
        {
            if (finder->input[(dcpU32)candidate + bestLength] ==
                finder->input[position + bestLength])
            {
                length = 0;
                while (length < maximumLength && finder->input[(dcpU32)candidate + length] ==
                                                     finder->input[position + length])
                {
                    length++;
                }
                if (length > bestLength)
                {
                    bestLength = length;
                    bestDistance = position - (dcpU32)candidate;
                    if (length == maximumLength)
                    {
                        break;
                    }
                }
            }
        }
        candidate = finder->previous[candidate];
        chain++;
    }
    if (bestLength >= DCP_LZ_MIN_MATCH)
    {
        *matchLength = bestLength;
        *matchDistance = bestDistance;
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

DCP_Status DCP_LzEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    DCP_LzFinder finder;
    dcpU8 *source;
    dcpI32 *previous;
    dcpI32 *head;
    dcpU32 position;
    dcpU32 length;
    dcpU32 distance;
    dcpU32 offset;
    dcpSize total;
    dcpSize index;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_LZ_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (inputLength == 0)
    {
        return DCP_OK;
    }
    total = inputLength;
    allocator = DCP_DefaultAllocator();
    source = DCP_NULL;
    previous = DCP_NULL;
    head = DCP_NULL;
    status = dcpLzAlloc(allocator, total, sizeof(dcpU8), (void **)&source);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpLzAlloc(allocator, total, sizeof(dcpI32), (void **)&previous);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = dcpLzAlloc(allocator, (dcpSize)DCP_LZ_HASH_SIZE, sizeof(dcpI32), (void **)&head);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, previous);
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    status = DCP_BitInputReadBytes(input, source, total);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, head);
        DCP_AllocatorDeallocate(allocator, previous);
        DCP_AllocatorDeallocate(allocator, source);
        return status;
    }
    for (index = 0; index < (dcpSize)DCP_LZ_HASH_SIZE; index++)
    {
        head[index] = -1;
    }
    finder.input = source;
    finder.length = (dcpI32)total;
    finder.head = head;
    finder.previous = previous;
    position = 0;
    while (position < (dcpU32)total)
    {
        if (dcpLzFindLongest(&finder, position, &length, &distance))
        {
            status = DCP_BitOutputWriteBit(output, 1);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, DCP_LZ_WINDOW_BITS, (dcpU64)distance);
            }
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, 8u, (dcpU64)(length - DCP_LZ_MIN_MATCH));
            }
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(allocator, head);
                DCP_AllocatorDeallocate(allocator, previous);
                DCP_AllocatorDeallocate(allocator, source);
                return status;
            }
            for (offset = 0; offset < length; offset++)
            {
                dcpLzInsert(&finder, position + offset);
            }
            position += length;
        }
        else
        {
            status = DCP_BitOutputWriteBit(output, 0);
            if (status == DCP_OK)
            {
                status = DCP_BitOutputWriteBits64(output, 8u, (dcpU64)source[position]);
            }
            if (status != DCP_OK)
            {
                DCP_AllocatorDeallocate(allocator, head);
                DCP_AllocatorDeallocate(allocator, previous);
                DCP_AllocatorDeallocate(allocator, source);
                return status;
            }
            dcpLzInsert(&finder, position);
            position++;
        }
    }
    DCP_AllocatorDeallocate(allocator, head);
    DCP_AllocatorDeallocate(allocator, previous);
    DCP_AllocatorDeallocate(allocator, source);
    return DCP_OK;
}

DCP_Status DCP_LzDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    dcpU8 window[DCP_LZ_WINDOW_SIZE];
    dcpU8 isMatch;
    dcpU8 value;
    dcpU64 literal;
    dcpU64 distance;
    dcpU64 matchCode;
    dcpSize produced;
    dcpSize offset;
    dcpSize matchLength;
    dcpSize sourceIndex;
    dcpSize index;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < (dcpSize)DCP_LZ_WINDOW_SIZE; index++)
    {
        window[index] = 0;
    }
    produced = 0;
    while (produced < outputLength)
    {
        status = DCP_BitInputReadBit(input, &isMatch);
        if (status != DCP_OK)
        {
            return status;
        }
        if (isMatch == 0)
        {
            status = DCP_BitInputReadBits64(input, 8u, &literal);
            if (status != DCP_OK)
            {
                return status;
            }
            window[produced % DCP_LZ_WINDOW_SIZE] = (dcpU8)literal;
            status = DCP_BitOutputWriteByte(output, (dcpU8)literal);
            if (status != DCP_OK)
            {
                return status;
            }
            produced++;
        }
        else
        {
            status = DCP_BitInputReadBits64(input, DCP_LZ_WINDOW_BITS, &distance);
            if (status != DCP_OK)
            {
                return status;
            }
            status = DCP_BitInputReadBits64(input, 8u, &matchCode);
            if (status != DCP_OK)
            {
                return status;
            }
            if (distance < 1u || distance > (dcpU64)produced)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            matchLength = (dcpSize)matchCode + (dcpSize)DCP_LZ_MIN_MATCH;
            if (matchLength > outputLength - produced)
            {
                return DCP_ERROR_MALFORMED_INPUT;
            }
            for (offset = 0; offset < matchLength; offset++)
            {
                sourceIndex = produced - (dcpSize)distance;
                value = window[sourceIndex % DCP_LZ_WINDOW_SIZE];
                window[produced % DCP_LZ_WINDOW_SIZE] = value;
                status = DCP_BitOutputWriteByte(output, value);
                if (status != DCP_OK)
                {
                    return status;
                }
                produced++;
            }
        }
    }
    return DCP_OK;
}
