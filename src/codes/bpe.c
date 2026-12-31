#include "dcp/codes/bpe.h"

#include "dcp/alloc.h"

#define DCP_BPE_MAX_LENGTH ((dcpU64)2147483647)
#define DCP_BPE_BASE_TOKEN_COUNT 256u
#define DCP_BPE_SMALL_TOKEN_BITS 8u
#define DCP_BPE_LARGE_TOKEN_BITS 16u
#define DCP_BPE_MAXIMUM_MERGES 256u
#define DCP_BPE_TOKEN_SPACE 512u
#define DCP_BPE_PAIR_SPACE 262144u
#define DCP_BPE_MAXIMUM_EXPANSION ((dcpU32)4194304UL)

static DCP_Status dcpBpeAlloc(const DCP_Allocator *allocator, dcpSize count, dcpSize size,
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

static DCP_Status dcpBpeWriteExpansion(DCP_BitOutput *output, dcpU32 token, const dcpU16 *left,
                                       const dcpU16 *right, dcpU32 *stack, dcpSize capacity)
{
    dcpSize stackCount;
    dcpU32 current;
    dcpU32 mergeIndex;
    DCP_Status status;

    stackCount = 0;
    stack[stackCount] = token;
    stackCount++;
    while (stackCount > 0)
    {
        stackCount--;
        current = stack[stackCount];
        if (current < DCP_BPE_BASE_TOKEN_COUNT)
        {
            status = DCP_BitOutputWriteByte(output, (dcpU8)current);
            if (status != DCP_OK)
            {
                return status;
            }
        }
        else
        {
            mergeIndex = current - DCP_BPE_BASE_TOKEN_COUNT;
            if (stackCount + 2 > capacity)
            {
                return DCP_ERROR_INTERNAL;
            }
            stack[stackCount] = right[mergeIndex];
            stackCount++;
            stack[stackCount] = left[mergeIndex];
            stackCount++;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_BpeEncode(DCP_BitOutput *output, DCP_BitInput *input, dcpSize inputLength)
{
    const DCP_Allocator *allocator;
    dcpU16 *sequence;
    dcpU16 *nextSequence;
    dcpU32 *counts;
    dcpU32 *touched;
    dcpU16 mergeLeft[DCP_BPE_MAXIMUM_MERGES];
    dcpU16 mergeRight[DCP_BPE_MAXIMUM_MERGES];
    dcpU8 byte;
    dcpU16 left;
    dcpU16 right;
    dcpU16 newToken;
    dcpU64 keyValue;
    dcpU64 bestKey;
    dcpU32 bestCount;
    dcpU32 touchedCount;
    dcpU32 count;
    dcpU32 pairIndex;
    dcpU32 mergeCount;
    dcpU32 tokenBits;
    dcpSize total;
    dcpSize sequenceLength;
    dcpSize index;
    dcpSize writeIndex;
    dcpSize tableIndex;
    dcpSize tokenIndex;
    dcpBool bestFound;
    dcpBool mergeMore;
    DCP_Status status;

    if (output == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)inputLength > DCP_BPE_MAX_LENGTH)
    {
        return DCP_ERROR_OVERFLOW;
    }
    if (inputLength == 0)
    {
        return DCP_BitOutputWriteBits64(output, 32u, 0);
    }
    total = inputLength;
    allocator = DCP_DefaultAllocator();
    sequence = DCP_NULL;
    nextSequence = DCP_NULL;
    counts = DCP_NULL;
    touched = DCP_NULL;
    status = dcpBpeAlloc(allocator, total, sizeof(dcpU16), (void **)&sequence);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpBpeAlloc(allocator, total, sizeof(dcpU16), (void **)&nextSequence);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, sequence);
        return status;
    }
    status = dcpBpeAlloc(allocator, (dcpSize)DCP_BPE_PAIR_SPACE, sizeof(dcpU32), (void **)&counts);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, nextSequence);
        DCP_AllocatorDeallocate(allocator, sequence);
        return status;
    }
    status = dcpBpeAlloc(allocator, total, sizeof(dcpU32), (void **)&touched);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, counts);
        DCP_AllocatorDeallocate(allocator, nextSequence);
        DCP_AllocatorDeallocate(allocator, sequence);
        return status;
    }
    for (index = 0; index < total; index++)
    {
        status = DCP_BitInputReadByte(input, &byte);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, touched);
            DCP_AllocatorDeallocate(allocator, counts);
            DCP_AllocatorDeallocate(allocator, nextSequence);
            DCP_AllocatorDeallocate(allocator, sequence);
            return status;
        }
        sequence[index] = (dcpU16)byte;
    }
    for (tableIndex = 0; tableIndex < (dcpSize)DCP_BPE_PAIR_SPACE; tableIndex++)
    {
        counts[tableIndex] = 0;
    }
    sequenceLength = total;
    mergeCount = 0;
    while (mergeCount < DCP_BPE_MAXIMUM_MERGES)
    {
        bestFound = DCP_FALSE;
        bestCount = 0;
        bestKey = 0;
        touchedCount = 0;
        for (index = 0; index + 1 < sequenceLength; index++)
        {
            left = sequence[index];
            right = sequence[index + 1];
            pairIndex = ((dcpU32)left << 9) | (dcpU32)right;
            if (counts[pairIndex] == 0)
            {
                touched[touchedCount] = pairIndex;
                touchedCount++;
            }
            count = counts[pairIndex] + 1;
            counts[pairIndex] = count;
            keyValue = ((dcpU64)left << 16) | (dcpU64)right;
            if (count > bestCount || (count == bestCount && (!bestFound || keyValue < bestKey)))
            {
                bestCount = count;
                bestKey = keyValue;
                bestFound = DCP_TRUE;
            }
        }
        for (tableIndex = 0; tableIndex < (dcpSize)touchedCount; tableIndex++)
        {
            counts[touched[tableIndex]] = 0;
        }
        if (!bestFound || bestCount < 2)
        {
            break;
        }
        left = (dcpU16)(bestKey >> 16);
        right = (dcpU16)(bestKey & (dcpU64)0xFFFF);
        newToken = (dcpU16)(DCP_BPE_BASE_TOKEN_COUNT + mergeCount);
        mergeLeft[mergeCount] = left;
        mergeRight[mergeCount] = right;
        mergeCount++;
        writeIndex = 0;
        index = 0;
        while (index < sequenceLength)
        {
            if (index + 1 < sequenceLength && sequence[index] == left &&
                sequence[index + 1] == right)
            {
                nextSequence[writeIndex] = newToken;
                writeIndex++;
                index += 2;
            }
            else
            {
                nextSequence[writeIndex] = sequence[index];
                writeIndex++;
                index++;
            }
        }
        {
            dcpU16 *swap;
            swap = sequence;
            sequence = nextSequence;
            nextSequence = swap;
        }
        sequenceLength = writeIndex;
    }
    tokenBits = (mergeCount > 0) ? DCP_BPE_LARGE_TOKEN_BITS : DCP_BPE_SMALL_TOKEN_BITS;
    status = DCP_BitOutputWriteBits64(output, 32u, (dcpU64)sequenceLength);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 8u, (dcpU64)tokenBits);
    }
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits64(output, 16u, (dcpU64)mergeCount);
    }
    mergeMore = (status == DCP_OK) ? DCP_TRUE : DCP_FALSE;
    for (tokenIndex = 0; tokenIndex < (dcpSize)mergeCount && mergeMore; tokenIndex++)
    {
        status = DCP_BitOutputWriteBits64(output, 16u, (dcpU64)mergeLeft[tokenIndex]);
        if (status == DCP_OK)
        {
            status = DCP_BitOutputWriteBits64(output, 16u, (dcpU64)mergeRight[tokenIndex]);
        }
        if (status != DCP_OK)
        {
            mergeMore = DCP_FALSE;
        }
    }
    for (tokenIndex = 0; tokenIndex < sequenceLength && mergeMore; tokenIndex++)
    {
        status = DCP_BitOutputWriteBits64(output, tokenBits, (dcpU64)sequence[tokenIndex]);
        if (status != DCP_OK)
        {
            mergeMore = DCP_FALSE;
        }
    }
    DCP_AllocatorDeallocate(allocator, touched);
    DCP_AllocatorDeallocate(allocator, counts);
    DCP_AllocatorDeallocate(allocator, nextSequence);
    DCP_AllocatorDeallocate(allocator, sequence);
    return status;
}

DCP_Status DCP_BpeDecode(DCP_BitInput *input, DCP_BitOutput *output, dcpSize outputLength)
{
    const DCP_Allocator *allocator;
    dcpU16 *mergeLeft;
    dcpU16 *mergeRight;
    dcpU32 *lengths;
    dcpU32 *stack;
    dcpU64 tokenCount;
    dcpU64 tokenBitsValue;
    dcpU64 mergeCount;
    dcpU64 leftValue;
    dcpU64 rightValue;
    dcpU64 tokenValue;
    dcpU32 tokenBits;
    dcpU32 totalTokens;
    dcpU32 mergeIter;
    dcpU32 newToken;
    dcpU32 expansionLength;
    dcpU32 leftLength;
    dcpU32 rightLength;
    dcpSize produced;
    dcpSize index;
    dcpSize tokenIter;
    DCP_Status status;

    if (input == DCP_NULL || output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_BitInputReadBits64(input, 32u, &tokenCount);
    if (status != DCP_OK)
    {
        return status;
    }
    if (tokenCount > DCP_BPE_MAX_LENGTH)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (tokenCount == 0)
    {
        if (outputLength != 0)
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        return DCP_OK;
    }
    status = DCP_BitInputReadBits64(input, 8u, &tokenBitsValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (tokenBitsValue != DCP_BPE_SMALL_TOKEN_BITS && tokenBitsValue != DCP_BPE_LARGE_TOKEN_BITS)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    tokenBits = (dcpU32)tokenBitsValue;
    status = DCP_BitInputReadBits64(input, 16u, &mergeCount);
    if (status != DCP_OK)
    {
        return status;
    }
    totalTokens = (dcpU32)DCP_BPE_BASE_TOKEN_COUNT + (dcpU32)mergeCount;
    allocator = DCP_DefaultAllocator();
    mergeLeft = DCP_NULL;
    mergeRight = DCP_NULL;
    lengths = DCP_NULL;
    stack = DCP_NULL;
    if (mergeCount != 0)
    {
        status = dcpBpeAlloc(allocator, (dcpSize)mergeCount, sizeof(dcpU16), (void **)&mergeLeft);
        if (status != DCP_OK)
        {
            return status;
        }
        status = dcpBpeAlloc(allocator, (dcpSize)mergeCount, sizeof(dcpU16), (void **)&mergeRight);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(allocator, mergeLeft);
            return status;
        }
    }
    status = dcpBpeAlloc(allocator, (dcpSize)totalTokens, sizeof(dcpU32), (void **)&lengths);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, mergeRight);
        DCP_AllocatorDeallocate(allocator, mergeLeft);
        return status;
    }
    status = dcpBpeAlloc(allocator, (dcpSize)totalTokens, sizeof(dcpU32), (void **)&stack);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, lengths);
        DCP_AllocatorDeallocate(allocator, mergeRight);
        DCP_AllocatorDeallocate(allocator, mergeLeft);
        return status;
    }
    for (index = 0; index < (dcpSize)DCP_BPE_BASE_TOKEN_COUNT; index++)
    {
        lengths[index] = 1;
    }
    status = DCP_OK;
    for (mergeIter = 0; mergeIter < (dcpU32)mergeCount; mergeIter++)
    {
        status = DCP_BitInputReadBits64(input, 16u, &leftValue);
        if (status == DCP_OK)
        {
            status = DCP_BitInputReadBits64(input, 16u, &rightValue);
        }
        if (status != DCP_OK)
        {
            break;
        }
        mergeLeft[mergeIter] = (dcpU16)leftValue;
        mergeRight[mergeIter] = (dcpU16)rightValue;
    }
    if (status == DCP_OK)
    {
        for (mergeIter = 0; mergeIter < (dcpU32)mergeCount; mergeIter++)
        {
            leftValue = (dcpU64)mergeLeft[mergeIter];
            rightValue = (dcpU64)mergeRight[mergeIter];
            newToken = DCP_BPE_BASE_TOKEN_COUNT + mergeIter;
            if (leftValue >= (dcpU64)newToken || rightValue >= (dcpU64)newToken)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            leftLength = lengths[leftValue];
            rightLength = lengths[rightValue];
            if ((dcpU64)leftLength + (dcpU64)rightLength > (dcpU64)DCP_BPE_MAXIMUM_EXPANSION)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            expansionLength = leftLength + rightLength;
            lengths[newToken] = expansionLength;
        }
    }
    produced = 0;
    if (status == DCP_OK)
    {
        for (tokenIter = 0; tokenIter < (dcpSize)tokenCount; tokenIter++)
        {
            status = DCP_BitInputReadBits64(input, tokenBits, &tokenValue);
            if (status != DCP_OK)
            {
                break;
            }
            if (tokenValue >= (dcpU64)totalTokens)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            expansionLength = lengths[tokenValue];
            if ((dcpSize)expansionLength > outputLength - produced)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
            status = dcpBpeWriteExpansion(output, (dcpU32)tokenValue, mergeLeft, mergeRight, stack,
                                          (dcpSize)totalTokens);
            if (status != DCP_OK)
            {
                break;
            }
            produced += (dcpSize)expansionLength;
        }
    }
    if (status == DCP_OK && produced != outputLength)
    {
        status = DCP_ERROR_MALFORMED_INPUT;
    }
    DCP_AllocatorDeallocate(allocator, stack);
    DCP_AllocatorDeallocate(allocator, lengths);
    DCP_AllocatorDeallocate(allocator, mergeRight);
    DCP_AllocatorDeallocate(allocator, mergeLeft);
    return status;
}
