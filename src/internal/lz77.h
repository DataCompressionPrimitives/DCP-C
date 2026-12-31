#ifndef DCP_INTERNAL_LZ77_H
#define DCP_INTERNAL_LZ77_H

#include "dcp/types.h"
#include "dcp/status.h"
#include "dcp/alloc.h"

#define DCP_LZ77_HASH_BITS 16u
#define DCP_LZ77_HASH_SIZE 65536u
#define DCP_LZ77_HASH_MULTIPLIER ((dcpU32)0x1E35A7BDUL)

typedef struct DCP_Lz77Finder
{
    const dcpU8 *input;
    dcpSize length;
    dcpSize windowSize;
    dcpSize minimumMatch;
    dcpSize maximumMatch;
    dcpU32 chainLimit;
    dcpI32 *head;
    dcpI32 *previous;
    const DCP_Allocator *allocator;
} DCP_Lz77Finder;

static dcpU32 dcpLz77Hash(const DCP_Lz77Finder *finder, dcpSize position)
{
    dcpU32 value;

    value = ((dcpU32)finder->input[position] << 16) | ((dcpU32)finder->input[position + 1] << 8) |
            (dcpU32)finder->input[position + 2];
    return (dcpU32)(value * DCP_LZ77_HASH_MULTIPLIER) >> (32u - DCP_LZ77_HASH_BITS);
}

static DCP_Status dcpLz77Init(DCP_Lz77Finder *finder, const dcpU8 *input, dcpSize length,
                              dcpSize windowSize, dcpSize minimumMatch, dcpSize maximumMatch,
                              dcpU32 chainLimit, const DCP_Allocator *allocator)
{
    dcpSize index;
    dcpSize hashBytes;
    dcpSize previousBytes;

    if (finder == DCP_NULL || input == DCP_NULL || allocator == DCP_NULL || windowSize < 1 ||
        minimumMatch < 1 || maximumMatch < minimumMatch || chainLimit < 1)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)length > (dcpU64)2147483647UL)
    {
        return DCP_ERROR_OVERFLOW;
    }
    finder->input = input;
    finder->length = length;
    finder->windowSize = windowSize;
    finder->minimumMatch = minimumMatch;
    finder->maximumMatch = maximumMatch;
    finder->chainLimit = chainLimit;
    finder->head = DCP_NULL;
    finder->previous = DCP_NULL;
    finder->allocator = allocator;
    hashBytes = (dcpSize)DCP_LZ77_HASH_SIZE * sizeof(dcpI32);
    finder->head = (dcpI32 *)DCP_AllocatorAllocate(allocator, hashBytes);
    if (finder->head == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    if (length > ((dcpSize)-1) / sizeof(dcpI32))
    {
        DCP_AllocatorDeallocate(allocator, finder->head);
        finder->head = DCP_NULL;
        return DCP_ERROR_OVERFLOW;
    }
    previousBytes = length * sizeof(dcpI32);
    if (previousBytes != 0)
    {
        finder->previous = (dcpI32 *)DCP_AllocatorAllocate(allocator, previousBytes);
        if (finder->previous == DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, finder->head);
            finder->head = DCP_NULL;
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (index = 0; index < (dcpSize)DCP_LZ77_HASH_SIZE; index++)
    {
        finder->head[index] = -1;
    }
    return DCP_OK;
}

static void dcpLz77Release(DCP_Lz77Finder *finder)
{
    if (finder == DCP_NULL)
    {
        return;
    }
    if (finder->allocator != DCP_NULL)
    {
        if (finder->previous != DCP_NULL)
        {
            DCP_AllocatorDeallocate(finder->allocator, finder->previous);
        }
        if (finder->head != DCP_NULL)
        {
            DCP_AllocatorDeallocate(finder->allocator, finder->head);
        }
    }
    finder->input = DCP_NULL;
    finder->length = 0;
    finder->head = DCP_NULL;
    finder->previous = DCP_NULL;
    finder->allocator = DCP_NULL;
}

static void dcpLz77Insert(DCP_Lz77Finder *finder, dcpSize position)
{
    dcpU32 slot;

    if (position >= finder->length || finder->length - position < 3)
    {
        return;
    }
    slot = dcpLz77Hash(finder, position);
    finder->previous[position] = finder->head[slot];
    finder->head[slot] = (dcpI32)position;
}

static dcpBool dcpLz77FindLongest(const DCP_Lz77Finder *finder, dcpSize position,
                                  dcpSize *matchLength, dcpSize *matchDistance)
{
    dcpU32 slot;
    dcpI32 candidate;
    dcpU32 chain;
    dcpSize candidatePosition;
    dcpSize maximumLength;
    dcpSize bestLength;
    dcpSize bestDistance;
    dcpSize length;

    if (position >= finder->length || finder->length - position < 3)
    {
        return DCP_FALSE;
    }
    maximumLength = finder->length - position;
    if (maximumLength > finder->maximumMatch)
    {
        maximumLength = finder->maximumMatch;
    }
    bestLength = 0;
    bestDistance = 0;
    slot = dcpLz77Hash(finder, position);
    candidate = finder->head[slot];
    chain = 0;
    while (candidate >= 0 && chain < finder->chainLimit)
    {
        candidatePosition = (dcpSize)candidate;
        if (candidatePosition < position && position - candidatePosition <= finder->windowSize)
        {
            if (finder->input[candidatePosition + bestLength] ==
                finder->input[position + bestLength])
            {
                length = 0;
                while (length < maximumLength && finder->input[candidatePosition + length] ==
                                                     finder->input[position + length])
                {
                    length++;
                }
                if (length > bestLength)
                {
                    bestLength = length;
                    bestDistance = position - candidatePosition;
                    if (length == maximumLength)
                    {
                        break;
                    }
                }
            }
        }
        candidate = finder->previous[candidatePosition];
        chain++;
    }
    if (bestLength >= finder->minimumMatch)
    {
        *matchLength = bestLength;
        *matchDistance = bestDistance;
        return DCP_TRUE;
    }
    return DCP_FALSE;
}

#endif
