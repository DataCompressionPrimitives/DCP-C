#include "dcp/succ/cquery.h"

#include "dcp/alloc.h"

DCP_Status DCP_CompressedQueryRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                         dcpU32 highInclusive, dcpSize left, dcpSize right,
                                         dcpSize *count)
{
    if (tree == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_WaveletTreeRangeCount(tree, lowInclusive, highInclusive, left, right, count);
}

DCP_Status DCP_CompressedQueryQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                       dcpSize k, dcpU32 *value)
{
    if (tree == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_WaveletTreeQuantile(tree, left, right, k, value);
}

DCP_Status DCP_CompressedQueryEqualityCount(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                            dcpSize right, dcpSize *count)
{
    if (tree == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left > right || right > DCP_WaveletTreeSize(tree))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_WaveletTreeCountValue(tree, value, left, right, count);
}

DCP_Status DCP_CompressedQueryEqualityFilter(const DCP_WaveletTree *tree, dcpU32 value,
                                             dcpSize *positions, dcpSize capacity, dcpSize *count)
{
    dcpSize matches;
    dcpSize index;
    dcpSize position;
    dcpSize size;
    dcpU32 current;
    DCP_Status status;

    if (tree == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    size = DCP_WaveletTreeSize(tree);
    status = DCP_CompressedQueryEqualityCount(tree, value, 0, size, &matches);
    if (status != DCP_OK)
    {
        return status;
    }
    if (matches > capacity)
    {
        *count = matches;
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (matches > 0 && positions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    position = 0;
    for (index = 0; index < size; index++)
    {
        status = DCP_WaveletTreeAccess(tree, index, &current);
        if (status != DCP_OK)
        {
            return status;
        }
        if (current == value)
        {
            positions[position] = index;
            position++;
        }
    }
    *count = position;
    return DCP_OK;
}

DCP_Status DCP_CompressedQueryRangeCountOnes(const DCP_RankSelectBitVector *vector, dcpSize left,
                                             dcpSize right, dcpSize *count)
{
    dcpSize rightRank;
    dcpSize leftRank;
    DCP_Status status;

    if (vector == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left > right || right > DCP_RankSelectBitVectorLength(vector))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_RankSelectBitVectorRank1(vector, right, &rightRank);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_RankSelectBitVectorRank1(vector, left, &leftRank);
    if (status != DCP_OK)
    {
        return status;
    }
    *count = rightRank - leftRank;
    return DCP_OK;
}

DCP_Status DCP_CompressedQueryRangeCountZeros(const DCP_RankSelectBitVector *vector, dcpSize left,
                                              dcpSize right, dcpSize *count)
{
    dcpSize rightRank;
    dcpSize leftRank;
    DCP_Status status;

    if (vector == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left > right || right > DCP_RankSelectBitVectorLength(vector))
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_RankSelectBitVectorRank0(vector, right, &rightRank);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_RankSelectBitVectorRank0(vector, left, &leftRank);
    if (status != DCP_OK)
    {
        return status;
    }
    *count = rightRank - leftRank;
    return DCP_OK;
}

DCP_Status DCP_CompressedQueryBitEqualityFilter(const DCP_RankSelectBitVector *vector, dcpBool bit,
                                                dcpSize *positions, dcpSize capacity,
                                                dcpSize *count)
{
    dcpSize total;
    dcpSize occurrence;
    dcpSize index;
    DCP_Status status;

    if (vector == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (bit)
    {
        total = DCP_RankSelectBitVectorCardinality(vector);
    }
    else
    {
        total = DCP_RankSelectBitVectorLength(vector) - DCP_RankSelectBitVectorCardinality(vector);
    }
    if (total > capacity)
    {
        *count = total;
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (total > 0 && positions == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (occurrence = 1; occurrence <= total; occurrence++)
    {
        if (bit)
        {
            status = DCP_RankSelectBitVectorSelect1(vector, occurrence, &index);
        }
        else
        {
            status = DCP_RankSelectBitVectorSelect0(vector, occurrence, &index);
        }
        if (status != DCP_OK)
        {
            return status;
        }
        positions[occurrence - 1] = index;
    }
    *count = total;
    return DCP_OK;
}

static dcpSize dcpQueryLowerBound(const dcpU32 *values, dcpSize count, dcpU32 target)
{
    dcpSize low;
    dcpSize high;
    dcpSize middle;

    low = 0;
    high = count;
    while (low < high)
    {
        middle = low + (high - low) / 2;
        if (values[middle] < target)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low;
}

static dcpSize dcpQueryUpperBound(const dcpU32 *values, dcpSize count, dcpU32 target)
{
    dcpSize low;
    dcpSize high;
    dcpSize middle;

    low = 0;
    high = count;
    while (low < high)
    {
        middle = low + (high - low) / 2;
        if (values[middle] <= target)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low;
}

DCP_Status DCP_CompressedQueryRangeCountBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 lowInclusive,
                                               dcpU32 highInclusive, dcpSize *count)
{
    const DCP_Allocator *allocator;
    dcpU64 rawCardinality;
    dcpSize cardinality;
    dcpSize written;
    dcpU32 *values;
    DCP_Status status;

    if (bitmap == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (lowInclusive > highInclusive)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *count = 0;
    status = DCP_RoaringBitmapCardinality(bitmap, &rawCardinality);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawCardinality == 0)
    {
        return DCP_OK;
    }
    if (rawCardinality > (dcpU64)((dcpSize)-1) ||
        rawCardinality > (dcpU64)(((dcpSize)-1) / sizeof(dcpU32)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    cardinality = (dcpSize)rawCardinality;
    allocator = DCP_DefaultAllocator();
    values = (dcpU32 *)DCP_AllocatorAllocate(allocator, cardinality * sizeof(dcpU32));
    if (values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    written = 0;
    status = DCP_RoaringBitmapToArray(bitmap, values, cardinality, &written);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, values);
        return status;
    }
    *count = dcpQueryUpperBound(values, written, highInclusive) -
             dcpQueryLowerBound(values, written, lowInclusive);
    DCP_AllocatorDeallocate(allocator, values);
    return DCP_OK;
}

DCP_Status DCP_CompressedQueryQuantileBitmap(const DCP_RoaringBitmap *bitmap, dcpSize k,
                                             dcpU32 *value)
{
    const DCP_Allocator *allocator;
    dcpU64 rawCardinality;
    dcpSize cardinality;
    dcpSize written;
    dcpU32 *values;
    DCP_Status status;

    if (bitmap == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = DCP_RoaringBitmapCardinality(bitmap, &rawCardinality);
    if (status != DCP_OK)
    {
        return status;
    }
    if (k >= (dcpU64)rawCardinality || rawCardinality == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (rawCardinality > (dcpU64)((dcpSize)-1) ||
        rawCardinality > (dcpU64)(((dcpSize)-1) / sizeof(dcpU32)))
    {
        return DCP_ERROR_OVERFLOW;
    }
    cardinality = (dcpSize)rawCardinality;
    allocator = DCP_DefaultAllocator();
    values = (dcpU32 *)DCP_AllocatorAllocate(allocator, cardinality * sizeof(dcpU32));
    if (values == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    written = 0;
    status = DCP_RoaringBitmapToArray(bitmap, values, cardinality, &written);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, values);
        return status;
    }
    *value = values[k];
    DCP_AllocatorDeallocate(allocator, values);
    return DCP_OK;
}

DCP_Status DCP_CompressedQueryContainsBitmap(const DCP_RoaringBitmap *bitmap, dcpU32 value,
                                             dcpBool *contains)
{
    if (bitmap == DCP_NULL || contains == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    return DCP_RoaringBitmapContains(bitmap, value, contains);
}
