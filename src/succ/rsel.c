#include "dcp/succ/rsel.h"

struct DCP_RankSelectBitVector
{
    const DCP_Allocator *allocator;
    dcpSize length;
    dcpSize wordCount;
    dcpU64 *words;
    dcpSize *wordRanks;
};

static dcpU32 dcpRselPopcount64(dcpU64 value)
{
    dcpU32 count;

    count = 0;
    while (value != 0)
    {
        value &= value - 1;
        count++;
    }
    return count;
}

static dcpU32 dcpRselTrailingZeros64(dcpU64 value)
{
    dcpU32 count;

    count = 0;
    while ((value & (dcpU64)1) == 0)
    {
        value >>= 1;
        count++;
    }
    return count;
}

DCP_Status DCP_RankSelectBitVectorCreate(DCP_RankSelectBitVector **out, const dcpU8 *bits,
                                         dcpSize length, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_RankSelectBitVector *vector;
    dcpSize index;
    dcpSize wordIndex;
    dcpSize rankSlots;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (bits == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < length; index++)
    {
        if (bits[index] > 1)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    if (length > ((dcpSize)-1) - 63)
    {
        return DCP_ERROR_OVERFLOW;
    }
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    vector =
        (DCP_RankSelectBitVector *)DCP_AllocatorAllocate(selected, sizeof(DCP_RankSelectBitVector));
    if (vector == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    vector->allocator = selected;
    vector->length = length;
    vector->wordCount = (length + 63) / 64;
    vector->words = DCP_NULL;
    vector->wordRanks = DCP_NULL;

    if (vector->wordCount > ((dcpSize)-1) / sizeof(dcpU64))
    {
        DCP_AllocatorDeallocate(selected, vector);
        return DCP_ERROR_OVERFLOW;
    }
    if (vector->wordCount > 0)
    {
        vector->words =
            (dcpU64 *)DCP_AllocatorAllocate(selected, vector->wordCount * sizeof(dcpU64));
        if (vector->words == DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, vector);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    rankSlots = vector->wordCount + 1;
    if (rankSlots > ((dcpSize)-1) / sizeof(dcpSize))
    {
        if (vector->words != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, vector->words);
        }
        DCP_AllocatorDeallocate(selected, vector);
        return DCP_ERROR_OVERFLOW;
    }
    vector->wordRanks = (dcpSize *)DCP_AllocatorAllocate(selected, rankSlots * sizeof(dcpSize));
    if (vector->wordRanks == DCP_NULL)
    {
        if (vector->words != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, vector->words);
        }
        DCP_AllocatorDeallocate(selected, vector);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (wordIndex = 0; wordIndex < vector->wordCount; wordIndex++)
    {
        vector->words[wordIndex] = 0;
    }
    for (index = 0; index < length; index++)
    {
        if (bits[index] != 0)
        {
            vector->words[index >> 6] |= ((dcpU64)1) << (index & 63);
        }
    }
    vector->wordRanks[0] = 0;
    for (wordIndex = 0; wordIndex < vector->wordCount; wordIndex++)
    {
        vector->wordRanks[wordIndex + 1] =
            vector->wordRanks[wordIndex] + (dcpSize)dcpRselPopcount64(vector->words[wordIndex]);
    }
    *out = vector;
    return DCP_OK;
}

void DCP_RankSelectBitVectorDestroy(DCP_RankSelectBitVector *vector)
{
    const DCP_Allocator *allocator;

    if (vector == DCP_NULL)
    {
        return;
    }
    allocator = vector->allocator;
    if (vector->words != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, vector->words);
    }
    if (vector->wordRanks != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, vector->wordRanks);
    }
    DCP_AllocatorDeallocate(allocator, vector);
}

dcpSize DCP_RankSelectBitVectorLength(const DCP_RankSelectBitVector *vector)
{
    if (vector == DCP_NULL)
    {
        return 0;
    }
    return vector->length;
}

dcpSize DCP_RankSelectBitVectorCardinality(const DCP_RankSelectBitVector *vector)
{
    if (vector == DCP_NULL)
    {
        return 0;
    }
    return vector->wordRanks[vector->wordCount];
}

DCP_Status DCP_RankSelectBitVectorGet(const DCP_RankSelectBitVector *vector, dcpSize index,
                                      dcpBool *value)
{
    dcpSize wordIndex;
    dcpU64 mask;

    if (vector == DCP_NULL || value == DCP_NULL || index >= vector->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    wordIndex = index >> 6;
    mask = ((dcpU64)1) << (index & 63);
    *value = (vector->words[wordIndex] & mask) != 0 ? DCP_TRUE : DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_RankSelectBitVectorRank1(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank)
{
    dcpSize wordIndex;
    dcpSize used;
    dcpU64 mask;

    if (vector == DCP_NULL || rank == DCP_NULL || position > vector->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (position == 0)
    {
        *rank = 0;
        return DCP_OK;
    }
    wordIndex = (position - 1) >> 6;
    used = position - (wordIndex << 6);
    if (used == 64)
    {
        mask = ~(dcpU64)0;
    }
    else
    {
        mask = (((dcpU64)1) << used) - 1;
    }
    *rank =
        vector->wordRanks[wordIndex] + (dcpSize)dcpRselPopcount64(vector->words[wordIndex] & mask);
    return DCP_OK;
}

DCP_Status DCP_RankSelectBitVectorRank0(const DCP_RankSelectBitVector *vector, dcpSize position,
                                        dcpSize *rank)
{
    dcpSize ones;
    DCP_Status status;

    if (vector == DCP_NULL || rank == DCP_NULL || position > vector->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_RankSelectBitVectorRank1(vector, position, &ones);
    if (status != DCP_OK)
    {
        return status;
    }
    *rank = position - ones;
    return DCP_OK;
}

static dcpSize dcpRselCountUpToWord(const DCP_RankSelectBitVector *vector, dcpBool one,
                                    dcpI64 wordIndex)
{
    dcpSize index;
    dcpSize ones;
    dcpSize bits;

    if (wordIndex < 0)
    {
        return 0;
    }
    index = (dcpSize)wordIndex;
    ones = vector->wordRanks[index + 1];
    if (one)
    {
        return ones;
    }
    if (index + 1 == vector->wordCount)
    {
        bits = vector->length;
    }
    else
    {
        bits = (index + 1) << 6;
    }
    return bits - ones;
}

static DCP_Status dcpRselSelect(const DCP_RankSelectBitVector *vector, dcpBool one,
                                dcpSize occurrence, dcpSize *index)
{
    dcpSize total;
    dcpSize low;
    dcpSize high;
    dcpSize middle;
    dcpSize wordIndex;
    dcpSize remaining;
    dcpSize count;
    dcpU64 word;
    dcpU32 trailing;

    if (vector == DCP_NULL || index == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (one)
    {
        total = DCP_RankSelectBitVectorCardinality(vector);
    }
    else
    {
        total = vector->length - DCP_RankSelectBitVectorCardinality(vector);
    }
    if (occurrence == 0 || occurrence > total)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    low = 0;
    high = vector->wordCount - 1;
    while (low < high)
    {
        middle = (low + high) / 2;
        if (dcpRselCountUpToWord(vector, one, (dcpI64)middle) >= occurrence)
        {
            high = middle;
        }
        else
        {
            low = middle + 1;
        }
    }
    wordIndex = low;
    remaining = occurrence - dcpRselCountUpToWord(vector, one, (dcpI64)wordIndex - 1);
    if (one)
    {
        word = vector->words[wordIndex];
    }
    else
    {
        word = ~vector->words[wordIndex];
        if (wordIndex + 1 == vector->wordCount && (vector->length & 63) != 0)
        {
            word &= (((dcpU64)1) << (vector->length & 63)) - 1;
        }
    }
    for (count = 1; count < remaining; count++)
    {
        word &= word - 1;
    }
    trailing = dcpRselTrailingZeros64(word);
    *index = (wordIndex << 6) + (dcpSize)trailing;
    return DCP_OK;
}

DCP_Status DCP_RankSelectBitVectorSelect1(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index)
{
    return dcpRselSelect(vector, DCP_TRUE, occurrence, index);
}

DCP_Status DCP_RankSelectBitVectorSelect0(const DCP_RankSelectBitVector *vector, dcpSize occurrence,
                                          dcpSize *index)
{
    return dcpRselSelect(vector, DCP_FALSE, occurrence, index);
}

DCP_Status DCP_RankSelectBitVectorWrite(DCP_BitOutput *output,
                                        const DCP_RankSelectBitVector *vector)
{
    dcpSize index;
    dcpU32 bitIndex;
    dcpSize wordIndex;
    dcpU64 word;
    DCP_Status status;

    if (output == DCP_NULL || vector == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)vector->length > ((((dcpU64)1) << 32) - 1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)vector->length);
    if (status != DCP_OK)
    {
        return status;
    }
    for (index = 0; index < vector->length; index++)
    {
        wordIndex = index >> 6;
        bitIndex = (dcpU32)(index & 63);
        word = vector->words[wordIndex];
        status = DCP_BitOutputWriteBit(output, (dcpU8)((word >> bitIndex) & (dcpU64)1));
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_RankSelectBitVectorRead(DCP_RankSelectBitVector **out, DCP_BitInput *input,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_RankSelectBitVector *vector;
    dcpU64 version;
    dcpU64 rawLength;
    dcpSize length;
    dcpSize index;
    dcpU8 *allocated;
    dcpU8 dummy;
    dcpU8 *bits;
    dcpU8 bit;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_BitInputReadBits64(input, 8, &version);
    if (status != DCP_OK)
    {
        return status;
    }
    if (version != 1)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawLength);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLength > (dcpU64)((dcpSize)-1))
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    length = (dcpSize)rawLength;
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    allocated = DCP_NULL;
    dummy = 0;
    if (length > 0)
    {
        allocated = (dcpU8 *)DCP_AllocatorAllocate(selected, length);
        if (allocated == DCP_NULL)
        {
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    bits = length > 0 ? allocated : &dummy;
    for (index = 0; index < length; index++)
    {
        status = DCP_BitInputReadBit(input, &bit);
        if (status != DCP_OK)
        {
            if (allocated != DCP_NULL)
            {
                DCP_AllocatorDeallocate(selected, allocated);
            }
            return status;
        }
        bits[index] = bit;
    }
    status = DCP_RankSelectBitVectorCreate(&vector, bits, length, allocator);
    if (allocated != DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, allocated);
    }
    if (status != DCP_OK)
    {
        return status;
    }
    *out = vector;
    return DCP_OK;
}
