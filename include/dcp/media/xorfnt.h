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

/**
 * @brief One XOR fountain symbol with seed and payload.
 */
typedef struct DCP_XorFountainSymbol
{
    dcpI32 seed;
    const dcpU8 *data;
    dcpSize length;
} DCP_XorFountainSymbol;

/**
 * @brief Opaque collection of encoded XOR fountain symbols.
 */
typedef struct DCP_XorFountainSymbols DCP_XorFountainSymbols;
/**
 * @brief Opaque XOR fountain decoder state.
 */
typedef struct DCP_XorFountainDecoder DCP_XorFountainDecoder;

/**
 * @brief Parameters for XOR fountain stream coding.
 */
typedef struct DCP_XorFountainHint
{
    dcpSize blockSize;
    dcpSize originalLength;
    dcpSize symbolCount;
    dcpU64 seed;
    dcpSize blockCount;
} DCP_XorFountainHint;

/**
 * @brief Initializes an XOR fountain coding hint.
 * @param hint Hint to initialize.
 * @param blockSize Size of each source block in bytes.
 * @param originalLength Length of the original data in bytes.
 * @param symbolCount Number of encoded symbols.
 * @param seed Base PRNG seed.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainHintInit(DCP_XorFountainHint *hint, dcpSize blockSize,
                                   dcpSize originalLength, dcpSize symbolCount, dcpU64 seed);
/**
 * @brief Computes the block subset associated with a symbol seed.
 * @param blockCount Number of source blocks.
 * @param symbolSeed Seed of the symbol.
 * @param mask Receives the subset bit mask.
 * @param maskCapacity Capacity of the mask byte array.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainSubsetForSymbol(dcpSize blockCount, dcpI32 symbolSeed, dcpU8 *mask,
                                          dcpSize maskCapacity, const DCP_Allocator *allocator);
/**
 * @brief Encodes data into XOR fountain symbols.
 * @param data Input data bytes.
 * @param dataLength Length of the input in bytes.
 * @param blockSize Size of each source block in bytes.
 * @param symbolCount Number of symbols to generate.
 * @param seed Base PRNG seed.
 * @param outSymbols Receives the encoded symbols.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainEncode(const dcpU8 *data, dcpSize dataLength, dcpSize blockSize,
                                 dcpSize symbolCount, dcpU64 seed,
                                 DCP_XorFountainSymbols **outSymbols,
                                 const DCP_Allocator *allocator);
/**
 * @brief Destroys XOR fountain symbols.
 * @param symbols Symbol collection to destroy.
 */
void DCP_XorFountainSymbolsDestroy(DCP_XorFountainSymbols *symbols);
/**
 * @brief Returns the number of encoded symbols.
 * @param symbols Symbol collection to inspect.
 */
dcpSize DCP_XorFountainSymbolsCount(const DCP_XorFountainSymbols *symbols);
/**
 * @brief Returns the symbol at an index.
 * @param symbols Symbol collection to inspect.
 * @param index Zero-based symbol index.
 */
const DCP_XorFountainSymbol *DCP_XorFountainSymbolsGet(const DCP_XorFountainSymbols *symbols,
                                                       dcpSize index);

/**
 * @brief Creates an XOR fountain decoder.
 * @param out Receives the new decoder.
 * @param blockCount Number of source blocks.
 * @param blockSize Size of each block in bytes.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainDecoderCreate(DCP_XorFountainDecoder **out, dcpSize blockCount,
                                        dcpSize blockSize, const DCP_Allocator *allocator);
/**
 * @brief Destroys an XOR fountain decoder.
 * @param decoder Decoder to destroy.
 */
void DCP_XorFountainDecoderDestroy(DCP_XorFountainDecoder *decoder);
/**
 * @brief Returns the number of blocks in a decoder.
 * @param decoder Decoder to inspect.
 */
dcpSize DCP_XorFountainDecoderBlockCount(const DCP_XorFountainDecoder *decoder);
/**
 * @brief Returns the block size of a decoder.
 * @param decoder Decoder to inspect.
 */
dcpSize DCP_XorFountainDecoderBlockSize(const DCP_XorFountainDecoder *decoder);
/**
 * @brief Returns the linear rank of received symbols.
 * @param decoder Decoder to inspect.
 */
dcpSize DCP_XorFountainDecoderRank(const DCP_XorFountainDecoder *decoder);
/**
 * @brief Returns whether all blocks have been recovered.
 * @param decoder Decoder to inspect.
 * @return DCP_TRUE when all blocks have been recovered.
 */
dcpBool DCP_XorFountainDecoderIsComplete(const DCP_XorFountainDecoder *decoder);
/**
 * @brief Adds a symbol to an XOR fountain decoder.
 * @param decoder Decoder to update.
 * @param symbol Symbol to add.
 * @param added Receives DCP_TRUE when the symbol increased the rank.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainDecoderAddSymbol(DCP_XorFountainDecoder *decoder,
                                           const DCP_XorFountainSymbol *symbol, dcpBool *added);
/**
 * @brief Recovers the currently solvable blocks.
 * @param decoder Decoder to query.
 * @param blocks Receives recovered block data.
 * @param blocksCapacity Capacity of the blocks array in bytes.
 * @param present Receives per-block presence flags.
 * @param presentCapacity Capacity of the present array.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainDecoderDecodePartial(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                               dcpSize blocksCapacity, dcpU8 *present,
                                               dcpSize presentCapacity);
/**
 * @brief Recovers all blocks from received symbols.
 * @param decoder Decoder to query.
 * @param blocks Receives recovered block data.
 * @param blocksCapacity Capacity of the blocks array in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainDecoderDecodeBlocks(const DCP_XorFountainDecoder *decoder, dcpU8 *blocks,
                                              dcpSize blocksCapacity);
/**
 * @brief Recovers the original data from received symbols.
 * @param decoder Decoder to query.
 * @param data Receives recovered data.
 * @param dataCapacity Capacity of the data array in bytes.
 * @param originalLength Length of the original data in bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainDecoderDecodeData(const DCP_XorFountainDecoder *decoder, dcpU8 *data,
                                            dcpSize dataCapacity, dcpSize originalLength);
/**
 * @brief Encodes a bit stream with XOR fountain coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint XOR fountain coding hint.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainStreamEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator);
/**
 * @brief Decodes an XOR fountain coded bit stream.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint XOR fountain coding hint.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_XorFountainStreamDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                       const DCP_XorFountainHint *hint,
                                       const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
