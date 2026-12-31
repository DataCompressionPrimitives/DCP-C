#include "dcp/sym/symseq.h"

#include "dcp/codes/canon.h"
#include "dcp/prim/unsigned.h"

#define DCP_SYMSEQ_MAX_SYMBOLS DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS
#define DCP_SYMSEQ_MAX_NODES ((DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS * 2) - 1)

struct DCP_SymbolSequence
{
    const DCP_Allocator *allocator;
    dcpI32 *keys;
    dcpSize count;
};

static DCP_Status dcpSymSeqSelectAllocator(const DCP_Allocator *requested,
                                           const DCP_Allocator **selected)
{
    const DCP_Allocator *choice;

    if (selected == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    choice = requested;
    if (choice == DCP_NULL)
    {
        choice = DCP_DefaultAllocator();
    }
    if (choice == DCP_NULL || choice->allocate == DCP_NULL || choice->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *selected = choice;
    return DCP_OK;
}

static DCP_Status dcpSymSeqDefaultKey(void *userData, const DCP_Symbol *symbol, dcpI32 *key)
{
    (void)userData;
    if (symbol == DCP_NULL || key == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *key = DCP_SymbolKey(symbol);
    return DCP_OK;
}

static dcpBool dcpSymSeqNodeComesFirst(const dcpU64 *weights, const dcpI32 *minimums, dcpSize left,
                                       dcpSize right)
{
    if (weights[left] < weights[right])
    {
        return DCP_TRUE;
    }
    if (weights[left] > weights[right])
    {
        return DCP_FALSE;
    }
    return minimums[left] < minimums[right] ? DCP_TRUE : DCP_FALSE;
}

static dcpSize dcpSymSeqFindBest(const dcpSize *active, dcpSize activeCount, const dcpU64 *weights,
                                 const dcpI32 *minimums)
{
    dcpSize bestPosition;
    dcpSize position;

    bestPosition = 0;
    for (position = 1; position < activeCount; position++)
    {
        if (dcpSymSeqNodeComesFirst(weights, minimums, active[position], active[bestPosition]))
        {
            bestPosition = position;
        }
    }
    return bestPosition;
}

static void dcpSymSeqAssignLengths(dcpI32 node, dcpU32 depth, const dcpI32 *left,
                                   const dcpI32 *right, dcpSize leafCount, dcpU32 *lengths)
{
    if ((dcpSize)node < leafCount)
    {
        lengths[(dcpSize)node] = depth < 1U ? 1U : depth;
        return;
    }
    dcpSymSeqAssignLengths(left[node], depth + 1U, left, right, leafCount, lengths);
    dcpSymSeqAssignLengths(right[node], depth + 1U, left, right, leafCount, lengths);
}

static DCP_Status dcpSymSeqBuildLengths(const dcpI32 *keys, const dcpU64 *weights, dcpSize count,
                                        dcpU32 *lengths)
{
    dcpU64 nodeWeight[DCP_SYMSEQ_MAX_NODES];
    dcpI32 nodeMinimum[DCP_SYMSEQ_MAX_NODES];
    dcpI32 nodeLeft[DCP_SYMSEQ_MAX_NODES];
    dcpI32 nodeRight[DCP_SYMSEQ_MAX_NODES];
    dcpSize active[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpSize activeCount;
    dcpSize nodeCount;
    dcpSize index;
    dcpSize position;
    dcpI32 first;
    dcpI32 second;
    dcpI32 internal;
    dcpI32 root;

    if (count == 0 || count > DCP_SYMSEQ_MAX_SYMBOLS)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    for (index = 0; index < count; index++)
    {
        nodeWeight[index] = weights[index];
        nodeMinimum[index] = keys[index];
        nodeLeft[index] = -1;
        nodeRight[index] = -1;
        active[index] = index;
        lengths[index] = 0;
    }
    activeCount = count;
    nodeCount = count;
    while (activeCount > 1)
    {
        position = dcpSymSeqFindBest(active, activeCount, nodeWeight, nodeMinimum);
        first = (dcpI32)active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        position = dcpSymSeqFindBest(active, activeCount, nodeWeight, nodeMinimum);
        second = (dcpI32)active[position];
        active[position] = active[activeCount - 1];
        activeCount--;
        internal = (dcpI32)nodeCount;
        nodeCount++;
        nodeLeft[internal] = first;
        nodeRight[internal] = second;
        nodeMinimum[internal] =
            nodeMinimum[first] < nodeMinimum[second] ? nodeMinimum[first] : nodeMinimum[second];
        nodeWeight[internal] = nodeWeight[first] + nodeWeight[second];
        active[activeCount] = (dcpSize)internal;
        activeCount++;
    }
    root = (dcpI32)active[0];
    dcpSymSeqAssignLengths(root, 0, nodeLeft, nodeRight, count, lengths);
    for (index = 0; index < count; index++)
    {
        if (lengths[index] < 1U || lengths[index] > DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
    }
    return DCP_OK;
}

static dcpI32 dcpSymSeqFromUnsigned32(dcpU64 value)
{
    if (value >= ((dcpU64)1 << 31))
    {
        return (dcpI32)((dcpI64)value - ((dcpI64)1 << 32));
    }
    return (dcpI32)value;
}

DCP_Status DCP_SymbolSequenceWriteWithKey(DCP_BitOutput *output, const DCP_Symbol *const *symbols,
                                          dcpSize symbolCount, DCP_SymbolKeyFn keyFn,
                                          void *userData)
{
    dcpI32 keys[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpU64 weights[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpU32 lengths[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpSize uniqueCount;
    dcpSize index;
    dcpSize other;
    dcpI32 key;
    dcpBool found;
    DCP_CanonicalHuffmanTable table;
    DCP_Status status;
    dcpI32 tableSymbol;
    dcpU32 tableLength;
    dcpU32 tableCount;
    dcpU32 entry;

    if (output == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (keyFn == DCP_NULL)
    {
        keyFn = dcpSymSeqDefaultKey;
    }
    if (symbolCount > (dcpSize)0x7FFFFFFF)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (symbolCount == 0)
    {
        return DCP_UnsignedIntegerWrite(output, 32, (dcpU64)0);
    }
    if (symbols == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    uniqueCount = 0;
    for (index = 0; index < symbolCount; index++)
    {
        if (symbols[index] == DCP_NULL)
        {
            return DCP_ERROR_INVALID_ARGUMENT;
        }
        status = keyFn(userData, symbols[index], &key);
        if (status != DCP_OK)
        {
            return status;
        }
        found = DCP_FALSE;
        for (other = 0; other < uniqueCount; other++)
        {
            if (keys[other] == key)
            {
                weights[other]++;
                found = DCP_TRUE;
                break;
            }
        }
        if (found == 0)
        {
            if (uniqueCount >= DCP_SYMSEQ_MAX_SYMBOLS)
            {
                return DCP_ERROR_UNSUPPORTED;
            }
            keys[uniqueCount] = key;
            weights[uniqueCount] = 1;
            uniqueCount++;
        }
    }
    status = dcpSymSeqBuildLengths(keys, weights, uniqueCount, lengths);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_CanonicalHuffmanFromLengths(keys, lengths, (dcpU32)uniqueCount, &table);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)symbolCount);
    if (status != DCP_OK)
    {
        return status;
    }
    tableCount = DCP_CanonicalHuffmanSymbolCount(&table);
    status = DCP_UnsignedIntegerWrite(output, 32, (dcpU64)tableCount);
    if (status != DCP_OK)
    {
        return status;
    }
    for (entry = 0; entry < tableCount; entry++)
    {
        status = DCP_CanonicalHuffmanSymbolAt(&table, entry, &tableSymbol);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_CanonicalHuffmanLengthAt(&table, entry, &tableLength);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_UnsignedIntegerWrite(
            output, 32, ((dcpU64)(dcpI64)tableSymbol) & ((((dcpU64)1) << 32) - 1));
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_UnsignedIntegerWrite(output, 16, (dcpU64)tableLength);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    for (index = 0; index < symbolCount; index++)
    {
        status = keyFn(userData, symbols[index], &key);
        if (status != DCP_OK)
        {
            return status;
        }
        status = DCP_CanonicalHuffmanWriteSymbol(&table, output, key);
        if (status != DCP_OK)
        {
            return status;
        }
    }
    return DCP_OK;
}

DCP_Status DCP_SymbolSequenceWrite(DCP_BitOutput *output, const DCP_Symbol *const *symbols,
                                   dcpSize symbolCount)
{
    return DCP_SymbolSequenceWriteWithKey(output, symbols, symbolCount, DCP_NULL, DCP_NULL);
}

DCP_Status DCP_SymbolSequenceRead(DCP_SymbolSequence **out, const DCP_Allocator *allocator,
                                  DCP_BitInput *input)
{
    dcpU64 countValue;
    dcpU64 alphabetValue;
    dcpU64 rawKey;
    dcpU64 lengthValue;
    dcpSize count;
    dcpSize alphabetSize;
    dcpI32 keys[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpU32 lengths[DCP_SYMSEQ_MAX_SYMBOLS];
    dcpSize index;
    dcpI32 key;
    const DCP_Allocator *selected;
    DCP_SymbolSequence *sequence;
    DCP_CanonicalHuffmanTable table;
    DCP_Status status;

    if (out == DCP_NULL || input == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    status = dcpSymSeqSelectAllocator(allocator, &selected);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_UnsignedIntegerRead(input, 32, &countValue);
    if (status != DCP_OK)
    {
        return status;
    }
    if (countValue > (dcpU64)0x7FFFFFFF)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    count = (dcpSize)countValue;
    sequence = (DCP_SymbolSequence *)DCP_AllocatorAllocate(selected, sizeof(DCP_SymbolSequence));
    if (sequence == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    sequence->allocator = selected;
    sequence->keys = DCP_NULL;
    sequence->count = count;
    if (count == 0)
    {
        *out = sequence;
        return DCP_OK;
    }
    status = DCP_UnsignedIntegerRead(input, 32, &alphabetValue);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return status;
    }
    if (alphabetValue < 1 || alphabetValue > (dcpU64)0x7FFFFFFF)
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (alphabetValue > (dcpU64)DCP_SYMSEQ_MAX_SYMBOLS)
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return DCP_ERROR_UNSUPPORTED;
    }
    alphabetSize = (dcpSize)alphabetValue;
    for (index = 0; index < alphabetSize; index++)
    {
        status = DCP_UnsignedIntegerRead(input, 32, &rawKey);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, sequence);
            return status;
        }
        status = DCP_UnsignedIntegerRead(input, 16, &lengthValue);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, sequence);
            return status;
        }
        if (lengthValue < 1 || lengthValue > DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS)
        {
            DCP_AllocatorDeallocate(selected, sequence);
            return DCP_ERROR_MALFORMED_INPUT;
        }
        keys[index] = dcpSymSeqFromUnsigned32(rawKey);
        lengths[index] = (dcpU32)lengthValue;
    }
    status = DCP_CanonicalHuffmanFromLengths(keys, lengths, (dcpU32)alphabetSize, &table);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return status == DCP_ERROR_INVALID_ARGUMENT ? DCP_ERROR_MALFORMED_INPUT : status;
    }
    if (count > ((dcpSize)-1) / sizeof(dcpI32))
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return DCP_ERROR_OVERFLOW;
    }
    sequence->keys = (dcpI32 *)DCP_AllocatorAllocate(selected, count * sizeof(dcpI32));
    if (sequence->keys == DCP_NULL)
    {
        DCP_AllocatorDeallocate(selected, sequence);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        status = DCP_CanonicalHuffmanReadSymbol(&table, input, &key);
        if (status != DCP_OK)
        {
            DCP_AllocatorDeallocate(selected, sequence->keys);
            DCP_AllocatorDeallocate(selected, sequence);
            return status;
        }
        sequence->keys[index] = key;
    }
    *out = sequence;
    return DCP_OK;
}

void DCP_SymbolSequenceDestroy(DCP_SymbolSequence *sequence)
{
    if (sequence == DCP_NULL)
    {
        return;
    }
    if (sequence->keys != DCP_NULL)
    {
        DCP_AllocatorDeallocate(sequence->allocator, sequence->keys);
    }
    DCP_AllocatorDeallocate(sequence->allocator, sequence);
}

DCP_Status DCP_SymbolSequenceCount(const DCP_SymbolSequence *sequence, dcpSize *count)
{
    if (sequence == DCP_NULL || count == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *count = sequence->count;
    return DCP_OK;
}

DCP_Status DCP_SymbolSequenceKeyAt(const DCP_SymbolSequence *sequence, dcpSize index, dcpI32 *key)
{
    if (sequence == DCP_NULL || key == DCP_NULL || index >= sequence->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *key = sequence->keys[index];
    return DCP_OK;
}

DCP_Status DCP_SymbolSequenceSymbolAt(const DCP_SymbolSequence *sequence, dcpSize index,
                                      DCP_Symbol *symbol)
{
    if (sequence == DCP_NULL || symbol == DCP_NULL || index >= sequence->count)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    DCP_SymbolInit(symbol, sequence->keys[index]);
    return DCP_OK;
}
