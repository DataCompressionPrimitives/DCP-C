/*!
 * @file dcp/codes/dictsup.h
 * @brief Shared header, dictionary-prefix and SHA-256 helpers for dictionary codecs.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_DICTSUP_H
#define DCP_CODES_DICTSUP_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "dict.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Codec encode callback used by dictionary framing helpers.
 */
typedef DCP_Status (*DCP_DictionaryCodecEncodeFn)(DCP_BitOutput *output, DCP_BitInput *input,
                                                  dcpSize inputLength);
/**
 * @brief Codec decode callback used by dictionary framing helpers.
 */
typedef DCP_Status (*DCP_DictionaryCodecDecodeFn)(DCP_BitInput *input, DCP_BitOutput *output,
                                                  dcpSize outputLength);

/**
 * @brief Returns the total shared-dictionary prefix length.
 * @param hint Shared dictionary hint.
 * @param totalLength Receives the total prefix length.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryTotalLength(const DCP_SharedDictionaryHint *hint, dcpU64 *totalLength);
/**
 * @brief Encodes input with a shared dictionary prefix and codec.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Shared dictionary hint.
 * @param encode Codec encode callback.
 * @param magic Format magic bytes.
 * @param magicLength Number of magic bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryEncode(DCP_BitOutput *output, DCP_BitInput *input,
                                const DCP_SharedDictionaryHint *hint,
                                DCP_DictionaryCodecEncodeFn encode, const dcpU8 *magic,
                                dcpSize magicLength);
/**
 * @brief Encodes input with a shared dictionary prefix and codec using an allocator.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Shared dictionary hint.
 * @param encode Codec encode callback.
 * @param magic Format magic bytes.
 * @param magicLength Number of magic bytes.
 * @param allocator Allocator to use.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryEncodeAlloc(DCP_BitOutput *output, DCP_BitInput *input,
                                     const DCP_SharedDictionaryHint *hint,
                                     DCP_DictionaryCodecEncodeFn encode, const dcpU8 *magic,
                                     dcpSize magicLength, const DCP_Allocator *allocator);
/**
 * @brief Decodes a shared dictionary framed stream.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Shared dictionary hint.
 * @param decode Codec decode callback.
 * @param magic Expected format magic bytes.
 * @param magicLength Number of magic bytes.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryDecode(DCP_BitInput *input, DCP_BitOutput *output,
                                const DCP_SharedDictionaryHint *hint,
                                DCP_DictionaryCodecDecodeFn decode, const dcpU8 *magic,
                                dcpSize magicLength);
/**
 * @brief Decodes a shared dictionary framed stream using an allocator.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Shared dictionary hint.
 * @param decode Codec decode callback.
 * @param magic Expected format magic bytes.
 * @param magicLength Number of magic bytes.
 * @param allocator Allocator to use.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_DictionaryDecodeAlloc(DCP_BitInput *input, DCP_BitOutput *output,
                                     const DCP_SharedDictionaryHint *hint,
                                     DCP_DictionaryCodecDecodeFn decode, const dcpU8 *magic,
                                     dcpSize magicLength, const DCP_Allocator *allocator);

DCP_END_EXTERN_C

#endif
