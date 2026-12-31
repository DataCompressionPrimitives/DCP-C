#include "dcp/succ/wave.h"

#include "dcp/succ/rsel.h"

typedef struct DCP_WaveletNode
{
    dcpU32 low;
    dcpU32 high;
    DCP_RankSelectBitVector *bits;
    struct DCP_WaveletNode *zero;
    struct DCP_WaveletNode *one;
} DCP_WaveletNode;

struct DCP_WaveletTree
{
    const DCP_Allocator *allocator;
    dcpSize length;
    dcpU32 maxValue;
    DCP_WaveletNode *root;
};

static void dcpWaveDestroyNode(const DCP_Allocator *allocator, DCP_WaveletNode *node)
{
    if (node == DCP_NULL)
    {
        return;
    }
    dcpWaveDestroyNode(allocator, node->zero);
    dcpWaveDestroyNode(allocator, node->one);
    if (node->bits != DCP_NULL)
    {
        DCP_RankSelectBitVectorDestroy(node->bits);
    }
    DCP_AllocatorDeallocate(allocator, node);
}

static DCP_Status dcpWaveBuildNode(DCP_WaveletNode **out, const dcpU32 *values, dcpSize length,
                                   dcpU32 low, dcpU32 high, const DCP_Allocator *allocator)
{
    DCP_WaveletNode *node;
    dcpU8 *bits;
    dcpU32 *zeroValues;
    dcpU32 *oneValues;
    dcpU32 middle;
    dcpSize zeros;
    dcpSize ones;
    dcpSize index;
    dcpSize zeroPosition;
    dcpSize onePosition;
    DCP_Status status;

    if (out == DCP_NULL || values == DCP_NULL || length == 0 || low > high)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    node = (DCP_WaveletNode *)DCP_AllocatorAllocate(allocator, sizeof(DCP_WaveletNode));
    if (node == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    node->low = low;
    node->high = high;
    node->bits = DCP_NULL;
    node->zero = DCP_NULL;
    node->one = DCP_NULL;
    if (low == high)
    {
        *out = node;
        return DCP_OK;
    }

    middle = low + ((high - low) / 2);
    if (length > ((dcpSize)-1) / sizeof(dcpU8))
    {
        DCP_AllocatorDeallocate(allocator, node);
        return DCP_ERROR_OVERFLOW;
    }
    bits = (dcpU8 *)DCP_AllocatorAllocate(allocator, length * sizeof(dcpU8));
    if (bits == DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, node);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    zeros = 0;
    for (index = 0; index < length; index++)
    {
        if (values[index] > middle)
        {
            bits[index] = 1;
        }
        else
        {
            bits[index] = 0;
            zeros++;
        }
    }
    ones = length - zeros;
    zeroValues = DCP_NULL;
    oneValues = DCP_NULL;
    if (zeros > 0)
    {
        if (zeros > ((dcpSize)-1) / sizeof(dcpU32))
        {
            DCP_AllocatorDeallocate(allocator, bits);
            DCP_AllocatorDeallocate(allocator, node);
            return DCP_ERROR_OVERFLOW;
        }
        zeroValues = (dcpU32 *)DCP_AllocatorAllocate(allocator, zeros * sizeof(dcpU32));
        if (zeroValues == DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, bits);
            DCP_AllocatorDeallocate(allocator, node);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    if (ones > 0)
    {
        if (ones > ((dcpSize)-1) / sizeof(dcpU32))
        {
            if (zeroValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, zeroValues);
            }
            DCP_AllocatorDeallocate(allocator, bits);
            DCP_AllocatorDeallocate(allocator, node);
            return DCP_ERROR_OVERFLOW;
        }
        oneValues = (dcpU32 *)DCP_AllocatorAllocate(allocator, ones * sizeof(dcpU32));
        if (oneValues == DCP_NULL)
        {
            if (zeroValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, zeroValues);
            }
            DCP_AllocatorDeallocate(allocator, bits);
            DCP_AllocatorDeallocate(allocator, node);
            return DCP_ERROR_OUT_OF_MEMORY;
        }
    }
    zeroPosition = 0;
    onePosition = 0;
    for (index = 0; index < length; index++)
    {
        if (bits[index] != 0)
        {
            oneValues[onePosition] = values[index];
            onePosition++;
        }
        else
        {
            zeroValues[zeroPosition] = values[index];
            zeroPosition++;
        }
    }
    status = DCP_RankSelectBitVectorCreate(&node->bits, bits, length, allocator);
    DCP_AllocatorDeallocate(allocator, bits);
    if (status != DCP_OK)
    {
        if (zeroValues != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, zeroValues);
        }
        if (oneValues != DCP_NULL)
        {
            DCP_AllocatorDeallocate(allocator, oneValues);
        }
        DCP_AllocatorDeallocate(allocator, node);
        return status;
    }
    if (zeros > 0)
    {
        status = dcpWaveBuildNode(&node->zero, zeroValues, zeros, low, middle, allocator);
        if (status != DCP_OK)
        {
            if (zeroValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, zeroValues);
            }
            if (oneValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, oneValues);
            }
            dcpWaveDestroyNode(allocator, node);
            return status;
        }
    }
    if (ones > 0)
    {
        status = dcpWaveBuildNode(&node->one, oneValues, ones, middle + 1, high, allocator);
        if (status != DCP_OK)
        {
            if (zeroValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, zeroValues);
            }
            if (oneValues != DCP_NULL)
            {
                DCP_AllocatorDeallocate(allocator, oneValues);
            }
            dcpWaveDestroyNode(allocator, node);
            return status;
        }
    }
    if (zeroValues != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, zeroValues);
    }
    if (oneValues != DCP_NULL)
    {
        DCP_AllocatorDeallocate(allocator, oneValues);
    }
    *out = node;
    return DCP_OK;
}

DCP_Status DCP_WaveletTreeCreate(DCP_WaveletTree **out, const dcpU32 *values, dcpSize length,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_WaveletTree *tree;
    dcpU32 maximum;
    dcpSize index;
    DCP_Status status;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (values == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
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
    tree = (DCP_WaveletTree *)DCP_AllocatorAllocate(selected, sizeof(DCP_WaveletTree));
    if (tree == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    tree->allocator = selected;
    tree->length = length;
    tree->maxValue = 0;
    tree->root = DCP_NULL;
    maximum = 0;
    for (index = 0; index < length; index++)
    {
        if (values[index] > maximum)
        {
            maximum = values[index];
        }
    }
    tree->maxValue = maximum;
    if (length > 0)
    {
        status = dcpWaveBuildNode(&tree->root, values, length, 0, maximum, selected);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, tree);
            return status;
        }
    }
    *out = tree;
    return DCP_OK;
}

void DCP_WaveletTreeDestroy(DCP_WaveletTree *tree)
{
    const DCP_Allocator *allocator;

    if (tree == DCP_NULL)
    {
        return;
    }
    allocator = tree->allocator;
    dcpWaveDestroyNode(allocator, tree->root);
    DCP_AllocatorDeallocate(allocator, tree);
}

dcpSize DCP_WaveletTreeSize(const DCP_WaveletTree *tree)
{
    if (tree == DCP_NULL)
    {
        return 0;
    }
    return tree->length;
}

dcpU32 DCP_WaveletTreeMaxValue(const DCP_WaveletTree *tree)
{
    if (tree == DCP_NULL)
    {
        return 0;
    }
    return tree->maxValue;
}

DCP_Status DCP_WaveletTreeAccess(const DCP_WaveletTree *tree, dcpSize index, dcpU32 *value)
{
    const DCP_WaveletNode *node;
    dcpSize position;
    dcpSize nextPosition;
    dcpBool one;
    DCP_Status status;

    if (tree == DCP_NULL || value == DCP_NULL || index >= tree->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    node = tree->root;
    if (node == DCP_NULL)
    {
        return DCP_ERROR_INTERNAL;
    }
    position = index;
    while (node->low != node->high)
    {
        status = DCP_RankSelectBitVectorGet(node->bits, position, &one);
        if (status != DCP_OK)
        {
            return status;
        }
        if (one)
        {
            status = DCP_RankSelectBitVectorRank1(node->bits, position, &nextPosition);
            node = node->one;
        }
        else
        {
            status = DCP_RankSelectBitVectorRank0(node->bits, position, &nextPosition);
            node = node->zero;
        }
        if (status != DCP_OK)
        {
            return status;
        }
        if (node == DCP_NULL)
        {
            return DCP_ERROR_INTERNAL;
        }
        position = nextPosition;
    }
    *value = node->low;
    return DCP_OK;
}

static DCP_Status dcpWaveRankInternal(const DCP_WaveletTree *tree, dcpU32 value, dcpSize position,
                                      dcpSize *rank)
{
    const DCP_WaveletNode *node;
    dcpSize current;
    dcpSize next;
    dcpU32 middle;
    DCP_Status status;

    if (tree == DCP_NULL || rank == DCP_NULL || position > tree->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tree->root == DCP_NULL || value < tree->root->low || value > tree->root->high)
    {
        *rank = 0;
        return DCP_OK;
    }
    node = tree->root;
    current = position;
    while (node->low != node->high)
    {
        middle = node->low + ((node->high - node->low) / 2);
        if (value <= middle)
        {
            status = DCP_RankSelectBitVectorRank0(node->bits, current, &next);
            node = node->zero;
        }
        else
        {
            status = DCP_RankSelectBitVectorRank1(node->bits, current, &next);
            node = node->one;
        }
        if (status != DCP_OK)
        {
            return status;
        }
        if (node == DCP_NULL)
        {
            *rank = 0;
            return DCP_OK;
        }
        current = next;
    }
    *rank = current;
    return DCP_OK;
}

DCP_Status DCP_WaveletTreeRank(const DCP_WaveletTree *tree, dcpU32 value, dcpSize position,
                               dcpSize *rank)
{
    return dcpWaveRankInternal(tree, value, position, rank);
}

DCP_Status DCP_WaveletTreeCountValue(const DCP_WaveletTree *tree, dcpU32 value, dcpSize left,
                                     dcpSize right, dcpSize *count)
{
    dcpSize rightRank;
    dcpSize leftRank;
    DCP_Status status;

    if (tree == DCP_NULL || count == DCP_NULL || left > right || right > tree->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    status = dcpWaveRankInternal(tree, value, right, &rightRank);
    if (status != DCP_OK)
    {
        return status;
    }
    status = dcpWaveRankInternal(tree, value, left, &leftRank);
    if (status != DCP_OK)
    {
        return status;
    }
    *count = rightRank - leftRank;
    return DCP_OK;
}

static dcpSize dcpWaveCountLessEqual(const DCP_WaveletNode *node, dcpI64 value, dcpSize left,
                                     dcpSize right)
{
    dcpSize zeroLeft;
    dcpSize zeroRight;
    dcpSize oneLeft;
    dcpSize oneRight;
    DCP_Status status;

    if (node == DCP_NULL || left >= right || value < (dcpI64)node->low)
    {
        return 0;
    }
    if ((dcpI64)node->high <= value)
    {
        return right - left;
    }
    if (node->low == node->high)
    {
        return (dcpI64)node->low <= value ? right - left : 0;
    }
    zeroLeft = 0;
    zeroRight = 0;
    oneLeft = 0;
    oneRight = 0;
    status = DCP_RankSelectBitVectorRank0(node->bits, left, &zeroLeft);
    if (status != DCP_OK)
    {
        return 0;
    }
    status = DCP_RankSelectBitVectorRank0(node->bits, right, &zeroRight);
    if (status != DCP_OK)
    {
        return 0;
    }
    status = DCP_RankSelectBitVectorRank1(node->bits, left, &oneLeft);
    if (status != DCP_OK)
    {
        return 0;
    }
    status = DCP_RankSelectBitVectorRank1(node->bits, right, &oneRight);
    if (status != DCP_OK)
    {
        return 0;
    }
    return dcpWaveCountLessEqual(node->zero, value, zeroLeft, zeroRight) +
           dcpWaveCountLessEqual(node->one, value, oneLeft, oneRight);
}

DCP_Status DCP_WaveletTreeRangeCount(const DCP_WaveletTree *tree, dcpU32 lowInclusive,
                                     dcpU32 highInclusive, dcpSize left, dcpSize right,
                                     dcpSize *count)
{
    dcpSize highCount;
    dcpSize lowCount;

    if (tree == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (lowInclusive > highInclusive || left > right || right > tree->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tree->root == DCP_NULL || lowInclusive > tree->maxValue)
    {
        *count = 0;
        return DCP_OK;
    }
    highCount = dcpWaveCountLessEqual(tree->root, (dcpI64)highInclusive, left, right);
    lowCount = dcpWaveCountLessEqual(tree->root, (dcpI64)lowInclusive - 1, left, right);
    *count = highCount - lowCount;
    return DCP_OK;
}

DCP_Status DCP_WaveletTreeQuantile(const DCP_WaveletTree *tree, dcpSize left, dcpSize right,
                                   dcpSize k, dcpU32 *value)
{
    const DCP_WaveletNode *node;
    dcpSize currentLeft;
    dcpSize currentRight;
    dcpSize remaining;
    dcpSize zeroLeft;
    dcpSize zeroRight;
    dcpSize zeroCount;
    dcpSize oneLeft;
    dcpSize oneRight;
    DCP_Status status;

    if (tree == DCP_NULL || value == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (left > right || right > tree->length)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (tree->root == DCP_NULL || k >= right - left)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    node = tree->root;
    currentLeft = left;
    currentRight = right;
    remaining = k;
    while (node->low != node->high)
    {
        status = DCP_RankSelectBitVectorRank0(node->bits, currentLeft, &zeroLeft);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_RankSelectBitVectorRank0(node->bits, currentRight, &zeroRight);
        if (status != DCP_OK)
        {
            return status;
        }
        zeroCount = zeroRight - zeroLeft;
        if (remaining < zeroCount)
        {
            currentLeft = zeroLeft;
            currentRight = zeroRight;
            node = node->zero;
        }
        else
        {
            remaining -= zeroCount;
            status = DCP_RankSelectBitVectorRank1(node->bits, currentLeft, &oneLeft);
            if (status != DCP_OK)
            {
                return status;
            }
            status = DCP_RankSelectBitVectorRank1(node->bits, currentRight, &oneRight);
            if (status != DCP_OK)
            {
                return status;
            }
            currentLeft = oneLeft;
            currentRight = oneRight;
            node = node->one;
        }
        if (node == DCP_NULL)
        {
            return DCP_ERROR_INTERNAL;
        }
    }
    *value = node->low;
    return DCP_OK;
}

static DCP_Status dcpWaveWriteNode(DCP_BitOutput *output, const DCP_WaveletNode *node)
{
    dcpSize length;
    dcpSize ones;
    dcpSize zeros;
    DCP_Status status;

    if (node == DCP_NULL)
    {
        return DCP_ERROR_INTERNAL;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)node->low);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)node->high);
    if (status != DCP_OK)
    {
        return status;
    }
    if (node->low == node->high)
    {
        return DCP_OK;
    }
    if (node->bits == DCP_NULL)
    {
        return DCP_ERROR_INTERNAL;
    }
    status = DCP_RankSelectBitVectorWrite(output, node->bits);
    if (status != DCP_OK)
    {
        return status;
    }
    length = DCP_RankSelectBitVectorLength(node->bits);
    ones = DCP_RankSelectBitVectorCardinality(node->bits);
    zeros = length - ones;
    if (zeros > 0)
    {
        status = dcpWaveWriteNode(output, node->zero);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    if (ones > 0)
    {
        status = dcpWaveWriteNode(output, node->one);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_WaveletTreeWrite(DCP_BitOutput *output, const DCP_WaveletTree *tree)
{
    DCP_Status status;

    if (output == DCP_NULL || tree == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if ((dcpU64)tree->length > ((((dcpU64)1) << 32) - 1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    status = DCP_BitOutputWriteBits64(output, 8, (dcpU64)1);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)tree->length);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBits64(output, 32, (dcpU64)tree->maxValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (tree->length > 0)
    {
        return dcpWaveWriteNode(output, tree->root);
    }
    return DCP_OK;
}

static DCP_Status dcpWaveReadNode(DCP_WaveletNode **out, DCP_BitInput *input,
                                  dcpSize expectedLength, const DCP_Allocator *allocator)
{
    DCP_WaveletNode *node;
    dcpU64 rawLow;
    dcpU64 rawHigh;
    dcpU32 low;
    dcpU32 high;
    dcpU32 middle;
    dcpSize ones;
    dcpSize zeros;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = DCP_BitInputReadBits64(input, 32, &rawLow);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitInputReadBits64(input, 32, &rawHigh);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLow > rawHigh || expectedLength == 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    low = (dcpU32)rawLow;
    high = (dcpU32)rawHigh;
    node = (DCP_WaveletNode *)DCP_AllocatorAllocate(allocator, sizeof(DCP_WaveletNode));
    if (node == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    node->low = low;
    node->high = high;
    node->bits = DCP_NULL;
    node->zero = DCP_NULL;
    node->one = DCP_NULL;
    if (low == high)
    {
        *out = node;
        return DCP_OK;
    }
    middle = low + ((high - low) / 2);
    status = DCP_RankSelectBitVectorRead(&node->bits, input, allocator);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(allocator, node);
        return status;
    }
    if (DCP_RankSelectBitVectorLength(node->bits) != expectedLength)
    {
        dcpWaveDestroyNode(allocator, node);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    ones = DCP_RankSelectBitVectorCardinality(node->bits);
    zeros = expectedLength - ones;
    if (zeros > 0)
    {
        status = dcpWaveReadNode(&node->zero, input, zeros, allocator);
        if (status != DCP_OK)
        {
            dcpWaveDestroyNode(allocator, node);
            return status;
        }
        if (node->zero->low != low || node->zero->high != middle)
        {
            dcpWaveDestroyNode(allocator, node);
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    if (ones > 0)
    {
        status = dcpWaveReadNode(&node->one, input, ones, allocator);
        if (status != DCP_OK)
        {
            dcpWaveDestroyNode(allocator, node);
            return status;
        }
        if (node->one->low != middle + 1 || node->one->high != high)
        {
            dcpWaveDestroyNode(allocator, node);
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    *out = node;
    return DCP_OK;
}

DCP_Status DCP_WaveletTreeRead(DCP_WaveletTree **out, DCP_BitInput *input,
                               const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_WaveletTree *tree;
    dcpU64 version;
    dcpU64 rawLength;
    dcpU64 rawMax;
    dcpSize length;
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
    status = DCP_BitInputReadBits64(input, 32, &rawMax);
    if (status != DCP_OK)
    {
        return status;
    }
    if (rawLength > (dcpU64)((dcpSize)-1))
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (rawLength == 0 && rawMax != 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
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
    tree = (DCP_WaveletTree *)DCP_AllocatorAllocate(selected, sizeof(DCP_WaveletTree));
    if (tree == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    length = (dcpSize)rawLength;
    tree->allocator = selected;
    tree->length = length;
    tree->maxValue = (dcpU32)rawMax;
    tree->root = DCP_NULL;
    if (length > 0)
    {
        status = dcpWaveReadNode(&tree->root, input, length, selected);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, tree);
            return status;
        }
        if (tree->root->low != 0 || tree->root->high != (dcpU32)rawMax)
        {
            dcpWaveDestroyNode(selected, tree->root);
            DCP_AllocatorDeallocate(selected, tree);
            return DCP_ERROR_MALFORMED_INPUT;
        }
    }
    *out = tree;
    return DCP_OK;
}
