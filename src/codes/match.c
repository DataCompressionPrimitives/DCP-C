#include "dcp/codes/match.h"

#define DCP_MATCH_HASH_BITS 16u
#define DCP_MATCH_HASH_SIZE 65536u
#define DCP_MATCH_HASH_MULTIPLIER ((dcpU32)0x1E35A7BDUL)
#define DCP_MATCH_MAX_LENGTH ((dcpU64)2147483647UL)

static dcpU32 dcpMatchHash(const DCP_Lz77MatchFinder *finder, dcpSize position)
{
    dcpU32 value;

    value = ((dcpU32)finder->input[position] << 16) | ((dcpU32)finder->input[position + 1u] << 8) |
            (dcpU32)finder->input[position + 2u];
    return (dcpU32)(value * DCP_MATCH_HASH_MULTIPLIER) >> (32u - DCP_MATCH_HASH_BITS);
}

DCP_Status DCP_Lz77MatchFinderInit(DCP_Lz77MatchFinder *finder, const dcpU8 *input,
                                   dcpSize inputLength, dcpSize windowSize, dcpSize minimumMatch,
                                   dcpSize maximumMatch, dcpU32 chainLimit,
                                   const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize index;
    dcpSize hashBytes;
    dcpSize previousBytes;

    if (finder == DCP_NULL || input == DCP_NULL || windowSize < 1u || minimumMatch < 1u ||
        maximumMatch < minimumMatch || chainLimit < 1u)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_MATCH_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected == DCP_NULL || selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    finder->input = input;
    finder->length = inputLength;
    finder->windowSize = windowSize;
    finder->minimumMatch = minimumMatch;
    finder->maximumMatch = maximumMatch;
    finder->chainLimit = chainLimit;
    finder->head = DCP_NULL;
    finder->previous = DCP_NULL;
    finder->allocator = selected;
    hashBytes = (dcpSize)DCP_MATCH_HASH_SIZE * sizeof(dcpI32);
    finder->head = (dcpI32 *)DCP_AllocatorAllocate(selected, hashBytes);
    if (finder->head == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    if (inputLength > ((dcpSize)-1) / sizeof(dcpI32))
    {
        DCP_AllocatorDeallocate(selected, finder->head);
        finder->head = DCP_NULL;
        return DCP_ERROR_OVERFLOW;
    }
    previousBytes = inputLength * sizeof(dcpI32);
    if (previousBytes != 0)
    {
        finder->previous = (dcpI32 *)DCP_AllocatorAllocate(selected, previousBytes);
        if (finder->previous == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, finder->head);
            finder->head = DCP_NULL;
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    for (index = 0; index < (dcpSize)DCP_MATCH_HASH_SIZE; index++)
    {
        finder->head[index] = -1;
    }
    return DCP_OK;
}

DCP_Status DCP_Lz77MatchFinderInitDefault(DCP_Lz77MatchFinder *finder, const dcpU8 *input,
                                          dcpSize inputLength, dcpSize windowSize,
                                          dcpSize minimumMatch, dcpSize maximumMatch)
{
    return DCP_Lz77MatchFinderInit(finder, input, inputLength, windowSize, minimumMatch,
                                   maximumMatch, (dcpU32)DCP_LZ77_MATCH_DEFAULT_CHAIN,
                                   DCP_DefaultAllocator());
}

void DCP_Lz77MatchFinderRelease(DCP_Lz77MatchFinder *finder)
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
    finder->windowSize = 0;
    finder->minimumMatch = 0;
    finder->maximumMatch = 0;
    finder->chainLimit = 0;
    finder->head = DCP_NULL;
    finder->previous = DCP_NULL;
    finder->allocator = DCP_NULL;
}

dcpBool DCP_Lz77MatchFound(const DCP_Lz77Match *match)
{
    if (match == DCP_NULL)
    {
        return DCP_FALSE;
    }
    return match->length > 0 ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_Lz77MatchFinderInsert(DCP_Lz77MatchFinder *finder, dcpSize position)
{
    dcpU32 slot;

    if (finder == DCP_NULL || finder->head == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (position >= finder->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (finder->length - position < 3u)
    {
        return DCP_OK;
    }
    if (finder->previous == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    slot = dcpMatchHash(finder, position);
    finder->previous[position] = finder->head[slot];
    finder->head[slot] = (dcpI32)position;
    return DCP_OK;
}

DCP_Status DCP_Lz77MatchFinderFindLongest(const DCP_Lz77MatchFinder *finder, dcpSize position,
                                          DCP_Lz77Match *match)
{
    dcpU32 slot;
    dcpI32 candidate;
    dcpU32 chain;
    dcpSize candidatePosition;
    dcpSize maximumLength;
    dcpSize bestLength;
    dcpSize bestDistance;
    dcpSize length;

    if (finder == DCP_NULL || match == DCP_NULL || finder->head == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    match->length = 0;
    match->distance = 0;
    if (position >= finder->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (finder->length - position < 3u)
    {
        return DCP_OK;
    }
    maximumLength = finder->length - position;
    if (maximumLength > finder->maximumMatch)
    {
        maximumLength = finder->maximumMatch;
    }
    bestLength = 0;
    bestDistance = 0;
    slot = dcpMatchHash(finder, position);
    candidate = finder->head[slot];
    chain = 0;
    while (candidate >= 0 && chain < finder->chainLimit)
    {
        candidatePosition = (dcpSize)candidate;
        if (candidatePosition < position && position - candidatePosition <= finder->windowSize)
        {
            if (candidatePosition + bestLength < finder->length &&
                position + bestLength < finder->length &&
                finder->input[candidatePosition + bestLength] ==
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
        match->length = bestLength;
        match->distance = bestDistance;
    }
    return DCP_OK;
}
