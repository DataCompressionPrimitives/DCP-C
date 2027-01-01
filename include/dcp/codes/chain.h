/*!
 * @file dcp/codes/chain.h
 * @brief Transform chain composition helpers.
 * @ingroup dcp_codes
 */

#ifndef DCP_CODES_CHAIN_H
#define DCP_CODES_CHAIN_H

#include "../types.h"
#include "../status.h"
#include "../alloc.h"
#include "../io/bitin.h"
#include "../io/bitout.h"
#include "xform.h"

DCP_BEGIN_EXTERN_C

/**
 * @brief Opaque chain of transforms followed by a terminal codec.
 */
typedef struct DCP_ChainedCodec DCP_ChainedCodec;

/**
 * @brief Creates a codec that applies transform stages before a terminal codec.
 * @param out Receives the new codec.
 * @param terminal Terminal codec applied last on encode and first on decode.
 * @param stages Array of transform stages.
 * @param stageCount Number of transform stages.
 * @param allocator Allocator to use; NULL selects the default allocator.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ChainedCodecCreate(DCP_ChainedCodec **out, const DCP_Codec *terminal,
                                  const DCP_Transform *stages, dcpSize stageCount,
                                  const DCP_Allocator *allocator);
/**
 * @brief Destroys a chained codec.
 * @param codec Codec to destroy.
 */
void DCP_ChainedCodecDestroy(DCP_ChainedCodec *codec);
/**
 * @brief Returns the number of transform stages in a chained codec.
 * @param codec Codec to inspect.
 * @param count Receives the stage count.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ChainedCodecStageCount(const DCP_ChainedCodec *codec, dcpSize *count);
/**
 * @brief Encodes input through the transform chain and terminal codec.
 * @param codec Codec to use.
 * @param output Destination bit output.
 * @param input Source bit input.
 * @param hint Optional codec hint; may be NULL.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ChainedCodecEncode(DCP_ChainedCodec *codec, DCP_BitOutput *output,
                                  DCP_BitInput *input, const void *hint);
/**
 * @brief Decodes input through the terminal codec and inverse transform chain.
 * @param codec Codec to use.
 * @param input Source bit input.
 * @param output Destination bit output.
 * @param hint Optional codec hint; may be NULL.
 * @return DCP_OK on success, or a DCP_Status error code.
 */
DCP_Status DCP_ChainedCodecDecode(DCP_ChainedCodec *codec, DCP_BitInput *input,
                                  DCP_BitOutput *output, const void *hint);

DCP_END_EXTERN_C

#endif
