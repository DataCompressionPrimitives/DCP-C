/*!
 * @file dcp/media/xorfnt.h
 * @brief XOR fountain coding.
 * @ingroup dcp_media
 */

#ifndef DCP_MEDIA_XORFNT_H
#define DCP_MEDIA_XORFNT_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

typedef struct DCP_XorFountainSymbol
{
    dcpI32 seed;
    const dcpU8 *data;
    dcpSize length;
} DCP_XorFountainSymbol;

typedef struct DCP_XorFountainSymbols DCP_XorFountainSymbols;
typedef struct DCP_XorFountainDecoder DCP_XorFountainDecoder;

typedef struct DCP_XorFountainHint
{
    dcpSize blockSize;
    dcpSize originalLength;
    dcpSize symbolCount;
    dcpU64 seed;
    dcpSize blockCount;
} DCP_XorFountainHint;

DCP_Status DCP_XorFountainHintInit(DCP_XorFountainHint *hint, dcpSize blockSize,
                                   dcpSize originalLength, dcpSize symbolCount, dcpU64 seed);
DCP_Status DCP_XorFountainSubsetForSymbol(dcpSize blockCount, dcpI32 symbolSeed, dcpU8 *mask,
                                          dcpSize maskCapacity, const DCP_Allocator *allocator);
DCP_Status DCP_XorFountainEncode(const dcpU8 *data, dcpSize dataLength, dcpSize blockSize,
                                 dcpSize symbolCount, dcpU64 seed,
                                 DCP_XorFountainSymbols **outSymbols,
                                 const DCP_Allocator *allocator);
void DCP_XorFountainSymbolsDestroy(DCP_XorFountainSymbols *symbols);
dcpSize DCP_XorFountainSymbolsCount(const DCP_XorFountainSymbols *symbols);
const DCP_XorFountainSymbol *DCP_XorFountainSymbolsGet(const DCP_XorFountainSymbols *symbols,
                                                       dcpSize index);

DCP_Status DCP_XorFountainDecoderCreate(DCP_XorFountainDecoder **out, dcpSize blockCount,
                                        dcpSize blockSize, const DCP_Allocator *allocator);
void DCP_XorFountainDecoderDestroy(DCP_XorFountainDecoder *decoder);
dcpSize DCP_XorFountainDecoderBlockCount(const DCP_XorFountainDecoder *decoder);
dcpSize DCP_XorFountainDecoderBlockSize(const DCP_XorFountainDecoder *decoder);
dcpSize DCP_XorFountainDecoderRank(const DCP_XorFountainDecoder *decoder);
dcpBool DCP_XorFountainDecoderIsComplete(const DCP_XorFountainDecoder *decoder);
DCP_Status DCP_XorFountainDecoderAddSymbol(DCP_XorFountainDecoder *decoder,
                                           const DCP_XorFountainSymbol *symbol, dcpBool *added);
DCP_Status DCP_XorFountainDecoderDecodePartial(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                               dcpSize blocksCapacity, dcpU8 *present,
                                               dcpSize presentCapacity);
DCP_Status DCP_XorFountainDecoderDecodeBlocks(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                              dcpSize blocksCapacity);
DCP_Status DCP_XorFountainDecoderDecodeData(const DCP_XorFountainDecoder *decoder, dcpU8 *data,
                                            dcpSize dataCapacity, dcpSize originalLength);
DCP_Status DCP_XorFountainStreamEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator);
DCP_Status DCP_XorFountainStreamDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
