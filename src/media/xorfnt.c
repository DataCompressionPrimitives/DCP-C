#include "dcp/media/xorfnt.h"

#include "mathutil.h"

#include <string.h>

#define DCP_XOR_FOUNTAIN_INT_MAX 2147483647U

struct DCP_XorFountainSymbols
{
    const DCP_Allocator *allocator;
    dcpSize count;
    DCP_XorFountainSymbol *symbols;
    dcpU8 *payloads;
};

struct DCP_XorFountainDecoder
{
    const DCP_Allocator *allocator;
    dcpSize blockCount;
    dcpSize blockSize;
    dcpSize rank;
    dcpU8 *pivotPresent;
    dcpU8 *pivotCoefficients;
    dcpU8 *pivotData;
    dcpU8 *workCoefficients;
    dcpU8 *workData;
    dcpSize *workIndices;
};

static dcpU32 dcpXorFountainBoundedInt(dcpU64 state, dcpU32 bound)
{
    return (dcpU32)(state % (dcpU64)bound);
}

static void dcpXorFountainSubsetScratch(dcpSize blockCount, dcpI32 symbolSeed, dcpU8 *mask,
                                        dcpSize *indices)
{
    dcpU64 state;
    dcpSize index;
    dcpSize selected;
    dcpSize degree;
    dcpSize maximum;
    dcpSize remaining;
    dcpSize swap;
    dcpSize temporary;
    double selector;

    for (index = 0; index < blockCount; index++)
    {
        mask[index] = 0;
    }
    if (symbolSeed >= 0 && (dcpSize)symbolSeed < blockCount)
    {
        mask[(dcpSize)symbolSeed] = 1;
        return;
    }
    state = dcpMediaMix64(((dcpU64)(dcpU32)symbolSeed) ^ DCP_MEDIA_MIX_GAMMA);
    for (index = 0; index < blockCount; index++)
    {
        indices[index] = index;
    }
    selector = (double)(state >> 11) * (1.0 / 9007199254740992.0);
    state = dcpMediaMix64(state + 1);
    if (selector < 0.20)
    {
        degree = 1;
    }
    else if (selector < 0.50)
    {
        degree = 2;
    }
    else if (selector < 0.75)
    {
        degree = 3;
    }
    else
    {
        maximum = blockCount < 8U ? blockCount : (dcpSize)8U;
        if (maximum > 4U)
        {
            degree = 4U + (dcpSize)dcpXorFountainBoundedInt(state, (dcpU32)(maximum - 3U));
        }
        else
        {
            degree = 4U;
        }
    }
    if (degree < 1U)
    {
        degree = 1U;
    }
    if (degree > blockCount)
    {
        degree = blockCount;
    }
    for (selected = 0; selected < degree; selected++)
    {
        remaining = blockCount - selected;
        swap = selected + (dcpSize)dcpXorFountainBoundedInt(
                              dcpMediaMix64(state + (dcpU64)selected + 1), (dcpU32)remaining);
        temporary = indices[selected];
        indices[selected] = indices[swap];
        indices[swap] = temporary;
    }
    for (selected = 0; selected < degree; selected++)
    {
        mask[indices[selected]] = 1;
    }
}

static dcpI32 dcpXorFountainRandomSeed(dcpSize blockCount, dcpU64 seed, dcpSize index)
{
    dcpU64 mixed;
    dcpU32 candidate;
    dcpI64 range;

    mixed = dcpMediaMix64(seed + (dcpU64)index * DCP_MEDIA_MIX_GAMMA);
    candidate = (dcpU32)((mixed >> 33) & (dcpU64)0x7FFFFFFFU);
    range = (dcpI64)DCP_XOR_FOUNTAIN_INT_MAX - (dcpI64)blockCount;
    if (range <= 0)
    {
        if ((dcpU64)blockCount > (dcpU64)candidate)
        {
            return (dcpI32)blockCount;
        }
        return (dcpI32)candidate;
    }
    return (dcpI32)((dcpU64)blockCount + (dcpU64)(candidate % (dcpU32)range));
}

static dcpBool dcpXorFountainNextSetBit(const dcpU8 *coefficients, dcpSize start, dcpSize count,
                                        dcpSize *column)
{
    dcpSize index;

    for (index = start; index < count; index++)
    {
        if (coefficients[index] != 0)
        {
            *column = index;
            return DCP_TRUE;
        }
    }
    return DCP_FALSE;
}

static dcpBool dcpXorFountainIsZero(const dcpU8 *data, dcpSize length)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        if (data[index] != 0)
        {
            return DCP_FALSE;
        }
    }
    return DCP_TRUE;
}

static void dcpXorFountainXorBytes(dcpU8 *target, const dcpU8 *source, dcpSize length)
{
    dcpSize index;

    for (index = 0; index < length; index++)
    {
        target[index] ^= source[index];
    }
}

static dcpBool dcpXorFountainHintValid(const DCP_XorFountainHint *hint, dcpSize *blockCountOut)
{
    dcpSize blockCount;

    if (hint == DCP_NULL || hint->blockSize == 0 || hint->originalLength == 0)
    {
        return DCP_FALSE;
    }
    blockCount = (hint->originalLength - 1U) / hint->blockSize + 1U;
    if (blockCount > (dcpSize)DCP_XOR_FOUNTAIN_INT_MAX || hint->symbolCount < blockCount ||
        hint->blockCount != blockCount)
    {
        return DCP_FALSE;
    }
    if (blockCountOut != DCP_NULL)
    {
        *blockCountOut = blockCount;
    }
    return DCP_TRUE;
}

DCP_Status DCP_XorFountainHintInit(DCP_XorFountainHint *hint, dcpSize blockSize,
                                   dcpSize originalLength, dcpSize symbolCount, dcpU64 seed)
{
    dcpSize blockCount;

    if (hint == DCP_NULL || blockSize == 0 || originalLength == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    blockCount = (originalLength - 1U) / blockSize + 1U;
    if (blockCount > (dcpSize)DCP_XOR_FOUNTAIN_INT_MAX || symbolCount < blockCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    hint->blockSize = blockSize;
    hint->originalLength = originalLength;
    hint->symbolCount = symbolCount;
    hint->seed = seed;
    hint->blockCount = blockCount;
    return DCP_OK;
}

DCP_Status DCP_XorFountainSubsetForSymbol(dcpSize blockCount, dcpI32 symbolSeed, dcpU8 *mask,
                                          dcpSize maskCapacity, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize *indices;

    if (mask == DCP_NULL || blockCount == 0 || blockCount > (dcpSize)DCP_XOR_FOUNTAIN_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (maskCapacity < blockCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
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
    if (blockCount > ((dcpSize)-1) / sizeof(dcpSize))
    {
        return DCP_ERROR_OVERFLOW;
    }
    indices = (dcpSize *)DCP_AllocatorAllocate(selected, blockCount * sizeof(dcpSize));
    if (indices == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    dcpXorFountainSubsetScratch(blockCount, symbolSeed, mask, indices);
    DCP_AllocatorDeallocate(selected, indices);
    return DCP_OK;
}

DCP_Status DCP_XorFountainEncode(const dcpU8 *data, dcpSize dataLength, dcpSize blockSize,
                                 dcpSize symbolCount, dcpU64 seed,
                                 DCP_XorFountainSymbols **outSymbols,
                                 const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize blockCount;
    dcpSize payloadLength;
    dcpSize index;
    dcpSize block;
    dcpSize byteIndex;
    dcpSize position;
    dcpI32 symbolSeed;
    dcpU8 *mask;
    dcpSize *indices;
    DCP_XorFountainSymbols *symbols;
    dcpU8 *payload;

    if (outSymbols == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *outSymbols = DCP_NULL;
    if (data == DCP_NULL || dataLength == 0 || blockSize == 0)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    blockCount = (dataLength - 1U) / blockSize + 1U;
    if (blockCount > (dcpSize)DCP_XOR_FOUNTAIN_INT_MAX || symbolCount < blockCount)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (symbolCount > ((dcpSize)-1) / sizeof(DCP_XorFountainSymbol) ||
        symbolCount > ((dcpSize)-1) / blockSize || blockCount > ((dcpSize)-1) / sizeof(dcpSize) ||
        blockCount > ((dcpSize)-1))
    {
        return DCP_ERROR_OVERFLOW;
    }
    payloadLength = symbolCount * blockSize;
    selected = allocator;
    if (selected == DCP_NULL)
    {
        selected = DCP_DefaultAllocator();
    }
    if (selected->allocate == DCP_NULL || selected->deallocate == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    symbols =
        (DCP_XorFountainSymbols *)DCP_AllocatorAllocate(selected, sizeof(DCP_XorFountainSymbols));
    if (symbols == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    symbols->allocator = selected;
    symbols->count = symbolCount;
    symbols->symbols = (DCP_XorFountainSymbol *)DCP_AllocatorAllocate(
        selected, symbolCount * sizeof(DCP_XorFountainSymbol));
    symbols->payloads = (dcpU8 *)DCP_AllocatorAllocate(selected, payloadLength);
    if (symbols->symbols == DCP_NULL || symbols->payloads == DCP_NULL)
    {
        if (symbols->symbols != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, symbols->symbols);
        }
        if (symbols->payloads != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, symbols->payloads);
        }
        DCP_AllocatorDeallocate(selected, symbols);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    mask = (dcpU8 *)DCP_AllocatorAllocate(selected, blockCount);
    indices = (dcpSize *)DCP_AllocatorAllocate(selected, blockCount * sizeof(dcpSize));
    if (mask == DCP_NULL || indices == DCP_NULL)
    {
        if (mask != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, mask);
        }
        if (indices != DCP_NULL)
        {
            DCP_AllocatorDeallocate(selected, indices);
        }
        DCP_AllocatorDeallocate(selected, symbols->symbols);
        DCP_AllocatorDeallocate(selected, symbols->payloads);
        DCP_AllocatorDeallocate(selected, symbols);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; index < symbolCount; index++)
    {
        if (index < blockCount)
        {
            symbolSeed = (dcpI32)index;
        }
        else
        {
            symbolSeed = dcpXorFountainRandomSeed(blockCount, seed, index);
        }
        dcpXorFountainSubsetScratch(blockCount, symbolSeed, mask, indices);
        payload = symbols->payloads + index * blockSize;
        for (byteIndex = 0; byteIndex < blockSize; byteIndex++)
        {
            payload[byteIndex] = 0;
        }
        for (block = 0; block < blockCount; block++)
        {
            if (mask[block] == 0)
            {
                continue;
            }
            for (byteIndex = 0; byteIndex < blockSize; byteIndex++)
            {
                position = block * blockSize + byteIndex;
                if (position < dataLength)
                {
                    payload[byteIndex] ^= data[position];
                }
            }
        }
        symbols->symbols[index].seed = symbolSeed;
        symbols->symbols[index].data = payload;
        symbols->symbols[index].length = blockSize;
    }
    DCP_AllocatorDeallocate(selected, mask);
    DCP_AllocatorDeallocate(selected, indices);
    *outSymbols = symbols;
    return DCP_OK;
}

void DCP_XorFountainSymbolsDestroy(DCP_XorFountainSymbols *symbols)
{
    if (symbols == DCP_NULL)
    {
        return;
    }
    DCP_AllocatorDeallocate(symbols->allocator, symbols->symbols);
    DCP_AllocatorDeallocate(symbols->allocator, symbols->payloads);
    DCP_AllocatorDeallocate(symbols->allocator, symbols);
}

dcpSize DCP_XorFountainSymbolsCount(const DCP_XorFountainSymbols *symbols)
{
    return symbols == DCP_NULL ? 0 : symbols->count;
}

const DCP_XorFountainSymbol *DCP_XorFountainSymbolsGet(const DCP_XorFountainSymbols *symbols,
                                                       dcpSize index)
{
    if (symbols == DCP_NULL || index >= symbols->count)
    {
        return DCP_NULL;
    }
    return &symbols->symbols[index];
}

DCP_Status DCP_XorFountainDecoderCreate(DCP_XorFountainDecoder **out, dcpSize blockCount,
                                        dcpSize blockSize, const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    DCP_XorFountainDecoder *decoder;
    dcpU8 *storage;

    if (out == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    *out = DCP_NULL;
    if (blockCount == 0 || blockSize == 0 || blockCount > (dcpSize)DCP_XOR_FOUNTAIN_INT_MAX)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (blockCount > ((dcpSize)-1) / blockCount ||
        blockCount * blockCount > ((dcpSize)-1) / sizeof(dcpU8) ||
        blockCount > ((dcpSize)-1) / blockSize ||
        blockCount * blockSize > ((dcpSize)-1) / sizeof(dcpU8) ||
        blockCount > ((dcpSize)-1) / sizeof(dcpSize))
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
    decoder =
        (DCP_XorFountainDecoder *)DCP_AllocatorAllocate(selected, sizeof(DCP_XorFountainDecoder));
    if (decoder == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    decoder->allocator = selected;
    decoder->blockCount = blockCount;
    decoder->blockSize = blockSize;
    decoder->rank = 0;
    decoder->pivotPresent = DCP_NULL;
    decoder->pivotCoefficients = DCP_NULL;
    decoder->pivotData = DCP_NULL;
    decoder->workCoefficients = DCP_NULL;
    decoder->workData = DCP_NULL;
    decoder->workIndices = DCP_NULL;
    decoder->pivotPresent = (dcpU8 *)DCP_AllocatorAllocate(selected, blockCount);
    decoder->pivotCoefficients = (dcpU8 *)DCP_AllocatorAllocate(selected, blockCount * blockCount);
    decoder->pivotData = (dcpU8 *)DCP_AllocatorAllocate(selected, blockCount * blockSize);
    decoder->workCoefficients = (dcpU8 *)DCP_AllocatorAllocate(selected, blockCount);
    decoder->workData = (dcpU8 *)DCP_AllocatorAllocate(selected, blockSize);
    decoder->workIndices = (dcpSize *)DCP_AllocatorAllocate(selected, blockCount * sizeof(dcpSize));
    if (decoder->pivotPresent == DCP_NULL || decoder->pivotCoefficients == DCP_NULL ||
        decoder->pivotData == DCP_NULL || decoder->workCoefficients == DCP_NULL ||
        decoder->workData == DCP_NULL || decoder->workIndices == DCP_NULL)
    {
        DCP_XorFountainDecoderDestroy(decoder);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    storage = decoder->pivotPresent;
    memset(storage, 0, blockCount);
    *out = decoder;
    return DCP_OK;
}

void DCP_XorFountainDecoderDestroy(DCP_XorFountainDecoder *decoder)
{
    const DCP_Allocator *allocator;

    if (decoder == DCP_NULL)
    {
        return;
    }
    allocator = decoder->allocator;
    DCP_AllocatorDeallocate(allocator, decoder->pivotPresent);
    DCP_AllocatorDeallocate(allocator, decoder->pivotCoefficients);
    DCP_AllocatorDeallocate(allocator, decoder->pivotData);
    DCP_AllocatorDeallocate(allocator, decoder->workCoefficients);
    DCP_AllocatorDeallocate(allocator, decoder->workData);
    DCP_AllocatorDeallocate(allocator, decoder->workIndices);
    DCP_AllocatorDeallocate(allocator, decoder);
}

dcpSize DCP_XorFountainDecoderBlockCount(const DCP_XorFountainDecoder *decoder)
{
    return decoder == DCP_NULL ? 0 : decoder->blockCount;
}

dcpSize DCP_XorFountainDecoderBlockSize(const DCP_XorFountainDecoder *decoder)
{
    return decoder == DCP_NULL ? 0 : decoder->blockSize;
}

dcpSize DCP_XorFountainDecoderRank(const DCP_XorFountainDecoder *decoder)
{
    return decoder == DCP_NULL ? 0 : decoder->rank;
}

dcpBool DCP_XorFountainDecoderIsComplete(const DCP_XorFountainDecoder *decoder)
{
    return decoder != DCP_NULL && decoder->rank == decoder->blockCount ? DCP_TRUE : DCP_FALSE;
}

DCP_Status DCP_XorFountainDecoderAddSymbol(DCP_XorFountainDecoder *decoder,
                                           const DCP_XorFountainSymbol *symbol, dcpBool *added)
{
    dcpSize column;
    dcpSize other;
    dcpU8 *coefficients;
    dcpU8 *data;
    dcpU8 *pivotCoefficients;
    dcpU8 *pivotData;

    if (decoder == DCP_NULL || symbol == DCP_NULL || symbol->data == DCP_NULL ||
        symbol->length != decoder->blockSize || added == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    coefficients = decoder->workCoefficients;
    data = decoder->workData;
    dcpXorFountainSubsetScratch(decoder->blockCount, symbol->seed, coefficients,
                                decoder->workIndices);
    memcpy(data, symbol->data, decoder->blockSize);
    if (!dcpXorFountainNextSetBit(coefficients, 0, decoder->blockCount, &column))
    {
        if (!dcpXorFountainIsZero(data, decoder->blockSize))
        {
            return DCP_ERROR_MALFORMED_INPUT;
        }
        *added = DCP_FALSE;
        return DCP_OK;
    }
    for (;;)
    {
        if (decoder->pivotPresent[column] == 0)
        {
            pivotCoefficients = decoder->pivotCoefficients + column * decoder->blockCount;
            pivotData = decoder->pivotData + column * decoder->blockSize;
            for (other = 0; other < decoder->blockCount; other++)
            {
                pivotCoefficients[other] = coefficients[other];
            }
            memcpy(pivotData, data, decoder->blockSize);
            decoder->pivotPresent[column] = 1;
            decoder->rank++;
            *added = DCP_TRUE;
            return DCP_OK;
        }
        pivotCoefficients = decoder->pivotCoefficients + column * decoder->blockCount;
        pivotData = decoder->pivotData + column * decoder->blockSize;
        for (other = 0; other < decoder->blockCount; other++)
        {
            coefficients[other] ^= pivotCoefficients[other];
        }
        dcpXorFountainXorBytes(data, pivotData, decoder->blockSize);
        if (!dcpXorFountainNextSetBit(coefficients, column + 1U, decoder->blockCount, &column))
        {
            break;
        }
    }
    if (!dcpXorFountainIsZero(data, decoder->blockSize))
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    *added = DCP_FALSE;
    return DCP_OK;
}

DCP_Status DCP_XorFountainDecoderDecodePartial(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                               dcpSize blocksCapacity, dcpU8 *present,
                                               dcpSize presentCapacity)
{
    dcpSize column;
    dcpSize other;
    dcpSize totalSize;
    dcpBool solvable;
    dcpU8 *target;
    const dcpU8 *coefficients;

    if (decoder == DCP_NULL || blocks == DCP_NULL || present == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    totalSize = decoder->blockCount * decoder->blockSize;
    if (blocksCapacity < totalSize)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (presentCapacity < decoder->blockCount)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    for (column = 0; column < decoder->blockCount; column++)
    {
        present[column] = 0;
    }
    column = decoder->blockCount;
    while (column > 0)
    {
        column--;
        if (decoder->pivotPresent[column] == 0)
        {
            continue;
        }
        coefficients = decoder->pivotCoefficients + column * decoder->blockCount;
        solvable = DCP_TRUE;
        for (other = column + 1U; other < decoder->blockCount; other++)
        {
            if (coefficients[other] != 0 && present[other] == 0)
            {
                solvable = DCP_FALSE;
                break;
            }
        }
        if (solvable == 0)
        {
            continue;
        }
        target = blocks + column * decoder->blockSize;
        memcpy(target, decoder->pivotData + column * decoder->blockSize, decoder->blockSize);
        for (other = column + 1U; other < decoder->blockCount; other++)
        {
            if (coefficients[other] != 0)
            {
                dcpXorFountainXorBytes(target, blocks + other * decoder->blockSize,
                                       decoder->blockSize);
            }
        }
        present[column] = 1;
    }
    return DCP_OK;
}

DCP_Status DCP_XorFountainDecoderDecodeBlocks(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                              dcpSize blocksCapacity)
{
    const DCP_Allocator *allocator;
    dcpU8 *present;
    DCP_Status status;
    dcpSize index;
    dcpSize totalSize;

    if (decoder == DCP_NULL || blocks == DCP_NULL)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    totalSize = decoder->blockCount * decoder->blockSize;
    if (blocksCapacity < totalSize)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (decoder->rank != decoder->blockCount)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    allocator = decoder->allocator;
    present = (dcpU8 *)DCP_AllocatorAllocate(allocator, decoder->blockCount);
    if (present == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_XorFountainDecoderDecodePartial(decoder, blocks, blocksCapacity, present,
                                                 decoder->blockCount);
    if (status == DCP_OK)
    {
        for (index = 0; index < decoder->blockCount; index++)
        {
            if (present[index] == 0)
            {
                status = DCP_ERROR_MALFORMED_INPUT;
                break;
            }
        }
    }
    DCP_AllocatorDeallocate(allocator, present);
    return status;
}

DCP_Status DCP_XorFountainDecoderDecodeData(const DCP_XorFountainDecoder *decoder, dcpU8 *data,
                                            dcpSize dataCapacity, dcpSize originalLength)
{
    const DCP_Allocator *allocator;
    dcpU8 *blocks;
    dcpSize totalSize;
    DCP_Status status;

    if (decoder == DCP_NULL || (data == DCP_NULL && originalLength != 0) ||
        decoder->blockCount > ((dcpSize)-1) / decoder->blockSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    totalSize = decoder->blockCount * decoder->blockSize;
    if (originalLength > totalSize)
    {
        return DCP_ERROR_INVALID_ARGUMENT;
    }
    if (dataCapacity < originalLength)
    {
        return DCP_ERROR_BUFFER_TOO_SMALL;
    }
    if (decoder->rank != decoder->blockCount)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    if (originalLength == 0)
    {
        return DCP_OK;
    }
    allocator = decoder->allocator;
    blocks = (dcpU8 *)DCP_AllocatorAllocate(allocator, totalSize);
    if (blocks == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_XorFountainDecoderDecodeBlocks(decoder, blocks, totalSize);
    if (status == DCP_OK)
    {
        memcpy(data, blocks, originalLength);
    }
    DCP_AllocatorDeallocate(allocator, blocks);
    return status;
}

static const dcpU8 dcpXorFountainMagic[8] = {'D', 'C', 'P', 'F', 'O', 'U', 'N', 'T'};

DCP_Status DCP_XorFountainStreamEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize blockCount;
    dcpU8 *data;
    DCP_XorFountainSymbols *symbols;
    DCP_Status status;
    dcpSize index;
    const DCP_XorFountainSymbol *symbol;

    if (output == DCP_NULL || input == DCP_NULL || !dcpXorFountainHintValid(hint, &blockCount))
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
    data = (dcpU8 *)DCP_AllocatorAllocate(selected, hint->originalLength);
    if (data == DCP_NULL)
    {
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    status = DCP_BitInputReadBytes(input, data, hint->originalLength);
    if (status != DCP_OK)
    {
        DCP_AllocatorDeallocate(selected, data);
        return status;
    }
    status = DCP_XorFountainEncode(data, hint->originalLength, hint->blockSize, hint->symbolCount,
                                   hint->seed, &symbols, selected);
    DCP_AllocatorDeallocate(selected, data);
    if (status != DCP_OK)
    {
        return status;
    }
    status = DCP_BitOutputWriteBytes(output, dcpXorFountainMagic, 8U);
    if (status == DCP_OK)
    {
        status = DCP_BitOutputWriteBits(output, 8U, 1U);
    }
    for (index = 0; status == DCP_OK && index < hint->symbolCount; index++)
    {
        symbol = DCP_XorFountainSymbolsGet(symbols, index);
        status = DCP_BitOutputWriteBits(output, 32U, (dcpU32)symbol->seed);
        if (status == DCP_OK)
        {
            status = DCP_BitOutputWriteBytes(output, symbol->data, symbol->length);
        }
    }
    DCP_XorFountainSymbolsDestroy(symbols);
    return status;
}

DCP_Status DCP_XorFountainStreamDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator)
{
    const DCP_Allocator *selected;
    dcpSize blockCount;
    dcpU8 magic[8];
    dcpU32 version;
    dcpU32 seedBits;
    dcpU8 *payload;
    dcpU8 *data;
    DCP_XorFountainDecoder *decoder;
    DCP_XorFountainSymbol symbol;
    dcpBool added;
    DCP_Status status;
    dcpSize index;

    if (input == DCP_NULL || output == DCP_NULL || !dcpXorFountainHintValid(hint, &blockCount))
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
    status = DCP_BitInputReadBytes(input, magic, 8U);
    if (status != DCP_OK)
    {
        return status;
    }
    if (memcmp(magic, dcpXorFountainMagic, 8U) != 0)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_BitInputReadBits(input, 8U, &version);
    if (status != DCP_OK)
    {
        return status;
    }
    if (version != 1U)
    {
        return DCP_ERROR_MALFORMED_INPUT;
    }
    status = DCP_XorFountainDecoderCreate(&decoder, blockCount, hint->blockSize, selected);
    if (status != DCP_OK)
    {
        return status;
    }
    payload = (dcpU8 *)DCP_AllocatorAllocate(selected, hint->blockSize);
    if (payload == DCP_NULL)
    {
        DCP_XorFountainDecoderDestroy(decoder);
        return DCP_ERROR_OUT_OF_MEMORY;
    }
    for (index = 0; status == DCP_OK && index < hint->symbolCount; index++)
    {
        status = DCP_BitInputReadBits(input, 32U, &seedBits);
        if (status != DCP_OK)
        {
            break;
        }
        status = DCP_BitInputReadBytes(input, payload, hint->blockSize);
        if (status != DCP_OK)
        {
            break;
        }
        symbol.seed = (dcpI32)seedBits;
        symbol.data = payload;
        symbol.length = hint->blockSize;
        status = DCP_XorFountainDecoderAddSymbol(decoder, &symbol, &added);
    }
    if (status == DCP_OK)
    {
        if (!DCP_XorFountainDecoderIsComplete(decoder))
        {
            status = DCP_ERROR_MALFORMED_INPUT;
        }
        else
        {
            data = (dcpU8 *)DCP_AllocatorAllocate(selected, hint->originalLength);
            if (data == DCP_NULL)
            {
                status = DCP_ERROR_OUT_OF_MEMORY;
            }
            else
            {
                status = DCP_XorFountainDecoderDecodeData(decoder, data, hint->originalLength,
                                                          hint->originalLength);
                if (status == DCP_OK)
                {
                    status = DCP_BitOutputWriteBytes(output, data, hint->originalLength);
                }
                DCP_AllocatorDeallocate(selected, data);
            }
        }
    }
    DCP_AllocatorDeallocate(selected, payload);
    DCP_XorFountainDecoderDestroy(decoder);
    return status;
}
