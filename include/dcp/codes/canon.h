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

#define DCP_CANONICAL_HUFFMAN_MAX_SYMBOLS 256
#define DCP_CANONICAL_HUFFMAN_MAX_CODE_BITS 62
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

DCP_Status DCP_CanonicalHuffmanBuild(const dcpI32 *symbols, const dcpU64 *weights, dcpU32 count,
                                     dcpU32 maximumCodeBits, DCP_CanonicalHuffmanTable *table);
DCP_Status DCP_CanonicalHuffmanFromLengths(const dcpI32 *symbols, const dcpU32 *lengths,
                                           dcpU32 count, DCP_CanonicalHuffmanTable *table);
dcpU32 DCP_CanonicalHuffmanSymbolCount(const DCP_CanonicalHuffmanTable *table);
DCP_Status DCP_CanonicalHuffmanSymbolAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpI32 *symbol);
DCP_Status DCP_CanonicalHuffmanLengthAt(const DCP_CanonicalHuffmanTable *table, dcpU32 index,
                                        dcpU32 *length);
DCP_Status DCP_CanonicalHuffmanCodeLength(const DCP_CanonicalHuffmanTable *table, dcpI32 symbol,
                                          dcpU32 *length);
DCP_Status DCP_CanonicalHuffmanMaximumLength(const DCP_CanonicalHuffmanTable *table,
                                             dcpU32 *maximumLength);
DCP_Status DCP_CanonicalHuffmanWriteSymbol(const DCP_CanonicalHuffmanTable *table,
                                           DCP_BitOutput *output, dcpI32 symbol);
DCP_Status DCP_CanonicalHuffmanReadSymbol(const DCP_CanonicalHuffmanTable *table,
                                          DCP_BitInput *input, dcpI32 *symbol);

DCP_Status DCP_CanonicalHuffmanEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                      dcpSize inputLength);
DCP_Status DCP_CanonicalHuffmanEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                           dcpSize inputLength, const DCP_Allocator *allocator);
DCP_Status DCP_CanonicalHuffmanDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                      dcpSize outputLength);

DCP_END_EXTERN_C

#endif
