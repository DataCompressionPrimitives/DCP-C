/*!
 * @file dcp/codes/canon.h
 * @brief Canonical Huffman table construction and coding.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_CANON_H
#define DCP_CODES_CANON_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Maximum number of symbols in a canonical Huffman table.
 */
#define DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS 256
/**
 * @brief Maximum canonical Huffman code length in bits.
 */
#define DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS 62
/**
 * @brief Canonical Huffman code table with up to 256 symbols.
 */
typedef struct DCP_CanonicalHuffmanTable
{
    dcpU32 symbolCount;
    dcpU32 maximumLength;
    dcpI32 symbols[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU8 lengths[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU64 codes[DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS];
    dcpU32 lengthCounts[DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS + 1];
    dcpU32 firstIndex[DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS + 1];
    dcpU64 firstCode[DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS + 1];
} DCP_CanonicalHuffmanTable;

/**
 * @brief Builds a canonical Huffman table from symbol weights.
 * @param symbols Array of symbol values.
 * @param weights Array of symbol weights.
 * @param count Number of symbols.
 * @param maximumCodeBits Maximum allowed code length in bits.
 * @param table Receives the built table.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanBuild(const dcpI32 *symbols, const dcpU64 *weights, dcpU32 count,
                                     dcpU32 maximumCodeBits, DCP_CanonicalHuffmanTable *table);
/**
 * @brief Builds a canonical Huffman table from code lengths.
 * @param symbols Array of symbol values.
 * @param lengths Array of code lengths in bits.
 * @param count Number of symbols.
 * @param table Receives the built table.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanFromLengths(const dcpI32 *symbols, const dcpU32 *lengths,
                                           dcpU32 count, DCP_CanonicalHuffmanTable *table);
/**
 * @brief Returns the number of symbols in a canonical Huffman table.
 * @param table Table to inspect.
 */
dcpU32 DCP_CanonicalHuffmanSymbolCount(const DCP_CanonicalHuffmanTable *table);
/**
 * @brief Returns the symbol at a table ordinal.
 * @param table Table to inspect.
 * @param index Zero-based table index.
 * @param symbol Receives the symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanSymbolAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpI32 *symbol);
/**
 * @brief Returns the code length at a table ordinal.
 * @param table Table to inspect.
 * @param index Zero-based table index.
 * @param length Receives the code length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanLengthAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpU32 *length);
/**
 * @brief Returns the code length for a symbol.
 * @param table Table to inspect.
 * @param symbol Symbol to look up.
 * @param length Receives the code length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanCodeLength(const DCP_CanonicalHuffmanTable *table, dcpI32 symbol,
                                          dcpU32 *length);
/**
 * @brief Returns the maximum code length in the table.
 * @param table Table to inspect.
 * @param maximumLength Receives the maximum length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanMaximumLength(const DCP_CanonicalHuffmanTable *table,
                                             dcpU32 *maximumLength);
/**
 * @brief Writes the canonical Huffman code for a symbol.
 * @param table Table to use.
 * @param output Destination bit output.
 * @param symbol Symbol to encode.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanWriteSymbol(const DCP_CanonicalHuffmanTable *table,
                                           DCP_BitOutput *output, dcpI32 symbol);
/**
 * @brief Reads a canonical Huffman coded symbol.
 * @param table Table to use.
 * @param input Source bit input.
 * @param symbol Receives the decoded symbol.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanReadSymbol(const DCP_CanonicalHuffmanTable *table,
                                          DCP_BitInput *input, dcpI32 *symbol);

/**
 * @brief Encodes input with canonical Huffman coding.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength);
/**
 * @brief Encodes input with canonical Huffman coding using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param inputLength Number of input bytes to process.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                           dcpSize inputLength, const DCP_Allocator *allocator);
/**
 * @brief Decodes canonical Huffman coded input.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param outputLength Number of output bytes to produce.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_CanonicalHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                      dcpSize outputLength);

DCP_END_EXTERN_C

#endif
